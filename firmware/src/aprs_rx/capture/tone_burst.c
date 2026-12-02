/*
 * D56 — Goertzel tone bins + hysteresis burst SM (portable).
 */

#include "tone_burst.h"

#include <math.h>
#include <stddef.h>

#ifndef TONE_EPS
#define TONE_EPS 1.0e-12f
#endif

static float goertzel_power(const float *x, unsigned n, float freq_hz,
                            float fs_hz) {
  const float omega = 2.0f * 3.14159265358979323846f * freq_hz / fs_hz;
  const float coeff = 2.0f * cosf(omega);
  float s0 = 0.0f;
  float s1 = 0.0f;
  float s2 = 0.0f;
  unsigned i;

  for (i = 0; i < n; i++) {
    s0 = x[i] + coeff * s1 - s2;
    s2 = s1;
    s1 = s0;
  }
  /* Power ~ |Y|^2 (unnormalized; OK for ratios / relative thr). */
  return s1 * s1 + s2 * s2 - coeff * s1 * s2;
}

void tone_burst_analyze_f32(const float *x, unsigned n, float fs_hz,
                            tone_block_t *out) {
  float mean = 0.0f;
  unsigned i;
  float ac[512];
  unsigned use_n = n;

  if (out == NULL || x == NULL || n == 0u || fs_hz <= 0.0f) {
    return;
  }
  if (use_n > 512u) {
    use_n = 512u;
  }

  for (i = 0; i < use_n; i++) {
    mean += x[i];
  }
  mean /= (float)use_n;
  for (i = 0; i < use_n; i++) {
    ac[i] = x[i] - mean;
  }

  out->p1200 = goertzel_power(ac, use_n, TONE_F_MARK_HZ, fs_hz);
  out->p2200 = goertzel_power(ac, use_n, TONE_F_SPACE_HZ, fs_hz);
  out->pnoise = goertzel_power(ac, use_n, TONE_F_NOISE_HZ, fs_hz);
  out->tone_score = out->p1200 + out->p2200;
  {
    const float den =
        (out->pnoise > TONE_EPS) ? out->pnoise : TONE_EPS;
    out->snr_like = out->tone_score / den;
  }
}

void tone_burst_analyze_u12(const uint16_t *x, unsigned n, float fs_hz,
                            tone_block_t *out) {
  float tmp[512];
  unsigned i;
  unsigned use_n = n;

  if (use_n > 512u) {
    use_n = 512u;
  }
  for (i = 0; i < use_n; i++) {
    tmp[i] = (float)x[i];
  }
  tone_burst_analyze_f32(tmp, use_n, fs_hz, out);
}

void tone_burst_sm_reset(tone_burst_sm_t *sm) {
  if (sm == NULL) {
    return;
  }
  sm->baseline = 0.0f;
  sm->thr_enter = 0.0f;
  sm->thr_exit = 0.0f;
  sm->burst_n = 0;
  sm->active_blocks = 0;
  sm->in_burst = false;
  sm->baseline_ready = false;
  sm->boot_n = 0;
  sm->boot_sum = 0.0f;
  sm->consec_hi = 0;
  sm->consec_lo = 0;
  sm->dwell_latched = false;
}

static void tone_update_thrs(tone_burst_sm_t *sm) {
  sm->thr_enter = sm->baseline * TONE_ENTER_K;
  sm->thr_exit = sm->baseline * TONE_EXIT_K;
  if (sm->thr_exit < sm->baseline) {
    /* keep exit ≥ baseline so we don't stick in hiss */
    sm->thr_exit = sm->baseline * 1.05f;
  }
  if (sm->thr_exit >= sm->thr_enter) {
    sm->thr_exit = sm->thr_enter * 0.6f;
  }
}

static void tone_floor_idle_update(tone_burst_sm_t *sm, float score) {
  if (score >= sm->baseline) {
    sm->baseline += (score - sm->baseline) / TONE_EMA_UP_DIV;
  } else {
    /* Slow downward only — prevent M1B collapse class. */
    sm->baseline -= (sm->baseline - score) / TONE_EMA_DOWN_DIV;
  }
  if (sm->baseline < TONE_EPS) {
    sm->baseline = TONE_EPS;
  }
  tone_update_thrs(sm);
}

void tone_burst_sm_feed(tone_burst_sm_t *sm, const tone_block_t *b) {
  bool want_hi;
  bool want_lo;

  if (sm == NULL || b == NULL) {
    return;
  }

  if (!sm->baseline_ready) {
    sm->boot_sum += b->tone_score;
    sm->boot_n++;
    if (sm->boot_n >= TONE_BOOTSTRAP_BLOCKS) {
      sm->baseline = sm->boot_sum / (float)sm->boot_n;
      if (sm->baseline < TONE_EPS) {
        sm->baseline = TONE_EPS;
      }
      sm->baseline_ready = true;
      tone_update_thrs(sm);
    }
    return;
  }

  want_hi = (b->tone_score > sm->thr_enter) && (b->snr_like >= TONE_SNR_ENTER);
  want_lo = (b->tone_score < sm->thr_exit) || (b->snr_like < TONE_SNR_EXIT);

  if (want_hi) {
    sm->active_blocks++;
    sm->consec_hi++;
    sm->consec_lo = 0;
    if (!sm->in_burst) {
      if (sm->consec_hi >= (uint16_t)TONE_MIN_DWELL_BLOCKS) {
        if (!sm->dwell_latched) {
          sm->burst_n++;
          sm->dwell_latched = true;
        }
        sm->in_burst = true;
      }
    }
  } else if (want_lo) {
    sm->consec_hi = 0;
    sm->consec_lo++;
    if (!sm->in_burst) {
      tone_floor_idle_update(sm, b->tone_score);
    }
    if (sm->in_burst &&
        sm->consec_lo >= (uint16_t)TONE_END_IDLE_BLOCKS) {
      sm->in_burst = false;
      sm->dwell_latched = false;
      sm->consec_lo = 0;
    }
  } else {
    /* Between enter and exit bands — hold state, freeze floor. */
    sm->consec_hi = 0;
    sm->consec_lo = 0;
  }
}
