/*
 * Copyright (c) 2023-2025, David C. Platt
 *
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include "dpll.h"

#include <stdio.h>
#include <stdlib.h>

// #include <zephyr/logging/log.h>

// LOG_MODULE_REGISTER(dpll, LOG_LEVEL_INF);

void dpll_init(dpll* loop, const dpll_config* config) {
  memset(loop, 0, sizeof(*loop));
  float center_frequency =
      (config->upper_frequency + config->lower_frequency) / 2;
  float center_normalized = center_frequency / config->sample_frequency;
  loop->vco = float_phase_to_vco_phase(center_normalized);
  loop->vco_min = float_phase_to_vco_phase((float)config->lower_frequency /
                                           config->sample_frequency);
  loop->vco_max = float_phase_to_vco_phase((float)config->upper_frequency /
                                           config->sample_frequency);
  loop->vco_center = loop->vco;
  loop->hysteresis = config->hysteresis;
  // For now, first-order low-pass only.  Add second-order with a zero later
  // if it is required to keep the loop stable.
  compute_lowpass_firstorder_f(&loop->lpf, (float)config->sample_frequency,
                               (float)config->lpf_pole_frequency);
  reset_biquad_f(&loop->lpf, center_normalized);
  // Set up a shorter-time-constant low-pass filter for the discriminator-
  // output indicator.
  compute_lowpass_firstorder_f(&loop->discrim_lpf,
                               (float)config->sample_frequency, 10.0f);
  reset_biquad_f(&loop->discrim_lpf, 128);  // Full scale will be 255
  // If automatic fine tuning parameters have been provided, set up the
  // downsampling and compute the AFT low-pass filter
  if (config->aft_update_frequency > 0 && config->aft_lpf_pole_frequency > 0) {
    loop->aft_enabled = true;
    loop->aft_downsampling_rate =
        config->sample_frequency / config->aft_update_frequency;
    loop->vco_aft = loop->vco;
    compute_lowpass_firstorder_f(&loop->aft_lpf,
                                 (float)config->aft_update_frequency,
                                 (float)config->aft_lpf_pole_frequency);
    reset_biquad_f(&loop->aft_lpf, center_normalized);
    //    LOG_INF("DPLL AFT enabled, VCO 0x%08X, downsampling rate %d",
    //	    loop->vco_aft, loop->aft_downsampling_rate);
  }
}

void step_dpll(dpll* loop, int32_t input) {
  // Advance the oscillator.  Mask off the top bit after adding so the
  // apparent value doesn't go negative.
  loop->current_phase_angle =
      0x7FFFFFFF & (loop->current_phase_angle + loop->vco);
  // Extract the phases of the oscillator and input.  The oscillator phase
  // angle ranges from 0x00000000 to 0x7FFFFFFF.
  bool oscillator_phase = (loop->current_phase_angle & 0x40000000) == 0;
  bool input_phase = (input >= 0);
  bool xor_of_phases = oscillator_phase ^ input_phase;
  fp32_t adjustment = xor_of_phases ? loop->vco_max : loop->vco_min;
  //  LOG_DBG("CPA %x input %d oscphase %d inphase %d xor %d adj %x",
  //	  loop->current_phase_angle, input, oscillator_phase, input_phase,
  //xor_of_phases,
  //  	  adjustment);
  // Feed the adjustment into the low-pass filter, and update the VCO.
  loop->vco = iterate_firstorder_fp(&loop->lpf, adjustment);
  // Set the above-or-below, based on previous state/hysteresis
  if (loop->high && loop->vco < loop->vco_center - loop->hysteresis) {
    loop->high = false;
  } else if (!loop->high && loop->vco > loop->vco_center + loop->hysteresis) {
    loop->high = true;
  }
  // Perform AFT if enabled
  if (loop->aft_enabled) {
    // Update the average discriminator output, in [0,255] each cycle
    loop->discrim_avg =
        iterate_firstorder_fp(&loop->discrim_lpf, loop->high ? 255 : 0);
    //  Update the fine tuning rather less frequently.
    if (++loop->aft_downsampling_count >= loop->aft_downsampling_rate) {
      loop->aft_downsampling_count = 0;
      //      LOG_DBG("Iterate AFT from 0x%08X with 0x%08X", loop->vco_aft,
      //      loop->vco);
      loop->vco_aft = iterate_firstorder_fp(&loop->aft_lpf, loop->vco);
    }
    if (loop->aft_high && loop->vco < loop->vco_aft - loop->hysteresis) {
      loop->aft_high = false;
    } else if (!loop->aft_high &&
               loop->vco > loop->vco_aft + loop->hysteresis) {
      loop->aft_high = true;
    }
  }
}
