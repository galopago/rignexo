/*
 * D44 S0 offline harness — still valid after S1 API change.
 * Uses dw_afsk_init(NULL,...) + self-check (no FCS claim).
 */

#include "dw_afsk.h"

#include <math.h>
#include <stdio.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

int main(void) {
  const int rate = DW_AFSK_SAMPLE_RATE_HZ;
  const int n = rate / 10;
  int i;

  dw_afsk_init(NULL, NULL);

  for (i = 0; i < n; i++) {
    const float t = (float)i / (float)rate;
    const float x = 0.5f * sinf(2.0f * (float)M_PI * 1200.0f * t);
    dw_afsk_process_sample(x);
  }

  const int ok = dw_afsk_s0_self_check();
  printf("dw_s0_ok=%d profile=%c rate=%d samples=%lu prefilter=A\n", ok,
         dw_afsk_profile(), dw_afsk_sample_rate(),
         (unsigned long)dw_afsk_samples_seen());
  return ok ? 0 : 1;
}
