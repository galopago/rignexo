#include "otnc_rx.h"

#include "otnc_demod.h"
#include "otnc_hdlc.h"

static int16_t s_avg_buf[4];
static unsigned s_avg_n;
static int16_t s_block[256];
static unsigned s_block_n;

void otnc_rx_init(otnc_rx_frame_cb_t cb, void *user) {
  otnc_hdlc_set_frame_cb(cb, user);
  otnc_demod_init();
  otnc_hdlc_dbg_clear();
  s_avg_n = 0;
  s_block_n = 0;
}

void otnc_rx_reset(void) {
  otnc_demod_reset();
  s_avg_n = 0;
  s_block_n = 0;
}

void otnc_rx_handle_block(int16_t *samples, uint32_t count) {
  uint32_t i;
  uint32_t j;

  if (samples == NULL || count < (uint32_t)OTNC_OVERSAMPLING) {
    return;
  }
  for (i = 0, j = 0; i + 3u < count; i += (uint32_t)OTNC_OVERSAMPLING, j++) {
    int32_t sum = (int32_t)samples[i] + (int32_t)samples[i + 1] +
                  (int32_t)samples[i + 2] + (int32_t)samples[i + 3];
    samples[j] = (int16_t)(sum / (int32_t)OTNC_OVERSAMPLING);
  }
  otnc_demodulate(samples, j);
}

void otnc_rx_process_adc12(uint16_t raw12) {
  /* Keep OpenTNC-style mid-scale ADC domain (0..4095). */
  s_avg_buf[s_avg_n++] = (int16_t)(raw12 & 0xFFFu);
  if (s_avg_n < (unsigned)OTNC_OVERSAMPLING) {
    return;
  }
  {
    int32_t sum = (int32_t)s_avg_buf[0] + (int32_t)s_avg_buf[1] +
                  (int32_t)s_avg_buf[2] + (int32_t)s_avg_buf[3];
    s_block[s_block_n++] = (int16_t)(sum / (int32_t)OTNC_OVERSAMPLING);
  }
  s_avg_n = 0;
  if (s_block_n >= 64u) {
    otnc_demodulate(s_block, s_block_n);
    s_block_n = 0;
  }
}

void otnc_rx_dbg_get(uint32_t *ok, uint32_t *bad_fcs, uint32_t *bits,
                     uint32_t *abort_n) {
  otnc_hdlc_dbg_get(ok, bad_fcs, bits, abort_n);
}

void otnc_rx_dbg_clear(void) {
  otnc_hdlc_dbg_clear();
}

bool otnc_rx_dcd(void) {
  return otnc_hdlc_locked(&otnc_hdlc_flat) ||
         otnc_hdlc_locked(&otnc_hdlc_highboost) ||
         otnc_hdlc_locked(&otnc_hdlc_highcut);
}

int otnc_rx_adc_rate(void) {
  return OTNC_ADC_RATE_HZ;
}
int otnc_rx_demod_rate(void) {
  return OTNC_DEMOD_RATE_HZ;
}
int otnc_rx_oversampling(void) {
  return OTNC_OVERSAMPLING;
}
