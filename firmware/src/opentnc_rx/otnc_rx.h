/**
 * RIGNEXO glue — OpenTNC demod-4 RX @ 38400→9600 (D83 / RXPLAN_OTNC_KISS1).
 */

#ifndef OTNC_RX_H
#define OTNC_RX_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OTNC_ADC_RATE_HZ 38400
#define OTNC_DEMOD_RATE_HZ 9600
#define OTNC_OVERSAMPLING 4

typedef void (*otnc_rx_frame_cb_t)(const uint8_t *payload, size_t len,
                                   void *user);

void otnc_rx_init(otnc_rx_frame_cb_t cb, void *user);
void otnc_rx_reset(void);

/* Feed one ADC sample (12-bit raw or pcm-like int16). Batches avg×4 internally
 * when called sample-by-sample; or call otnc_rx_handle_block for a block. */
void otnc_rx_process_adc12(uint16_t raw12);

/* OpenTNC handle_samples: in-place avg×4 then demod (count must be multiple of 4). */
void otnc_rx_handle_block(int16_t *samples, uint32_t count);

void otnc_rx_dbg_get(uint32_t *ok, uint32_t *bad_fcs, uint32_t *bits,
                     uint32_t *abort_n);
void otnc_rx_dbg_clear(void);
bool otnc_rx_dcd(void);

int otnc_rx_adc_rate(void);
int otnc_rx_demod_rate(void);
int otnc_rx_oversampling(void);

#ifdef __cplusplus
}
#endif

#endif
