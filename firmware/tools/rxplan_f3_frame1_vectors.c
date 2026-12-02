/*
 * F3_FRAME1 — synthetic stuffed AX.25-class frame → destuff + FCS PASS.
 */

#include "hdlc_frame.h"

#include <stdio.h>
#include <string.h>

int main(void) {
  /* Minimal payload (not a full APRS UI; CRC path only). */
  static const uint8_t pay[] = {
      0x96, 0x70, 0x9A, 0x9A, 0x9E, 0x40, 0xE0, /* fake dest */
      0xAE, 0x84, 0x64, 0x86, 0xA2, 0x40, 0x61, /* fake src */
      0x03, 0xF0, 'H', 'I'};
  uint8_t bits[4096];
  size_t nbits;
  hdlc_frame_t rx;
  size_t i;
  int ok = 0;
  int bad = 0;
  int abort_n = 0;
  const uint8_t *out = NULL;
  size_t out_len = 0;

  printf("rxplan_f3_frame1_vectors\n");
  nbits = hdlc_frame_tx_build_bits(pay, sizeof(pay), 5, 2, bits, sizeof(bits));
  if (nbits == 0) {
    printf("FAIL tx_build\n");
    return 1;
  }
  memset(&rx, 0, sizeof(rx));
  hdlc_frame_reset(&rx);
  for (i = 0; i < nbits; i++) {
    hdlc_frame_event_t ev =
        hdlc_frame_bit(&rx, bits[i], &out, &out_len);
    if (ev == HDLC_FRAME_OK) {
      ok++;
      if (out_len != sizeof(pay) || memcmp(out, pay, sizeof(pay)) != 0) {
        printf("FAIL payload_mismatch len=%zu\n", out_len);
        return 2;
      }
    } else if (ev == HDLC_FRAME_BAD_FCS) {
      bad++;
    } else if (ev == HDLC_FRAME_ABORT) {
      abort_n++;
    }
  }
  printf("nbits=%zu ok=%d bad_fcs=%d abort=%d stats_ok=%lu\n", nbits, ok, bad,
         abort_n, (unsigned long)rx.st.ok);
  if (ok >= 1 && bad == 0) {
    printf("vectors_gate=PASS\n");
    return 0;
  }
  printf("vectors_gate=FAIL\n");
  return 3;
}
