#pragma once
#include <driver/gpio.h>

// Alientek DNESP32S3B3, ST7789V2 + CHSC5432. Not Espressif ESP-BOX-3.
#define DISPLAY_WIDTH 320
#define DISPLAY_HEIGHT 240
#define DISPLAY_SWAP_XY true
#define DISPLAY_MIRROR_X true
#define DISPLAY_MIRROR_Y false
#define LCD_SCLK_PIN GPIO_NUM_15
#define LCD_MOSI_PIN GPIO_NUM_16
#define LCD_MISO_PIN GPIO_NUM_17
#define LCD_CS_PIN GPIO_NUM_47
#define LCD_DC_PIN GPIO_NUM_48
#define BOARD_I2C_SDA GPIO_NUM_3
#define BOARD_I2C_SCL GPIO_NUM_2
#define BOOT_BUTTON_GPIO GPIO_NUM_0
#define AUDIO_I2S_MCLK GPIO_NUM_21
#define AUDIO_I2S_BCLK GPIO_NUM_38
#define AUDIO_I2S_WS GPIO_NUM_39
#define AUDIO_I2S_DOUT GPIO_NUM_40
#define AUDIO_I2S_DIN GPIO_NUM_41

constexpr uint16_t kBacklight = 1u << 8;  // Active low, binary GPIO control.
constexpr uint16_t kTouchReset = 1u << 15; // Shared with camera; reset once.
constexpr uint16_t kPowerOutputs = (1u << 4) | (1u << 5) | (1u << 11) |
                                  (1u << 12) | (1u << 13) | (1u << 14);
// K1, K2, charge status, charge control and external GPIO remain inputs.
constexpr uint16_t kOutputMask = kPowerOutputs | kBacklight | kTouchReset;
