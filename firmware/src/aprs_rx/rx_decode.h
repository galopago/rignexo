/**
 * RXPLAN_RX_LIVE1 (D69) — streaming NRZI + HDLC on live afsk_bits.
 * Same stack as WA8LMF corpus (CORR+PLL → NRZI A → hdlc_frame).
 */

#ifndef APRS_RX_DECODE_H
#define APRS_RX_DECODE_H

#include <stdbool.h>
#include <stdint.h>

#include "hdlc_frame.h"

#ifdef __cplusplus
extern "C" {
#endif

void rx_decode_init(void);
void rx_decode_reset(void);
void rx_decode_set_kiss(bool enable);
bool rx_decode_kiss(void);

/* Counters (same names as FRAME1 ingest). */
const hdlc_frame_stats_t *rx_decode_stats(void);
uint32_t rx_decode_ok(void);
uint32_t rx_decode_bad_fcs(void);
uint32_t rx_decode_abort(void);
uint32_t rx_decode_align_slip(void);
uint32_t rx_decode_bits(void);
uint32_t rx_decode_kiss_sent(void);

#ifdef __cplusplus
}
#endif

#endif
