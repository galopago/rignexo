/**
 * RXPLAN F3_M6 — NRZI (AX.25 / Direwolf convention).
 * Decode: transition → 0, same as previous → 1.
 * Encode: HDLC 0 → flip raw; HDLC 1 → hold raw.
 * Portable C (host + future device).
 */

#ifndef APRS_RX_NRZI_H
#define APRS_RX_NRZI_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  unsigned prev_raw; /* 0 or 1; init to 1 for AX.25-class streams */
} nrzi_dec_t;

typedef struct {
  unsigned prev_raw;
} nrzi_enc_t;

void nrzi_dec_init(nrzi_dec_t *s, unsigned prev_raw);
unsigned nrzi_dec_bit(nrzi_dec_t *s, unsigned raw_bit);

void nrzi_enc_init(nrzi_enc_t *s, unsigned prev_raw);
unsigned nrzi_enc_bit(nrzi_enc_t *s, unsigned hdlc_bit);

/* Quality scan on post-NRZI bit stream (unpacked 0/1). */
typedef struct {
  uint32_t bits_n;
  uint32_t flag_n;       /* count of 01111110 */
  uint32_t abort_n;      /* runs of ≥7 consecutive 1s */
  uint32_t gap_n;        /* intervals between consecutive flags */
  uint32_t gap_mod8_bad; /* gaps with length % 8 != 0 */
  float gap_mod8_bad_pct;
} nrzi_quality_t;

void nrzi_quality_scan(const uint8_t *hdlc_bits /* 0/1 */, uint32_t n,
                       nrzi_quality_t *out);

#ifdef __cplusplus
}
#endif

#endif
