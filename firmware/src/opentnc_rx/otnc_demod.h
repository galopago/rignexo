/*
 * OpenTNC demod-4 (biquad ×3) — GPL-3.0 trim for RIGNEXO.
 * SPDX-License-Identifier: GPL-3.0-only
 */

#ifndef OTNC_DEMOD_H
#define OTNC_DEMOD_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int16_t otnc_input_sample_t;

void otnc_demod_init(void);
void otnc_demod_reset(void);
/* samples already at 9600 sps (after avg×4). */
void otnc_demodulate(otnc_input_sample_t *samples, uint32_t sample_count);

#ifdef __cplusplus
}
#endif

#endif
