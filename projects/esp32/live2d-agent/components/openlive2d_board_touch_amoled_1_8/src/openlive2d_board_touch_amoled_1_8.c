#include "openlive2d_board_touch_amoled_1_8.h"

#include <math.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_lcd_co5300.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "lvgl.h"

#define BOARD_SPI_HOST SPI2_HOST
#define BOARD_PIN_NUM_LCD_CS 12
#define BOARD_PIN_NUM_LCD_PCLK 11
#define BOARD_PIN_NUM_LCD_DATA0 4
#define BOARD_PIN_NUM_LCD_DATA1 5
#define BOARD_PIN_NUM_LCD_DATA2 6
#define BOARD_PIN_NUM_LCD_DATA3 7
#define BOARD_LCD_PHYS_H_RES 368
#define BOARD_LCD_PHYS_V_RES 448
#define BOARD_LCD_PCLK_HZ (20 * 1000 * 1000)
#define BOARD_LCD_INIT_BRIGHTNESS 70

#define BOARD_I2C_NUM I2C_NUM_0
#define BOARD_PIN_NUM_I2C_SCL 14
#define BOARD_PIN_NUM_I2C_SDA 15
#define BOARD_I2C_FREQ_HZ 400000
#define BOARD_I2C_XFER_TIMEOUT_MS 50

#define BOARD_CO5300_X_GAP 0x10

#define BOARD_CST816_ADDR 0x15
#define BOARD_CST816_REG_TOUCH_DATA 0x02
#define BOARD_CST816_REG_CHIP_ID 0xA7
#define BOARD_TOUCH_SAMPLE_PERIOD_MS 40
#define BOARD_TOUCH_ERROR_BACKOFF_MS 250
#define BOARD_TOUCH_LONG_BACKOFF_MS 1000

#define BOARD_QMI8658_ADDR 0x6B
#define BOARD_QMI8658_WHO_AM_I 0x00
#define BOARD_QMI8658_CTRL1 0x02
#define BOARD_QMI8658_CTRL2 0x03
#define BOARD_QMI8658_CTRL3 0x04
#define BOARD_QMI8658_CTRL7 0x08
#define BOARD_QMI8658_STATUS0 0x2E
#define BOARD_QMI8658_AX_L 0x35
#define BOARD_QMI8658_RESET 0x60
#define BOARD_QMI8658_ACC_SCALE_G (4.0f / 32768.0f)
#define BOARD_QMI8658_GYRO_SCALE_DPS (512.0f / 32768.0f)
#define BOARD_QMI8658_SAMPLE_PERIOD_MS 20

#define BOARD_LVGL_TICK_PERIOD_MS 2
#define BOARD_LVGL_TASK_MAX_DELAY_MS 500
#define BOARD_LVGL_TASK_MIN_DELAY_MS 1
#define BOARD_LCD_DMA_ROWS 8
#define BOARD_LCD_DMA_BUFFER_COUNT 2

static const char* TAG = "openlive2d_amoled";

static SemaphoreHandle_t s_lvgl_mux;
static SemaphoreHandle_t s_i2c_mux;
static SemaphoreHandle_t s_lcd_flush_done;
static esp_lcd_panel_io_handle_t s_panel_io;
static esp_lcd_panel_handle_t s_panel;
static i2c_master_bus_handle_t s_i2c_bus;
static i2c_master_dev_handle_t s_cst816_dev;
static i2c_master_dev_handle_t s_qmi8658_dev;
static uint16_t* s_lcd_dma_buf[BOARD_LCD_DMA_BUFFER_COUNT];
static OpenLive2DBoardTouchState s_touch_state;
static OpenLive2DBoardImuState s_imu_state;
static portMUX_TYPE s_touch_mux = portMUX_INITIALIZER_UNLOCKED;
static portMUX_TYPE s_imu_mux = portMUX_INITIALIZER_UNLOCKED;

static i2c_master_dev_handle_t i2c_device_for_addr(uint8_t addr)
{
    if (addr == BOARD_CST816_ADDR)
    {
        return s_cst816_dev;
    }
    if (addr == BOARD_QMI8658_ADDR)
    {
        return s_qmi8658_dev;
    }
    return NULL;
}

esp_err_t openlive2d_board_touch_amoled_1_8_add_i2c_device(
    uint16_t device_address,
    uint32_t scl_speed_hz,
    i2c_master_dev_handle_t* out_handle)
{
    ESP_RETURN_ON_FALSE(s_i2c_bus, ESP_ERR_INVALID_STATE, TAG, "i2c bus not initialized");
    ESP_RETURN_ON_FALSE(out_handle, ESP_ERR_INVALID_ARG, TAG, "i2c handle output is null");
    const i2c_device_config_t dev_conf = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = device_address,
        .scl_speed_hz = scl_speed_hz,
        .scl_wait_us = 20000,
    };
    return i2c_master_bus_add_device(s_i2c_bus, &dev_conf, out_handle);
}

static const co5300_lcd_init_cmd_t s_lcd_init_cmds[] = {
    {0xFE, (uint8_t[]){0x00}, 1, 0},
    {0xC4, (uint8_t[]){0x80}, 1, 0},
    {0x3A, (uint8_t[]){0x55}, 1, 0},
    {0x35, (uint8_t[]){0x00}, 1, 0},
    {0x53, (uint8_t[]){0x20}, 1, 0},
    {0x51, (uint8_t[]){0xFF}, 1, 0},
    {0x63, (uint8_t[]){0xFF}, 1, 0},
    {0x2A, (uint8_t[]){0x00, 0x00, 0x01, 0x6F}, 4, 0},
    {0x2B, (uint8_t[]){0x00, 0x00, 0x01, 0xBF}, 4, 0},
    {0x11, (uint8_t[]){0x00}, 0, 100},
    {0x29, (uint8_t[]){0x00}, 0, 0},
};

static bool lcd_color_trans_done_cb(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_io_event_data_t* edata, void* user_ctx)
{
    (void)panel_io;
    (void)edata;
    (void)user_ctx;
    if (!s_lcd_flush_done)
    {
        return false;
    }
    BaseType_t high_task_woken = pdFALSE;
    xSemaphoreGiveFromISR(s_lcd_flush_done, &high_task_woken);
    return high_task_woken == pdTRUE;
}

bool openlive2d_board_lvgl_lock(int timeout_ms)
{
    if (!s_lvgl_mux)
    {
        return false;
    }
    const TickType_t timeout_ticks = timeout_ms < 0 ? portMAX_DELAY : pdMS_TO_TICKS(timeout_ms);
    return xSemaphoreTakeRecursive(s_lvgl_mux, timeout_ticks) == pdTRUE;
}

void openlive2d_board_lvgl_unlock(void)
{
    if (s_lvgl_mux)
    {
        xSemaphoreGiveRecursive(s_lvgl_mux);
    }
}

OpenLive2DBoardTouchState openlive2d_board_touch_amoled_1_8_get_touch(void)
{
    OpenLive2DBoardTouchState state;
    portENTER_CRITICAL(&s_touch_mux);
    state = s_touch_state;
    portEXIT_CRITICAL(&s_touch_mux);
    return state;
}

OpenLive2DBoardImuState openlive2d_board_touch_amoled_1_8_get_imu(void)
{
    OpenLive2DBoardImuState state;
    portENTER_CRITICAL(&s_imu_mux);
    state = s_imu_state;
    portEXIT_CRITICAL(&s_imu_mux);
    return state;
}

static esp_err_t i2c_write_bytes(uint8_t addr, const uint8_t* data, size_t len)
{
    i2c_master_dev_handle_t dev = i2c_device_for_addr(addr);
    if (!dev)
    {
        return ESP_ERR_INVALID_STATE;
    }
    if (s_i2c_mux)
    {
        xSemaphoreTake(s_i2c_mux, portMAX_DELAY);
    }
    esp_err_t err = i2c_master_transmit(dev, data, len, BOARD_I2C_XFER_TIMEOUT_MS);
    if (s_i2c_mux)
    {
        xSemaphoreGive(s_i2c_mux);
    }
    return err;
}

static esp_err_t i2c_write_read(uint8_t addr, uint8_t reg, uint8_t* data, size_t len)
{
    i2c_master_dev_handle_t dev = i2c_device_for_addr(addr);
    if (!dev)
    {
        return ESP_ERR_INVALID_STATE;
    }
    if (s_i2c_mux)
    {
        xSemaphoreTake(s_i2c_mux, portMAX_DELAY);
    }
    esp_err_t err = i2c_master_transmit_receive(dev, &reg, 1, data, len, BOARD_I2C_XFER_TIMEOUT_MS);
    if (s_i2c_mux)
    {
        xSemaphoreGive(s_i2c_mux);
    }
    return err;
}

static esp_err_t i2c_write_reg(uint8_t addr, uint8_t reg, uint8_t value)
{
    const uint8_t data[2] = {reg, value};
    return i2c_write_bytes(addr, data, sizeof(data));
}

static esp_err_t i2c_init(void)
{
    const i2c_master_bus_config_t bus_conf = {
        .i2c_port = BOARD_I2C_NUM,
        .sda_io_num = BOARD_PIN_NUM_I2C_SDA,
        .scl_io_num = BOARD_PIN_NUM_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus_conf, &s_i2c_bus), TAG, "i2c master bus failed");
    ESP_RETURN_ON_ERROR(openlive2d_board_touch_amoled_1_8_add_i2c_device(
                            BOARD_CST816_ADDR, BOARD_I2C_FREQ_HZ, &s_cst816_dev),
        TAG, "CST816 i2c add failed");
    ESP_RETURN_ON_ERROR(openlive2d_board_touch_amoled_1_8_add_i2c_device(
                            BOARD_QMI8658_ADDR, BOARD_I2C_FREQ_HZ, &s_qmi8658_dev),
        TAG, "QMI8658 i2c add failed");
    s_i2c_mux = xSemaphoreCreateMutex();
    ESP_RETURN_ON_FALSE(s_i2c_mux, ESP_ERR_NO_MEM, TAG, "i2c mutex failed");
    return ESP_OK;
}

static esp_err_t display_init(void)
{
    ESP_LOGI(TAG, "initialize CO5300 QSPI AMOLED V2 %dx%d RGB565",
        OPENLIVE2D_BOARD_LCD_H_RES, OPENLIVE2D_BOARD_LCD_V_RES);
    const spi_bus_config_t buscfg = CO5300_PANEL_BUS_QSPI_CONFIG(
        BOARD_PIN_NUM_LCD_PCLK,
        BOARD_PIN_NUM_LCD_DATA0,
        BOARD_PIN_NUM_LCD_DATA1,
        BOARD_PIN_NUM_LCD_DATA2,
        BOARD_PIN_NUM_LCD_DATA3,
        OPENLIVE2D_BOARD_LCD_H_RES * BOARD_LCD_DMA_ROWS * sizeof(uint16_t));
    ESP_RETURN_ON_ERROR(spi_bus_initialize(BOARD_SPI_HOST, &buscfg, SPI_DMA_CH_AUTO), TAG, "spi_bus_initialize failed");

    s_lcd_flush_done = xSemaphoreCreateCounting(BOARD_LCD_DMA_BUFFER_COUNT, 0);
    ESP_RETURN_ON_FALSE(s_lcd_flush_done, ESP_ERR_NO_MEM, TAG, "LCD flush semaphore allocation failed");

    const esp_lcd_panel_io_spi_config_t io_config = {
        .cs_gpio_num = BOARD_PIN_NUM_LCD_CS,
        .dc_gpio_num = -1,
        .spi_mode = 0,
        .pclk_hz = BOARD_LCD_PCLK_HZ,
        .trans_queue_depth = 10,
        .on_color_trans_done = lcd_color_trans_done_cb,
        .user_ctx = NULL,
        .lcd_cmd_bits = 32,
        .lcd_param_bits = 8,
        .flags = {.quad_mode = true},
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)BOARD_SPI_HOST, &io_config, &s_panel_io),
        TAG, "panel io init failed");

    co5300_vendor_config_t vendor_cfg = {
        .init_cmds = s_lcd_init_cmds,
        .init_cmds_size = sizeof(s_lcd_init_cmds) / sizeof(s_lcd_init_cmds[0]),
        .flags = {.use_qspi_interface = 1},
    };
    const esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = -1,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .data_endian = LCD_RGB_DATA_ENDIAN_BIG,
        .bits_per_pixel = 16,
        .vendor_config = &vendor_cfg,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_co5300(s_panel_io, &panel_config, &s_panel), TAG, "co5300 init failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(s_panel), TAG, "panel reset failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(s_panel), TAG, "panel init failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_set_gap(s_panel, BOARD_CO5300_X_GAP, 0), TAG, "panel gap failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_disp_on_off(s_panel, true), TAG, "panel on failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_co5300_set_brightness(s_panel, BOARD_LCD_INIT_BRIGHTNESS),
        TAG, "panel brightness failed");
    for (size_t i = 0; i < BOARD_LCD_DMA_BUFFER_COUNT; ++i)
    {
        s_lcd_dma_buf[i] = heap_caps_malloc(
            OPENLIVE2D_BOARD_LCD_H_RES * BOARD_LCD_DMA_ROWS * sizeof(uint16_t),
            MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT);
        ESP_RETURN_ON_FALSE(s_lcd_dma_buf[i], ESP_ERR_NO_MEM, TAG, "LCD DMA buffer allocation failed");
    }
    return ESP_OK;
}

static esp_err_t cst816_read_regs(uint8_t reg, uint8_t* data, size_t len)
{
    return i2c_write_read(BOARD_CST816_ADDR, reg, data, len);
}

static esp_err_t read_touch_state(OpenLive2DBoardTouchState* state)
{
    uint8_t touch_data[5] = {0};
    esp_err_t err = cst816_read_regs(BOARD_CST816_REG_TOUCH_DATA, touch_data, sizeof(touch_data));
    if (err != ESP_OK)
    {
        state->pressed = false;
        return err;
    }

    uint8_t finger_num = touch_data[0];
    if (finger_num == 0 || finger_num > 2)
    {
        state->pressed = false;
        return ESP_OK;
    }

    uint8_t xh = touch_data[1];
    uint8_t xl = touch_data[2];
    uint8_t yh = touch_data[3];
    uint8_t yl = touch_data[4];
    uint16_t phys_x = (uint16_t)(((xh & 0x0Fu) << 8) | xl);
    uint16_t phys_y = (uint16_t)(((yh & 0x0Fu) << 8) | yl);
    if (phys_x >= BOARD_LCD_PHYS_H_RES)
    {
        phys_x = BOARD_LCD_PHYS_H_RES - 1;
    }
    if (phys_y >= BOARD_LCD_PHYS_V_RES)
    {
        phys_y = BOARD_LCD_PHYS_V_RES - 1;
    }
    state->x = (uint16_t)((OPENLIVE2D_BOARD_LCD_H_RES - 1) - phys_y);
    state->y = phys_x;
    state->pressed = true;
    return ESP_OK;
}

static void touch_task(void* param)
{
    (void)param;
    OpenLive2DBoardTouchState state = {0};
    uint32_t consecutive_errors = 0;
    while (1)
    {
        esp_err_t err = read_touch_state(&state);
        if (err == ESP_OK)
        {
            consecutive_errors = 0;
        }
        else
        {
            consecutive_errors++;
            if ((consecutive_errors % 20u) == 1u)
            {
                ESP_LOGW(TAG, "CST816 touch read failed: %s (errors=%u)",
                    esp_err_to_name(err), (unsigned int)consecutive_errors);
            }
        }
        portENTER_CRITICAL(&s_touch_mux);
        s_touch_state = state;
        portEXIT_CRITICAL(&s_touch_mux);
        uint32_t delay_ms = BOARD_TOUCH_SAMPLE_PERIOD_MS;
        if (consecutive_errors >= 20u)
        {
            delay_ms = BOARD_TOUCH_LONG_BACKOFF_MS;
        }
        else if (consecutive_errors > 0u)
        {
            delay_ms = BOARD_TOUCH_ERROR_BACKOFF_MS;
        }
        vTaskDelay(pdMS_TO_TICKS(delay_ms));
    }
}

static esp_err_t touch_init(void)
{
    ESP_LOGI(TAG, "initialize CST816 touch over I2C");
    uint8_t chip_id = 0;
    esp_err_t touch_err = cst816_read_regs(BOARD_CST816_REG_CHIP_ID, &chip_id, 1);
    if (touch_err == ESP_OK)
    {
        ESP_LOGI(TAG, "CST816 chip id=0x%02x", chip_id);
    }
    else
    {
        ESP_LOGW(TAG, "CST816 chip id read failed: %s", esp_err_to_name(touch_err));
    }
    BaseType_t task_ok = xTaskCreatePinnedToCore(touch_task, "touch_poll", 1024 * 3, NULL, 4, NULL, 0);
    return task_ok == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}

static int16_t read_i16_le(const uint8_t* data)
{
    return (int16_t)((uint16_t)data[0] | ((uint16_t)data[1] << 8));
}

static esp_err_t qmi8658_write_byte(uint8_t reg, uint8_t value)
{
    return i2c_write_reg(BOARD_QMI8658_ADDR, reg, value);
}

static esp_err_t qmi8658_read(uint8_t reg, uint8_t* data, size_t len)
{
    return i2c_write_read(BOARD_QMI8658_ADDR, reg, data, len);
}

static esp_err_t qmi8658_init(void)
{
    uint8_t id = 0;
    esp_err_t err = qmi8658_read(BOARD_QMI8658_WHO_AM_I, &id, 1);
    if (err != ESP_OK)
    {
        ESP_LOGW(TAG, "QMI8658 probe failed: %s", esp_err_to_name(err));
        return err;
    }
    if (id != 0x05)
    {
        ESP_LOGW(TAG, "QMI8658 unexpected who_am_i=0x%02x", id);
        return ESP_ERR_NOT_FOUND;
    }

    ESP_RETURN_ON_ERROR(qmi8658_write_byte(BOARD_QMI8658_RESET, 0xB0), TAG, "QMI8658 reset failed");
    vTaskDelay(pdMS_TO_TICKS(10));
    ESP_RETURN_ON_ERROR(qmi8658_write_byte(BOARD_QMI8658_CTRL1, 0x40), TAG, "QMI8658 CTRL1 failed");
    ESP_RETURN_ON_ERROR(qmi8658_write_byte(BOARD_QMI8658_CTRL7, 0x03), TAG, "QMI8658 CTRL7 failed");
    ESP_RETURN_ON_ERROR(qmi8658_write_byte(BOARD_QMI8658_CTRL2, 0x95), TAG, "QMI8658 CTRL2 failed");
    ESP_RETURN_ON_ERROR(qmi8658_write_byte(BOARD_QMI8658_CTRL3, 0xD5), TAG, "QMI8658 CTRL3 failed");
    ESP_LOGI(TAG, "QMI8658 ready");
    return ESP_OK;
}

static esp_err_t qmi8658_read_state(OpenLive2DBoardImuState* state)
{
    uint8_t status = 0;
    esp_err_t err = qmi8658_read(BOARD_QMI8658_STATUS0, &status, 1);
    if (err != ESP_OK)
    {
        return err;
    }
    if ((status & 0x03u) == 0)
    {
        return ESP_ERR_INVALID_STATE;
    }

    uint8_t raw[12] = {0};
    err = qmi8658_read(BOARD_QMI8658_AX_L, raw, sizeof(raw));
    if (err != ESP_OK)
    {
        return err;
    }

    const int16_t acc_x = read_i16_le(&raw[0]);
    const int16_t acc_y = read_i16_le(&raw[2]);
    const int16_t acc_z = read_i16_le(&raw[4]);
    const int16_t gyro_x = read_i16_le(&raw[6]);
    const int16_t gyro_y = read_i16_le(&raw[8]);
    const int16_t gyro_z = read_i16_le(&raw[10]);

    state->acc_x_g = (float)acc_x * BOARD_QMI8658_ACC_SCALE_G;
    state->acc_y_g = (float)acc_y * BOARD_QMI8658_ACC_SCALE_G;
    state->acc_z_g = (float)acc_z * BOARD_QMI8658_ACC_SCALE_G;
    state->gyro_x_dps = (float)gyro_x * BOARD_QMI8658_GYRO_SCALE_DPS;
    state->gyro_y_dps = (float)gyro_y * BOARD_QMI8658_GYRO_SCALE_DPS;
    state->gyro_z_dps = (float)gyro_z * BOARD_QMI8658_GYRO_SCALE_DPS;
    state->angle_x_deg = atan2f(state->acc_x_g, sqrtf(state->acc_y_g * state->acc_y_g + state->acc_z_g * state->acc_z_g)) * 57.29578f;
    state->angle_y_deg = atan2f(state->acc_y_g, sqrtf(state->acc_x_g * state->acc_x_g + state->acc_z_g * state->acc_z_g)) * 57.29578f;
    state->angle_z_deg = atan2f(
                             sqrtf(state->acc_x_g * state->acc_x_g + state->acc_y_g * state->acc_y_g),
                             state->acc_z_g) *
        57.29578f;
    return ESP_OK;
}

static void qmi8658_task(void* param)
{
    (void)param;
    if (qmi8658_init() != ESP_OK)
    {
        ESP_LOGW(TAG, "QMI8658 disabled");
        vTaskDelete(NULL);
        return;
    }

    OpenLive2DBoardImuState state = {0};
    state.available = true;
    while (1)
    {
        if (qmi8658_read_state(&state) == ESP_OK)
        {
            state.available = true;
            state.sample_count++;
            portENTER_CRITICAL(&s_imu_mux);
            s_imu_state = state;
            portEXIT_CRITICAL(&s_imu_mux);
        }
        vTaskDelay(pdMS_TO_TICKS(BOARD_QMI8658_SAMPLE_PERIOD_MS));
    }
}

static esp_err_t imu_init(void)
{
    BaseType_t task_ok = xTaskCreatePinnedToCore(qmi8658_task, "qmi8658", 1024 * 3, NULL, 4, NULL, 0);
    return task_ok == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}

void openlive2d_board_touch_amoled_1_8_set_brightness(uint8_t level)
{
    if (level > 100)
    {
        level = 100;
    }
    if (s_panel)
    {
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_lcd_panel_co5300_set_brightness(s_panel, level));
    }
}

esp_err_t openlive2d_board_touch_amoled_1_8_draw_rgb565(
    int x_start,
    int y_start,
    int x_end,
    int y_end,
    const uint16_t* pixels)
{
    ESP_RETURN_ON_FALSE(s_panel, ESP_ERR_INVALID_STATE, TAG, "panel not initialized");
    ESP_RETURN_ON_FALSE(pixels, ESP_ERR_INVALID_ARG, TAG, "pixels is null");
    ESP_RETURN_ON_FALSE(s_lcd_dma_buf[0] && s_lcd_dma_buf[1], ESP_ERR_INVALID_STATE, TAG, "LCD DMA buffer not initialized");
    ESP_RETURN_ON_FALSE(x_start >= 0 && y_start >= 0 && x_end > x_start && y_end > y_start,
        ESP_ERR_INVALID_ARG, TAG, "invalid draw rectangle");

    const int width = x_end - x_start;
    const int phys_x_start = y_start;
    const int phys_x_end = y_end;
    const int phys_y_start = OPENLIVE2D_BOARD_LCD_H_RES - x_end;
    const int phys_y_end = OPENLIVE2D_BOARD_LCD_H_RES - x_start;
    const int phys_width = phys_x_end - phys_x_start;
    int y = phys_y_start;
    int inflight = 0;
    size_t dma_index = 0;
    while (y < phys_y_end)
    {
        int rows = phys_y_end - y;
        if (rows > BOARD_LCD_DMA_ROWS)
        {
            rows = BOARD_LCD_DMA_ROWS;
        }
        if (inflight >= BOARD_LCD_DMA_BUFFER_COUNT)
        {
            ESP_RETURN_ON_FALSE(xSemaphoreTake(s_lcd_flush_done, pdMS_TO_TICKS(1000)) == pdTRUE,
                ESP_ERR_TIMEOUT, TAG, "panel draw chunk timeout");
            --inflight;
        }
        for (int row = 0; row < rows; ++row)
        {
            const int phys_y = y + row;
            const int logical_x = (OPENLIVE2D_BOARD_LCD_H_RES - 1) - phys_y;
            uint16_t* dst = s_lcd_dma_buf[dma_index] + (size_t)row * (size_t)phys_width;
            for (int phys_x = phys_x_start; phys_x < phys_x_end; ++phys_x)
            {
                const int logical_y = phys_x;
                dst[phys_x - phys_x_start] =
                    pixels[(size_t)(logical_y - y_start) * (size_t)width + (size_t)(logical_x - x_start)];
            }
        }
        ESP_RETURN_ON_ERROR(esp_lcd_panel_draw_bitmap(
                                s_panel, phys_x_start, y, phys_x_end, y + rows, s_lcd_dma_buf[dma_index]),
            TAG, "panel draw chunk failed");
        ++inflight;
        dma_index = (dma_index + 1u) % BOARD_LCD_DMA_BUFFER_COUNT;
        y += rows;
    }
    while (inflight > 0)
    {
        ESP_RETURN_ON_FALSE(xSemaphoreTake(s_lcd_flush_done, pdMS_TO_TICKS(1000)) == pdTRUE,
            ESP_ERR_TIMEOUT, TAG, "panel draw chunk timeout");
        --inflight;
    }
    return ESP_OK;
}

static void increase_lvgl_tick(void* arg)
{
    (void)arg;
    lv_tick_inc(BOARD_LVGL_TICK_PERIOD_MS);
}

static esp_err_t lvgl_port_init(void)
{
    const esp_timer_create_args_t tick_args = {
        .callback = increase_lvgl_tick,
        .name = "openlive2d_lvgl_tick",
    };
    esp_timer_handle_t tick_timer = NULL;
    ESP_RETURN_ON_ERROR(esp_timer_create(&tick_args, &tick_timer), TAG, "esp_timer_create failed");
    return esp_timer_start_periodic(tick_timer, BOARD_LVGL_TICK_PERIOD_MS * 1000);
}

static void lvgl_task(void* param)
{
    (void)param;
    while (1)
    {
        uint32_t delay_ms = BOARD_LVGL_TASK_MAX_DELAY_MS;
        if (openlive2d_board_lvgl_lock(-1))
        {
            delay_ms = lv_timer_handler();
            openlive2d_board_lvgl_unlock();
        }
        if (delay_ms > BOARD_LVGL_TASK_MAX_DELAY_MS)
        {
            delay_ms = BOARD_LVGL_TASK_MAX_DELAY_MS;
        }
        else if (delay_ms < BOARD_LVGL_TASK_MIN_DELAY_MS)
        {
            delay_ms = BOARD_LVGL_TASK_MIN_DELAY_MS;
        }
        vTaskDelay(pdMS_TO_TICKS(delay_ms));
    }
}

esp_err_t openlive2d_board_touch_amoled_1_8_init(void)
{
    s_lvgl_mux = xSemaphoreCreateRecursiveMutex();
    ESP_RETURN_ON_FALSE(s_lvgl_mux, ESP_ERR_NO_MEM, TAG, "lvgl mutex failed");

    lv_init();
    ESP_RETURN_ON_ERROR(i2c_init(), TAG, "i2c init failed");
    ESP_RETURN_ON_ERROR(display_init(), TAG, "display init failed");
    ESP_RETURN_ON_ERROR(touch_init(), TAG, "touch init failed");
    ESP_RETURN_ON_ERROR(imu_init(), TAG, "imu init failed");
    ESP_RETURN_ON_ERROR(lvgl_port_init(), TAG, "lvgl port init failed");

    BaseType_t task_ok = xTaskCreatePinnedToCore(lvgl_task, "openlive2d_lvgl", 1024 * 20, NULL, 5, NULL, 0);
    return task_ok == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}
