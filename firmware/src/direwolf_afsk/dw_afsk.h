/**
 * RIGNEXO glue to vendored Direwolf demod_afsk (D44 / D77 DEC2).
 *
 * Binding budget (air STAT, pegged FIFO): full-rate 24 kHz Profile A needs
 * ~43.77 µs/sample; budget is 41.67 µs → OVER by ~5%. Therefore demod runs
 * decimate×2 @ 12 kHz (measured air fifo_drop=0). Hot path in RAM on Pico.
 */

#ifndef DW_AFSK_H
#define DW_AFSK_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef DW_AFSK_ADC_RATE_HZ
#define DW_AFSK_ADC_RATE_HZ 24000
#endif

#ifndef DW_AFSK_DEMOD_RATE_HZ
#define DW_AFSK_DEMOD_RATE_HZ 12000
#endif

#ifndef DW_AFSK_DECIMATE
#define DW_AFSK_DECIMATE 2
#endif

#ifndef DW_AFSK_SAMPLE_RATE_HZ
#define DW_AFSK_SAMPLE_RATE_HZ DW_AFSK_ADC_RATE_HZ
#endif

#ifndef DW_AFSK_BAUD
#define DW_AFSK_BAUD 1200
#endif
#ifndef DW_AFSK_MARK_HZ
#define DW_AFSK_MARK_HZ 1200
#endif
#ifndef DW_AFSK_SPACE_HZ
#define DW_AFSK_SPACE_HZ 2200
#endif

typedef void (*dw_afsk_frame_cb_t)(const uint8_t *payload, size_t len, void *user);

void dw_afsk_init(dw_afsk_frame_cb_t cb, void *user);
void dw_afsk_reset(void);

void dw_afsk_process_sample(float x);
void dw_afsk_process_pcm16(int16_t pcm);
void dw_afsk_process_adc12(uint16_t raw12);

int dw_afsk_s0_self_check(void);
uint32_t dw_afsk_samples_seen(void);
char dw_afsk_profile(void);
int dw_afsk_sample_rate(void);
int dw_afsk_adc_rate(void);
int dw_afsk_decimate(void);
int dw_afsk_num_slicers(void);
bool dw_afsk_dcd(void);
int32_t dw_afsk_pll(void);

void dw_afsk_taps_get(int *pre_filter_taps, int *lp_filter_taps);

void dw_afsk_dbg_get(uint32_t *ok, uint32_t *bad_fcs, uint32_t *bits,
                     uint32_t *abort_n);
void dw_afsk_levels_get(float *m_amp_peak, float *s_amp_peak);
void dw_afsk_dbg_clear(void);

#ifdef __cplusplus
}
#endif

#endif
