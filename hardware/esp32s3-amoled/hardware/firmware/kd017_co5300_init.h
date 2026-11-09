#pragma once

#include <stdint.h>

/*
 * KD017HVOSN005-C000 Rev V1.1 initialization translated directly from the
 * supplied KD017HVOSN005-C000-4QSPI text file.
 *
 * Reset sequence:
 *   RESET=1, delay 1 ms
 *   RESET=0, delay 10 ms
 *   RESET=1, delay 120 ms
 *
 * QSPI command framing:
 *   instruction = 0x02
 *   address     = {0x00, command, 0x00}
 * Pixel data uses quad instruction 0x32 after RAMWR/RAMWRC setup.
 */

#define KD017_QSPI_COMMAND_INSTRUCTION 0x02
#define KD017_QSPI_PIXEL_INSTRUCTION   0x32
#define KD017_CMD_RAMWR                0x2C
#define KD017_CMD_RAMWRC               0x3C

typedef struct {
    uint8_t command;
    uint8_t data_length;
    uint8_t data[4];
    uint16_t delay_after_ms;
} kd017_co5300_init_command_t;

static const kd017_co5300_init_command_t kd017_co5300_init_commands[] = {
    {0xFE, 1, {0x00, 0x00, 0x00, 0x00},   0},
    {0xC4, 1, {0x80, 0x00, 0x00, 0x00},   0},
    {0x3A, 1, {0x55, 0x00, 0x00, 0x00},   0},
    {0x35, 1, {0x00, 0x00, 0x00, 0x00},   0},
    {0x53, 1, {0x20, 0x00, 0x00, 0x00},   0},
    {0x51, 1, {0xFF, 0x00, 0x00, 0x00},   0},
    {0x63, 1, {0xFF, 0x00, 0x00, 0x00},   0},
    {0x2A, 4, {0x00, 0x10, 0x01, 0x7F},   0},
    {0x2B, 4, {0x00, 0x00, 0x01, 0xBF},   0},
    {0x11, 0, {0x00, 0x00, 0x00, 0x00},  60},
    {0x29, 0, {0x00, 0x00, 0x00, 0x00},   0},
};

#define KD017_CO5300_INIT_COMMAND_COUNT \
    (sizeof(kd017_co5300_init_commands) / \
     sizeof(kd017_co5300_init_commands[0]))

