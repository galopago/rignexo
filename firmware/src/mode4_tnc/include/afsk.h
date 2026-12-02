/*
 * AFSK modem: OpenTNC TX PWM path + OpenTNC BIQUAD demod RX.
 * SPDX-License-Identifier: GPL-3.0-only
 */
#ifndef PICO_NATIVE_AFSK_H
#define PICO_NATIVE_AFSK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef void (*afsk_frame_cb)(const uint8_t *data, size_t len, void *user);

void afsk_init(void);
void afsk_tx_frame(const uint8_t *payload, size_t len);
void afsk_set_rx_callback(afsk_frame_cb cb, void *user);
bool afsk_tx_busy(void);
void afsk_rx_start(void);
void afsk_rx_poll(void);
void afsk_rx_debug_stats(uint32_t *dma_irqs, uint32_t *halves,
                         int16_t *last_sample);
void afsk_tx_debug_stats(uint32_t *dma_irqs, uint32_t *underruns);
uint32_t afsk_rx_overruns(void);
/* Inject OpenTNC-style synthetic AFSK into Demodulate; returns decode count. */
uint32_t afsk_demod_selftest(void);
void ptt_set(bool on);
void afsk_tx_tone(bool mark_not_space, uint32_t ms);

#endif
