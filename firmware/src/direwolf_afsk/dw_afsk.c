/*
 * Glue to vendored Direwolf demod_afsk (GPL-2+). D44/D46/D49 / D77 DEC2.
 * Does not reimplement demod — only init params, scale/feed, decimate, HDLC.
 */

#include "dw_afsk.h"

#include "demod_afsk.h"
#include "dw_hot.h"
#include "fsk_demod_state.h"
#include "hdlc_bridge.h"

#include <math.h>
#include <string.h>

static struct demodulator_state_s s_D;
static uint32_t s_samples;
static int s_inited;
static unsigned s_dec_phase;

/* Direwolf demod.c: longer-term envelope for alevel mark/space (STAT). */
static void dw_afsk_apply_level_tau(void) {
  s_D.quick_attack = s_D.agc_fast_attack * 0.2f;
  s_D.sluggish_decay = s_D.agc_slow_decay * 0.2f;
}

/*
 * Clear delay lines / PLL / AGC state without regenerating FIR coeffs.
 * Live TX used full demod_afsk_init before — expensive + zeroed level tau.
 */
static void dw_afsk_clear_runtime(void) {
  memset(s_D.raw_cb, 0, sizeof(s_D.raw_cb));
  memset(s_D.u.afsk.m_I_raw, 0, sizeof(s_D.u.afsk.m_I_raw));
  memset(s_D.u.afsk.m_Q_raw, 0, sizeof(s_D.u.afsk.m_Q_raw));
  memset(s_D.u.afsk.s_I_raw, 0, sizeof(s_D.u.afsk.s_I_raw));
  memset(s_D.u.afsk.s_Q_raw, 0, sizeof(s_D.u.afsk.s_Q_raw));
  memset(s_D.u.afsk.c_I_raw, 0, sizeof(s_D.u.afsk.c_I_raw));
  memset(s_D.u.afsk.c_Q_raw, 0, sizeof(s_D.u.afsk.c_Q_raw));
  memset(s_D.slicer, 0, sizeof(s_D.slicer));

  s_D.raw_cb_head = 0;
  s_D.u.afsk.m_I_head = 0;
  s_D.u.afsk.m_Q_head = 0;
  s_D.u.afsk.s_I_head = 0;
  s_D.u.afsk.s_Q_head = 0;
  s_D.u.afsk.c_I_head = 0;
  s_D.u.afsk.c_Q_head = 0;

  s_D.u.afsk.m_osc_phase = 0;
  s_D.u.afsk.s_osc_phase = 0;
  s_D.u.afsk.c_osc_phase = 0;
  s_D.u.afsk.prev_phase = 0.0f;

  s_D.m_peak = 0.0f;
  s_D.m_valley = 0.0f;
  s_D.s_peak = 0.0f;
  s_D.s_valley = 0.0f;
  s_D.m_amp_prev = 0.0f;
  s_D.s_amp_prev = 0.0f;
  s_D.alevel_mark_peak = 0.0f;
  s_D.alevel_space_peak = 0.0f;
  s_D.alevel_rec_peak = 0.0f;
  s_D.alevel_rec_valley = 0.0f;

  s_dec_phase = 0;
  dw_afsk_apply_level_tau();
}

void dw_afsk_init(dw_afsk_frame_cb_t cb, void *user) {
  memset(&s_D, 0, sizeof(s_D));
  s_samples = 0;
  s_dec_phase = 0;
  hdlc_bridge_set_frame_cb(cb, user);
  hdlc_bridge_reset();
  hdlc_bridge_dbg_clear();

  /* D77: Profile A @ 12 kHz (budget). ADC feed 24 kHz + decimate. */
  demod_afsk_init(DW_AFSK_DEMOD_RATE_HZ, DW_AFSK_BAUD, DW_AFSK_MARK_HZ,
                  DW_AFSK_SPACE_HZ, 'A', &s_D);
  /* num_slicers=1 until a live cure meets 100% certainty (human rule). */
  s_D.num_slicers = 1;
  dw_afsk_apply_level_tau();
  s_inited = 1;
}

void dw_afsk_reset(void) {
  if (!s_inited) {
    return;
  }
  hdlc_bridge_reset();
  dw_afsk_clear_runtime();
  s_samples = 0;
}

void __not_in_flash_func(dw_afsk_process_sample)(float x) {
  int sam;

  if (!s_inited) {
    return;
  }

#if DW_AFSK_DECIMATE > 1
  s_dec_phase++;
  if ((s_dec_phase % (unsigned)DW_AFSK_DECIMATE) != 0u) {
    return;
  }
#endif

  if (x > 1.0f) {
    x = 1.0f;
  } else if (x < -1.0f) {
    x = -1.0f;
  }
  sam = (int)(x * 16384.0f);
  if (sam > 32767) {
    sam = 32767;
  } else if (sam < -32768) {
    sam = -32768;
  }
  demod_afsk_process_sample(0, 0, sam, &s_D);
  s_samples++;
}

void __not_in_flash_func(dw_afsk_process_pcm16)(int16_t pcm) {
  if (!s_inited) {
    return;
  }
  dw_afsk_process_sample((float)pcm / 32768.0f);
}

void __not_in_flash_func(dw_afsk_process_adc12)(uint16_t raw12) {
  int32_t pcm = ((int32_t)raw12 - 2048) << 4;
  if (pcm > 32767) {
    pcm = 32767;
  } else if (pcm < -32768) {
    pcm = -32768;
  }
  dw_afsk_process_pcm16((int16_t)pcm);
}

int dw_afsk_s0_self_check(void) {
  return (s_inited && s_D.profile == 'A' && s_D.use_prefilter &&
          s_D.quick_attack > 0.0f)
             ? 1
             : 0;
}

uint32_t dw_afsk_samples_seen(void) {
  return s_samples;
}

char dw_afsk_profile(void) {
  return s_D.profile ? s_D.profile : 'A';
}

int dw_afsk_sample_rate(void) {
  return DW_AFSK_DEMOD_RATE_HZ;
}

int dw_afsk_adc_rate(void) {
  return DW_AFSK_ADC_RATE_HZ;
}

int dw_afsk_decimate(void) {
  return DW_AFSK_DECIMATE;
}

int dw_afsk_num_slicers(void) {
  return s_inited ? s_D.num_slicers : 0;
}

bool dw_afsk_dcd(void) {
  if (!s_inited) {
    return false;
  }
  return s_D.slicer[0].data_detect != 0;
}

int32_t dw_afsk_pll(void) {
  return s_inited ? (int32_t)s_D.slicer[0].data_clock_pll : 0;
}

void dw_afsk_taps_get(int *pre_filter_taps, int *lp_filter_taps) {
  if (pre_filter_taps) {
    *pre_filter_taps = s_inited ? s_D.pre_filter_taps : 0;
  }
  if (lp_filter_taps) {
    *lp_filter_taps = s_inited ? s_D.lp_filter_taps : 0;
  }
}

void dw_afsk_dbg_get(uint32_t *ok, uint32_t *bad_fcs, uint32_t *bits,
                     uint32_t *abort_n) {
  hdlc_bridge_dbg(ok, bad_fcs, bits, abort_n);
}

void dw_afsk_levels_get(float *m_amp_peak, float *s_amp_peak) {
  if (m_amp_peak) {
    *m_amp_peak = s_inited ? s_D.alevel_mark_peak : 0.0f;
  }
  if (s_amp_peak) {
    *s_amp_peak = s_inited ? s_D.alevel_space_peak : 0.0f;
  }
}

void dw_afsk_dbg_clear(void) {
  hdlc_bridge_dbg_clear();
}
