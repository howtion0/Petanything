#ifndef AUDIO_TONE_H
#define AUDIO_TONE_H

#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t audio_tone_init(uint32_t sample_rate_hz);
esp_err_t audio_tone_play_flash_pcm_s16le_stereo(const uint8_t* pcm, size_t len);
esp_err_t audio_tone_write_pcm_s16le_mono_as_stereo(const uint8_t* pcm, size_t len);

#ifdef __cplusplus
}
#endif

#endif
