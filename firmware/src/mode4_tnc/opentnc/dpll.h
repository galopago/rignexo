/*
  Digital phase-locked loop implementation
*/

#ifndef _H_DPLL
#define _H_DPLL

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "biquad.h"
#include "fp32.h"

// VCO phase variables are represented in terms of fractional full
// cycles, in signed-integer form, scaled by 2^31, and are always
// positive.  This representation is equivalent to using an ft32_t
// with values scaled up by 2^15, so it's compatible with the
// fp32_t-based biquad and other filter classes as long as you're
// careful to avoid overflows.

typedef int32_t vco_phase_t;

static inline vco_phase_t float_phase_to_vco_phase(float angle) {
  return 0x7FFFFFFF & ((vco_phase_t)(angle * 0x80000000UL));
}

typedef struct dpll_config {
  int32_t sample_frequency;
  int32_t lower_frequency;
  int32_t upper_frequency;
  int32_t lpf_pole_frequency;
  int32_t aft_update_frequency;
  int32_t aft_lpf_pole_frequency;
  int32_t hysteresis;
} dpll_config;

typedef struct dpll {
  vco_phase_t current_phase_angle;
  vco_phase_t vco;
  vco_phase_t vco_center;
  vco_phase_t vco_aft;
  vco_phase_t vco_min;
  vco_phase_t vco_max;
  vco_phase_t hysteresis;
  int32_t aft_downsampling_rate;
  int32_t aft_downsampling_count;
  bool aft_enabled;
  bool high;
  bool aft_high;
  uint8_t discrim_avg;
  biquad_f lpf;
  biquad_f aft_lpf;
  biquad_f discrim_lpf;
} dpll;

// Initialize per configuration
void dpll_init(dpll* loop, const dpll_config* config);

// Step the PLL phase angle forward by one step, and then
// run the phase detection between the oscillator and the input
// signal and adjust the VCO accordingly.
void step_dpll(dpll* loop, int32_t input);

// Step the PLL angle forward by one step, without doing any
// phase detection and adjustment.  This is to be used when
// phase-locking to a signal is not desired, or when we
// happen to be using a DPLL as a convenient single-
// frequency oscillator, just because.
static inline void advance_dpll(dpll* loop) {
  loop->current_phase_angle =
      0x7FFFFFFF & (loop->current_phase_angle + loop->vco);
}

// Set the VCO manually and then advance one step.  This can
// be used to have one oscillator locked to a harmonic or
// subharmonic of another.
static inline void set_and_advance_dpll(dpll* loop, vco_phase_t vco) {
  loop->vco = vco;
  loop->current_phase_angle =
      0x7FFFFFFF & (loop->current_phase_angle + loop->vco);
}

static inline vco_phase_t dpll_vco(dpll* loop) { return loop->vco; }

static inline bool dpll_high(dpll* loop) { return loop->high; }

static inline bool dpll_aft_high(dpll* loop) { return loop->aft_high; }

static inline uint8_t dpll_discrim_avg(dpll* loop) { return loop->discrim_avg; }

static inline vco_phase_t dpll_phase_angle(dpll* loop) {
  return loop->current_phase_angle;
}

#endif
