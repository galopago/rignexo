/*
 * F3_M6 — NRZI encode/decode + flag/abort/mod8 quality scan.
 */

#include "nrzi.h"

#include <stddef.h>

void nrzi_dec_init(nrzi_dec_t *s, unsigned prev_raw) {
  if (s == NULL) {
    return;
  }
  s->prev_raw = prev_raw ? 1u : 0u;
}

unsigned nrzi_dec_bit(nrzi_dec_t *s, unsigned raw_bit) {
  unsigned raw = raw_bit ? 1u : 0u;
  unsigned h;
  if (s == NULL) {
    return 0;
  }
  /* transition = 0, hold = 1 */
  h = (raw == s->prev_raw) ? 1u : 0u;
  s->prev_raw = raw;
  return h;
}

void nrzi_enc_init(nrzi_enc_t *s, unsigned prev_raw) {
  if (s == NULL) {
    return;
  }
  s->prev_raw = prev_raw ? 1u : 0u;
}

unsigned nrzi_enc_bit(nrzi_enc_t *s, unsigned hdlc_bit) {
  unsigned raw;
  if (s == NULL) {
    return 0;
  }
  if (hdlc_bit & 1u) {
    raw = s->prev_raw; /* hold */
  } else {
    raw = s->prev_raw ? 0u : 1u; /* transition */
  }
  s->prev_raw = raw;
  return raw;
}

void nrzi_quality_scan(const uint8_t *hdlc_bits, uint32_t n,
                       nrzi_quality_t *out) {
  uint32_t i;
  uint32_t ones = 0;
  uint32_t flag_n = 0;
  uint32_t abort_n = 0;
  uint32_t gap_n = 0;
  uint32_t gap_bad = 0;
  int last_flag_end = -1; /* index after last flag bit */
  uint8_t win = 0;

  if (out == NULL) {
    return;
  }
  out->bits_n = n;
  out->flag_n = 0;
  out->abort_n = 0;
  out->gap_n = 0;
  out->gap_mod8_bad = 0;
  out->gap_mod8_bad_pct = 0.0f;

  if (hdlc_bits == NULL || n == 0u) {
    return;
  }

  for (i = 0; i < n; i++) {
    const unsigned b = hdlc_bits[i] ? 1u : 0u;
    win = (uint8_t)(((win << 1) | b) & 0xFFu);

    if (b) {
      ones++;
      if (ones == 7u) {
        abort_n++; /* count each ≥7 run once at threshold */
      }
    } else {
      ones = 0;
    }

    /* Flag 01111110 after we have ≥8 bits. */
    if (i >= 7u && win == 0x7Eu) {
      flag_n++;
      if (last_flag_end >= 0) {
        /* Gap = bits strictly between previous flag and this flag start. */
        const int flag_start = (int)i - 7;
        const uint32_t gap = (uint32_t)(flag_start - last_flag_end);
        gap_n++;
        if ((gap % 8u) != 0u) {
          gap_bad++;
        }
      }
      last_flag_end = (int)i + 1;
    }
  }

  out->flag_n = flag_n;
  out->abort_n = abort_n;
  out->gap_n = gap_n;
  out->gap_mod8_bad = gap_bad;
  if (gap_n > 0u) {
    out->gap_mod8_bad_pct =
        (100.0f * (float)gap_bad) / (float)gap_n;
  }
}
