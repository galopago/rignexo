/**
 * RXPLAN_BITS4 (D65) — AFSK raw bits.
 * Sync: PLL (default) or IAD.
 * Discr: DELAY (default delay-disc), SOFT/HARD Goertzel kept for A/B.
 * Raw: 1 = mark (1200 Hz), 0 = space (2200 Hz). No NRZI/HDLC.
 */

#ifndef AFSK_BITS_H
#define AFSK_BITS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef AFSK_BITS_FS_HZ
#define AFSK_BITS_FS_HZ 26400u
#endif

#ifndef AFSK_BITS_BAUD
#define AFSK_BITS_BAUD 1200u
#endif

#ifndef AFSK_BITS_SPB
#define AFSK_BITS_SPB (AFSK_BITS_FS_HZ / AFSK_BITS_BAUD)
#endif

/* ~½ bit delay @ 26400/1200 (SPB=22 → 11). */
#ifndef AFSK_BITS_DELAY_N
#define AFSK_BITS_DELAY_N 11u
#endif

#ifndef AFSK_BITS_SOFT_N
#define AFSK_BITS_SOFT_N 11u
#endif

#ifndef AFSK_BITS_NBITS
#define AFSK_BITS_NBITS 8192u
#endif

#ifndef AFSK_BITS_NOISE_HZ
#define AFSK_BITS_NOISE_HZ 400.0f
#endif

typedef enum {
  AFSK_BITS_GATE_BURST = 0,
  AFSK_BITS_GATE_ALL = 1
} afsk_bits_gate_t;

typedef enum {
  AFSK_BITS_SYNC_IAD = 0,
  AFSK_BITS_SYNC_PLL = 1
} afsk_bits_sync_t;

typedef enum {
  AFSK_BITS_DISCR_HARD = 0,  /* Goertzel Pm>=Ps (BITS2) */
  AFSK_BITS_DISCR_SOFT = 1,  /* Goertzel full+mid (BITS3) */
  AFSK_BITS_DISCR_DELAY = 2, /* delay discriminator (D65 primary) */
  AFSK_BITS_DISCR_CORR = 3   /* compact I/Q correlator 1200/2200 (D65 alt) */
} afsk_bits_discr_t;

typedef struct {
  uint32_t soft_n;
  uint32_t weak_n;
  uint32_t mid_n; /* SOFT mid-override, or DELAY polarity flips logged as 0 */
  float soft_abs_sum;
  float snr_sum; /* Goertzel SNR; DELAY uses |soft| proxy in snr_sum */
} afsk_bits_soft_stats_t;

void afsk_bits_init(void);
void afsk_bits_reset(void);

void afsk_bits_set_sync(afsk_bits_sync_t sync);
afsk_bits_sync_t afsk_bits_sync(void);

void afsk_bits_set_discr(afsk_bits_discr_t discr);
afsk_bits_discr_t afsk_bits_discr(void);

/* D74: PLL period nudge enable (default on). A/B for weak air AF. */
void afsk_bits_set_pll_nudge(bool enable);
bool afsk_bits_pll_nudge(void);

/* D74: CORR per-tone peak AGC (twist). Default off until measured. */
void afsk_bits_set_corr_agc(bool enable);
bool afsk_bits_corr_agc(void);

/*
 * D74: when live, only emit hard bits while capture_ok (tone in_burst).
 * Cuts open-squelch hiss into HDLC. Default false (legacy LIVE1 always-on).
 */
void afsk_bits_set_live_burst_gate(bool enable);
bool afsk_bits_live_burst_gate(void);

/* DELAY path: +1 or -1 soft polarity (A/B if mark/space inverted). */
void afsk_bits_set_delay_polarity(int pol);
int afsk_bits_delay_polarity(void);
/* Runtime delay taps (2..SPB); default AFSK_BITS_DELAY_N. */
void afsk_bits_set_delay_n(unsigned n);
unsigned afsk_bits_delay_n(void);

void afsk_bits_arm(afsk_bits_gate_t gate);
void afsk_bits_disarm(void);
bool afsk_bits_armed(void);
afsk_bits_gate_t afsk_bits_gate(void);

/* LIVE1: continuous demod without dump ARM (corpus-equivalent stream). */
void afsk_bits_set_live(bool enable);
bool afsk_bits_live(void);

typedef void (*afsk_bits_sink_fn)(unsigned hard_bit, void *user);
void afsk_bits_set_sink(afsk_bits_sink_fn fn, void *user);

void afsk_bits_on_burst_enter(void);

void afsk_bits_feed_sample(float x_ac, bool capture_ok);
void afsk_bits_feed_u12_block(const uint16_t *blk, unsigned n, bool capture_ok);

uint32_t afsk_bits_n(void);
float afsk_bits_last_soft(void);
uint8_t afsk_bits_last_hard(void);
float afsk_bits_last_snr(void);
uint32_t afsk_bits_pll_nudge_n(void);
float afsk_bits_spb_est(void);

void afsk_bits_soft_stats(afsk_bits_soft_stats_t *out);
float afsk_bits_mean_abs_soft(void);
float afsk_bits_weak_frac(void);
float afsk_bits_mean_snr(void);

void afsk_bits_request_dump(void);
bool afsk_bits_dump_pending(void);
void afsk_bits_dump_now(void);

void afsk_bits_get(const uint8_t **packed, uint32_t *nbits);

#ifdef __cplusplus
}
#endif

#endif
