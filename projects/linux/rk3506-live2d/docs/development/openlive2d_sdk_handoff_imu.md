# OpenLive2D SDK IMU Handoff

This document records the post-1.1 QMI8658 body-sway update for the
ESP32-S3 Touch LCD 2 ATRI example.

For the accepted 1.2 tuning, see
`docs/development/openlive2d_sdk_handoff_1.2.md`. The mapping below has been
updated to match 1.2.

## Scope

```text
board: Waveshare ESP32-S3-Touch-LCD-2
sensor: QMI8658 6-axis IMU
display: ST7789T3 SPI LCD, still submitted through SPI DMA
example: examples/esp32s3_touch_lcd_2_atri
base visual profile: v1.1 static room background, 512 RGB565+A8 ATRI
```

## Data Flow

```text
QMI8658 over I2C
  |
  v
qmi8658 task on CPU0, priority 4, 20ms period
  |
  |-- reads accel and gyro registers
  |-- converts accel to g
  |-- converts gyro to dps
  |-- computes accel tilt angles
  `-- stores latest OpenLive2DBoardImuState behind a critical section
  |
  v
render_atri() on LVGL/render task
  |
  |-- reads cached IMU state, no I2C transaction in render path
  |-- first available pose becomes neutral origin
  |-- relative tilt drives body/head sway
  |-- z-axis gyro adds a small body swing impulse
  |
  v
csmUpdateModel()
  |
  v
dual-core software raster + SPI DMA LCD submit
```

## I2C Sharing

The CST816 touch controller and QMI8658 IMU share I2C bus 0. The board
component protects both paths with `s_i2c_mux`:

```text
CST816 touch read: esp_lcd_touch_read_data() + esp_lcd_touch_get_data()
QMI8658 read/write: i2c_master_write_read_device() / i2c_master_write_to_device()
```

The render loop never takes this mutex. It only copies the latest cached IMU
snapshot, so sensor traffic does not directly block software rasterization.

## Live2D Mapping

```text
neutral: first valid QMI8658 angle_x/angle_y sample
relative x: (angle_y - neutral_y) / 6
relative y: -(angle_x - neutral_x) / 6
clamp: -1..1

ParamBodyAngleX:
  touch x contribution + amplified IMU x sway + gyro_z impulse + amplified IMU y sway

ParamAngleX/ParamAngleY:
  existing touch look + amplified IMU head sway

ParamEyeBallX/ParamEyeBallY:
  existing touch eye target + IMU offset
```

The 1.2 gains are intentionally large because the 2-inch screen and this model's
body parameter need a strong control signal to make handheld motion obvious.

## DMA Status

LCD DMA remains enabled and unchanged:

```text
spi_bus_initialize(..., SPI_DMA_CH_AUTO)
esp_lcd_panel_draw_bitmap(...)
```

The new IMU code does not change the LCD submit path.

## Verified Monitor Log

```text
openlive2d_board: initialize SPI LCD bus
openlive2d_board: initialize CST816D/CST816S touch over I2C
CST816S: IC id: 182
openlive2d_board: QMI8658 ready
openlive2d_atri: imu ready ax=... ay=... az=... angle_x=... angle_y=...
openlive2d_atri: initial render complete
openlive2d_atri: touch press x=...
openlive2d_atri: touch release
openlive2d_atri: perf frames=180 total_avg=210401 us model_avg=16795 us draw_avg=181974 us finish_avg=5 us swap_avg=11607 us submit_avg=3299 us imu_samples=461
```

## Resource Use

```text
App binary: 0x1d9250
Factory app partition: 0x400000
Free app partition space: 0x226db0
QMI8658 task stack: 3072 bytes
QMI8658 sample period: 20ms
```

The frame cost stayed close to the v1.1 baseline:

```text
v1.1 static background sample: total_avg about 210.1ms, submit_avg about 3.27ms
1.2 amplified IMU sample:      total_avg about 212.7ms, submit_avg about 3.28ms
```

## Next Speed Work

```text
1. keep IMU reads out of the render loop;
2. reduce model update overhead if more IMU parameters are added;
3. reduce full-frame RGB565 byte-swap, currently about 11.6ms/frame;
4. optimize the software rasterizer draw path, still about 182ms/frame;
5. only increase IMU sample rate after measuring I2C contention with touch.
```
