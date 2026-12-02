/**
 * RXPLAN F1_M1D — capture + tone burst_n + per-burst RAM snapshots (D57).
 * Detector thresholds unchanged from M1C; this adds records only.
 */

#ifndef RX_CAPTURE_H
#define RX_CAPTURE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef RX_CAPTURE_FS_HZ
#define RX_CAPTURE_FS_HZ 26400u
#endif

#ifndef RX_CAPTURE_BLOCK_N
#define RX_CAPTURE_BLOCK_N 264u
#endif

#ifndef RX_BURST_SNAP_N
#define RX_BURST_SNAP_N 16u
#endif

void rx_capture_init(void);
void rx_capture_start(void);
void rx_capture_stop(void);
void rx_capture_pause(void);
void rx_capture_resume(void);

void rx_capture_poll(void);

void rx_capture_clear_stats(void);
void rx_capture_request_stats(void);
bool rx_capture_stats_pending(void);
void rx_capture_stats_dump_now(void);

void rx_capture_request_bursts(void);
bool rx_capture_bursts_pending(void);
void rx_capture_bursts_dump_now(void);

typedef struct {
  uint16_t idx; /* 1-based since CLRSTATS (= burst_n at accept) */
  uint32_t t0_ms;
  uint32_t t1_ms;
  uint32_t block0;
  uint32_t block1;
  uint16_t dur_blocks;
  uint32_t dur_ms;
  float peak_p1200;
  float peak_p2200;
  float peak_pnoise;
  float peak_tone_score;
  float peak_snr_like;
  float mean_tone_score;
  uint16_t peak_ac_pp;
  uint16_t mean_dc;
  bool valid;
} rx_burst_snap_t;

typedef struct {
  uint32_t adc_blocks;
  uint32_t adc_overruns;
  uint32_t samples;
  uint32_t fs_hz_cfg;
  uint32_t fs_hz_meas;
  float p1200;
  float p2200;
  float pnoise;
  float tone_score;
  float snr_like;
  float baseline_tone;
  float thr_enter;
  float thr_exit;
  uint32_t burst_n;
  uint32_t active_blocks;
  uint32_t burst_snap_n;    /* valid slots currently held (≤16) */
  uint32_t burst_snap_drop; /* overwritten oldest count */
  bool in_burst;
  bool baseline_ready;
  uint16_t last_mean;
  uint16_t last_ac_pp;
  uint16_t last_ac_rms;
  uint32_t last_clip_n;
  uint32_t block_n;
  bool running;
  bool paused;
} rx_capture_snap_t;

void rx_capture_get(rx_capture_snap_t *out);

#ifdef __cplusplus
}
#endif

#endif
