/*
 * Copyright (c) 2023-2024, David C. Platt
 *
 * SPDX-License-Identifier: GPL-3.0-only
 */

#ifndef _H_BIQUAD
#define _H_BIQUAD

#include <stdint.h>

#include "fp32.h"

typedef struct biquad_f {
  float a1, a2, b0, b1, b2;
  float normalization_gain;
  float x1, x2, y1, y2;
  fp32_t a1_fp, a2_fp, b0_fp, b1_fp, b2_fp;
  fp32_t normalization_gain_fp, residue_fp;
  fp32_t x1_fp, x2_fp, y1_fp, y2_fp;
} biquad_f;

void dump_biquad(biquad_f* bq);

void compute_bandpass_biquad_f(biquad_f* bq, float Fs, float F0, float Q);

void compute_lowpass_biquad_f(biquad_f* bq, float Fs, float F0, float Q);

void compute_lowpass_firstorder_f(biquad_f* bq, float Fs, float F0);

void compute_highpass_firstorder_f(biquad_f* bq, float Fs, float F0);

void reset_biquad_f(biquad_f* bq, float init_constant);

float iterate_biquad_f(biquad_f* bq, float x);

fp32_t iterate_biquad_fp(biquad_f* bq, fp32_t x);

float iterate_firstorder_f(biquad_f* bq, float x);

fp32_t iterate_firstorder_fp(biquad_f* bq, fp32_t x);

// iterate_firstorder_fp_fract() is a faster version of
// iterate_firstorder_fp().  It can only be used when
// all of the values involved (the incoming "x" value, and
// all of the "a" and "b" coefficients) have an absolute
// value of less than 1, and thus have all of their significant
// bits in the low 16 bits of the word.  This limitation allows
// the iterator to require only 32 bits as the result of each
// multiplication, saving quite a bit of time on Cortex M0+ which
// has to perform 32x32->64 multiplies by parts.
fp32_t iterate_firstorder_fp_fract(biquad_f* bq, fp32_t x);

#define BOXCAR_ENTRIES 32

typedef struct boxcar_f {
  int entries;
  float running_sum;
  int index;
  float history[BOXCAR_ENTRIES];
} boxcar_f;

typedef struct boxcar_fp {
  int entries;
  fp32_t running_sum;
  int index;
  fp32_t history[BOXCAR_ENTRIES];
} boxcar_fp;

void init_boxcar_f(boxcar_f* filter, int entries);
void init_boxcar_fp(boxcar_fp* filter, int entries);

// The iterate functions return the running sum.  Use this
// return value if you care only about relative filtered
// values for one or more boxcars with the same entry count,
// and don't care about the scale factor.
float iterate_boxcar_f(boxcar_f* filter, float input);
fp32_t iterate_boxcar_fp(boxcar_fp* filter, fp32_t input);

// The result functions divide the running sum by the number
// of entries in the boxcar.  Use these if need a return result
// which is on the same scale as the inputs.
float result_boxcar_f(boxcar_f* filter);
fp32_t result_boxcar_fp(boxcar_fp* filter);

// Automatic Gain Control
struct AGC {
  fp32_t clip_at;
  fp32_t target;
  fp32_t gain;
  fp32_t gain_step;
  fp32_t gain_backoff;
  fp32_t gain_limit;
};

fp32_t iterate_agc(struct AGC* agc, fp32_t value);

#endif
