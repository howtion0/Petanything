#pragma once

/*
 * Electrical pin map for the Waveshare-compatible ESP32-S3R8 board using
 * KD017HVOSN005-C000 (CO5300 + FT3168).
 */

/* CO5300 QSPI */
#define BOARD_LCD_SDIO0_GPIO       4
#define BOARD_LCD_SDIO1_GPIO       5
#define BOARD_LCD_SDIO2_GPIO       6
#define BOARD_LCD_SDIO3_GPIO       7
#define BOARD_LCD_SCLK_GPIO       11
#define BOARD_LCD_CS_GPIO         12
#define BOARD_LCD_WIDTH          368
#define BOARD_LCD_HEIGHT         448
#define BOARD_LCD_X_OFFSET        16
#define BOARD_LCD_Y_OFFSET         0

/* Shared I2C */
#define BOARD_I2C_SDA_GPIO        15
#define BOARD_I2C_SCL_GPIO        14
#define BOARD_TOUCH_INT_GPIO      21
#define BOARD_TCA9554_ADDRESS   0x20
#define BOARD_FT3168_ADDRESS    0x38

/* TCA9554 outputs */
#define BOARD_EXIO_LCD_RESET        0
#define BOARD_EXIO_LCD_VCI_EN       1
#define BOARD_EXIO_TOUCH_RESET      2
#define BOARD_EXIO_RTC_INT          3
#define BOARD_EXIO_SYS_OUT          4
#define BOARD_EXIO_AXP_IRQ          5
#define BOARD_EXIO_QMI_INT1         6
#define BOARD_EXIO_SD_CS            7

/* ES8311 / NS4150B */
#define BOARD_I2S_MCLK_GPIO       16
#define BOARD_I2S_BCLK_GPIO        9
#define BOARD_I2S_DOUT_GPIO        8
#define BOARD_I2S_DIN_GPIO        10
#define BOARD_I2S_LRCK_GPIO       45
#define BOARD_PA_ENABLE_GPIO      46

/* microSD, 1-bit SDMMC */
#define BOARD_SD_CMD_GPIO          1
#define BOARD_SD_CLK_GPIO          2
#define BOARD_SD_DATA0_GPIO        3

/* Native USB and UART */
#define BOARD_USB_DN_GPIO         19
#define BOARD_USB_DP_GPIO         20
#define BOARD_UART0_TX_GPIO       43
#define BOARD_UART0_RX_GPIO       44

/* GPIO13 is available only because KD017 P_TE is explicitly NC. */
#define BOARD_SPARE_GPIO13        13

