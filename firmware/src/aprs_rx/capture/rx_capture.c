/*
 * D57 / RXPLAN F1_M1D — capture + tone burst (M1C) + per-burst RAM snaps.
 * Detector thresholds unchanged; ring records each completed burst.
 */

#include "rx_capture.h"

#include "afsk_bits.h"
#include "airrec.h"
#include "board_config.h"
#include "rx_decode.h"
#include "tone_burst.h"

#include "hardware/adc.h"
#include "pico/stdlib.h"
#include "tusb.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CAP_BASE_US ((1000000u / RX_CAPTURE_FS_HZ))
#define CAP_REM_INC ((1000000u % RX_CAPTURE_FS_HZ))

static uint16_t s_buf[2][RX_CAPTURE_BLOCK_N];
static volatile uint8_t s_fill;
static volatile bool s_ready[2];
static volatile uint16_t s_wr;
static volatile bool s_running;
static volatile bool s_paused;
static volatile bool s_alarm_on;
static alarm_id_t s_alarm;
static int32_t s_rem;
static absolute_time_t s_next_fire;

static volatile uint32_t s_overruns;
static volatile uint32_t s_samples;
static volatile uint32_t s_blocks_done;

static uint32_t s_adc_blocks;
static uint32_t s_meas_t0_ms;
static uint32_t s_meas_samples0;

static tone_burst_sm_t s_sm;
static tone_block_t s_last_tone;
static bool s_have_tone;

static uint16_t s_last_mean, s_last_ac_pp, s_last_ac_rms;
static uint32_t s_last_clip_n;
static bool s_have_diag;

static volatile bool s_stats_req;
static volatile bool s_bursts_req;

/* Per-burst accumulator (open while SM in_burst). */
static bool s_burst_open;
static rx_burst_snap_t s_acc;
static uint32_t s_acc_n; /* blocks contributing to mean */
static double s_acc_tone_sum;
static double s_acc_dc_sum;

/* Ring: overwrite oldest; count drops. */
static rx_burst_snap_t s_ring[RX_BURST_SNAP_N];
static uint8_t s_ring_w;   /* next write index */
static uint8_t s_ring_n;   /* valid count 0..16 */
static uint32_t s_ring_drop;

static bool cap_cdc_write_str(const char *s) {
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

static void cap_deadline_advance(void) {
  s_rem += (int32_t)CAP_REM_INC;
  uint32_t period = CAP_BASE_US;
  if (s_rem >= (int32_t)RX_CAPTURE_FS_HZ) {
    s_rem -= (int32_t)RX_CAPTURE_FS_HZ;
    period += 1u;
  }
  s_next_fire = delayed_by_us(s_next_fire, period);
}

static void cap_take_one(void) {
  const uint8_t slot = s_fill;

  if (s_ready[slot]) {
    s_overruns++;
    return;
  }

  const uint16_t raw = (uint16_t)(adc_read() & 0xFFFu);
  s_buf[slot][s_wr] = raw;
  s_wr++;
  s_samples++;

  if (s_wr >= (uint16_t)RX_CAPTURE_BLOCK_N) {
    s_ready[slot] = true;
    s_blocks_done++;
    s_fill = (uint8_t)(slot ^ 1u);
    s_wr = 0;
  }
}

static int64_t cap_alarm_cb(alarm_id_t id, void *user_data) {
  (void)id;
  (void)user_data;

  if (!s_running) {
    s_alarm_on = false;
    return 0;
  }

  if (!s_paused) {
    adc_select_input(BOARD_ADC_INPUT_INDEX);
    cap_take_one();
  }
  cap_deadline_advance();

  for (unsigned guard = 0; guard < 8u; guard++) {
    const int64_t delta =
        absolute_time_diff_us(get_absolute_time(), s_next_fire);
    if (delta > 0) {
      return delta;
    }
    if (!s_paused) {
      cap_take_one();
    }
    cap_deadline_advance();
  }

  s_next_fire = get_absolute_time();
  cap_deadline_advance();
  {
    const int64_t delta =
        absolute_time_diff_us(get_absolute_time(), s_next_fire);
    return (delta > 0) ? delta : (int64_t)CAP_BASE_US;
  }
}

static void cap_diag_ac(const uint16_t *blk) {
  uint16_t amin = 4095u;
  uint16_t amax = 0u;
  uint64_t sum = 0;
  uint32_t clip = 0;
  unsigned i;

  for (i = 0; i < RX_CAPTURE_BLOCK_N; i++) {
    const uint16_t v = blk[i];
    if (v < amin) {
      amin = v;
    }
    if (v > amax) {
      amax = v;
    }
    sum += v;
    if (v == 0u || v >= 4095u) {
      clip++;
    }
  }

  {
    const uint16_t mean =
        (uint16_t)(sum / (uint64_t)RX_CAPTURE_BLOCK_N);
    const uint16_t ac_pp = (uint16_t)(amax - amin);
    uint64_t ac_sumsq = 0;
    const int32_t mean_i = (int32_t)mean;

    for (i = 0; i < RX_CAPTURE_BLOCK_N; i++) {
      const int32_t d = (int32_t)blk[i] - mean_i;
      ac_sumsq += (uint64_t)(d * d);
    }
    {
      const double ac_rms_f =
          sqrt((double)ac_sumsq / (double)RX_CAPTURE_BLOCK_N);
      uint16_t ac_rms = (uint16_t)(ac_rms_f + 0.5);
      if (ac_rms > 4095u) {
        ac_rms = 4095u;
      }
      s_last_mean = mean;
      s_last_ac_pp = ac_pp;
      s_last_ac_rms = ac_rms;
      s_last_clip_n = clip;
      s_have_diag = true;
    }
  }
}

static void cap_burst_acc_reset(void) {
  memset(&s_acc, 0, sizeof(s_acc));
  s_acc_n = 0;
  s_acc_tone_sum = 0.0;
  s_acc_dc_sum = 0.0;
}

static void cap_burst_acc_update(const tone_block_t *tb) {
  if (tb->p1200 > s_acc.peak_p1200) {
    s_acc.peak_p1200 = tb->p1200;
  }
  if (tb->p2200 > s_acc.peak_p2200) {
    s_acc.peak_p2200 = tb->p2200;
  }
  if (tb->pnoise > s_acc.peak_pnoise) {
    s_acc.peak_pnoise = tb->pnoise;
  }
  if (tb->tone_score > s_acc.peak_tone_score) {
    s_acc.peak_tone_score = tb->tone_score;
  }
  if (tb->snr_like > s_acc.peak_snr_like) {
    s_acc.peak_snr_like = tb->snr_like;
  }
  if (s_last_ac_pp > s_acc.peak_ac_pp) {
    s_acc.peak_ac_pp = s_last_ac_pp;
  }
  s_acc_tone_sum += (double)tb->tone_score;
  s_acc_dc_sum += (double)s_last_mean;
  s_acc_n++;
}

static void cap_burst_ring_commit(void) {
  if (s_acc_n > 0u) {
    s_acc.mean_tone_score =
        (float)(s_acc_tone_sum / (double)s_acc_n);
    s_acc.mean_dc = (uint16_t)(s_acc_dc_sum / (double)s_acc_n + 0.5);
  }
  s_acc.valid = true;

  if (s_ring_n >= RX_BURST_SNAP_N) {
    s_ring_drop++;
  } else {
    s_ring_n++;
  }
  s_ring[s_ring_w] = s_acc;
  s_ring_w = (uint8_t)((s_ring_w + 1u) % RX_BURST_SNAP_N);
}

static void cap_burst_track(const tone_block_t *tb) {
  const bool was = s_burst_open;
  const bool now = s_sm.in_burst;
  const uint32_t now_ms = to_ms_since_boot(get_absolute_time());

  if (!was && now) {
    /* Same edge as burst_n++ (after min dwell). */
    cap_burst_acc_reset();
    s_burst_open = true;
    s_acc.idx = (uint16_t)s_sm.burst_n; /* 1-based */
    s_acc.t0_ms = now_ms;
    s_acc.block0 = s_adc_blocks;
    afsk_bits_on_burst_enter(); /* BITS4: realign bit phase */
    cap_burst_acc_update(tb);
  } else if (was && now) {
    /* Skip exit-hysteresis quiet blocks (consec_lo > 0). */
    if (s_sm.consec_lo == 0u) {
      cap_burst_acc_update(tb);
    }
  } else if (was && !now) {
    s_acc.t1_ms = now_ms;
    s_acc.block1 = s_adc_blocks;
    if (s_acc.block1 >= s_acc.block0) {
      s_acc.dur_blocks =
          (uint16_t)(s_acc.block1 - s_acc.block0 + 1u);
    }
    s_acc.dur_ms = (s_acc.t1_ms >= s_acc.t0_ms)
                       ? (s_acc.t1_ms - s_acc.t0_ms)
                       : 0u;
    cap_burst_ring_commit();
    s_burst_open = false;
  }
}

static void cap_process_block(const uint16_t *blk) {
  tone_block_t tb;

  /* AIRREC1: enqueue raw block before heavy DSP (zero-loss drain). */
  airrec_push_block(blk, RX_CAPTURE_BLOCK_N);

  tone_burst_analyze_u12(blk, RX_CAPTURE_BLOCK_N, (float)RX_CAPTURE_FS_HZ,
                         &tb);
  tone_burst_sm_feed(&s_sm, &tb);
  s_last_tone = tb;
  s_have_tone = true;

  cap_diag_ac(blk);
  cap_burst_track(&tb);
  /* BITS1: raw channel bits (gated by F1 in_burst unless ARM ALL). */
  afsk_bits_feed_u12_block(blk, RX_CAPTURE_BLOCK_N, s_sm.in_burst);
  s_adc_blocks++;
}

static void cap_ring_clear(void) {
  memset(s_ring, 0, sizeof(s_ring));
  s_ring_w = 0;
  s_ring_n = 0;
  s_ring_drop = 0;
  s_burst_open = false;
  cap_burst_acc_reset();
}

static uint32_t cap_fs_hz_meas(void) {
  const uint32_t now = to_ms_since_boot(get_absolute_time());
  const uint32_t dt = now - s_meas_t0_ms;
  const uint32_t ds = s_samples - s_meas_samples0;

  if (dt < 100u) {
    return 0u;
  }
  return (uint32_t)(((uint64_t)ds * 1000ull) / (uint64_t)dt);
}

void rx_capture_init(void) {
  s_fill = 0;
  s_ready[0] = false;
  s_ready[1] = false;
  s_wr = 0;
  s_running = false;
  s_paused = false;
  s_alarm_on = false;
  s_alarm = 0;
  s_rem = 0;
  s_overruns = 0;
  s_samples = 0;
  s_blocks_done = 0;
  s_adc_blocks = 0;
  s_have_tone = false;
  s_have_diag = false;
  s_stats_req = false;
  s_bursts_req = false;
  memset(&s_last_tone, 0, sizeof(s_last_tone));
  s_last_mean = s_last_ac_pp = s_last_ac_rms = 0;
  s_last_clip_n = 0;
  s_meas_t0_ms = to_ms_since_boot(get_absolute_time());
  s_meas_samples0 = 0;
  tone_burst_sm_reset(&s_sm);
  cap_ring_clear();
  afsk_bits_init();
  rx_decode_init(); /* D69 LIVE1: continuous NRZI+HDLC on afsk_bits */
  airrec_init();    /* D71 AIRREC1 grabador */

  adc_init();
  adc_gpio_init(BOARD_RADIO_AUDIO_IN_GPIO);
  adc_select_input(BOARD_ADC_INPUT_INDEX);
}

void rx_capture_start(void) {
  if (s_running) {
    return;
  }
  adc_select_input(BOARD_ADC_INPUT_INDEX);
  s_fill = 0;
  s_ready[0] = false;
  s_ready[1] = false;
  s_wr = 0;
  s_paused = false;
  s_rem = 0;
  s_running = true;
  s_next_fire = get_absolute_time();
  cap_deadline_advance();
  {
    int64_t delta = absolute_time_diff_us(get_absolute_time(), s_next_fire);
    if (delta < 1) {
      delta = 1;
    }
    s_alarm = add_alarm_in_us(delta, cap_alarm_cb, NULL, true);
  }
  s_alarm_on = (s_alarm > 0);
  if (!s_alarm_on) {
    s_running = false;
  }
}

void rx_capture_stop(void) {
  s_running = false;
  if (s_alarm_on && s_alarm > 0) {
    cancel_alarm(s_alarm);
  }
  s_alarm_on = false;
  s_alarm = 0;
  s_paused = false;
}

void rx_capture_pause(void) {
  s_paused = true;
}

void rx_capture_resume(void) {
  adc_select_input(BOARD_ADC_INPUT_INDEX);
  s_paused = false;
}

void rx_capture_poll(void) {
  uint8_t i;
  for (i = 0; i < 2u; i++) {
    if (!s_ready[i]) {
      continue;
    }
    cap_process_block(s_buf[i]);
    s_ready[i] = false;
  }
  /* CDC TX from ring only in poll/main — never in ADC alarm. */
  airrec_poll();
}

void rx_capture_clear_stats(void) {
  s_overruns = 0;
  s_samples = 0;
  s_blocks_done = 0;
  s_adc_blocks = 0;
  s_have_tone = false;
  s_have_diag = false;
  memset(&s_last_tone, 0, sizeof(s_last_tone));
  s_last_mean = s_last_ac_pp = s_last_ac_rms = 0;
  s_last_clip_n = 0;
  s_meas_t0_ms = to_ms_since_boot(get_absolute_time());
  s_meas_samples0 = 0;
  tone_burst_sm_reset(&s_sm);
  cap_ring_clear();
  rx_decode_reset(); /* zero live ok/bad_fcs/… ; keep live+sink armed */
}

void rx_capture_request_stats(void) {
  s_stats_req = true;
}

bool rx_capture_stats_pending(void) {
  return s_stats_req;
}

void rx_capture_request_bursts(void) {
  s_bursts_req = true;
}

bool rx_capture_bursts_pending(void) {
  return s_bursts_req;
}

void rx_capture_get(rx_capture_snap_t *out) {
  if (out == NULL) {
    return;
  }
  out->adc_blocks = s_adc_blocks;
  out->adc_overruns = s_overruns;
  out->samples = s_samples;
  out->fs_hz_cfg = RX_CAPTURE_FS_HZ;
  out->fs_hz_meas = cap_fs_hz_meas();
  out->p1200 = s_have_tone ? s_last_tone.p1200 : 0.0f;
  out->p2200 = s_have_tone ? s_last_tone.p2200 : 0.0f;
  out->pnoise = s_have_tone ? s_last_tone.pnoise : 0.0f;
  out->tone_score = s_have_tone ? s_last_tone.tone_score : 0.0f;
  out->snr_like = s_have_tone ? s_last_tone.snr_like : 0.0f;
  out->baseline_tone = s_sm.baseline;
  out->thr_enter = s_sm.thr_enter;
  out->thr_exit = s_sm.thr_exit;
  out->burst_n = s_sm.burst_n;
  out->active_blocks = s_sm.active_blocks;
  out->burst_snap_n = s_ring_n;
  out->burst_snap_drop = s_ring_drop;
  out->in_burst = s_sm.in_burst;
  out->baseline_ready = s_sm.baseline_ready;
  out->last_mean = s_have_diag ? s_last_mean : 0;
  out->last_ac_pp = s_have_diag ? s_last_ac_pp : 0;
  out->last_ac_rms = s_have_diag ? s_last_ac_rms : 0;
  out->last_clip_n = s_have_diag ? s_last_clip_n : 0;
  out->block_n = RX_CAPTURE_BLOCK_N;
  out->running = s_running;
  out->paused = s_paused;
}

void rx_capture_stats_dump_now(void) {
  char line[180];
  rx_capture_snap_t s;

  s_stats_req = false;
  rx_capture_get(&s);

  snprintf(line, sizeof(line),
           "RGNXDBG STATS id=RXPLAN_RX_LIVE1 block_n=%lu fs_hz_cfg=%lu "
           "fs_hz_meas=%lu\n",
           (unsigned long)s.block_n, (unsigned long)s.fs_hz_cfg,
           (unsigned long)s.fs_hz_meas);
  (void)cap_cdc_write_str(line);

  snprintf(line, sizeof(line),
           "RGNXDBG STATS adc_blocks=%lu adc_overruns=%lu samples=%lu "
           "run=%u pause=%u\n",
           (unsigned long)s.adc_blocks, (unsigned long)s.adc_overruns,
           (unsigned long)s.samples, s.running ? 1u : 0u,
           s.paused ? 1u : 0u);
  (void)cap_cdc_write_str(line);

  snprintf(line, sizeof(line),
           "RGNXDBG STATS burst_n=%lu active_blocks=%lu in_burst=%u "
           "base_ready=%u snap_n=%lu snap_drop=%lu\n",
           (unsigned long)s.burst_n, (unsigned long)s.active_blocks,
           s.in_burst ? 1u : 0u, s.baseline_ready ? 1u : 0u,
           (unsigned long)s.burst_snap_n, (unsigned long)s.burst_snap_drop);
  (void)cap_cdc_write_str(line);

  snprintf(line, sizeof(line),
           "RGNXDBG STATS ok=%lu bad_fcs=%lu abort=%lu align_slip=%lu "
           "bits=%lu kiss_sent=%lu live=%u kiss=%u\n",
           (unsigned long)rx_decode_ok(), (unsigned long)rx_decode_bad_fcs(),
           (unsigned long)rx_decode_abort(),
           (unsigned long)rx_decode_align_slip(),
           (unsigned long)rx_decode_bits(),
           (unsigned long)rx_decode_kiss_sent(), afsk_bits_live() ? 1u : 0u,
           rx_decode_kiss() ? 1u : 0u);
  (void)cap_cdc_write_str(line);

  {
    const char *dn = "HARD";
    if (afsk_bits_discr() == AFSK_BITS_DISCR_SOFT) {
      dn = "SOFT";
    } else if (afsk_bits_discr() == AFSK_BITS_DISCR_DELAY) {
      dn = "DELAY";
    } else if (afsk_bits_discr() == AFSK_BITS_DISCR_CORR) {
      dn = "CORR";
    }
    snprintf(line, sizeof(line),
             "RGNXDBG STATS bits_n=%lu bits_armed=%u bits_gate=%s "
             "bits_sync=%s bits_discr=%s delay_n=%u dpol=%d spb_x100=%u "
             "nudge=%lu last_hard=%u last_soft=%.3g last_snr=%.3g "
             "mean_abs_soft=%.3g weak_frac=%.3g mean_snr=%.3g\n",
             (unsigned long)afsk_bits_n(), afsk_bits_armed() ? 1u : 0u,
             (afsk_bits_gate() == AFSK_BITS_GATE_ALL) ? "ALL" : "BURST",
             (afsk_bits_sync() == AFSK_BITS_SYNC_IAD) ? "IAD" : "PLL", dn,
             afsk_bits_delay_n(), afsk_bits_delay_polarity(),
             (unsigned)(afsk_bits_spb_est() * 100.0f + 0.5f),
             (unsigned long)afsk_bits_pll_nudge_n(),
             (unsigned)afsk_bits_last_hard(), (double)afsk_bits_last_soft(),
             (double)afsk_bits_last_snr(), (double)afsk_bits_mean_abs_soft(),
             (double)afsk_bits_weak_frac(), (double)afsk_bits_mean_snr());
    (void)cap_cdc_write_str(line);
  }

  snprintf(line, sizeof(line),
           "RGNXDBG STATS P1200=%.3g P2200=%.3g Pnoise=%.3g tone_score=%.3g "
           "snr_like=%.3g\n",
           (double)s.p1200, (double)s.p2200, (double)s.pnoise,
           (double)s.tone_score, (double)s.snr_like);
  (void)cap_cdc_write_str(line);

  snprintf(line, sizeof(line),
           "RGNXDBG STATS baseline_tone=%.3g thr_enter=%.3g thr_exit=%.3g\n",
           (double)s.baseline_tone, (double)s.thr_enter, (double)s.thr_exit);
  (void)cap_cdc_write_str(line);

  snprintf(line, sizeof(line),
           "RGNXDBG STATS diag_only mean=%u ac_pp=%u ac_rms=%u "
           "(NOT gate)\n",
           (unsigned)s.last_mean, (unsigned)s.last_ac_pp,
           (unsigned)s.last_ac_rms);
  (void)cap_cdc_write_str(line);

  (void)cap_cdc_write_str(
      "RGNXDBG STATS note=live=ALWAYS_demod(gateALL_eq); dump=BITS_ARM; "
      "ring=16; transfer_window=120s; kiss_on_fcs_ok\n");
  (void)cap_cdc_write_str("RGNXDBG STATSEND\n");
}

void rx_capture_bursts_dump_now(void) {
  char line[200];
  uint8_t i;
  uint8_t start;
  rx_capture_snap_t s;

  s_bursts_req = false;
  rx_capture_get(&s);

  snprintf(line, sizeof(line),
           "RGNXDBG BURSTS id=RXPLAN_F1_M1D burst_n=%lu snap_n=%lu "
           "snap_drop=%lu ring=%u\n",
           (unsigned long)s.burst_n, (unsigned long)s.burst_snap_n,
           (unsigned long)s.burst_snap_drop, (unsigned)RX_BURST_SNAP_N);
  (void)cap_cdc_write_str(line);

  if (s_ring_n == 0u) {
    (void)cap_cdc_write_str("RGNXDBG BURSTS empty\n");
    (void)cap_cdc_write_str("RGNXDBG BURSTSEND\n");
    return;
  }

  /* Oldest → newest. */
  start = (uint8_t)((s_ring_w + RX_BURST_SNAP_N - s_ring_n) % RX_BURST_SNAP_N);
  for (i = 0; i < s_ring_n; i++) {
    const rx_burst_snap_t *b =
        &s_ring[(start + i) % RX_BURST_SNAP_N];
    if (!b->valid) {
      continue;
    }
    snprintf(line, sizeof(line),
             "RGNXDBG BURST idx=%u t0_ms=%lu t1_ms=%lu dur_ms=%lu "
             "dur_blocks=%u block0=%lu block1=%lu\n",
             (unsigned)b->idx, (unsigned long)b->t0_ms,
             (unsigned long)b->t1_ms, (unsigned long)b->dur_ms,
             (unsigned)b->dur_blocks, (unsigned long)b->block0,
             (unsigned long)b->block1);
    (void)cap_cdc_write_str(line);
    snprintf(line, sizeof(line),
             "RGNXDBG BURST idx=%u peak_P1200=%.3g peak_P2200=%.3g "
             "peak_Pnoise=%.3g peak_tone=%.3g peak_snr=%.3g\n",
             (unsigned)b->idx, (double)b->peak_p1200, (double)b->peak_p2200,
             (double)b->peak_pnoise, (double)b->peak_tone_score,
             (double)b->peak_snr_like);
    (void)cap_cdc_write_str(line);
    snprintf(line, sizeof(line),
             "RGNXDBG BURST idx=%u mean_tone=%.3g mean_dc=%u peak_ac_pp=%u\n",
             (unsigned)b->idx, (double)b->mean_tone_score,
             (unsigned)b->mean_dc, (unsigned)b->peak_ac_pp);
    (void)cap_cdc_write_str(line);
  }

  (void)cap_cdc_write_str(
      "RGNXDBG BURSTS note=idx=1-based since CLR; commit on burst end; "
      "overflow=overwrite oldest\n");
  (void)cap_cdc_write_str("RGNXDBG BURSTSEND\n");
}
