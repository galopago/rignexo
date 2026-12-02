/*
 * OpenTNC BIQUAD_FILTER_DEMODULATOR (float) — GPL-3.0.
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright (c) 2023-2024, David C. Platt — adapted (demod-4 only).
 */

#include "otnc_demod.h"

#include "biquad.h"
#include "otnc_hdlc.h"

#include <math.h>
#include <stdint.h>

#ifndef TIME_CRITICAL
#define TIME_CRITICAL(x) x
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

#define INT32_TO_SCALED(i) ((i) << 8)
#define SCALED_TO_INT32(s) ((s) / 256)
#define IIR_FILTER(current, new, damping) \
  (((current) * ((damping) - 1) + (new)) / (damping))

typedef int32_t demod_fraction;

static biquad_f initial_bandpass_flat;
static biquad_f lowtone_bandpass_flat;
static biquad_f hightone_bandpass_flat;
static biquad_f discriminator_lowpass_flat;

static biquad_f initial_bandpass_highboost;
static biquad_f lowtone_bandpass_highboost;
static biquad_f hightone_bandpass_highboost;
static biquad_f discriminator_lowpass_highboost;

static biquad_f initial_bandpass_highcut;
static biquad_f lowtone_bandpass_highcut;
static biquad_f hightone_bandpass_highcut;
static biquad_f discriminator_lowpass_highcut;

static demod_fraction s_mean;

void otnc_demod_init(void) {
  otnc_hdlc_init(&otnc_hdlc_flat, "flat");
  otnc_hdlc_init(&otnc_hdlc_highboost, "highboost");
  otnc_hdlc_init(&otnc_hdlc_highcut, "highcut");

  compute_bandpass_biquad_f(&initial_bandpass_flat, 9600.0f, 1700.0f, 0.7f);
  compute_bandpass_biquad_f(&lowtone_bandpass_flat, 9600.0f, 1200.0f, 1.7f);
  compute_bandpass_biquad_f(&hightone_bandpass_flat, 9600.0f, 2200.0f, 1.7f);
  compute_lowpass_biquad_f(&discriminator_lowpass_flat, 9600.0f, 1700.0f, 0.7f);
  reset_biquad_f(&initial_bandpass_flat, 0.0f);
  reset_biquad_f(&lowtone_bandpass_flat, 0.0f);
  reset_biquad_f(&hightone_bandpass_flat, 0.0f);
  reset_biquad_f(&discriminator_lowpass_flat, 0.0f);

  compute_bandpass_biquad_f(&initial_bandpass_highboost, 9600.0f, 3900.0f, 0.6f);
  compute_bandpass_biquad_f(&lowtone_bandpass_highboost, 9600.0f, 1200.0f, 1.7f);
  compute_bandpass_biquad_f(&hightone_bandpass_highboost, 9600.0f, 2200.0f, 1.7f);
  compute_lowpass_biquad_f(&discriminator_lowpass_highboost, 9600.0f, 1700.0f,
                           0.7f);
  reset_biquad_f(&initial_bandpass_highboost, 0.0f);
  reset_biquad_f(&lowtone_bandpass_highboost, 0.0f);
  reset_biquad_f(&hightone_bandpass_highboost, 0.0f);
  reset_biquad_f(&discriminator_lowpass_highboost, 0.0f);

  compute_bandpass_biquad_f(&initial_bandpass_highcut, 9600.0f, 1000.0f, 0.6f);
  compute_bandpass_biquad_f(&lowtone_bandpass_highcut, 9600.0f, 1200.0f, 1.7f);
  compute_bandpass_biquad_f(&hightone_bandpass_highcut, 9600.0f, 2200.0f, 1.7f);
  compute_lowpass_biquad_f(&discriminator_lowpass_highcut, 9600.0f, 1700.0f,
                           0.7f);
  reset_biquad_f(&initial_bandpass_highcut, 0.0f);
  reset_biquad_f(&lowtone_bandpass_highcut, 0.0f);
  reset_biquad_f(&hightone_bandpass_highcut, 0.0f);
  reset_biquad_f(&discriminator_lowpass_highcut, 0.0f);

  s_mean = INT32_TO_SCALED(0x100);
}

void otnc_demod_reset(void) {
  otnc_hdlc_init(&otnc_hdlc_flat, "flat");
  otnc_hdlc_init(&otnc_hdlc_highboost, "highboost");
  otnc_hdlc_init(&otnc_hdlc_highcut, "highcut");
  reset_biquad_f(&initial_bandpass_flat, 0.0f);
  reset_biquad_f(&lowtone_bandpass_flat, 0.0f);
  reset_biquad_f(&hightone_bandpass_flat, 0.0f);
  reset_biquad_f(&discriminator_lowpass_flat, 0.0f);
  reset_biquad_f(&initial_bandpass_highboost, 0.0f);
  reset_biquad_f(&lowtone_bandpass_highboost, 0.0f);
  reset_biquad_f(&hightone_bandpass_highboost, 0.0f);
  reset_biquad_f(&discriminator_lowpass_highboost, 0.0f);
  reset_biquad_f(&initial_bandpass_highcut, 0.0f);
  reset_biquad_f(&lowtone_bandpass_highcut, 0.0f);
  reset_biquad_f(&hightone_bandpass_highcut, 0.0f);
  reset_biquad_f(&discriminator_lowpass_highcut, 0.0f);
  s_mean = INT32_TO_SCALED(0x100);
}

void TIME_CRITICAL(otnc_demodulate)(otnc_input_sample_t *samples,
                                    uint32_t sample_count) {
  float peak_float = 0.0f;

  while (sample_count > 0u) {
    int32_t nativeSigned = *samples;
    s_mean = IIR_FILTER(s_mean, INT32_TO_SCALED(nativeSigned), 256);
    nativeSigned -= SCALED_TO_INT32(s_mean);
    samples++;
    sample_count--;

    {
      float nativeFloat = (float)nativeSigned;
      float bandpassed, lowTone, highTone, discrim, lpf;
      bool bit;

      bandpassed = iterate_biquad_f(&initial_bandpass_flat, nativeFloat);
      peak_float = MAX(peak_float, fabsf(nativeFloat));
      lowTone = iterate_biquad_f(&lowtone_bandpass_flat, bandpassed);
      highTone = iterate_biquad_f(&hightone_bandpass_flat, bandpassed);
      discrim = fabsf(lowTone) - fabsf(highTone);
      lpf = iterate_biquad_f(&discriminator_lowpass_flat, discrim);
      bit = lpf > 0.0f;
      (void)otnc_consume_subbit(&otnc_hdlc_flat, bit ? 1u : 0u);

      bandpassed = iterate_biquad_f(&initial_bandpass_highboost, nativeFloat);
      lowTone = iterate_biquad_f(&lowtone_bandpass_highboost, bandpassed);
      highTone = iterate_biquad_f(&hightone_bandpass_highboost, bandpassed);
      discrim = lowTone * lowTone - highTone * highTone;
      lpf = iterate_biquad_f(&discriminator_lowpass_highboost, discrim);
      bit = lpf > 0.0f;
      (void)otnc_consume_subbit(&otnc_hdlc_highboost, bit ? 1u : 0u);

      bandpassed = iterate_biquad_f(&initial_bandpass_highcut, nativeFloat);
      lowTone = iterate_biquad_f(&lowtone_bandpass_highcut, bandpassed);
      highTone = iterate_biquad_f(&hightone_bandpass_highcut, bandpassed);
      discrim = lowTone * lowTone - highTone * highTone;
      lpf = iterate_biquad_f(&discriminator_lowpass_highcut, discrim);
      bit = lpf > 0.0f;
      (void)otnc_consume_subbit(&otnc_hdlc_highcut, bit ? 1u : 0u);
    }
  }

  {
    fp32_t peak = float_to_fp32(peak_float);
    otnc_hdlc_set_amplitude(&otnc_hdlc_flat, peak);
    otnc_hdlc_set_amplitude(&otnc_hdlc_highboost, peak);
    otnc_hdlc_set_amplitude(&otnc_hdlc_highcut, peak);
  }
}
