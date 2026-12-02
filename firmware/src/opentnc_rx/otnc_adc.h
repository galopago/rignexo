/*
 * OpenTNC RX sampler (D85) — Pico SDK equivalent of board_common_rp.c
 * init_adc / Configure_ADC_DMA / board_enable_rx.
 * SPDX-License-Identifier: GPL-3.0-only (structure from AE6EO OpenTNC)
 *
 * IRQ only marks a buffer ready. Core1 calls handle_samples (avg×4 +
 * one Demodulate of 256). No alarm, no adc_read sample clock.
 */

#ifndef OTNC_ADC_H
#define OTNC_ADC_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OTNC_ADC_CLKDIV 1249.0f
#define OTNC_ADC_RING_BITS 11
#define OTNC_ADC_BUF_BYTES (1u << OTNC_ADC_RING_BITS) /* 2048 */
#define OTNC_ADC_SAMPLES (OTNC_ADC_BUF_BYTES / 2u)    /* 1024 */

void otnc_adc_start(void);
void otnc_adc_stop(void);

/* Core1: if a DMA buffer is full, avg×4 + one demod of 256. Returns samples
 * consumed at ADC rate (0 or 1024). */
uint32_t otnc_adc_service(void);

/* Drop buffers filled while demod was held (TX / AIRREC). */
void otnc_adc_drop_ready(void);

uint32_t otnc_adc_overruns(void);

/* OTNC_INJECT1: bytes are the int16 stream that host handle_block sees
 * (little-endian). Caller has otnc_adc_stop()'d. Every 2048 bytes copies
 * into s_set0 and calls otnc_rx_handle_block once. */
#define OTNC_INJECT_STREAM_BYTES 9216000u

void otnc_adc_inject_reset_fill(void);
void otnc_adc_inject_bytes(const uint8_t *data, size_t len);

#ifdef __cplusplus
}
#endif

#endif
