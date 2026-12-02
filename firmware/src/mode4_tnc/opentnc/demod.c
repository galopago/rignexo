/*
 * Copyright (c) 2023-2024, David C. Platt
 *
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include <assert.h>
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/param.h>
#include <tgmath.h>

#if defined(CONFIG_SOC_POSIX)
#include <fcntl.h>
#include <unistd.h>
#endif

#include <zephyr/logging/log.h>

#include "biquad.h"
#include "board.h"
#include "console.h"
#include "demod.h"
#include "dpll.h"
#include "globals.h"
#include "hdlc.h"
#include "leds.h"
#include "peak.h"

LOG_MODULE_REGISTER(demod, LOG_LEVEL_INF);

#define sampleRate 9600
#define baudRate 1200
#define nPerBin (sampleRate / baudRate)
#define RAWBUF 512
#define pi 3.14159265
#define SINEBITS 12

#if defined(CONFIG_SOC_POSIX)
int bq = -1;
#endif

/*
  Data types used by the Goertzel demodulator.
*/

/*
  Coefficient variables use a 32-bit signed integer; the
  high order bit is the sign, next bit is the integer part,
  and the remaining 30 bits are the fractional part.
*/

typedef int32_t coefficient;

/*
  I/Q demodulator, using multiplication of samples using a carrier.
  Uses two essentially-identical multiply-and-accumulate banks
  in quadrature.
*/

typedef struct phasebank {
  int windowSize;              /* number of sample values in product array */
  int step;                    /* counter, 0 mod windowSize */
  int phaseIndex;              /* phase-step index in table */
  int phaseStepIndex;          /* phase-step increment in table */
  int32_t productsFP[nPerBin]; /* fixed-point product array */
  int32_t runningSumFP;        /* optimized summation of fixed-point products */
} phasebank;

typedef struct iqdemod {
  float peak;
  phasebank i;
  phasebank q;
} iqdemod;

#define SINETABLESIZE 256

int bitNumber;
int subPhase;
int outputBit, previousBit;
int i;
bool prior_positive;
uint8_t crossings;

/*
  Biquad filters and peak detectors for the filter-and-peak
  detector.  This all assumes 9600 samples/second.

  There are three complete sets - one for the demodulator tuned for
  discriminator output (no deemphasis), one for the demodulator tuned
  for speaker audio (deemphasis has been applied, and must be reversed
  by the initial bandpass filter), and one tuned for over-emphasized
  signals (preemphasized by the sender, and received without
  deemphasis).
*/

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

static biquad_f initial_bandpass_dpll_1200;
static biquad_f initial_bandpass_dpll_300;
static biquad_f v26_initial_highpass;
static biquad_f v26_jitter;

static boxcar_fp v26_real_boxcar, v26_imag_boxcar;

struct demodulator_state demodulator_state;

static dpll dpll_1200;
static dpll dpll_300;
static dpll dpll_v26_carrier;

void InitDemodulator(void) {
  InitHDLC(&hdlc_context_flat, "flat", RADIO_BAUD_1200);
  InitHDLC(&hdlc_context_highboost, "highboost", RADIO_BAUD_1200);
  InitHDLC(&hdlc_context_highcut, "highcut", RADIO_BAUD_1200);
  InitHDLC(&hdlc_context_g3ruh, "highcut", RADIO_BAUD_9600);
  InitHDLC(&hdlc_context_dpll_1200, "dpll_1200", RADIO_BAUD_1200);
  InitHDLC(&hdlc_context_dpll_300, "dpll_300", RADIO_BAUD_300);
  InitHDLC(&hdlc_context_dpll_300_aft, "dpll_300_aft", RADIO_BAUD_300);
  HDLC_JitterTolerant(&hdlc_context_dpll_1200, true);
  InitHDLC(&hdlc_context_g3ruh, "g3ruh", RADIO_BAUD_9600);
  InitHDLC(&hdlc_context_v26, "v26", RADIO_BAUD_V26B);
  // For discriminator input
  compute_bandpass_biquad_f(&initial_bandpass_flat, 9600.0, 1700.0, 0.7);
  compute_bandpass_biquad_f(&lowtone_bandpass_flat, 9600.0, 1200.0, 1.7);
  compute_bandpass_biquad_f(&hightone_bandpass_flat, 9600.0, 2200.0, 1.7);
  compute_lowpass_biquad_f(&discriminator_lowpass_flat, 9600.0, 1700.0, 0.7);
  reset_biquad_f(&initial_bandpass_flat, 0.0f);
  reset_biquad_f(&lowtone_bandpass_flat, 0.0f);
  reset_biquad_f(&hightone_bandpass_flat, 0.0f);
  reset_biquad_f(&discriminator_lowpass_flat, 0.0f);
  // For de-emphasized input
  compute_bandpass_biquad_f(&initial_bandpass_highboost, 9600.0, 3900.0, 0.6);
  compute_bandpass_biquad_f(&lowtone_bandpass_highboost, 9600.0, 1200.0, 1.7);
  compute_bandpass_biquad_f(&hightone_bandpass_highboost, 9600.0, 2200.0, 1.7);
  compute_lowpass_biquad_f(&discriminator_lowpass_highboost, 9600.0, 1700.0,
                           0.7);
  reset_biquad_f(&initial_bandpass_highboost, 0.0f);
  reset_biquad_f(&lowtone_bandpass_highboost, 0.0f);
  reset_biquad_f(&hightone_bandpass_highboost, 0.0f);
  reset_biquad_f(&discriminator_lowpass_highboost, 0.0f);
  // For over-emphasized signals
  compute_bandpass_biquad_f(&initial_bandpass_highcut, 9600.0, 1000.0, 0.6);
  compute_bandpass_biquad_f(&lowtone_bandpass_highcut, 9600.0, 1200.0, 1.7);
  compute_bandpass_biquad_f(&hightone_bandpass_highcut, 9600.0, 2200.0, 1.7);
  compute_lowpass_biquad_f(&discriminator_lowpass_highcut, 9600.0, 1700.0, 0.7);
  reset_biquad_f(&initial_bandpass_highcut, 0.0f);
  reset_biquad_f(&lowtone_bandpass_highcut, 0.0f);
  reset_biquad_f(&hightone_bandpass_highcut, 0.0f);
  reset_biquad_f(&discriminator_lowpass_highcut, 0.0f);
  // For the 1200-baud DPLL
  compute_bandpass_biquad_f(&initial_bandpass_dpll_1200, 38400.0, 1700.0, 0.8);
  reset_biquad_f(&initial_bandpass_dpll_1200, 0.0f);
  // For the 300-baud DPLL
  compute_bandpass_biquad_f(&initial_bandpass_dpll_300, 38400.0, 1700.0, 0.8);
  reset_biquad_f(&initial_bandpass_dpll_300, 0.0f);
  // DPLL demodulator for 1200 baud.  Values chosen via a fairly exhaustive
  // search for optimum packet recovery.
  const struct dpll_config config_1200 = {.sample_frequency = 38400,
                                          .lower_frequency = 975,
                                          .upper_frequency = 2425,
                                          .lpf_pole_frequency = 900,
                                          .hysteresis = 150};
  dpll_init(&dpll_1200, &config_1200);
  LOG_DBG("1200-baud vco center 0x%08X min 0x%08X max 0x%08X LPF %d",
          dpll_1200.vco_center, dpll_1200.vco_min, dpll_1200.vco_max,
          config_1200.lpf_pole_frequency);
  // DPLL demodulator for 300 baud.  For clean signals there appears to be a
  // wide range of parameters which work... aiming for a reasonable set here.
  // Need to re-test with a signal to which noise and distortion have been
  // artificially added.  Automatic fine tuning is enabled.
  const struct dpll_config config_300 = {.sample_frequency = 38400,
                                         .lower_frequency = 1550,
                                         .upper_frequency = 1850,
                                         .lpf_pole_frequency = 300,
                                         .aft_update_frequency = 2400,
                                         .aft_lpf_pole_frequency = 1,
                                         .hysteresis = 20};
  dpll_init(&dpll_300, &config_300);
  LOG_DBG("300-baud vco center 0x%08X min 0x%08X max 0x%08X LPF %d",
          dpll_300.vco_center, dpll_300.vco_min, dpll_300.vco_max,
          config_300.lpf_pole_frequency);

  // For V.26 phase-shift demodulation
  compute_highpass_firstorder_f(&v26_initial_highpass, (float)V26_SAMPLE_RATE,
                                (float)V26_HIGHPASS);
  LOG_INF("V.26 high-pass at %d Hz, %d samples/second", V26_HIGHPASS,
          V26_SAMPLE_RATE);

  // Configure the V.26 carrier oscillator (we don't actually use the PLL
  // functionality)
  struct dpll_config config_v26 = {.sample_frequency = V26_SAMPLE_RATE,
                                   .lower_frequency = V26_CARRIER,
                                   .upper_frequency = V26_CARRIER};

  dpll_init(&dpll_v26_carrier, &config_v26);
}

void ReInitDemodulator(void) {
  InitHDLC(&hdlc_context_flat, "flat", RADIO_BAUD_1200);
  InitHDLC(&hdlc_context_highboost, "highboost", RADIO_BAUD_1200);
  InitHDLC(&hdlc_context_highcut, "highcut", RADIO_BAUD_1200);
  InitHDLC(&hdlc_context_g3ruh, "highcut", RADIO_BAUD_9600);
  InitHDLC(&hdlc_context_dpll_1200, "dpll_1200", RADIO_BAUD_1200);
  InitHDLC(&hdlc_context_dpll_300, "dpll_300", RADIO_BAUD_300);
  InitHDLC(&hdlc_context_dpll_300_aft, "dpll_300_aft", RADIO_BAUD_300);
  HDLC_JitterTolerant(&hdlc_context_dpll_1200, true);
  InitHDLC(&hdlc_context_g3ruh, "g3ruh", RADIO_BAUD_9600);
  InitHDLC(&hdlc_context_v26, "v26", RADIO_BAUD_V26B);
  // Clear the state to safe values, preserving a few values from one
  // demodulator run to the next
  demod_fraction mean = demodulator_state.mean;
  demod_fraction zero_crossing_rate = demodulator_state.zero_crossing_rate;
  memset(&demodulator_state, 0, sizeof(demodulator_state));
  demodulator_state.mean = mean;
  demodulator_state.zero_crossing_rate = zero_crossing_rate;
  // Do the board-specific demodulator setup: choose the sample
  // rate and configure the ADC hardware accordingly.
  board_configure_demodulator(&demodulator_state);
  // Set up G3RUH demodulation based on the chosen sample rate.
  demodulator_state.samples_per_baud =
      demodulator_state.adjusted_samples_per_baud =
          INT32_TO_SCALED(demodulator_state.samples_per_second) / 9600;
  // For now, just decide to do 7 zero-crossing scans per baud.  Since
  // the demodulator will use linear interpolation to try to figure
  // out the actual time of zero crossing, and since the curve should
  // be close-to-linear when it crosses the axis, there's not a huge
  // amount to be gained by doing a lot of shorter "looks".  Maybe
  // make this KConfig-urable later.
  demodulator_state.samples_per_zero_crossing_check =
      demodulator_state.samples_per_baud / 7;
  // There's a fair amount of jitter present in the zero-crossing times
  // for a G3RUH signal sent using a sinc() pulse prototype, due to the
  // significant amount of interference between the shoulders of the
  // individual pulses.  Measurements show an average jitter of
  // as high as 4.86 samples, which is just under 1/10 baud.  For now,
  // gonna say that an average jitter of more than 1/5 of the baud time
  // is Bad.
  demodulator_state.zero_crossing_jitter_limit =
      demodulator_state.samples_per_baud / 5;
  // The system should converge to approximately 0.5 zero crossings per
  // baud when sent a properly-scrambled signal.  We set some upper and
  // lower limits to the average rate which we consider reasonable for
  // a "locked" condition.  Too high (much above 1) probably means we're
  // receiving noise.  Too low probably means that we're receiving
  // silence.  The rates are scaled by 100 (i.e. as a percentage)
  // in order to avoid IIR filter truncation.
  demodulator_state.lower_zero_crossing_rate = INT32_TO_SCALED(20);
  demodulator_state.upper_zero_crossing_rate = INT32_TO_SCALED(120);
  // Drift the PLL by 1/5 sample time each time we correct.  This
  // should allow our 50-state DPLL to work about the same as
  // the 256-state G3RUH design - a maximum capture range of
  // 0.4%, 4 parts per thousand, 4000 parts per million - well
  // in excess of the worst-case expected error of the crystals
  // at both ends of the connection.
  demodulator_state.zero_crossing_shift_rate = INT32_TO_SCALED(1) / 5;
  // Initialize the "next time" values to something reasonable...
  // pretend that we started up just at a good zero crossing.
  // It's a lie, but keeps us out of trouble.
  demodulator_state.previous_look_time = -1;
  demodulator_state.next_look_time =
      demodulator_state.samples_per_zero_crossing_check;
  demodulator_state.next_sample_time = demodulator_state.samples_per_baud / 2;
  demodulator_state.next_zero_crossing_expected =
      demodulator_state.samples_per_baud;
  // Set the fast-lock period to allow a fast-lock attempt every
  // 10 baud.
  demodulator_state.fast_lock_period = 10;
  // V.26 PSK setup
  static const int32_t sampling_rate = V26_SAMPLE_RATE;
  float samples_per_subbit =
      ((float)demodulator_state.samples_per_second) / sampling_rate;
  LOG_DBG("V.26 - sample rate %d, ADC sample/second %d", sampling_rate,
          demodulator_state.samples_per_second);
  demodulator_state.v26.offset_increment = FLOAT_TO_SCALED(samples_per_subbit);
  // Set up the V.26 low-pass filters
  init_boxcar_fp(&v26_real_boxcar, V26_SAMPLES_PER_CARRIER);
  init_boxcar_fp(&v26_imag_boxcar, V26_SAMPLES_PER_CARRIER);
  compute_lowpass_firstorder_f(&v26_jitter, V26_SAMPLE_RATE, 100.0f);
  // The V.26 HDLC context needs a higher lock threshold to resist
  // false alerts in the presence of open-squelch white noise.
  HDLCSetLockThreshold(&hdlc_context_v26, V26_LOCK_THRESHOLD);
  LOG_DBG("V.26 offset increment is scaled 0x%x",
          demodulator_state.v26.offset_increment);
  LOG_DBG("Boxcar has %d samples", V26_SAMPLES_PER_CARRIER);
}

static bool force_log = false;

enum carrier_led TIME_CRITICAL(G3RUH_Demodulate)(
    struct demodulator_state* state, input_sample* samples,
    uint32_t sample_count, struct hdlc_rcv* hdlc_context, input_sample* peak) {
  demod_fraction time_limit = INT32_TO_SCALED(sample_count);
  // Assumption - all of the demod_fraction values in the state are, at this
  // point, relative to zero-being-the-beginning-of-this-buffer - they have
  // already been adjusted (we do that at the end of this routine).
  static const demod_fraction one_sample_time = INT32_TO_SCALED(1);
  bool log_this = false;
  bool low_amplitude = true;

  static const fp32_t min_g3ruh_amplitude = 1 << 12;

  if (force_log) {
    log_this = true;
    force_log = false;
  }
  if (log_this) {
    hexdump(samples, "Start of sample buffer", 256);
  }
  int loops = 250;
  if (state->next_look_time < 0 || state->next_sample_time < 0 ||
      state->previous_look_time >= 0) {
    LOG_ERR("Time botch?");
    LOG_ERR(" next look %d next_sample %d previous_look %d",
            state->next_look_time, state->next_sample_time,
            state->previous_look_time);
  }
  if (state->mean < 0 && state->mean > INT32_TO_SCALED(1 << 11)) {
    LOG_ERR("Mean botch: 0x%x", state->mean);
  }
  while (true) {
    if (--loops == 0) {
      log_this = false;
    }
    if (state->next_look_time <= state->next_sample_time &&
        state->next_look_time < time_limit) {
      // We're going to look for a zero-crossing between these two
      // times.  We first check to see if the "next expected zero
      // crossing" is more than a half-baud in the past - if so,
      // there wasn't one, so move our expectation time forwards by
      // one full baud.
      if (state->next_look_time - state->next_zero_crossing_expected >=
          state->samples_per_baud / 2) {
        state->next_zero_crossing_expected += state->samples_per_baud;
        state->zero_crossings_missed++;
        if (log_this) {
          LOG_INF("ZCEA: %d", state->next_zero_crossing_expected);
        }
      }
      // FIXME - use a board-specific lookup to grab the sample.  The RP2040
      // ADC can throw bad samples (flagged as such) due to metastability,
      // and we may need to look one or more samples on either side to find
      // a valid one.  Write a board wrapper to do this.
      if (state->next_look_time < 0) {
        LOG_ERR("next_look_time < 0");
      }
      input_sample this_sample =
          samples[SCALED_TO_INT32(state->next_look_time)];
      int32_t bad_sample = this_sample & tnc_state.board_bad_ADC_sample_flag;
      if (this_sample > 0x3FFF) {
        LOG_ERR("Got sample 0x%x", this_sample);
      }
      if (bad_sample) {
        LOG_ERR("Bad ADC sample!");
      }
      if (log_this) {
        LOG_DBG("ZCSA: %d at %d, mean %d", this_sample, state->next_look_time,
                SCALED_TO_INT32(state->mean));
      }
      state->mean = IIR_FILTER(state->mean, INT32_TO_SCALED(this_sample), 256);
      int32_t int_mean = SCALED_TO_INT32(state->mean);
      *peak = MAX(*peak, abs(this_sample - int_mean));
      if (!bad_sample && state->previous_look_value_valid &&
          ((this_sample > int_mean && state->previous_look_value < int_mean) ||
           (this_sample < int_mean && state->previous_look_value > int_mean))) {
        // We have a zero crossing, in one direction or the other, between these
        // two time points.  Do some linear interpolation to estimate the point
        // at which it actually crossed zero, without having to do further
        // searches... it should be good enough.
        demod_fraction delta_x =
            state->next_look_time - state->previous_look_time;
        int32_t delta_y = (int32_t)this_sample - state->previous_look_value;
        int32_t rise_y = int_mean - state->previous_look_value;
        demod_fraction since_previous = delta_x * rise_y / delta_y;
        demod_fraction when = state->previous_look_time + since_previous;
        demod_fraction delta_t = when - state->next_zero_crossing_expected;
        if (log_this) {
          LOG_INF("ZC! interpolated at %d expected at %d delta %d", when,
                  state->next_zero_crossing_expected, delta_t);
          LOG_INF("    delta_x %d delta_y %d rise_y %d since_previous %d",
                  delta_x, delta_y, rise_y, since_previous);
        }
        // If we aren't locked, we will periodically auto-lock to the first
        // edge we see,
        char effect;
        if (!state->pll_locked && state->fast_lock_countdown <= 0) {
          LOG_DBG("Fast-lock attempt");
          state->fast_lock_countdown = state->fast_lock_period;
          state->next_zero_crossing_expected = when + state->samples_per_baud;
          state->next_sample_time = when + state->samples_per_baud / 2;
          state->average_jitter = state->average_jitter / 2;
          state->average_mismatch = state->average_mismatch / 2;
          state->average_sampling_value = state->average_sampling_value / 2;
          effect = '!';
        } else {
          // Drift the PLL, depending on whether the crossing came "early"
          // or "late".  We adjust both the expectation of the next zero
          // crossing, and the next sampling time, by the same amount.
          demod_fraction drift_rate;
          drift_rate = state->zero_crossing_shift_rate;
          if (delta_t > 0) {
            state->next_zero_crossing_expected += drift_rate;
            state->next_sample_time += drift_rate;
            effect = '+';
          } else {
            state->next_zero_crossing_expected -= drift_rate;
            state->next_sample_time -= drift_rate;
            effect = '-';
          }
        }
        // Divide the time error by the number of zero-crossing periods it
        // covers, which will be one more than the number of crossing we
        // expected to see but did not.
        state->average_mismatch =
            IIR_FILTER(state->average_mismatch,
                       delta_t / (state->zero_crossings_missed + 1), 256);
        demod_fraction old_jitter = state->average_jitter;
        state->average_jitter =
            IIR_FILTER(state->average_jitter, abs(delta_t), 256);
        state->zero_crossings_missed = 0;
        if (log_this) {
          LOG_INF("PLL: adjust %c, next expected at %d", effect,
                  state->next_zero_crossing_expected);
          LOG_INF("Average jitter: old %d, delta-t %d, new %d", old_jitter,
                  delta_t, state->average_jitter);
        }
        // Count the crossings.
        state->zero_crossings++;
        // Track the jitter.
        int32_t jitter = abs(SCALED_TO_INT32(delta_t));
        if (jitter >= JITTER_BUCKETS) {
          jitter = JITTER_BUCKETS - 1;
        }
        state->jitter[jitter]++;
      }
      // Update the state, for the next go-around.
      state->previous_look_value = this_sample;
      state->previous_look_value_valid = !bad_sample;
      state->previous_look_time = state->next_look_time;
      state->next_look_time += state->samples_per_zero_crossing_check;
    } else if (state->next_sample_time <= state->next_look_time &&
               state->next_sample_time < time_limit) {
      // Count down the fast-lock time.
      state->fast_lock_countdown--;
      // Take a sample, adjust the mean, and pass the value along to
      // HDLC.  FIXME - see above.
      input_sample this_sample =
          samples[SCALED_TO_INT32(state->next_sample_time)];
      if (this_sample > 0x3FFF) {
        LOG_ERR("Got sample 0x%x", this_sample);
      }
      if (this_sample & tnc_state.board_bad_ADC_sample_flag) {
        LOG_ERR("Bad sample!");
        // I'm going to assume that all sample buffers contain at least two
        // samples.  Pick one of the two adjacent samples as a backup.
        if (state->next_sample_time >= one_sample_time) {
          this_sample = samples[SCALED_TO_INT32(state->next_sample_time) - 1];
        } else {
          this_sample = samples[SCALED_TO_INT32(state->next_sample_time) + 1];
        }
        if (this_sample & tnc_state.board_bad_ADC_sample_flag) {
          LOG_ERR("Bad neighbor sample!");
          // Ugh.  Fall back and punt - use the sample from the most recent
          // zero-crossing probe.  Unless the waveform is totally botched,
          // it'll be on the same side of zero as the one we wanted to really
          // look at.
          this_sample = state->previous_look_value;
        }
      }
      if (log_this) {
        LOG_INF("SAMPLE: %d at time %d, mean %d, %d crossings", this_sample,
                state->next_sample_time, SCALED_TO_INT32(state->mean),
                state->zero_crossings);
      }
      demod_fraction scaled_sample = INT32_TO_SCALED(this_sample);
      demod_fraction delta = scaled_sample - state->mean;
      bool high = (scaled_sample > state->mean);
      state->mean = IIR_FILTER(state->mean, scaled_sample, 256);
      state->average_amplitude =
          IIR_FILTER(state->average_amplitude, abs(delta), 256);
      // Track the average value of the positive samples, and the variation.
      if (high) {
        state->average_sampling_value =
            IIR_FILTER(state->average_sampling_value, this_sample, 256);
        state->average_sampling_AM =
            IIR_FILTER(state->average_sampling_AM,
                       abs(state->average_sampling_value - this_sample), 256);
      }
      // Unclamp carrier-detect if the sampling amplitude is high enough.
      if (state->average_amplitude > min_g3ruh_amplitude) {
        low_amplitude = false;
      }
      // Bits coming out of this demodulator are descrambled, and then go right
      // to the HDLC NRZI layer, as we've done all of the sub-bit-level work in
      // this routine.  The bits are also tapped off prior to the descrambler
      // and passed along in raw form, as this is what IL2P wants to see.
      bool out =
          1 & (high ^ (state->descrambler >> 11) ^ (state->descrambler >> 16));
      state->descrambler = (state->descrambler << 1) | high;
      state->output_bit_count[out]++;
      HDLC_Set_Jitter(hdlc_context, SCALED_TO_FP32(state->average_jitter));
      HDLC_Set_Amplitude(hdlc_context, int32_to_fp32(state->average_amplitude));
      ConsumeReceiverBit(hdlc_context, out, high);
      // Get set for the next bit-capture.
      state->next_sample_time += state->samples_per_baud;
      // Update the zero-crossing rate and reset the counter
      state->zero_crossing_rate =
          IIR_FILTER(state->zero_crossing_rate,
                     INT32_TO_SCALED(state->zero_crossings * 100), 256);
      if (log_this) {
        LOG_INF("  Zero crossing rate now %d / 256", state->zero_crossing_rate);
      }
      state->zero_crossings = 0;
    } else {
      // Both points of interest are beyond the end of this sample buffer.
      break;
    }
  }
  // Now, adjust all of the times so that they're meaningful the next time
  // around.
  state->previous_look_time -= time_limit;
  state->next_look_time -= time_limit;
  state->next_sample_time -= time_limit;
  state->next_zero_crossing_expected -= time_limit;
  if (state->next_sample_time < 0) {
    LOG_ERR("next_sample_time < 0");
    state->next_sample_time = 0;
  }
  if (state->next_look_time < 0) {
    LOG_ERR("next_look_time < 0");
    state->next_look_time = 0;
  }
  // Adjust the lock state.  We consider ourselves to be unlocked
  // if we're seeing an unreasonable number of zero crossings, or
  // if our average jitter is large, or if the average signal amplitude
  // is too low at the end of the buffer ("dead air").
  state->pll_locked =
      state->zero_crossing_rate < state->upper_zero_crossing_rate &&
      state->zero_crossing_rate > state->lower_zero_crossing_rate &&
      state->average_jitter < state->zero_crossing_jitter_limit &&
      state->fast_lock_countdown < 0;
  // Let the caller know whether we're locked.
  return (!low_amplitude && state->pll_locked) ? CARRIER_HDLC_9600
                                               : CARRIER_OFF;
}

// Helper macros and functions for V.26 demodulation

#define WRAP_BDEGREES(x) ((x) & 0xFF)
#define WRAP_OFFSET(x) ((x) & (SAMPLES_PER_BAUD - 1))
#define OFFSET_DELTA(x, y) WRAP_OFFSET(x - y)

static inline int32_t bdegree_distance(int32_t x, int32_t y) {
  int32_t delta = x - y;
  if (delta >= 128) {
    delta -= 256;
  } else if (delta < -128) {
    delta += 256;
  }
  return delta;
}

static inline int32_t offset_distance(int32_t x, int32_t y) {
  int32_t delta = x - y;
  if (delta >= SAMPLES_PER_BAUD / 2) {
    delta -= SAMPLES_PER_BAUD;
  } else if (delta < -SAMPLES_PER_BAUD / 2) {
    delta += SAMPLES_PER_BAUD;
  }
  return delta;
}

// Compute an arctangent, returning a result in [0,255] binary degrees.
static inline int32_t atan2_bd(int32_t y, int32_t x) {
  static const int32_t map_array[101] = {
      0,  0,  1,  1,  2,  2,  2,  3,  3,  4,  4,  4,  5,  5,  6,  6,  6,
      7,  7,  8,  8,  8,  9,  9,  10, 10, 10, 11, 11, 12, 12, 12, 13, 13,
      13, 14, 14, 14, 15, 15, 16, 16, 16, 17, 17, 17, 18, 18, 18, 19, 19,
      19, 20, 20, 20, 20, 21, 21, 21, 22, 22, 22, 23, 23, 23, 23, 24, 24,
      24, 25, 25, 25, 25, 26, 26, 26, 26, 27, 27, 27, 27, 28, 28, 28, 28,
      29, 29, 29, 29, 30, 30, 30, 30, 31, 31, 31, 31, 31, 31, 31, 31};

  int32_t quadrant = 0;

  // If in the bottom half it's 128-255
  if (y < 0) {
    y = -y;
    quadrant ^= 0xFF;
  }

  // If on the left, it's 64-127
  if (x < 0) {
    x = -x;
    quadrant ^= 0x7F;
  }

  // It's now in the upper right quarter.  If in the top octant of that quarter,
  // fold it down.
  if (y > x) {
    int32_t t = x;
    x = y;
    y = t;
    quadrant ^= 0x3F;
  }

  // Y is now <= X.  Map Y/X onto [0,100], and use this as an index into
  // a 101-entry array which linearizes the arctan function - the resulting
  // values should be in [0,31].  If X and Y are both zero, return a
  // degenerate index of 0.
  int32_t index = 0;

  if (x != 0) {
    index = (y * 100 + x / 2) / x;
  }

  int32_t arctanval = map_array[index];

  // Compensate for the folding we did
  arctanval ^= quadrant;

  return arctanval;
}

enum carrier_led TIME_CRITICAL(V26_Demodulate)(struct demodulator_state* state,
                                               input_sample* samples,
                                               uint32_t sample_count,
                                               struct hdlc_rcv* hdlc_context,
                                               input_sample* peak) {
  demod_fraction time_limit = INT32_TO_SCALED(sample_count);

  LOG_DBG("V.26: time limit 0x%08X starting sample offset 0x%08X", time_limit,
          state->v26.sample_offset);

  while (state->v26.sample_offset < time_limit) {
    int32_t offset = SCALED_TO_INT32(state->v26.sample_offset);

    input_sample this_sample = samples[offset];
    state->v26.sample_offset += state->v26.offset_increment;

    // Track the mean.
    state->v26.mean = IIR_FILTER(state->v26.mean, this_sample, 256);

    // Center it on the mean (DC restore)
    input_sample leveled_sample = this_sample - state->v26.mean;

    // Maintain the peak value
    *peak = MAX(*peak, abs(leveled_sample));

    // Maybe someday apply high-pass filter to remove hum
    fp32_t fpfilteredsample = leveled_sample;

    // Run the carrier oscillator.
    advance_dpll(&dpll_v26_carrier);

    // Perform coherent demodulation.  First, look up the in-phase and
    // quadrature values of the reconstructed carrier oscillator.  The
    // fractional angle is guaranteed to be positive.
    int32_t fractional_angle = dpll_phase_angle(&dpll_v26_carrier);
    int32_t sine_index = fractional_angle >> (31 - 8);
    assert(sinetable_count == 256);
    int32_t cosine_index = (sine_index + 256 / 4) & 0xFF;
    fp32_t sine_value = sinetable[sine_index] << 4;
    fp32_t cosine_value = sinetable[cosine_index] << 4;

    // Multiply, and low-pass-filter.  We grab the scaled-up filtered results
    // on the fly, rather than scaling back to match the inputs, since we
    // are doing only scale-independent things with the values.  This saves
    // two calls and two (not-super-fast) divides.
    fp32_t real_product =
        fp64_to_fp32(fp32_x_fp32(fpfilteredsample, sine_value));
    fp32_t imag_product =
        fp64_to_fp32(fp32_x_fp32(fpfilteredsample, cosine_value));
    fp32_t real_result = iterate_boxcar_fp(&v26_real_boxcar, real_product);
    fp32_t imag_result = iterate_boxcar_fp(&v26_imag_boxcar, imag_product);

    // Compute the phase angle, relative to the reference carrier.
    int32_t captured_angle = atan2_bd(imag_result, real_result);

    LOG_DBG(
        "Sample 0x%08X FA 0x%08X sin 0x%08X cos 0x%08X rp 0x%08X ip 0x%08X rr "
        "0x%08X ir 0x%08X",
        fpfilteredsample, fractional_angle, sine_value, cosine_value,
        real_product, imag_product, real_result, imag_result);

    // Compute the amount by which the phase angle changed, relative to one
    // symbol time in the past.
    int32_t delta_angle = captured_angle - state->v26.angles[state->v26.subbit];
    state->v26.delta_angle = delta_angle;
    state->v26.delta_angles[state->v26.subbit] = delta_angle;
    state->v26.angles[state->v26.subbit] = captured_angle;

    // Check to see if the phase angle is stable... that is, if it's within a
    // few degrees of the phase angle several samples ago.
    int32_t prior_offset =
        OFFSET_DELTA(state->v26.subbit, V26_STABILITY_LOOKBACK);
    int32_t prior_angle = state->v26.angles[prior_offset];
    int32_t delta_window = bdegree_distance(captured_angle, prior_angle);
    //    if (stability_delta) {
    //      delta_window =
    //      bdegree_distance(state->v26.delta_angles[state->v26.subbit],
    //      state->v26.delta_angles[prior_offset]);
    //    } else {
    //    }
    state->v26.angle_was_stable = state->v26.angle_stable;
    state->v26.angle_stable = abs(delta_window) < V26_STABILITY_BDEGREE_LIMIT;

    // Handle entry into, and exit from a period of phase stability.  We'll want
    // to gradually nudge the samping point into the middle of the phase-stable
    // periods, as this will be the midpoint of each symbol and will give the
    // best fidelity of the actual transmitted signal phase shift.
    if (state->v26.angle_stable) {
      if (!state->v26.angle_was_stable) {
        LOG_DBG("# Stable phase detected between offset %d and %d",
                prior_offset, state->v26.subbit);
        state->v26.stability_start = prior_offset;
        state->v26.stability_count = V26_STABILITY_LOOKBACK;
      } else {
        state->v26.stability_count++;
      }
    } else if (state->v26.angle_was_stable) {
      LOG_DBG("# Phase change detected at offset %d, stability time %d",
              state->v26.subbit, state->v26.stability_count);
      if (state->v26.stability_count >= V26_STABILITY_MIN_LIMIT &&
          state->v26.stability_count <= V26_STABILITY_MAX_LIMIT) {
        // Move the sampling point forwards or backwards by at most 1
        int32_t center_point =
            WRAP_OFFSET(state->v26.subbit - state->v26.stability_count / 2);
        LOG_DBG("#  Sample time now at %d, center of interval is at %d",
                state->v26.sample_time, center_point);
        int32_t correction =
            offset_distance(center_point, state->v26.sample_time);
        if (correction > 0) {
          state->v26.stability_advance = true;
          LOG_DBG("#  Scheduling advance of sampling point");
        } else if (correction < 0) {
          state->v26.stability_retard = true;
          LOG_DBG("#  Scheduling retard of sampling point");
        }
        state->v26.stability_hit = true;
        // Track the average jitter, for reporting purposes
        fp32_t jitter =
            iterate_firstorder_fp(&v26_jitter, int32_to_fp32(abs(correction)));
        HDLC_Set_Jitter(&hdlc_context_v26, jitter);
        // If we're close enough, raise our lock level
        if (abs(correction) < V26_LOCK_RANGE_LIMIT) {
          state->v26.lock_level =
              MIN(V26_LOCK_MAXIMUM, state->v26.lock_level + V26_LOCK_ATTACK);
        }
      } else {
        LOG_DBG("#  This stable period width outside of [%d,%d]",
                V26_STABILITY_MIN_LIMIT, V26_STABILITY_MAX_LIMIT);
      }
    }

    // If we're at the right sub-bit position (ideally, right in the center of
    // a stable phase-angle period), take the phase-change we just computed
    // and map it to a pair of bits.

    if (state->v26.subbit == state->v26.sample_time) {
      // We distinguish between V26A and V26B based on whether the delta
      // angle is closest to an even or odd multiple of 45 degrees.
      int32_t eighths = (delta_angle + 16) >> 5;
      LOG_DBG("captured angle %d delta %d eighths %d", captured_angle,
              delta_angle, eighths);
      if (eighths & 1) {
        state->v26.b_modulation =
            MIN(V26_MODULATION_CONFIDENCE_LIMIT, state->v26.b_modulation + 1);
      } else {
        state->v26.b_modulation =
            MAX(-V26_MODULATION_CONFIDENCE_LIMIT, state->v26.b_modulation - 1);
      }
      // Figure out how many quadrants the phase was shifted.  For
      // V.26B this is easy since we always shift to the center of
      // one of the quadrants.  For V.26A, we're at the edge of
      // a quadrant, so we add half-a-quadrant (one eighth) to
      // shift our angle to the center of a quadrant.
      int32_t corrected_eighths = eighths;
      if (state->v26.b_modulation <= 0) {
        HDLC_SetBaudRate(&hdlc_context_v26, RADIO_BAUD_V26A);
        corrected_eighths++;
      } else {
        HDLC_SetBaudRate(&hdlc_context_v26, RADIO_BAUD_V26B);
      }
      HDLC_Set_Amplitude(&hdlc_context_v26, *peak);
      // Do the phase-shift-to-bits mapping
      switch (0x3 & (corrected_eighths >> 1)) {
        case 0:  // No phase change (A) or 45 degrees (B)
          ConsumeReceiverBit(&hdlc_context_v26, 0, 0);
          ConsumeReceiverBit(&hdlc_context_v26, 0, 0);
          break;
        case 1:  // 90 degrees (A) or 135 degrees (B)
          ConsumeReceiverBit(&hdlc_context_v26, 0, 0);
          ConsumeReceiverBit(&hdlc_context_v26, 1, 1);
          break;
        case 2:  // 180 degrees (A) or 225 degrees (B)
          ConsumeReceiverBit(&hdlc_context_v26, 1, 1);
          ConsumeReceiverBit(&hdlc_context_v26, 1, 1);
          break;
        case 3:  // 270 degrees (A) or 315 degrees (B)
          ConsumeReceiverBit(&hdlc_context_v26, 1, 1);
          ConsumeReceiverBit(&hdlc_context_v26, 0, 0);
          break;
        default:
          break;
      }
      // Relax our lock level towards zero
      state->v26.lock_level = MAX(0, state->v26.lock_level - V26_LOCK_DECAY);
    }

    // If a period of phase stability has been detected, adjust our sampling
    // time forwards or backwards towards the center of it.
    assert(SAMPLES_PER_BAUD == 32);
    if (state->v26.sample_time ==
        (state->v26.subbit ^ (SAMPLES_PER_BAUD / 2))) {
      if (state->v26.stability_advance) {
        state->v26.sample_time = WRAP_OFFSET(state->v26.sample_time + 1);
        LOG_DBG("# Advancing sampling offset to %d", state->v26.sample_time);
      } else if (state->v26.stability_retard) {
        state->v26.sample_time = WRAP_OFFSET(state->v26.sample_time - 1);
        LOG_DBG("# Retarding sampling offset to %d", state->v26.sample_time);
      }
      state->v26.stability_advance = state->v26.stability_retard = false;
    }

    state->v26.subbit = (state->v26.subbit + 1);

    if (state->v26.subbit >= V26_SAMPLES_PER_BAUD) {
      state->v26.subbit = 0;
    }
  }

  state->v26.sample_offset -= time_limit;

  state->pll_locked = state->v26.lock_level >= tnc_state.lock_threshold;
  return (state->pll_locked) ? CARRIER_HDLC_V26 : CARRIER_OFF;
}

/* The tweak gain (adjusting the high-tone power to compensate for
 * non-flat frequency response in the signal path) assumes a unity
 * factor of 16.
 */
#define GOERTZEL_TWEAK_GAIN 24

void TIME_CRITICAL(Demodulate)(input_sample* samples, uint32_t sample_count) {
  input_sample nativeSigned;
  bool goodPacket = false;
  enum carrier_led locked = CARRIER_OFF;
  static demod_fraction mean =
      INT32_TO_SCALED(0x100);  // arbitrary starting point
  input_sample peak = 0;
  LOG_DBG("Demodulate %d samples at %p demod %d", sample_count, samples,
          tnc_state.demodulator);
#if CONFIG_FPU
  float peak_float = 0.0;
#endif
  fp32_t peak_fp = 0;
  if (tnc_state.hdlc_loopback) {
    return;
  }
  switch (tnc_state.demodulator) {
    case BIQUAD_FILTER_DEMODULATOR:
    case GOERTZEL_DEMODULATOR_DEPRECATED:
    case ZERO_CROSSING_COUNTER_DEMODULATOR_DEPRECATED:
    case ZERO_CROSSING_TIME_DEMODULATOR_DEPRECATED:
    case DIRECT_SIGN_DEMODULATOR_DEPRECATED:

      // Currently, on the STM32F411, at 98 MHz, using single-precision
      // hardware floating point, each biquad demodulator
      // consumes less than 10% of the CPU.  On the RP2040 Pico, at
      // 125 MHz, using the fixed-point version costs about 20% of the
      // CPU per demodulator (software floating point is too slow to use
      // on this platform).
      LOG_DBG("Start biquad demod");
      while (sample_count > 0) {
        nativeSigned = *samples;
        mean = IIR_FILTER(mean, INT32_TO_SCALED(nativeSigned), 256);
        nativeSigned -= SCALED_TO_INT32(mean);
        samples++;
        sample_count--;
        // Discriminate and decode, using a flat frequency response.  Good
        // for direct-modulator / direct-demodulator signal path (no use of
        // preemphasis), and for microphone-input / speaker-output path
        // (preemphasis during transmission, deemphasis during reception).
        // The output of this discriminator's initial bandpass filter is
        // used for the audio-level-peak detection... this should help
        // reject out-of-band noise from a radio's audio amp circuit.
#if CONFIG_FPU
        float nativeFloat, bandpassed, lowTone, highTone;
        float discrim, lpf;
        nativeFloat = nativeSigned;
        bandpassed = iterate_biquad_f(&initial_bandpass_flat, nativeFloat);
        peak_float = MAX(peak_float, fabs(nativeFloat));
        lowTone = iterate_biquad_f(&lowtone_bandpass_flat, bandpassed);
        highTone = iterate_biquad_f(&hightone_bandpass_flat, bandpassed);
        discrim = fabsf(lowTone) - fabsf(highTone);
        ;
        lpf = iterate_biquad_f(&discriminator_lowpass_flat, discrim);
        bool bit = lpf > 0;
#else
        fp32_t native_fp = int32_to_fp32(nativeSigned);
        fp32_t bandpassed_fp, lowTone_fp, highTone_fp, discrim_fp, lpf_fp;
        bandpassed_fp = iterate_biquad_fp(&initial_bandpass_flat, native_fp);
        peak_fp = MAX(peak_fp, abs(native_fp));
        lowTone_fp = iterate_biquad_fp(&lowtone_bandpass_flat, bandpassed_fp);
        highTone_fp = iterate_biquad_fp(&hightone_bandpass_flat, bandpassed_fp);
        discrim_fp = abs(lowTone_fp) - abs(highTone_fp);
        lpf_fp = iterate_biquad_fp(&discriminator_lowpass_flat, discrim_fp);
        bool bit = lpf_fp > 0;
#endif
        bool goodPacket_flat = ConsumeSubbit(&hdlc_context_flat, bit);
        // We can only report one of the three choices...
        set_data_leds(bit);
        // Discriminate and decode, using a tweaked bandpass filter which
        // applies a high-boost.  This works well for signals which were
        // transmitted without preemphasis (e.g. via direct modulator input)
        // and received with deemphasis (e.g. via the speaker path).
#if CONFIG_FPU
        bandpassed = iterate_biquad_f(&initial_bandpass_highboost, nativeFloat);
        lowTone = iterate_biquad_f(&lowtone_bandpass_highboost, bandpassed);
        highTone = iterate_biquad_f(&hightone_bandpass_highboost, bandpassed);
        discrim = lowTone * lowTone - highTone * highTone;
        lpf = iterate_biquad_f(&discriminator_lowpass_highboost, discrim);
        bit = lpf > 0;
#else
        bandpassed_fp =
            iterate_biquad_fp(&initial_bandpass_highboost, native_fp);
        lowTone_fp =
            iterate_biquad_fp(&lowtone_bandpass_highboost, bandpassed_fp);
        highTone_fp =
            iterate_biquad_fp(&hightone_bandpass_highboost, bandpassed_fp);
        discrim_fp = abs(lowTone_fp) - abs(lowTone_fp);
        lpf_fp =
            iterate_biquad_fp(&discriminator_lowpass_highboost, discrim_fp);
        bit = lpf_fp > 0;
#endif
        bool goodPacket_highboost = ConsumeSubbit(&hdlc_context_highboost, bit);
        // Discriminate and decode, using a tweaked bandpass filter which
        // applies a high-cut.  This works well for signals which were
        // transmitted with preemphasis (via the microphone path) and
        // received without deemphasis (e.g. discriminator path).
#if CONFIG_FPU
        bandpassed = iterate_biquad_f(&initial_bandpass_highcut, nativeFloat);
        lowTone = iterate_biquad_f(&lowtone_bandpass_highcut, bandpassed);
        highTone = iterate_biquad_f(&hightone_bandpass_highcut, bandpassed);
        discrim = lowTone * lowTone - highTone * highTone;
        lpf = iterate_biquad_f(&discriminator_lowpass_highcut, discrim);
        bit = lpf > 0;
#else
        bandpassed_fp = iterate_biquad_fp(&initial_bandpass_highcut, native_fp);
        lowTone_fp =
            iterate_biquad_fp(&lowtone_bandpass_highcut, bandpassed_fp);
        highTone_fp =
            iterate_biquad_fp(&hightone_bandpass_highcut, bandpassed_fp);
        discrim_fp = abs(lowTone_fp) - abs(highTone_fp);
        lpf_fp = iterate_biquad_fp(&discriminator_lowpass_highcut, discrim_fp);
        bit = lpf_fp > 0;
#endif
        bool goodPacket_highcut = ConsumeSubbit(&hdlc_context_highcut, bit);
        goodPacket |=
            goodPacket_flat | goodPacket_highboost | goodPacket_highcut;
        locked = (HDLCLocked(&hdlc_context_flat) |
                  HDLCLocked(&hdlc_context_highboost) |
                  HDLCLocked(&hdlc_context_highcut))
                     ? CARRIER_HDLC_1200
                     : CARRIER_OFF;
      }
#if CONFIG_FPU
      peak = peak_float;
#else
      peak = fp32_to_int32(peak_fp);
      LOG_DBG("Peak is %d", peak);
#endif
      HDLC_Set_Amplitude(&hdlc_context_flat, int32_to_fp32(peak));
      HDLC_Set_Amplitude(&hdlc_context_highboost, int32_to_fp32(peak));
      HDLC_Set_Amplitude(&hdlc_context_highcut, int32_to_fp32(peak));
      break;
    case G3RUH_DEMODULATOR:
      locked = G3RUH_Demodulate(&demodulator_state, samples, sample_count,
                                &hdlc_context_g3ruh, &peak);
      break;
    case V26_DEMODULATOR:
      locked = V26_Demodulate(&demodulator_state, samples, sample_count,
                              &hdlc_context_v26, &peak);
      break;
    case MULTIBAUD_DEMODULATOR:
      // Always enable the demodulator for the current default radio baud
      // rate, even if it's not specifically named in the multibaud setting.
      uint32_t enabled = tnc_state.multibaud | (1 << tnc_state.radio_baud_rate);
      LOG_DBG("In the multiband demodulator");
      locked = CARRIER_OFF;
      if (enabled & MULTIBAUD_9600) {
        locked = G3RUH_Demodulate(&demodulator_state, samples, sample_count,
                                  &hdlc_context_g3ruh, &peak);
      }
      if (enabled & (MULTIBAUD_V26 | MULTIBAUD_V26B)) {
        locked = V26_Demodulate(&demodulator_state, samples, sample_count,
                                &hdlc_context_g3ruh, &peak);
      }
      static int tickl = 0;  // should get rid of this devel/debug thing...
      if (enabled & (MULTIBAUD_1200 | MULTIBAUD_300)) {
        // Run a merged version of the DPLL-1200 and DPLL-300 demodulators.
        // This requires that the same sample-processing rate be used for
        // both, and that the initial band-pass filters are the same.
        if ((++tickl & 511) == 0) {
          LOG_DBG("vco center 0x%08X now 0x%08X", dpll_1200.vco_center,
                  dpll_1200.vco);
        }
        if (demodulator_state.offset_increment_1200 == 0) {
          demodulator_state.offset_increment_1200 =
              FLOAT_TO_SCALED(demodulator_state.samples_per_second / 38400.0f);
          LOG_DBG("Demodulator offset increment now 0x%08X",
                  demodulator_state.offset_increment_1200);
        }
        while (SCALED_TO_INT32(demodulator_state.sample_offset_1200) <
               sample_count) {
          int32_t sample =
              samples[SCALED_TO_INT32(demodulator_state.sample_offset_1200)];
          fp32_t native_fp = int32_to_fp32(sample);
          fp32_t bandpassed_fp;
          bandpassed_fp =
              iterate_biquad_fp(&initial_bandpass_dpll_1200, native_fp);
          peak_fp = MAX(peak_fp, bandpassed_fp);
          demodulator_state.sample_offset_1200 +=
              demodulator_state.offset_increment_1200;
          if (enabled & MULTIBAUD_1200) {
            // Do 1200-baud PLL detection
            step_dpll(&dpll_1200, bandpassed_fp);
            if ((tickl & 127) == 0) {
              LOG_DBG(
                  "Sample at %d: raw 0x%08X bp 0x%08X VCOP1200 0x%08X VCO1200 "
                  "0x%08X",
                  demodulator_state.sample_offset, native_fp, bandpassed_fp,
                  dpll_1200.current_phase_angle, dpll_1200.vco);
            }
            // Must down-sample the DPLL state output by 4:1 to get to the
            // 9600 sub-bits/symbol rate
            if (((++demodulator_state.dpll_1200_downsample_count) & 0x3) == 0) {
              goodPacket |= ConsumeSubbit(&hdlc_context_dpll_1200,
                                          !dpll_high(&dpll_1200));
            }
            if (HDLCLocked(&hdlc_context_dpll_1200)) {
              locked = CARRIER_HDLC_1200;
            }
          }
          if (enabled & MULTIBAUD_300) {
            // Do 300-baud PLL detection
            step_dpll(&dpll_300, bandpassed_fp);
            if ((tickl & 127) == 0) {
              LOG_DBG(
                  "Sample at %d: raw 0x%08X bp 0x%08X VCOP300 0x%08X VCO300 "
                  "0x%08X",
                  demodulator_state.sample_offset, native_fp, bandpassed_fp,
                  dpll_300.current_phase_angle, dpll_300.vco);
            }
            // Must down-sample the DPLL state output by 16:1 to get to the
            // 8 sub-bits/bit rate.
            if (((++demodulator_state.dpll_300_downsample_count) & 0xF) == 0) {
              goodPacket |=
                  ConsumeSubbit(&hdlc_context_dpll_300, dpll_high(&dpll_300));
              goodPacket |= ConsumeSubbit(&hdlc_context_dpll_300_aft,
                                          dpll_aft_high(&dpll_300));
            }
            if (HDLCLocked(&hdlc_context_dpll_300) ||
                HDLCLocked(&hdlc_context_dpll_300_aft)) {
              locked = CARRIER_HDLC_300;
            }
          }
        }
        // Reset to the proper probe offset in the next buffer, whenever
        // it arrives
        demodulator_state.sample_offset_1200 -= INT32_TO_SCALED(sample_count);
        peak = fp32_to_int32(peak_fp);
      }
      // Reset to the proper probe offset in the next buffer, whenever
      // it arrives
      demodulator_state.sample_offset -= sample_count;
      break;
    case DPLL_1200_DEMODULATOR:
      if ((++tickl & 511) == 0) {
        LOG_DBG("vco center 0x%08X now 0x%08X", dpll_1200.vco_center,
                dpll_1200.vco);
      }
      if (demodulator_state.offset_increment_1200 == 0) {
        demodulator_state.offset_increment_1200 =
            FLOAT_TO_SCALED(demodulator_state.samples_per_second / 38400.0f);
        LOG_DBG("Demodulator offset increment now 0x%08X",
                demodulator_state.offset_increment_1200);
      }
      while (SCALED_TO_INT32(demodulator_state.sample_offset_1200) <
             sample_count) {
        int32_t sample =
            samples[SCALED_TO_INT32(demodulator_state.sample_offset_1200)];
        fp32_t native_fp = int32_to_fp32(sample);
        fp32_t bandpassed_fp;
        bandpassed_fp =
            iterate_biquad_fp(&initial_bandpass_dpll_1200, native_fp);
        peak_fp = MAX(peak_fp, bandpassed_fp);
        demodulator_state.sample_offset_1200 +=
            demodulator_state.offset_increment_1200;
        step_dpll(&dpll_1200, bandpassed_fp);
        if ((tickl & 127) == 0) {
          LOG_DBG("Sample at %d: raw 0x%08X bp 0x%08X VCOP 0x%08X VCO 0x%08X",
                  demodulator_state.sample_offset, native_fp, bandpassed_fp,
                  dpll_1200.current_phase_angle, dpll_1200.vco);
        }
        // Must down-sample the DPLL state output by 4:1 to get to the
        // 9600 sub-bits/symbol rate
        if (((++demodulator_state.dpll_1200_downsample_count) & 0x3) == 0) {
          goodPacket =
              ConsumeSubbit(&hdlc_context_dpll_1200, !dpll_high(&dpll_1200));
        }
        if (HDLCLocked(&hdlc_context_dpll_1200)) {
          locked = CARRIER_HDLC_1200;
        }
      }
      // Reset to the proper probe offset in the next buffer, whenever
      // it arrives
      demodulator_state.sample_offset_1200 -= INT32_TO_SCALED(sample_count);
      peak = fp32_to_int32(peak_fp);
      break;
    case DPLL_300_DEMODULATOR:
      static int tickl_300 = 0;
      if ((++tickl_300 & 511) == 0) {
        LOG_DBG("vco center 0x%08X now 0x%08X, AFT 0x%08X", dpll_300.vco_center,
                dpll_300.vco, dpll_300.vco_aft);
      }
      if (demodulator_state.offset_increment_300 == 0) {
        demodulator_state.offset_increment_300 =
            FLOAT_TO_SCALED(demodulator_state.samples_per_second / 38400.0f);
        LOG_DBG("Demodulator offset increment now 0x%08X",
                demodulator_state.offset_increment_300);
      }
      while (SCALED_TO_INT32(demodulator_state.sample_offset_300) <
             sample_count) {
        int32_t sample =
            samples[SCALED_TO_INT32(demodulator_state.sample_offset_300)];
        fp32_t native_fp = int32_to_fp32(sample);
        fp32_t bandpassed_fp;
        bandpassed_fp =
            iterate_biquad_fp(&initial_bandpass_dpll_300, native_fp);
        peak_fp = MAX(peak_fp, bandpassed_fp);
        demodulator_state.sample_offset_300 +=
            demodulator_state.offset_increment_300;
        step_dpll(&dpll_300, bandpassed_fp);
        if ((tickl_300 & 127) == 0) {
          LOG_DBG("Sample at %d: raw 0x%08X bp 0x%08X VCOP 0x%08X VCO 0x%08X",
                  demodulator_state.sample_offset, native_fp, bandpassed_fp,
                  dpll_300.current_phase_angle, dpll_300.vco);
        }
        // Must down-sample the DPLL state output by 16:1 to get to the
        // 8 sub-bits/bit rate.
        if (((++demodulator_state.dpll_300_downsample_count) & 0xF) == 0) {
          goodPacket =
              ConsumeSubbit(&hdlc_context_dpll_300, dpll_high(&dpll_300));
          goodPacket |= ConsumeSubbit(&hdlc_context_dpll_300_aft,
                                      dpll_aft_high(&dpll_300));
          switch (tnc_state.tuning_indicator) {
            case TUNING_OFF:
            default:
              break;
            case TUNING_AFT:
              // Sneak a peek at the PLL's AFT center frequency, and compute its
              // relative position in the total tuning range on a scale of
              // [0,255].  Set the tuning-high VLED to this value, and the
              // tuning-low to its complement.
              int32_t aft_position = (dpll_300.vco_aft - dpll_300.vco_min) *
                                     256 /
                                     (dpll_300.vco_max - dpll_300.vco_min);
              aft_position = MAX(aft_position, 0);
              aft_position = MIN(aft_position, 255);
              LOG_DBG("AFT scaled value is %d", aft_position);
              set_tune_high_led(aft_position);
              set_tune_low_led(255 - aft_position);
              break;
            case TUNING_DISCRIM:
              uint8_t tuning_position = dpll_discrim_avg(&dpll_300);
              set_tune_high_led(tuning_position);
              set_tune_low_led(255 - tuning_position);
              LOG_DBG("Discrim value is %d", tuning_position);
              break;
          }
        }
        if (HDLCLocked(&hdlc_context_dpll_300) ||
            HDLCLocked(&hdlc_context_dpll_300_aft)) {
          locked = CARRIER_HDLC_300;
        }
      }
      // Reset to the proper probe offset in the next buffer, whenever
      // it arrives
      demodulator_state.sample_offset_300 -= INT32_TO_SCALED(sample_count);
      peak = fp32_to_int32(peak_fp);
      break;
  }
  set_hdlc_lock_led(locked);
  bool changed = locked ^ tnc_state.hdlc_locked;
  tnc_state.hdlc_locked = locked;
  if (changed) {
    LOG_DBG("HDLC lock now %d", locked);
  }
  if (locked != CARRIER_OFF) {
    tnc_state.time_of_last_carrier = k_uptime_get();
  }
  tnc_state.audio_peak = peak;
  LOG_DBG("Audio peak is %d", peak);
}

/*
 * Print G3RUH jitter statistics
 */

static void format_fraction(char* buffer, size_t buffer_len, char* format,
                            demod_fraction f) {
  // Convert F from 256'ths to 100'ths
  f = (f * 25 + 32) / 64;
  bool invert = false;
  if (f < 0) {
    f = -f;
    invert = true;
  }
  int32_t integer = f / 100;
  int32_t fraction = f % 100;
  if (invert) {
    integer = -integer;
  }
  char converted[32];
  snprintf(converted, sizeof(converted), "%d.%02d", integer, fraction);
  snprintf(buffer, buffer_len, format, converted);
}

void Demodulator_Statistics(void) {
  console_printline("G3RUH demodulator jitter:");
  char buffer[64];
  for (int i = 0; i < JITTER_BUCKETS; i++) {
    snprintf(buffer, sizeof buffer, "%2d: %d", i, demodulator_state.jitter[i]);
    console_printline(buffer);
  }
  format_fraction(buffer, sizeof(buffer), "Average zero-crossing   rate: %s%%",
                  demodulator_state.zero_crossing_rate);
  console_printline(buffer);
  format_fraction(buffer, sizeof(buffer), "Average zero-crossing  error: %s",
                  demodulator_state.average_mismatch);
  console_printline(buffer);
  format_fraction(buffer, sizeof(buffer), "Average zero-crossing jitter: %s",
                  demodulator_state.average_jitter);
  console_printline(buffer);
  snprintf(buffer, sizeof(buffer), "Average zero-crossing jitter (raw): %d",
           demodulator_state.average_jitter);
  console_printline(buffer);
  format_fraction(buffer, sizeof(buffer), "Average sample amplitude: %s",
                  demodulator_state.average_sampling_value);
  console_printline(buffer);
  int32_t asv = demodulator_state.average_sampling_value
                    ? demodulator_state.average_sampling_value
                    : 1;
  format_fraction(
      buffer, sizeof(buffer), "Average sample variation: %s%%",
      (100 * demodulator_state.average_sampling_AM + asv / 2) / asv);
  console_printline(buffer);
  snprintf(buffer, sizeof(buffer), "Post-descrambler bits: %d %d",
           demodulator_state.output_bit_count[0],
           demodulator_state.output_bit_count[1]);
  console_printline(buffer);
}

void G3RUH_Bit_Counts(void) {
  char buffer[256];
  char rate[32];
  char error[32];
  char jitter[32];
  format_fraction(rate, sizeof(rate), "ZC: %s%%",
                  demodulator_state.zero_crossing_rate);
  format_fraction(error, sizeof(error), "err: %s",
                  demodulator_state.average_mismatch);
  format_fraction(jitter, sizeof(jitter), "jitter: %s",
                  demodulator_state.average_jitter);
  int32_t asv = demodulator_state.average_sampling_value
                    ? demodulator_state.average_sampling_value
                    : 1;
  snprintf(buffer, sizeof(buffer),
           "Post-descrambler bits: %d %d; %s %s %s A: %d AV: %d%%",
           demodulator_state.output_bit_count[0],
           demodulator_state.output_bit_count[1], rate, error, jitter,
           demodulator_state.average_sampling_value,
           (100 * demodulator_state.average_sampling_AM + asv / 2) / asv);
  console_printline(buffer);
}
