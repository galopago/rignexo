/*
 * F3_M6 — synthetic NRZI vectors (host). All must PASS.
 */

#include "nrzi.h"

#include <stdio.h>
#include <string.h>

static int expect_eq(const char *name, unsigned got, unsigned want) {
  if (got != want) {
    printf("FAIL %s got=%u want=%u\n", name, got, want);
    return 1;
  }
  printf("PASS %s\n", name);
  return 0;
}

/* HDLC flag bits LSB-first within the byte? AX.25 bit order: flag is
 * transmitted LSB first as 0,1,1,1,1,1,1,0 — same as 01111110 in wire
 * chronological order (first bit sent = 0). */
static const uint8_t FLAG_BITS[8] = {0, 1, 1, 1, 1, 1, 1, 0};

static int test_roundtrip_flag(void) {
  nrzi_enc_t enc;
  nrzi_dec_t dec;
  uint8_t raw[8];
  uint8_t back[8];
  unsigned i;
  int fail = 0;

  nrzi_enc_init(&enc, 1);
  nrzi_dec_init(&dec, 1);
  for (i = 0; i < 8; i++) {
    raw[i] = (uint8_t)nrzi_enc_bit(&enc, FLAG_BITS[i]);
  }
  for (i = 0; i < 8; i++) {
    back[i] = (uint8_t)nrzi_dec_bit(&dec, raw[i]);
  }
  for (i = 0; i < 8; i++) {
    if (back[i] != FLAG_BITS[i]) {
      fail = 1;
    }
  }
  return expect_eq("roundtrip_flag", fail ? 0u : 1u, 1u) ? 1 : 0;
}

static int test_quality_flags(void) {
  /* Three flags back-to-back → 2 gaps of length 0 (mod8 OK). */
  uint8_t bits[24];
  nrzi_quality_t q;
  unsigned i;
  int fail = 0;

  for (i = 0; i < 24; i++) {
    bits[i] = FLAG_BITS[i % 8];
  }
  nrzi_quality_scan(bits, 24, &q);
  fail |= expect_eq("flag_n_3", q.flag_n, 3u);
  fail |= expect_eq("gap_n_2", q.gap_n, 2u);
  fail |= expect_eq("gap_mod8_bad_0", q.gap_mod8_bad, 0u);
  return fail;
}

static int test_abort_run(void) {
  uint8_t bits[16];
  nrzi_quality_t q;
  unsigned i;

  for (i = 0; i < 16; i++) {
    bits[i] = 1;
  }
  nrzi_quality_scan(bits, 16, &q);
  return expect_eq("abort_ge7", (q.abort_n >= 1u) ? 1u : 0u, 1u);
}

static int test_transition_zero(void) {
  nrzi_dec_t d;
  unsigned h;

  nrzi_dec_init(&d, 1);
  h = nrzi_dec_bit(&d, 0); /* transition from 1→0 → HDLC 0 */
  if (expect_eq("trans_to_0", h, 0u)) {
    return 1;
  }
  h = nrzi_dec_bit(&d, 0); /* hold → HDLC 1 */
  return expect_eq("hold_to_1", h, 1u);
}

int main(void) {
  int fail = 0;
  printf("rxplan_f3_m6_vectors\n");
  fail += test_transition_zero();
  fail += test_roundtrip_flag();
  fail += test_quality_flags();
  fail += test_abort_run();
  printf("vectors_gate=%s fail=%d\n", fail ? "FAIL" : "PASS", fail);
  return fail ? 1 : 0;
}
