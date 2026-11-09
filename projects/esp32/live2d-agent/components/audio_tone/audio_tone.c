#include "audio_tone.h"

#include <stdint.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/i2s_std.h"
#include "es8311.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "openlive2d_board_touch_amoled_1_8.h"

#define AUDIO_TONE_I2C_FREQ_HZ 400000
#define AUDIO_TONE_CODEC_ADDR ES8311_ADDRESS_0
#define AUDIO_TONE_I2S_MCLK_GPIO GPIO_NUM_16
#define AUDIO_TONE_I2S_BCLK_GPIO GPIO_NUM_9
#define AUDIO_TONE_I2S_WS_GPIO GPIO_NUM_45
#define AUDIO_TONE_I2S_DOUT_GPIO GPIO_NUM_8
#define AUDIO_TONE_I2S_DIN_GPIO GPIO_NUM_10
#define AUDIO_TONE_AMP_EN_GPIO GPIO_NUM_46
#define AUDIO_TONE_WRITE_TIMEOUT_MS 1000
#define AUDIO_TONE_MONO_CHUNK_BYTES 1024
#define AUDIO_TONE_STEREO_CHUNK_BYTES (AUDIO_TONE_MONO_CHUNK_BYTES * 2)
#define AUDIO_TONE_CODEC_VOLUME 65
#define AUDIO_TONE_PCM_GAIN_NUM 1
#define AUDIO_TONE_PCM_GAIN_DEN 1

static const char* TAG = "audio_tone";

static i2s_chan_handle_t s_tx_handle;
static i2c_master_dev_handle_t s_codec_i2c_dev;
static es8311_handle_t s_codec;
static uint32_t s_sample_rate_hz;
static bool s_ready;
static int16_t s_stereo_write_buffer[AUDIO_TONE_STEREO_CHUNK_BYTES / sizeof(int16_t)];

static int16_t audio_tone_scale_sample(int16_t sample)
{
    int32_t scaled = ((int32_t)sample * AUDIO_TONE_PCM_GAIN_NUM) / AUDIO_TONE_PCM_GAIN_DEN;
    if (scaled > INT16_MAX)
    {
        return INT16_MAX;
    }
    if (scaled < INT16_MIN)
    {
        return INT16_MIN;
    }
    return (int16_t)scaled;
}

static esp_err_t audio_tone_init_i2s(uint32_t sample_rate_hz)
{
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan_cfg.dma_desc_num = 6;
    chan_cfg.dma_frame_num = 240;
    ESP_RETURN_ON_ERROR(i2s_new_channel(&chan_cfg, &s_tx_handle, NULL), TAG, "i2s_new_channel failed");

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(sample_rate_hz),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = AUDIO_TONE_I2S_MCLK_GPIO,
            .bclk = AUDIO_TONE_I2S_BCLK_GPIO,
            .ws = AUDIO_TONE_I2S_WS_GPIO,
            .dout = AUDIO_TONE_I2S_DOUT_GPIO,
            .din = AUDIO_TONE_I2S_DIN_GPIO,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false,
            },
        },
    };
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(s_tx_handle, &std_cfg), TAG, "i2s std init failed");
    ESP_RETURN_ON_ERROR(i2s_channel_enable(s_tx_handle), TAG, "i2s enable failed");
    return ESP_OK;
}

static esp_err_t audio_tone_init_codec(uint32_t sample_rate_hz)
{
    gpio_config_t amp_cfg = {
        .pin_bit_mask = BIT64(AUDIO_TONE_AMP_EN_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&amp_cfg), TAG, "amp gpio config failed");
    ESP_RETURN_ON_ERROR(gpio_set_level(AUDIO_TONE_AMP_EN_GPIO, 1), TAG, "amp enable failed");

    ESP_RETURN_ON_ERROR(openlive2d_board_touch_amoled_1_8_add_i2c_device(
                            AUDIO_TONE_CODEC_ADDR, AUDIO_TONE_I2C_FREQ_HZ, &s_codec_i2c_dev),
        TAG, "es8311 i2c add failed");

    s_codec = es8311_create(s_codec_i2c_dev);
    ESP_RETURN_ON_FALSE(s_codec, ESP_ERR_NO_MEM, TAG, "es8311 create failed");

    const es8311_clock_config_t clk_cfg = {
        .mclk_inverted = false,
        .sclk_inverted = false,
        .mclk_from_mclk_pin = true,
        .mclk_frequency = (int)(sample_rate_hz * 256),
        .sample_frequency = (int)sample_rate_hz,
    };
    ESP_RETURN_ON_ERROR(es8311_init(s_codec, &clk_cfg, ES8311_RESOLUTION_16, ES8311_RESOLUTION_16), TAG, "es8311 init failed");
    ESP_RETURN_ON_ERROR(es8311_microphone_config(s_codec, false), TAG, "es8311 mic config failed");
    ESP_RETURN_ON_ERROR(es8311_voice_volume_set(s_codec, AUDIO_TONE_CODEC_VOLUME, NULL), TAG, "es8311 volume failed");
    ESP_RETURN_ON_ERROR(es8311_voice_mute(s_codec, false), TAG, "es8311 unmute failed");
    return ESP_OK;
}

esp_err_t audio_tone_init(uint32_t sample_rate_hz)
{
    if (s_ready)
    {
        return ESP_OK;
    }
    ESP_RETURN_ON_ERROR(audio_tone_init_i2s(sample_rate_hz), TAG, "i2s init failed");
    ESP_RETURN_ON_ERROR(audio_tone_init_codec(sample_rate_hz), TAG, "codec init failed");
    s_sample_rate_hz = sample_rate_hz;
    s_ready = true;
    ESP_LOGI(TAG, "audio ready sample_rate=%u heap_sram=%u heap_psram=%u",
        (unsigned int)s_sample_rate_hz,
        (unsigned int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
        (unsigned int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    return ESP_OK;
}

static esp_err_t audio_tone_write_all(const uint8_t* data, size_t len)
{
    ESP_RETURN_ON_FALSE(s_ready && s_tx_handle, ESP_ERR_INVALID_STATE, TAG, "audio not initialized");
    while (len > 0)
    {
        size_t written = 0;
        esp_err_t err = i2s_channel_write(s_tx_handle, data, len, &written, pdMS_TO_TICKS(AUDIO_TONE_WRITE_TIMEOUT_MS));
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "i2s write failed at %u: %s", (unsigned int)len, esp_err_to_name(err));
            return err;
        }
        data += written;
        len -= written;
    }
    return ESP_OK;
}

esp_err_t audio_tone_play_flash_pcm_s16le_stereo(const uint8_t* pcm, size_t len)
{
    ESP_RETURN_ON_FALSE(pcm || len == 0, ESP_ERR_INVALID_ARG, TAG, "pcm is null");
    ESP_RETURN_ON_FALSE((len & 1u) == 0, ESP_ERR_INVALID_ARG, TAG, "stereo pcm length must be even");

    while (len > 0)
    {
        const size_t in_bytes = len > AUDIO_TONE_STEREO_CHUNK_BYTES ? AUDIO_TONE_STEREO_CHUNK_BYTES : len;
        const size_t samples = in_bytes / sizeof(int16_t);
        const int16_t* stereo = (const int16_t*)pcm;
        for (size_t i = 0; i < samples; ++i)
        {
            s_stereo_write_buffer[i] = audio_tone_scale_sample(stereo[i]);
        }
        ESP_RETURN_ON_ERROR(audio_tone_write_all((const uint8_t*)s_stereo_write_buffer, samples * sizeof(int16_t)), TAG, "pcm write failed");
        pcm += samples * sizeof(int16_t);
        len -= samples * sizeof(int16_t);
    }

    static const uint8_t silence[1024] = {0};
    return audio_tone_write_all(silence, sizeof(silence));
}

esp_err_t audio_tone_write_pcm_s16le_mono_as_stereo(const uint8_t* pcm, size_t len)
{
    ESP_RETURN_ON_FALSE(pcm || len == 0, ESP_ERR_INVALID_ARG, TAG, "pcm is null");
    ESP_RETURN_ON_FALSE((len & 1u) == 0, ESP_ERR_INVALID_ARG, TAG, "mono pcm length must be even");

    while (len > 0)
    {
        const size_t in_bytes = len > AUDIO_TONE_MONO_CHUNK_BYTES ? AUDIO_TONE_MONO_CHUNK_BYTES : len;
        const size_t samples = in_bytes / sizeof(int16_t);
        const int16_t* mono = (const int16_t*)pcm;
        for (size_t i = 0; i < samples; ++i)
        {
            const int16_t scaled = audio_tone_scale_sample(mono[i]);
            s_stereo_write_buffer[(i * 2) + 0] = scaled;
            s_stereo_write_buffer[(i * 2) + 1] = scaled;
        }
        ESP_RETURN_ON_ERROR(audio_tone_write_all((const uint8_t*)s_stereo_write_buffer, in_bytes * 2), TAG, "mono pcm write failed");
        pcm += in_bytes;
        len -= in_bytes;
    }
    return ESP_OK;
}
