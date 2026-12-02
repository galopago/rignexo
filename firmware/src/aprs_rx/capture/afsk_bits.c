/*
 * D65 / RXPLAN_BITS4 — AFSK → raw bits.
 * Discr: DELAY (default), SOFT/HARD Goertzel (A/B).
 * Sync: PLL early-late (default) or IAD.
 */

#include "afsk_bits.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#ifndef AFSK_BITS_HOST
#include "tusb.h"
#endif

#define AFSK_BITS_NBYTES ((AFSK_BITS_NBITS + 7u) / 8u)

#ifndef AFSK_BITS_SOFT_WEAK
#define AFSK_BITS_SOFT_WEAK 0.08f
#endif

#ifndef AFSK_BITS_SNR_WEAK
#define AFSK_BITS_SNR_WEAK 2.0f
#endif

/* Delay-disc LPF coefficient (per sample @ 26400). */
#ifndef AFSK_BITS_DELAY_LP
#define AFSK_BITS_DELAY_LP 0.18f
#endif

#ifndef AFSK_BITS_DC_EMA
#define AFSK_BITS_DC_EMA 0.002f
#endif

#ifndef AFSK_BITS_DELAY_WEAK
#define AFSK_BITS_DELAY_WEAK 0.05f
#endif

static uint8_t s_bits[AFSK_BITS_NBYTES];
static volatile uint32_t s_n;
static volatile bool s_arm;
static volatile bool s_live;
static volatile bool s_live_burst_gate;
static volatile bool s_pll_nudge_en;
static volatile bool s_dump_req;
static afsk_bits_gate_t s_gate;
static afsk_bits_sync_t s_sync;
static afsk_bits_discr_t s_discr;
static afsk_bits_sink_fn s_sink;
static void *s_sink_user;
static bool s_pack_enable; /* this sample may enter dump ring */
static bool s_emit_enable; /* live_burst_gate: emit hard bits this sample */

static float s_win[AFSK_BITS_SPB];
static unsigned s_wi;

static float s_last_soft;
static float s_last_snr;
static uint8_t s_last_hard;
static bool s_hard_valid;

static float s_coeff_mark;
static float s_coeff_space;
static float s_coeff_noise;
static bool s_coeff_ok;

/* Goertzel PLL window path */
static float s_pll_win[AFSK_BITS_SPB + 2u];
static unsigned s_pll_wi;
static unsigned s_need;
static float s_spb;
static uint32_t s_pll_nudge_n;
static unsigned s_bits_since_nudge;

/* Delay discriminator (line sized for max SPB taps). */
static float s_delay_line[AFSK_BITS_SPB];
static unsigned s_delay_n; /* active taps */
static unsigned s_delay_i;
static unsigned s_delay_fill;
static float s_dc_ema;
static float s_delay_lpf;
static float s_pwr_ema; /* for soft normalize */
static int s_delay_pol; /* +1 / -1 */

/* D74: per-tone peak AGC for CORR (twist / preemphasis mismatch). */
static bool s_corr_agc;
static float s_corr_m_peak;
static float s_corr_s_peak;

static afsk_bits_soft_stats_t s_sq;

static void bits_pack(uint32_t idx, unsigned bit) {
  const uint32_t bi = idx / 8u;
  const uint32_t sh = 7u - (idx % 8u);
  if (bit & 1u) {
    s_bits[bi] = (uint8_t)(s_bits[bi] | (uint8_t)(1u << sh));
  }
}

static float goertzel_win(const float *x, unsigned n, float coeff) {
  float s0 = 0.0f;
  float s1 = 0.0f;
  float s2 = 0.0f;
  unsigned i;
  for (i = 0; i < n; i++) {
    s0 = x[i] + coeff * s1 - s2;
    s2 = s1;
    s1 = s0;
  }
  return s1 * s1 + s2 * s2 - coeff * s1 * s2;
}

static void bits_ensure_coeff(void) {
  if (s_coeff_ok) {
    return;
  }
  {
    const float fs = (float)AFSK_BITS_FS_HZ;
    const float two_pi = 2.0f * 3.14159265358979323846f;
    s_coeff_mark = 2.0f * cosf(two_pi * 1200.0f / fs);
    s_coeff_space = 2.0f * cosf(two_pi * 2200.0f / fs);
    s_coeff_noise = 2.0f * cosf(two_pi * AFSK_BITS_NOISE_HZ / fs);
    s_coeff_ok = true;
  }
}

static void soft_stats_clear(void) {
  memset(&s_sq, 0, sizeof(s_sq));
}

static void bits_commit(unsigned hard) {
  uint32_t n;
  s_last_hard = (uint8_t)(hard & 1u);
  s_hard_valid = true;
  if (!s_emit_enable) {
    return;
  }
  if (s_sink) {
    s_sink(hard & 1u, s_sink_user);
  }
  if (!s_arm || !s_pack_enable) {
    return;
  }
  n = s_n;
  if (n >= AFSK_BITS_NBITS) {
    s_arm = false;
    return;
  }
  bits_pack(n, hard);
  n++;
  s_n = n;
  if (n >= AFSK_BITS_NBITS) {
    s_arm = false;
  }
}

static void stats_note(float soft, float snr) {
  float soft_abs = (soft >= 0.0f) ? soft : -soft;
  s_sq.soft_n++;
  s_sq.soft_abs_sum += soft_abs;
  s_sq.snr_sum += snr;
  if (s_discr == AFSK_BITS_DISCR_DELAY) {
    if (soft_abs < AFSK_BITS_DELAY_WEAK) {
      s_sq.weak_n++;
    }
  } else if (soft_abs < AFSK_BITS_SOFT_WEAK || snr < AFSK_BITS_SNR_WEAK) {
    s_sq.weak_n++;
  }
}

/* ---- Goertzel HARD/SOFT ---- */

static void discr_goertzel(const float *x, unsigned n, float *soft_out,
                           float *snr_out, unsigned *hard_out,
                           int update_stats) {
  float p_mark;
  float p_space;
  float p_noise;
  float soft;
  float snr;
  unsigned hard;
  float soft_abs;

  bits_ensure_coeff();
  if (n == 0u) {
    *soft_out = 0.0f;
    *snr_out = 0.0f;
    *hard_out = s_last_hard;
    return;
  }

  p_mark = goertzel_win(x, n, s_coeff_mark);
  p_space = goertzel_win(x, n, s_coeff_space);
  p_noise = goertzel_win(x, n, s_coeff_noise);
  {
    const float den = p_mark + p_space;
    soft = (den > 1.0e-12f) ? ((p_mark - p_space) / den) : 0.0f;
  }
  snr = (p_mark + p_space) / ((p_noise > 1.0e-12f) ? p_noise : 1.0e-12f);
  hard = (p_mark >= p_space) ? 1u : 0u;

  if (s_discr == AFSK_BITS_DISCR_SOFT && n >= AFSK_BITS_SOFT_N) {
    float soft_m;
    unsigned hard_m;
    float abs_f;
    float abs_m;
    const unsigned off = (n - AFSK_BITS_SOFT_N) / 2u;
    float pm = goertzel_win(x + off, AFSK_BITS_SOFT_N, s_coeff_mark);
    float ps = goertzel_win(x + off, AFSK_BITS_SOFT_N, s_coeff_space);
    const float den_m = pm + ps;
    soft_m = (den_m > 1.0e-12f) ? ((pm - ps) / den_m) : 0.0f;
    hard_m = (pm >= ps) ? 1u : 0u;
    abs_f = (soft >= 0.0f) ? soft : -soft;
    abs_m = (soft_m >= 0.0f) ? soft_m : -soft_m;
    if (hard_m == hard) {
      soft = (abs_m > abs_f) ? soft_m : soft;
    } else if (abs_m > abs_f + 0.05f) {
      hard = hard_m;
      soft = soft_m;
      if (update_stats) {
        s_sq.mid_n++;
      }
    }
  }

  soft_abs = (soft >= 0.0f) ? soft : -soft;
  if (update_stats) {
    stats_note(soft, snr);
  }
  (void)soft_abs;

  *soft_out = soft;
  *snr_out = snr;
  *hard_out = hard;
}

static void emit_goertzel(const float *x, unsigned n) {
  float soft;
  float snr;
  unsigned hard;
  discr_goertzel(x, n, &soft, &snr, &hard, 1);
  s_last_soft = soft;
  s_last_snr = snr;
  bits_commit(hard);
}

/* Compact I/Q correlator (clean-room; rotating phasor, not Goertzel). */
static void discr_corr(const float *x, unsigned n, float *soft_out,
                       float *snr_out, unsigned *hard_out, int update_stats) {
  float i12 = 0.0f, q12 = 0.0f, i22 = 0.0f, q22 = 0.0f;
  float p12, p22, soft, snr;
  unsigned hard;
  unsigned i;
  const float fs = (float)AFSK_BITS_FS_HZ;
  const float w12 = 2.0f * 3.14159265358979323846f * 1200.0f / fs;
  const float w22 = 2.0f * 3.14159265358979323846f * 2200.0f / fs;
  float c12 = 1.0f, s12 = 0.0f, c22 = 1.0f, s22 = 0.0f;
  const float dc12 = cosf(w12), ds12 = sinf(w12);
  const float dc22 = cosf(w22), ds22 = sinf(w22);

  for (i = 0; i < n; i++) {
    float nc, ns;
    i12 += x[i] * c12;
    q12 += x[i] * s12;
    i22 += x[i] * c22;
    q22 += x[i] * s22;
    nc = c12 * dc12 - s12 * ds12;
    ns = s12 * dc12 + c12 * ds12;
    c12 = nc;
    s12 = ns;
    nc = c22 * dc22 - s22 * ds22;
    ns = s22 * dc22 + c22 * ds22;
    c22 = nc;
    s22 = ns;
  }
  p12 = i12 * i12 + q12 * q12;
  p22 = i22 * i22 + q22 * q22;

  if (s_corr_agc) {
    /* Fast attack / slow decay peak track, then compare normalized tones. */
    const float atk = 0.5f;
    const float dec = 0.02f;
    if (p12 >= s_corr_m_peak) {
      s_corr_m_peak = p12 * atk + s_corr_m_peak * (1.0f - atk);
    } else {
      s_corr_m_peak = p12 * dec + s_corr_m_peak * (1.0f - dec);
    }
    if (p22 >= s_corr_s_peak) {
      s_corr_s_peak = p22 * atk + s_corr_s_peak * (1.0f - atk);
    } else {
      s_corr_s_peak = p22 * dec + s_corr_s_peak * (1.0f - dec);
    }
    if (s_corr_m_peak < 1.0e-12f) {
      s_corr_m_peak = 1.0e-12f;
    }
    if (s_corr_s_peak < 1.0e-12f) {
      s_corr_s_peak = 1.0e-12f;
    }
    {
      const float m_n = p12 / s_corr_m_peak;
      const float s_n = p22 / s_corr_s_peak;
      soft = m_n - s_n;
      hard = (m_n >= s_n) ? 1u : 0u;
      snr = (m_n > s_n) ? (m_n / (s_n + 1.0e-6f)) : (s_n / (m_n + 1.0e-6f));
    }
  } else {
    const float den = p12 + p22;
    soft = (den > 1.0e-12f) ? ((p12 - p22) / den) : 0.0f;
    snr = (p12 + p22) > 1.0e-12f ? ((p12 > p22 ? p12 : p22) /
                                    ((p12 > p22 ? p22 : p12) + 1.0e-12f))
                                 : 0.0f;
    hard = (p12 >= p22) ? 1u : 0u;
  }
  if (update_stats) {
    stats_note(soft, snr);
  }
  *soft_out = soft;
  *snr_out = snr;
  *hard_out = hard;
}

static void emit_corr(const float *x, unsigned n) {
  float soft;
  float snr;
  unsigned hard;
  discr_corr(x, n, &soft, &snr, &hard, 1);
  s_last_soft = soft;
  s_last_snr = snr;
  bits_commit(hard);
}

/* ---- Delay discriminator ---- */

static void delay_reset(void) {
  memset(s_delay_line, 0, sizeof(s_delay_line));
  if (s_delay_n < 2u || s_delay_n > AFSK_BITS_SPB) {
    s_delay_n = AFSK_BITS_DELAY_N;
  }
  s_delay_i = 0;
  s_delay_fill = 0;
  s_dc_ema = 0.0f;
  s_delay_lpf = 0.0f;
  s_pwr_ema = 1.0f;
}

static float delay_step(float x) {
  float ac;
  float delayed;
  float prod;
  float soft;
  float norm;

  s_dc_ema += AFSK_BITS_DC_EMA * (x - s_dc_ema);
  ac = x - s_dc_ema;
  s_pwr_ema += 0.01f * (ac * ac - s_pwr_ema);

  if (s_delay_fill >= s_delay_n) {
    delayed = s_delay_line[s_delay_i];
  } else {
    delayed = 0.0f;
  }
  s_delay_line[s_delay_i] = ac;
  s_delay_i = (s_delay_i + 1u) % s_delay_n;
  if (s_delay_fill < s_delay_n) {
    s_delay_fill++;
  }

  prod = ac * delayed;
  s_delay_lpf += AFSK_BITS_DELAY_LP * (prod - s_delay_lpf);
  norm = s_pwr_ema;
  if (norm < 1.0e-6f) {
    norm = 1.0e-6f;
  }
  soft = (s_delay_lpf / norm) * (float)s_delay_pol;
  return soft;
}

/* Soft samples aligned with PLL window for DELAY decision. */
static float s_delay_soft_win[AFSK_BITS_SPB + 2u];

static void emit_delay_pll_window(void) {
  unsigned use_n = s_pll_wi;
  unsigned off;
  unsigned n;
  unsigned i;
  unsigned half;
  float sum = 0.0f;
  float sum_e = 0.0f;
  float sum_l = 0.0f;
  float bit_soft;
  float abs_e;
  float abs_l;
  unsigned hard;
  unsigned hard_e;
  unsigned hard_l;
  int next_adj = 0;

  if (use_n < AFSK_BITS_SPB - 1u) {
    s_pll_wi = 0;
    s_need = AFSK_BITS_SPB;
    return;
  }

  if (use_n >= AFSK_BITS_SPB) {
    off = (use_n - AFSK_BITS_SPB) / 2u;
    n = AFSK_BITS_SPB;
  } else {
    off = 0;
    n = use_n;
  }

  for (i = 0; i < n; i++) {
    sum += s_delay_soft_win[off + i];
  }
  bit_soft = sum / (float)n;
  hard = (bit_soft >= 0.0f) ? 1u : 0u;
  s_last_soft = bit_soft;
  s_last_snr = (bit_soft >= 0.0f) ? bit_soft : -bit_soft;
  stats_note(bit_soft, s_last_snr);
  bits_commit(hard);

  half = n / 2u;
  for (i = 0; i < half; i++) {
    sum_e += s_delay_soft_win[off + i];
  }
  for (i = half; i < n; i++) {
    sum_l += s_delay_soft_win[off + i];
  }
  hard_e = (sum_e >= 0.0f) ? 1u : 0u;
  hard_l = (sum_l >= 0.0f) ? 1u : 0u;
  abs_e = (sum_e >= 0.0f) ? sum_e : -sum_e;
  abs_l = (sum_l >= 0.0f) ? sum_l : -sum_l;
  s_bits_since_nudge++;
  if (hard_e != hard_l && s_bits_since_nudge >= 8u) {
    next_adj = (abs_e >= abs_l) ? -1 : 1;
  }
  if (next_adj != 0) {
    s_pll_nudge_n++;
    s_bits_since_nudge = 0;
  }
  {
    int nn = (int)AFSK_BITS_SPB + next_adj;
    if (nn < (int)AFSK_BITS_SPB - 1) {
      nn = (int)AFSK_BITS_SPB - 1;
    }
    if (nn > (int)AFSK_BITS_SPB + 1) {
      nn = (int)AFSK_BITS_SPB + 1;
    }
    s_need = (unsigned)nn;
    s_spb = (float)AFSK_BITS_SPB;
  }
  s_pll_wi = 0;
}

/*
 * DELAY uses same PLL window cadence as Goertzel; hard from mean delay-soft
 * over the bit (demod class change without abandoning working sync).
 */
static void bits_feed_delay(float x_ac) {
  float soft = delay_step(x_ac);

  if (s_sync == AFSK_BITS_SYNC_IAD) {
    s_win[s_wi] = x_ac;
    s_delay_soft_win[s_wi] = soft;
    s_wi++;
    if (s_wi >= AFSK_BITS_SPB) {
      unsigned i;
      float sum = 0.0f;
      float bit_soft;
      unsigned hard;
      for (i = 0; i < AFSK_BITS_SPB; i++) {
        sum += s_delay_soft_win[i];
      }
      bit_soft = sum / (float)AFSK_BITS_SPB;
      hard = (bit_soft >= 0.0f) ? 1u : 0u;
      s_last_soft = bit_soft;
      s_last_snr = (bit_soft >= 0.0f) ? bit_soft : -bit_soft;
      stats_note(bit_soft, s_last_snr);
      bits_commit(hard);
      s_wi = 0;
    }
    return;
  }

  if (s_pll_wi >= (unsigned)(sizeof(s_pll_win) / sizeof(s_pll_win[0]))) {
    s_pll_wi = 0;
    s_need = AFSK_BITS_SPB;
  }
  s_pll_win[s_pll_wi] = x_ac;
  s_delay_soft_win[s_pll_wi] = soft;
  s_pll_wi++;
  if (s_pll_wi >= s_need) {
    emit_delay_pll_window();
  }
}

/* ---- Goertzel PLL / IAD paths ---- */

static void bits_pll_reset_phase(void) {
  s_spb = (float)AFSK_BITS_SPB;
  s_pll_wi = 0;
  s_need = AFSK_BITS_SPB;
  s_bits_since_nudge = 0;
  memset(s_pll_win, 0, sizeof(s_pll_win));
}

static void bits_emit_goertzel_pll_window(void) {
  float soft_e;
  float snr_e;
  unsigned hard_e;
  float soft_l;
  float snr_l;
  unsigned hard_l;
  unsigned half;
  unsigned use_n;
  unsigned off;
  float abs_e;
  float abs_l;
  int next_adj = 0;
  afsk_bits_discr_t saved;
  const int use_corr = (s_discr == AFSK_BITS_DISCR_CORR);

  use_n = s_pll_wi;
  if (use_n < AFSK_BITS_SPB - 1u) {
    s_pll_wi = 0;
    s_need = AFSK_BITS_SPB;
    return;
  }

  if (use_n >= AFSK_BITS_SPB) {
    off = (use_n - AFSK_BITS_SPB) / 2u;
    if (use_corr) {
      emit_corr(&s_pll_win[off], AFSK_BITS_SPB);
    } else {
      emit_goertzel(&s_pll_win[off], AFSK_BITS_SPB);
    }
    half = AFSK_BITS_SPB / 2u;
    /*
     * D74: TED must match discr. Goertzel early/late on weak air AF
     * false-nudges CORR away from lock (measured: fixed-phase finds flags).
     */
    if (use_corr) {
      discr_corr(&s_pll_win[off], half, &soft_e, &snr_e, &hard_e, 0);
      discr_corr(&s_pll_win[off + half], AFSK_BITS_SPB - half, &soft_l, &snr_l,
                 &hard_l, 0);
    } else {
      saved = s_discr;
      s_discr = AFSK_BITS_DISCR_HARD;
      discr_goertzel(&s_pll_win[off], half, &soft_e, &snr_e, &hard_e, 0);
      discr_goertzel(&s_pll_win[off + half], AFSK_BITS_SPB - half, &soft_l,
                     &snr_l, &hard_l, 0);
      s_discr = saved;
    }
  } else {
    if (use_corr) {
      emit_corr(s_pll_win, use_n);
    } else {
      emit_goertzel(s_pll_win, use_n);
    }
    half = use_n / 2u;
    if (use_corr) {
      discr_corr(s_pll_win, half, &soft_e, &snr_e, &hard_e, 0);
      discr_corr(&s_pll_win[half], use_n - half, &soft_l, &snr_l, &hard_l, 0);
    } else {
      saved = s_discr;
      s_discr = AFSK_BITS_DISCR_HARD;
      discr_goertzel(s_pll_win, half, &soft_e, &snr_e, &hard_e, 0);
      discr_goertzel(&s_pll_win[half], use_n - half, &soft_l, &snr_l, &hard_l,
                     0);
      s_discr = saved;
    }
  }

  abs_e = (soft_e >= 0.0f) ? soft_e : -soft_e;
  abs_l = (soft_l >= 0.0f) ? soft_l : -soft_l;
  s_bits_since_nudge++;
  if (s_pll_nudge_en && hard_e != hard_l && s_bits_since_nudge >= 8u) {
    next_adj = (abs_e >= abs_l) ? -1 : 1;
  }
  if (next_adj != 0) {
    s_pll_nudge_n++;
    s_bits_since_nudge = 0;
  }
  {
    int nn = (int)AFSK_BITS_SPB + next_adj;
    if (nn < (int)AFSK_BITS_SPB - 1) {
      nn = (int)AFSK_BITS_SPB - 1;
    }
    if (nn > (int)AFSK_BITS_SPB + 1) {
      nn = (int)AFSK_BITS_SPB + 1;
    }
    s_need = (unsigned)nn;
    s_spb = (float)AFSK_BITS_SPB;
  }
  s_pll_wi = 0;
}

static void bits_feed_goertzel(float x_ac) {
  if (s_sync == AFSK_BITS_SYNC_IAD) {
    s_win[s_wi++] = x_ac;
    if (s_wi >= AFSK_BITS_SPB) {
      s_wi = 0;
      if (s_discr == AFSK_BITS_DISCR_CORR) {
        emit_corr(s_win, AFSK_BITS_SPB);
      } else {
        emit_goertzel(s_win, AFSK_BITS_SPB);
      }
    }
    return;
  }

  if (s_pll_wi >= (unsigned)(sizeof(s_pll_win) / sizeof(s_pll_win[0]))) {
    s_pll_wi = 0;
    s_need = AFSK_BITS_SPB;
  }
  s_pll_win[s_pll_wi++] = x_ac;
  if (s_pll_wi >= s_need) {
    bits_emit_goertzel_pll_window();
  }
}

void afsk_bits_init(void) {
  s_sync = AFSK_BITS_SYNC_PLL;
  /*
   * D65 primary = DELAY, but Mode1 digi offline DELAY ok=0 (falsified for
   * fixture gate). Default = CORR (compact I/Q); DELAY kept for air A/B.
   */
  s_discr = AFSK_BITS_DISCR_CORR;
  s_delay_pol = -1;
  s_delay_n = AFSK_BITS_DELAY_N;
  s_pll_nudge_en = true;
  s_live_burst_gate = false;
  s_corr_agc = false;
  s_corr_m_peak = 1.0f;
  s_corr_s_peak = 1.0f;
  s_emit_enable = true;
  afsk_bits_reset();
  bits_ensure_coeff();
}

void afsk_bits_set_corr_agc(bool enable) {
  s_corr_agc = enable;
  if (enable) {
    s_corr_m_peak = 1.0f;
    s_corr_s_peak = 1.0f;
  }
}

bool afsk_bits_corr_agc(void) {
  return s_corr_agc;
}

void afsk_bits_set_pll_nudge(bool enable) {
  s_pll_nudge_en = enable;
}

bool afsk_bits_pll_nudge(void) {
  return s_pll_nudge_en;
}

void afsk_bits_reset(void) {
  memset(s_bits, 0, sizeof(s_bits));
  s_n = 0;
  s_arm = false;
  /* Keep s_live / sink across reset — live stream survives CLRSTATS. */
  s_dump_req = false;
  s_gate = AFSK_BITS_GATE_BURST;
  s_wi = 0;
  s_pack_enable = true;
  s_last_soft = 0.0f;
  s_last_snr = 0.0f;
  s_last_hard = 0;
  s_hard_valid = false;
  s_pll_nudge_n = 0;
  soft_stats_clear();
  bits_pll_reset_phase();
  delay_reset();
}

void afsk_bits_set_sync(afsk_bits_sync_t sync) {
  s_sync = sync;
  s_wi = 0;
  bits_pll_reset_phase();
  delay_reset();
}

afsk_bits_sync_t afsk_bits_sync(void) {
  return s_sync;
}

void afsk_bits_set_discr(afsk_bits_discr_t discr) {
  s_discr = discr;
  delay_reset();
  bits_pll_reset_phase();
  s_wi = 0;
}

afsk_bits_discr_t afsk_bits_discr(void) {
  return s_discr;
}

void afsk_bits_set_delay_polarity(int pol) {
  s_delay_pol = (pol < 0) ? -1 : 1;
}

int afsk_bits_delay_polarity(void) {
  return s_delay_pol;
}

void afsk_bits_set_delay_n(unsigned n) {
  if (n < 2u) {
    n = 2u;
  }
  if (n > AFSK_BITS_SPB) {
    n = AFSK_BITS_SPB;
  }
  s_delay_n = n;
  delay_reset();
}

unsigned afsk_bits_delay_n(void) {
  return s_delay_n;
}

void afsk_bits_arm(afsk_bits_gate_t gate) {
  memset(s_bits, 0, sizeof(s_bits));
  s_n = 0;
  s_dump_req = false;
  s_gate = gate;
  s_wi = 0;
  s_pll_nudge_n = 0;
  s_hard_valid = false;
  soft_stats_clear();
  bits_pll_reset_phase();
  delay_reset();
  s_arm = true;
}

void afsk_bits_disarm(void) {
  s_arm = false;
}

bool afsk_bits_armed(void) {
  return s_arm;
}

afsk_bits_gate_t afsk_bits_gate(void) {
  return s_gate;
}

void afsk_bits_set_live(bool enable) {
  s_live = enable;
}

bool afsk_bits_live(void) {
  return s_live;
}

void afsk_bits_set_live_burst_gate(bool enable) {
  s_live_burst_gate = enable;
}

bool afsk_bits_live_burst_gate(void) {
  return s_live_burst_gate;
}

void afsk_bits_set_sink(afsk_bits_sink_fn fn, void *user) {
  s_sink = fn;
  s_sink_user = user;
}

void afsk_bits_on_burst_enter(void) {
  s_wi = 0;
  bits_pll_reset_phase();
  delay_reset();
  if (s_corr_agc) {
    s_corr_m_peak = 1.0f;
    s_corr_s_peak = 1.0f;
  }
}

void afsk_bits_feed_sample(float x_ac, bool capture_ok) {
  if (!s_arm && !s_live) {
    return;
  }

  /*
   * Dump BURST without live: freeze phase outside burst (legacy BITS dump).
   * Live + live_burst_gate (D74): freeze outside tone burst (cut hiss).
   * Live without gate: keep demod running (corpus gate=ALL equivalent).
   */
  if (((s_arm && s_gate == AFSK_BITS_GATE_BURST && !s_live) ||
       (s_live && s_live_burst_gate)) &&
      !capture_ok) {
    s_wi = 0;
    bits_pll_reset_phase();
    delay_reset();
    s_emit_enable = false;
    return;
  }

  s_pack_enable =
      s_arm && (s_gate == AFSK_BITS_GATE_ALL || capture_ok);
  s_emit_enable = true;

  if (s_discr == AFSK_BITS_DISCR_DELAY) {
    bits_feed_delay(x_ac);
  } else {
    /* HARD / SOFT / CORR share PLL window cadence. */
    bits_feed_goertzel(x_ac);
  }
}

void afsk_bits_feed_u12_block(const uint16_t *blk, unsigned n,
                              bool capture_ok) {
  float mean = 0.0f;
  unsigned i;

  if (blk == NULL || n == 0u) {
    return;
  }
  for (i = 0; i < n; i++) {
    mean += (float)blk[i];
  }
  mean /= (float)n;
  for (i = 0; i < n; i++) {
    afsk_bits_feed_sample((float)blk[i] - mean, capture_ok);
  }
}

uint32_t afsk_bits_n(void) {
  return s_n;
}

float afsk_bits_last_soft(void) {
  return s_last_soft;
}

uint8_t afsk_bits_last_hard(void) {
  return s_last_hard;
}

float afsk_bits_last_snr(void) {
  return s_last_snr;
}

uint32_t afsk_bits_pll_nudge_n(void) {
  return s_pll_nudge_n;
}

float afsk_bits_spb_est(void) {
  return (float)AFSK_BITS_SPB;
}

void afsk_bits_soft_stats(afsk_bits_soft_stats_t *out) {
  if (out) {
    *out = s_sq;
  }
}

float afsk_bits_mean_abs_soft(void) {
  return (s_sq.soft_n > 0u) ? (s_sq.soft_abs_sum / (float)s_sq.soft_n) : 0.0f;
}

float afsk_bits_weak_frac(void) {
  return (s_sq.soft_n > 0u) ? ((float)s_sq.weak_n / (float)s_sq.soft_n) : 0.0f;
}

float afsk_bits_mean_snr(void) {
  return (s_sq.soft_n > 0u) ? (s_sq.snr_sum / (float)s_sq.soft_n) : 0.0f;
}

void afsk_bits_request_dump(void) {
  s_dump_req = true;
}

bool afsk_bits_dump_pending(void) {
  return s_dump_req;
}

void afsk_bits_get(const uint8_t **packed, uint32_t *nbits) {
  if (packed) {
    *packed = s_bits;
  }
  if (nbits) {
    *nbits = s_n;
  }
}

static const char *discr_name(void) {
  if (s_discr == AFSK_BITS_DISCR_DELAY) {
    return "DELAY";
  }
  if (s_discr == AFSK_BITS_DISCR_CORR) {
    return "CORR";
  }
  if (s_discr == AFSK_BITS_DISCR_SOFT) {
    return "SOFT";
  }
  return "HARD";
}

#ifndef AFSK_BITS_HOST

static bool bits_cdc_write_str(const char *s) {
  size_t off;
  size_t n;

  if (s == NULL || !tud_cdc_connected()) {
    return false;
  }
  n = strlen(s);
  off = 0;
  while (off < n) {
    const uint32_t avail = tud_cdc_write_available();
    uint32_t chunk;
    if (avail == 0u) {
      tud_cdc_write_flush();
      tud_task();
      continue;
    }
    chunk = (uint32_t)(n - off);
    if (chunk > avail) {
      chunk = avail;
    }
    if (tud_cdc_write(s + off, chunk) != chunk) {
      return false;
    }
    off += chunk;
    tud_cdc_write_flush();
    tud_task();
  }
  return true;
}

void afsk_bits_dump_now(void) {
  char line[240];
  const uint8_t *packed;
  uint32_t nbits;
  uint32_t nbytes;
  uint32_t off;
  static const char H[] = "0123456789abcdef";

  s_dump_req = false;
  afsk_bits_get(&packed, &nbits);
  nbytes = (nbits + 7u) / 8u;

  snprintf(line, sizeof(line),
           "RGNXDBG BITS id=RXPLAN_BITS4 nbits=%lu nbytes=%lu armed=%u "
           "gate=%s sync=%s discr=%s delay_n=%u dpol=%d spb_x100=%u "
           "nudge=%lu last_hard=%u last_soft=%.3g last_snr=%.3g "
           "mean_abs_soft=%.3g weak_frac=%.3g mean_snr=%.3g mid_n=%lu\n",
           (unsigned long)nbits, (unsigned long)nbytes, s_arm ? 1u : 0u,
           (s_gate == AFSK_BITS_GATE_ALL) ? "ALL" : "BURST",
           (s_sync == AFSK_BITS_SYNC_IAD) ? "IAD" : "PLL", discr_name(),
           (unsigned)s_delay_n, s_delay_pol,
           (unsigned)(afsk_bits_spb_est() * 100.0f + 0.5f),
           (unsigned long)s_pll_nudge_n, (unsigned)s_last_hard,
           (double)s_last_soft, (double)s_last_snr,
           (double)afsk_bits_mean_abs_soft(), (double)afsk_bits_weak_frac(),
           (double)afsk_bits_mean_snr(), (unsigned long)s_sq.mid_n);
  (void)bits_cdc_write_str(line);
  (void)bits_cdc_write_str(
      "RGNXDBG BITS note=raw 1=mark1200 0=space2200; MSB-first; "
      "DELAY=x*x_d LPF; no NRZI\n");

  off = 0;
  while (off < nbytes) {
    uint32_t chunk = nbytes - off;
    uint32_t i;
    size_t o = 0;
    if (chunk > 32u) {
      chunk = 32u;
    }
    o += (size_t)snprintf(line + o, sizeof(line) - o, "RGNXDBG BITS ");
    for (i = 0; i < chunk && (o + 2u) < sizeof(line); i++) {
      const uint8_t b = packed[off + i];
      line[o++] = H[(b >> 4) & 0xFu];
      line[o++] = H[b & 0xFu];
    }
    line[o++] = '\n';
    line[o] = '\0';
    (void)bits_cdc_write_str(line);
    off += chunk;
  }

  (void)bits_cdc_write_str("RGNXDBG BITSEND\n");
}

#else

void afsk_bits_dump_now(void) {
  const uint8_t *packed;
  uint32_t nbits;
  uint32_t nbytes;
  uint32_t i;
  static const char H[] = "0123456789abcdef";

  s_dump_req = false;
  afsk_bits_get(&packed, &nbits);
  nbytes = (nbits + 7u) / 8u;
  printf("RGNXDBG BITS id=RXPLAN_BITS4 nbits=%lu nbytes=%lu gate=%s "
         "sync=%s discr=%s delay_n=%u dpol=%d nudge=%lu last_hard=%u "
         "last_soft=%.3g mean_abs_soft=%.3g weak_frac=%.3g\n",
         (unsigned long)nbits, (unsigned long)nbytes,
         (s_gate == AFSK_BITS_GATE_ALL) ? "ALL" : "BURST",
         (s_sync == AFSK_BITS_SYNC_IAD) ? "IAD" : "PLL", discr_name(),
         (unsigned)s_delay_n, s_delay_pol,
         (unsigned long)s_pll_nudge_n, (unsigned)s_last_hard,
         (double)s_last_soft, (double)afsk_bits_mean_abs_soft(),
         (double)afsk_bits_weak_frac());
  printf("RGNXDBG BITS ");
  for (i = 0; i < nbytes; i++) {
    printf("%c%c", H[(packed[i] >> 4) & 0xFu], H[packed[i] & 0xFu]);
    if (((i + 1u) % 32u) == 0u && (i + 1u) < nbytes) {
      printf("\nRGNXDBG BITS ");
    }
  }
  printf("\nRGNXDBG BITSEND\n");
}

#endif
