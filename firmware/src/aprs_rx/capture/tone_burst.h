/**
 * D56 / RXPLAN F1_M1C — AFSK-bin tone energy + burst state machine.
 * Pure C (device + host offline). No bit demod / no NRZI.
 */

#ifndef TONE_BURST_H
#define TONE_BURST_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef TONE_F_MARK_HZ
#define TONE_F_MARK_HZ 1200.0f
#endif
#ifndef TONE_F_SPACE_HZ
#define TONE_F_SPACE_HZ 2200.0f
#endif
#ifndef TONE_F_NOISE_HZ
#define TONE_F_NOISE_HZ 400.0f
#endif

/* Relative to baseline tone_score (P1200+P2200). */
#ifndef TONE_ENTER_K
#define TONE_ENTER_K 2.5f
#endif
#ifndef TONE_EXIT_K
#define TONE_EXIT_K 1.3f
#endif
#ifndef TONE_SNR_ENTER
#define TONE_SNR_ENTER 1.8f
#endif
#ifndef TONE_SNR_EXIT
#define TONE_SNR_EXIT 1.2f
#endif

#ifndef TONE_BOOTSTRAP_BLOCKS
#define TONE_BOOTSTRAP_BLOCKS 64u /* ~0.64 s @ 10 ms */
#endif
#ifndef TONE_MIN_DWELL_BLOCKS
#define TONE_MIN_DWELL_BLOCKS 3u /* ~30 ms */
#endif
#ifndef TONE_END_IDLE_BLOCKS
/*
 * D74: ISS digi often has strong preamble then a quiet gap before data
 * (~0.5 s on AIRREC probe). 15 blocks (150 ms) exited mid-gap and starved
 * the decoder of payload bits. 80 blocks ≈ 800 ms bridges that class of gap.
 */
#define TONE_END_IDLE_BLOCKS 80u
#endif
#ifndef TONE_EMA_UP_DIV
#define TONE_EMA_UP_DIV 32.0f
#endif
#ifndef TONE_EMA_DOWN_DIV
#define TONE_EMA_DOWN_DIV 256.0f /* slow fall — no M1B collapse */
#endif

typedef struct {
  float p1200;
  float p2200;
  float pnoise;
  float tone_score; /* P1200 + P2200 (documented) */
  float snr_like;   /* tone_score / max(Pnoise, eps) */
} tone_block_t;

typedef struct {
  float baseline;
  float thr_enter;
  float thr_exit;
  uint32_t burst_n;
  uint32_t active_blocks;
  bool in_burst;
  bool baseline_ready;
  /* internals */
  uint32_t boot_n;
  float boot_sum;
  uint16_t consec_hi;
  uint16_t consec_lo;
  bool dwell_latched;
} tone_burst_sm_t;

/* AC-coupled Goertzel powers for one block (float samples). */
void tone_burst_analyze_f32(const float *x, unsigned n, float fs_hz,
                            tone_block_t *out);

/* Raw 12-bit ADC block → mean-remove → analyze. */
void tone_burst_analyze_u12(const uint16_t *x, unsigned n, float fs_hz,
                            tone_block_t *out);

void tone_burst_sm_reset(tone_burst_sm_t *sm);
void tone_burst_sm_feed(tone_burst_sm_t *sm, const tone_block_t *b);

#ifdef __cplusplus
}
#endif

#endif
