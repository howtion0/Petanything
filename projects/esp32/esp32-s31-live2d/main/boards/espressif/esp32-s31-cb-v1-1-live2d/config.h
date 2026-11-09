#ifndef ESP32_S31_CB_V1_1_LIVE2D_CONFIG_H
#define ESP32_S31_CB_V1_1_LIVE2D_CONFIG_H

#include <driver/gpio.h>
#include <driver/spi_master.h>

#define AUDIO_INPUT_SAMPLE_RATE  16000
#define AUDIO_OUTPUT_SAMPLE_RATE 16000
#define AUDIO_I2S_GPIO_MCLK GPIO_NUM_2
#define AUDIO_I2S_GPIO_BCLK GPIO_NUM_3
#define AUDIO_I2S_GPIO_WS   GPIO_NUM_4
#define AUDIO_I2S_GPIO_DIN  GPIO_NUM_6
#define AUDIO_I2S_GPIO_DOUT GPIO_NUM_5
#define AUDIO_CODEC_I2C_SDA_PIN GPIO_NUM_9
#define AUDIO_CODEC_I2C_SCL_PIN GPIO_NUM_56
#define AUDIO_CODEC_PA_PIN GPIO_NUM_7
#define AUDIO_CODEC_ES8389_ADDR ES8389_CODEC_DEFAULT_ADDR
#define AUDIO_CODEC_USE_MCLK false
#define AUDIO_INPUT_CHANNELS 2
#define AUDIO_OUTPUT_CHANNELS 2

#define BOOT_BUTTON_GPIO GPIO_NUM_61

#define DISPLAY_WIDTH 480
#define DISPLAY_HEIGHT 320
#define DISPLAY_MIRROR_X false
#define DISPLAY_MIRROR_Y false
#define DISPLAY_SWAP_XY false
#define DISPLAY_OFFSET_X 0
#define DISPLAY_OFFSET_Y 0

// ST7796U 4-wire SPI module. These pins are freed when the old RGB LCD is
// removed; all signals are 3.3V logic on the S31 carrier.
#define LCD_SPI_HOST SPI2_HOST
#define LCD_SPI_SCLK GPIO_NUM_57 // P1 top row, position 3
#define LCD_SPI_MOSI GPIO_NUM_46 // P1 bottom row, position 7
#define LCD_SPI_MISO GPIO_NUM_42 // P1 top row, position 5
#define LCD_SPI_CS GPIO_NUM_54   // P1 top row, position 6
#define LCD_SPI_DC GPIO_NUM_19   // P1 top row, position 7
#define LCD_RESET_GPIO GPIO_NUM_13 // P1 top row, position 8
#define LCD_BACKLIGHT_GPIO GPIO_NUM_12 // P1 top row, position 9

// FT6336U is FT5x06-compatible. The existing S31 I2C bus is GPIO0/1.
#define TOUCH_RESET_GPIO GPIO_NUM_39 // P1 bottom row, position 5
#define TOUCH_INT_GPIO GPIO_NUM_55
#define TOUCH_I2C_SDA_GPIO GPIO_NUM_9 // P1 top row, position 10
#define TOUCH_I2C_SCL_GPIO GPIO_NUM_56 // P1 bottom row, position 3
#define TOUCH_I2C_ADDR 0x38

// Keep the real ES8389 implementation in the tree, but do not probe audio
// hardware during LCD bring-up. Restore to 0 after the panel is stable.
#define SCREEN_BRINGUP_ONLY 1

#endif
