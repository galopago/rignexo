/**
 * RXPLAN_AIRREC1B (D72) — lossless air ADC grabador (instrument only).
 * Resumable BEGIN/END banners; ~2 s ring for host drain lag.
 */

#ifndef APRS_RX_AIRREC_H
#define APRS_RX_AIRREC_H

#include <stdbool.h>
#include <stdint.h>

#include "rx_capture.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef AIRREC_RING_BLOCKS
/* ~2.0 s cushion @ 10 ms/block (D72 binding default). ≈105 KiB. */
#define AIRREC_RING_BLOCKS 200u
#endif

#define AIRREC_DEFAULT_SECONDS 120u

void airrec_init(void);

/* Arm record; seconds==0 → AIRREC_DEFAULT_SECONDS. */
void airrec_arm(uint32_t seconds);
/* Force path to IDLE (ABORT banner if mid-stream/banner). */
void airrec_stop(void);
bool airrec_armed(void);

/* True while recording/streaming — suppress STAT spam / KISS TX. */
bool airrec_quiet(void);

/*
 * Copy one capture block into the SPSC ring (poll context only).
 * Drop-newest if ring full → airrec_drop_blocks++.
 * Call BEFORE heavy DSP so s_ready[] drains promptly.
 */
void airrec_push_block(const uint16_t *blk, unsigned n);

/* Drain ring → CDC (poll/main only; never from ADC alarm). */
void airrec_poll(void);

void airrec_request_status(void);
bool airrec_status_pending(void);
void airrec_status_dump_now(void);

uint32_t airrec_samples_pushed(void);
uint32_t airrec_samples_sent(void);
uint32_t airrec_drop_blocks(void);
uint32_t airrec_ring_hwm(void);

#ifdef __cplusplus
}
#endif

#endif
