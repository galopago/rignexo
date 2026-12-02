#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <zephyr/kernel.h>
#include "enums.h"

#define TIME_CRITICAL(x) x

#define BAUDRATE 1200
#define BAUDRATE_G3RUH 9600
#define LOW_TONE 1200
#define HIGH_TONE 2200
#define LOW_TONE_300 1600
#define HIGH_TONE_300 1800
#define SLICES_PER_BIT 8
#define OVERSAMPLING 4
#define OVERSAMPLING_300BAUD 16
#define SAMPLES_PER_BAUD (SLICES_PER_BIT * OVERSAMPLING)
#define SAMPLES_PER_300BAUD (SLICES_PER_BIT * OVERSAMPLING_300BAUD)
#define SAMPLES_PER_SECOND (SAMPLES_PER_BAUD * BAUDRATE)

/* V26 macros from OpenTNC board.h (needed to compile demod.c unchanged). */
#define V26_BAUDRATE 1200
#define V26_CARRIER 1800
#define V26_SAMPLES_PER_BAUD 32
#define V26_SAMPLE_RATE (V26_BAUDRATE * V26_SAMPLES_PER_BAUD)
#define V26_HIGHPASS 500
#define V26_BINARY_DEGREES 256
#define V26_MODULATION_CONFIDENCE_LIMIT 10
#define V26_SAMPLES_PER_CARRIER (V26_SAMPLE_RATE / V26_CARRIER)
#define V26_LOCK_RANGE_LIMIT 3
#define V26_LOCK_ATTACK 4
#define V26_LOCK_DECAY 1
#define V26_LOCK_THRESHOLD 12
#define V26_LOCK_MAXIMUM 63
#define V26_STABILITY_LOOKBACK 8
#define V26_STABILITY_MIN_LIMIT 19
#define V26_STABILITY_MAX_LIMIT 26
#define V26_STABILITY_BDEGREE_LIMIT 9

typedef int16_t input_sample;

#define CONFIG_FPU 1
#ifndef CONFIG_IL2P_SUPPORT
#define CONFIG_IL2P_SUPPORT 0
#endif

#ifndef MAX_IFRAME_PAYLOAD
#define MAX_IFRAME_PAYLOAD 256
#endif
#ifndef MAX_PACKET_OVERHEAD
#define MAX_PACKET_OVERHEAD 64
#endif
#define MAX_DIGIS 8

#ifndef MIN
#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#endif

extern const int32_t sinetable[];
extern const int32_t sinetable_count;

struct demodulator_state;
void board_configure_demodulator(struct demodulator_state *state);
void board_set_hdlc(uint32_t bit);
void board_set_tx_freq(uint32_t hz);
uint32_t board_get_random32(void);
void board_handle_samples(input_sample *samples, uint32_t count);
