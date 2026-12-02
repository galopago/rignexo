/**
 * RIGNEXO wrapper around amedes/pico_tnc RX modem (BSD-3).
 * Upstream: https://github.com/amedes/pico_tnc @ 0711f6b
 * D41.1 P1a: black-box proven demod (no AGC/B1/A+ spiral).
 */

#ifndef PICO_TNC_RX_H
#define PICO_TNC_RX_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*pico_tnc_frame_cb_t)(const uint8_t *payload, size_t len, void *user);

void pico_tnc_rx_init(pico_tnc_frame_cb_t cb, void *user);
void pico_tnc_rx_reset(void);
/* Pass 8-bit sample 0…255 (from 12-bit adc_read() >> 4), @ 13200 Hz. */
void pico_tnc_rx_process_adc(int adc_sample_u8);

bool pico_tnc_rx_cdt(void);

/* D42: debug CDT gate bypass (demod runs; real cdt/cdt_lvl still computed). */
void pico_tnc_rx_set_cdt_bypass(bool on);
bool pico_tnc_rx_cdt_bypass(void);

typedef struct {
  uint32_t bits;
  uint32_t ok;
  uint32_t bad_fcs;
  uint32_t abort;
  uint32_t disc_tr;
  int32_t cdt_lvl;
  int32_t adc_min;
  int32_t adc_max;
  int32_t dem_min;
  int32_t dem_max;
  uint8_t cdt;
  uint8_t cdt_byp;
} pico_tnc_rx_dbg_t;

void pico_tnc_rx_dbg_get(pico_tnc_rx_dbg_t *out);
void pico_tnc_rx_dbg_clear(void);

#ifdef __cplusplus
}
#endif

#endif
