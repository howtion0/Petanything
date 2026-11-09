#include "openlive2d_board_touch_lcd_2.h"

#include <assert.h>
#include <math.h>

#include "driver/gpio.h"
#include "driver/i2c.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_touch_cst816s.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#define BOARD_PIN_NUM_SCLK 39
#define BOARD_PIN_NUM_MOSI 38
#define BOARD_PIN_NUM_MISO 40
#define BOARD_SPI_HOST SPI2_HOST

#define BOARD_I2C_NUM 0
#define BOARD_PIN_NUM_I2C_SDA 48
#define BOARD_PIN_NUM_I2C_SCL 47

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
#define BOARD_TOUCH_SAMPLE_PERIOD_MS 16

#define BOARD_LCD_PIXEL_CLOCK_HZ (80 * 1000 * 1000)
#define BOARD_PIN_NUM_LCD_DC 42
#define BOARD_PIN_NUM_LCD_RST -1
#define BOARD_PIN_NUM_LCD_CS 45
#define BOARD_LCD_CMD_BITS 8
#define BOARD_LCD_PARAM_BITS 8

#define BOARD_PIN_NUM_BK_LIGHT 1
#define BOARD_BL_LEDC_TIMER LEDC_TIMER_0
#define BOARD_BL_LEDC_MODE LEDC_LOW_SPEED_MODE
#define BOARD_BL_LEDC_CHANNEL LEDC_CHANNEL_0
#define BOARD_BL_LEDC_DUTY_RES LEDC_TIMER_10_BIT
#define BOARD_BL_LEDC_DUTY 1024
#define BOARD_BL_LEDC_FREQUENCY 10000

#define BOARD_LVGL_TICK_PERIOD_MS 2
#define BOARD_LVGL_TASK_MAX_DELAY_MS 500
#define BOARD_LVGL_TASK_MIN_DELAY_MS 1

static const char* TAG = "openlive2d_board";

static lv_disp_drv_t s_disp_drv;
static lv_indev_drv_t s_indev_drv;
static SemaphoreHandle_t s_lvgl_mux;
static SemaphoreHandle_t s_i2c_mux;
static esp_lcd_panel_handle_t s_panel;
static esp_lcd_touch_handle_t s_touch;
static OpenLive2DBoardTouchState s_touch_state;
static OpenLive2DBoardImuState s_imu_state;
static portMUX_TYPE s_touch_mux = portMUX_INITIALIZER_UNLOCKED;
static portMUX_TYPE s_imu_mux = portMUX_INITIALIZER_UNLOCKED;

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

OpenLive2DBoardTouchState openlive2d_board_touch_lcd_2_get_touch(void)
{
    OpenLive2DBoardTouchState state;
    portENTER_CRITICAL(&s_touch_mux);
    state = s_touch_state;
    portEXIT_CRITICAL(&s_touch_mux);
    return state;
}

OpenLive2DBoardImuState openlive2d_board_touch_lcd_2_get_imu(void)
{
    OpenLive2DBoardImuState state;
    portENTER_CRITICAL(&s_imu_mux);
    state = s_imu_state;
    portEXIT_CRITICAL(&s_imu_mux);
    return state;
}

static int16_t read_i16_le(const uint8_t* data)
{
    return (int16_t)((uint16_t)data[0] | ((uint16_t)data[1] << 8));
}

static esp_err_t qmi8658_read(uint8_t reg, uint8_t* data, size_t len)
{
    if (s_i2c_mux)
    {
        xSemaphoreTake(s_i2c_mux, portMAX_DELAY);
    }
    esp_err_t err = i2c_master_write_read_device(
        BOARD_I2C_NUM, BOARD_QMI8658_ADDR, &reg, 1, data, len, pdMS_TO_TICKS(20));
    if (s_i2c_mux)
    {
        xSemaphoreGive(s_i2c_mux);
    }
    return err;
}

static esp_err_t qmi8658_write_byte(uint8_t reg, uint8_t value)
{
    uint8_t data[2] = {reg, value};
    if (s_i2c_mux)
    {
        xSemaphoreTake(s_i2c_mux, portMAX_DELAY);
    }
    esp_err_t err = i2c_master_write_to_device(BOARD_I2C_NUM, BOARD_QMI8658_ADDR, data, sizeof(data), pdMS_TO_TICKS(20));
    if (s_i2c_mux)
    {
        xSemaphoreGive(s_i2c_mux);
    }
    return err;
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

static bool notify_lvgl_flush_ready(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_io_event_data_t* edata, void* user_ctx)
{
    (void)panel_io;
    (void)edata;
    (void)user_ctx;
    lv_disp_flush_ready(&s_disp_drv);
    return false;
}

static void increase_lvgl_tick(void* arg)
{
    (void)arg;
    lv_tick_inc(BOARD_LVGL_TICK_PERIOD_MS);
}

static void lvgl_flush_cb(lv_disp_drv_t* drv, const lv_area_t* area, lv_color_t* color_map)
{
    (void)drv;
    esp_lcd_panel_draw_bitmap(s_panel, area->x1, area->y1, area->x2 + 1, area->y2 + 1, color_map);
}

static void read_touch_state(OpenLive2DBoardTouchState* state)
{
    esp_lcd_touch_point_data_t point[1] = {0};
    uint8_t count = 0;

    if (s_i2c_mux)
    {
        xSemaphoreTake(s_i2c_mux, portMAX_DELAY);
    }
    esp_err_t touch_err = esp_lcd_touch_read_data(s_touch);
    if (touch_err == ESP_OK)
    {
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_lcd_touch_get_data(s_touch, point, &count, 1));
    }
    if (s_i2c_mux)
    {
        xSemaphoreGive(s_i2c_mux);
    }

    if (count > 0)
    {
        state->pressed = true;
        state->x = point[0].x;
        state->y = point[0].y;
    }
    else
    {
        state->pressed = false;
    }
}

static void touch_task(void* param)
{
    (void)param;
    OpenLive2DBoardTouchState state = {0};
    while (1)
    {
        read_touch_state(&state);
        portENTER_CRITICAL(&s_touch_mux);
        s_touch_state = state;
        portEXIT_CRITICAL(&s_touch_mux);
        vTaskDelay(pdMS_TO_TICKS(BOARD_TOUCH_SAMPLE_PERIOD_MS));
    }
}

static void lvgl_touch_cb(lv_indev_drv_t* drv, lv_indev_data_t* data)
{
    (void)drv;
    OpenLive2DBoardTouchState state = openlive2d_board_touch_lcd_2_get_touch();
    if (state.pressed)
    {
        data->point.x = state.x;
        data->point.y = state.y;
        data->state = LV_INDEV_STATE_PRESSED;
    }
    else
    {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

static esp_err_t display_init(void)
{
    ESP_LOGI(TAG, "initialize SPI LCD bus");
    const spi_bus_config_t buscfg = {
        .sclk_io_num = BOARD_PIN_NUM_SCLK,
        .mosi_io_num = BOARD_PIN_NUM_MOSI,
        .miso_io_num = BOARD_PIN_NUM_MISO,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = OPENLIVE2D_BOARD_LCD_H_RES * OPENLIVE2D_BOARD_LCD_V_RES * sizeof(lv_color_t),
    };
    ESP_RETURN_ON_ERROR(spi_bus_initialize(BOARD_SPI_HOST, &buscfg, SPI_DMA_CH_AUTO), TAG, "spi_bus_initialize failed");

    esp_lcd_panel_io_handle_t io_handle = NULL;
    const esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num = BOARD_PIN_NUM_LCD_DC,
        .cs_gpio_num = BOARD_PIN_NUM_LCD_CS,
        .pclk_hz = BOARD_LCD_PIXEL_CLOCK_HZ,
        .lcd_cmd_bits = BOARD_LCD_CMD_BITS,
        .lcd_param_bits = BOARD_LCD_PARAM_BITS,
        .spi_mode = 0,
        .trans_queue_depth = 10,
        .on_color_trans_done = notify_lvgl_flush_ready,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)BOARD_SPI_HOST, &io_config, &io_handle),
        TAG, "esp_lcd_new_panel_io_spi failed");

    const esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = BOARD_PIN_NUM_LCD_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_st7789(io_handle, &panel_config, &s_panel), TAG, "st7789 init failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(s_panel), TAG, "panel reset failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(s_panel), TAG, "panel init failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_mirror(s_panel, false, false), TAG, "panel mirror failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_swap_xy(s_panel, false), TAG, "panel swap_xy failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_invert_color(s_panel, true), TAG, "panel invert failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_disp_on_off(s_panel, true), TAG, "panel on failed");
    return ESP_OK;
}

static esp_err_t touch_init(void)
{
    ESP_LOGI(TAG, "initialize CST816D/CST816S touch over I2C");
    const i2c_config_t i2c_conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = BOARD_PIN_NUM_I2C_SDA,
        .scl_io_num = BOARD_PIN_NUM_I2C_SCL,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 400000,
    };
    ESP_RETURN_ON_ERROR(i2c_param_config(BOARD_I2C_NUM, &i2c_conf), TAG, "i2c_param_config failed");
    ESP_RETURN_ON_ERROR(i2c_driver_install(BOARD_I2C_NUM, i2c_conf.mode, 0, 0, 0), TAG, "i2c_driver_install failed");
    s_i2c_mux = xSemaphoreCreateMutex();
    ESP_RETURN_ON_FALSE(s_i2c_mux, ESP_ERR_NO_MEM, TAG, "i2c mutex failed");

    esp_lcd_panel_io_handle_t tp_io_handle = NULL;
    esp_lcd_panel_io_i2c_config_t tp_io_config = ESP_LCD_TOUCH_IO_I2C_CST816S_CONFIG();
    tp_io_config.scl_speed_hz = 0;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i2c((esp_lcd_i2c_bus_handle_t)BOARD_I2C_NUM, &tp_io_config, &tp_io_handle),
        TAG, "touch panel IO init failed");

    const esp_lcd_touch_config_t tp_cfg = {
        .x_max = OPENLIVE2D_BOARD_LCD_V_RES,
        .y_max = OPENLIVE2D_BOARD_LCD_H_RES,
        .rst_gpio_num = -1,
        .int_gpio_num = -1,
        .flags = {
            .swap_xy = 0,
            .mirror_x = 0,
            .mirror_y = 0,
        },
    };
    ESP_RETURN_ON_ERROR(esp_lcd_touch_new_i2c_cst816s(tp_io_handle, &tp_cfg, &s_touch), TAG, "touch init failed");
    BaseType_t task_ok = xTaskCreatePinnedToCore(touch_task, "touch_poll", 1024 * 3, NULL, 4, NULL, 0);
    return task_ok == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}

static esp_err_t backlight_init(void)
{
    gpio_set_direction(BOARD_PIN_NUM_BK_LIGHT, GPIO_MODE_OUTPUT);
    gpio_set_level(BOARD_PIN_NUM_BK_LIGHT, 1);

    const ledc_timer_config_t timer = {
        .speed_mode = BOARD_BL_LEDC_MODE,
        .timer_num = BOARD_BL_LEDC_TIMER,
        .duty_resolution = BOARD_BL_LEDC_DUTY_RES,
        .freq_hz = BOARD_BL_LEDC_FREQUENCY,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_RETURN_ON_ERROR(ledc_timer_config(&timer), TAG, "ledc_timer_config failed");

    const ledc_channel_config_t channel = {
        .speed_mode = BOARD_BL_LEDC_MODE,
        .channel = BOARD_BL_LEDC_CHANNEL,
        .timer_sel = BOARD_BL_LEDC_TIMER,
        .intr_type = LEDC_INTR_DISABLE,
        .gpio_num = BOARD_PIN_NUM_BK_LIGHT,
        .duty = 0,
        .hpoint = 0,
    };
    return ledc_channel_config(&channel);
}

void openlive2d_board_touch_lcd_2_set_brightness(uint8_t level)
{
    if (level > 100)
    {
        level = 100;
    }
    uint32_t duty = ((uint32_t)level * (BOARD_BL_LEDC_DUTY - 1u)) / 100u;
    ESP_ERROR_CHECK(ledc_set_duty(BOARD_BL_LEDC_MODE, BOARD_BL_LEDC_CHANNEL, duty));
    ESP_ERROR_CHECK(ledc_update_duty(BOARD_BL_LEDC_MODE, BOARD_BL_LEDC_CHANNEL));
}

esp_err_t openlive2d_board_touch_lcd_2_draw_rgb565(
    int x_start,
    int y_start,
    int x_end,
    int y_end,
    const uint16_t* pixels)
{
    ESP_RETURN_ON_FALSE(s_panel, ESP_ERR_INVALID_STATE, TAG, "panel not initialized");
    ESP_RETURN_ON_FALSE(pixels, ESP_ERR_INVALID_ARG, TAG, "pixels is null");
    return esp_lcd_panel_draw_bitmap(s_panel, x_start, y_start, x_end, y_end, pixels);
}

static esp_err_t lvgl_port_init(void)
{
    static lv_disp_draw_buf_t draw_buf;
    lv_color_t* buf1 = heap_caps_malloc(
        OPENLIVE2D_BOARD_LCD_H_RES * OPENLIVE2D_BOARD_LCD_V_RES * sizeof(lv_color_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    lv_color_t* buf2 = heap_caps_malloc(
        OPENLIVE2D_BOARD_LCD_H_RES * OPENLIVE2D_BOARD_LCD_V_RES * sizeof(lv_color_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!buf1 || !buf2)
    {
        return ESP_ERR_NO_MEM;
    }

    lv_disp_draw_buf_init(&draw_buf, buf1, buf2, OPENLIVE2D_BOARD_LCD_H_RES * OPENLIVE2D_BOARD_LCD_V_RES);
    lv_disp_drv_init(&s_disp_drv);
    s_disp_drv.hor_res = OPENLIVE2D_BOARD_LCD_H_RES;
    s_disp_drv.ver_res = OPENLIVE2D_BOARD_LCD_V_RES;
    s_disp_drv.flush_cb = lvgl_flush_cb;
    s_disp_drv.draw_buf = &draw_buf;
    s_disp_drv.full_refresh = 1;
    lv_disp_drv_register(&s_disp_drv);

    lv_indev_drv_init(&s_indev_drv);
    s_indev_drv.type = LV_INDEV_TYPE_POINTER;
    s_indev_drv.read_cb = lvgl_touch_cb;
    s_indev_drv.user_data = s_touch;
    lv_indev_drv_register(&s_indev_drv);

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

esp_err_t openlive2d_board_touch_lcd_2_init(void)
{
    s_lvgl_mux = xSemaphoreCreateRecursiveMutex();
    if (!s_lvgl_mux)
    {
        return ESP_ERR_NO_MEM;
    }

    lv_init();
    ESP_RETURN_ON_ERROR(display_init(), TAG, "display init failed");
    ESP_RETURN_ON_ERROR(touch_init(), TAG, "touch init failed");
    ESP_RETURN_ON_ERROR(imu_init(), TAG, "imu init failed");
    ESP_RETURN_ON_ERROR(backlight_init(), TAG, "backlight init failed");
    ESP_RETURN_ON_ERROR(lvgl_port_init(), TAG, "lvgl port init failed");
    openlive2d_board_touch_lcd_2_set_brightness(80);

    BaseType_t task_ok = xTaskCreatePinnedToCore(lvgl_task, "openlive2d_lvgl", 1024 * 20, NULL, 5, NULL, 1);
    return task_ok == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}
