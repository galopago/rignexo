/*
 * Copied from OpenTNC src/noiseshaping_rpi_pico.h (AE6EO).
 * SPDX-License-Identifier: GPL-3.0-only
 */
#ifndef PICO_NATIVE_OPENTNC_PWMTABLE_H
#define PICO_NATIVE_OPENTNC_PWMTABLE_H

#include <stdint.h>

#define PWM_PERIOD 256
#define PWM_ENTRIES 256

#ifndef BAUDRATE
#define BAUDRATE 1200
#endif

/*
 * OpenTNC uses 128 samples/baud (153600 Hz) with DMA double-buffering:
 * two modulator buffers of MODULATOR_BUFFER_BYTES (2048 B = 512 samples
 * = 4 bauds) are streamed by chained DMA channels and refilled by
 * refill_modulator_buffer(). DDS math is unchanged.
 */
#define OUTPUT_SAMPLES_PER_BAUD 128
#define OUTPUT_SAMPLES_PER_SECOND (OUTPUT_SAMPLES_PER_BAUD * BAUDRATE)

#ifndef LOW_TONE
#define LOW_TONE 1200
#endif
#ifndef HIGH_TONE
#define HIGH_TONE 2200
#endif

static const int32_t pwmtable[PWM_ENTRIES] = {
    128, 131, 134, 137, 140, 143, 146, 149, 152, 155, 158, 161, 164, 167, 170,
    173, 176, 179, 182, 184, 187, 190, 193, 195, 198, 200, 203, 205, 208, 210,
    213, 215, 217, 219, 221, 223, 225, 227, 229, 231, 233, 235, 236, 238, 239,
    241, 242, 243, 245, 246, 247, 248, 249, 250, 250, 251, 252, 252, 253, 253,
    254, 254, 254, 254, 254, 254, 254, 254, 254, 253, 253, 252, 252, 251, 250,
    250, 249, 248, 247, 246, 245, 243, 242, 241, 239, 238, 236, 235, 233, 231,
    229, 227, 225, 223, 221, 219, 217, 215, 213, 210, 208, 205, 203, 200, 198,
    195, 193, 190, 187, 184, 182, 179, 176, 173, 170, 167, 164, 161, 158, 155,
    152, 149, 146, 143, 140, 137, 134, 131, 128, 124, 121, 118, 115, 112, 109,
    106, 103, 100, 97,  94,  91,  88,  85,  82,  79,  76,  73,  71,  68,  65,
    62,  60,  57,  55,  52,  50,  47,  45,  42,  40,  38,  36,  34,  32,  30,
    28,  26,  24,  22,  20,  19,  17,  16,  14,  13,  12,  10,  9,   8,   7,
    6,   5,   5,   4,   3,   3,   2,   2,   1,   1,   1,   1,   1,   1,   1,
    1,   1,   2,   2,   3,   3,   4,   5,   5,   6,   7,   8,   9,   10,  12,
    13,  14,  16,  17,  19,  20,  22,  24,  26,  28,  30,  32,  34,  36,  38,
    40,  42,  45,  47,  50,  52,  55,  57,  60,  62,  65,  68,  71,  73,  76,
    79,  82,  85,  88,  91,  94,  97,  100, 103, 106, 109, 112, 115, 118, 121,
    124,
};

#endif
