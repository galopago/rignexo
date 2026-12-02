/*
 * D69 / RXPLAN_RX_LIVE1 — bit sink: raw channel bit → NRZI → HDLC/FCS → KISS.
 */

#include "rx_decode.h"

#include "afsk_bits.h"
#include "kiss_cdc.h"
#include "nrzi.h"

#include <string.h>

static nrzi_dec_t s_nrzi;
static hdlc_frame_t s_hdlc;
static bool s_kiss;
static uint32_t s_kiss_sent;

static void rx_decode_on_bit(unsigned hard_bit, void *user) {
  unsigned h;
  hdlc_frame_event_t ev;
  const uint8_t *payload = NULL;
  size_t plen = 0;

  (void)user;
  h = nrzi_dec_bit(&s_nrzi, hard_bit);
  ev = hdlc_frame_bit(&s_hdlc, h, &payload, &plen);
  if (ev == HDLC_FRAME_OK && s_kiss && payload != NULL && plen > 0u) {
    kiss_cdc_send_frame(payload, plen);
    s_kiss_sent++;
  }
}

void rx_decode_init(void) {
  s_kiss = true;
  s_kiss_sent = 0;
  memset(&s_hdlc, 0, sizeof(s_hdlc));
  hdlc_frame_reset(&s_hdlc);
  nrzi_dec_init(&s_nrzi, 1u); /* polarity A (corpus / FRAME1) */
  afsk_bits_set_sink(rx_decode_on_bit, NULL);
  afsk_bits_set_discr(AFSK_BITS_DISCR_CORR);
  afsk_bits_set_sync(AFSK_BITS_SYNC_PLL);
  /*
   * D75: product air KISS = dw_afsk (Mode 4). CORR rebuild is probe-only
   * (WA8LMF / AIRREC side path) — keep live+kiss off unless a handoff arms it.
   */
  s_kiss = false;
  afsk_bits_set_live(false);
  afsk_bits_set_live_burst_gate(true);
  afsk_bits_set_corr_agc(false);
}

void rx_decode_reset(void) {
  s_kiss_sent = 0;
  memset(&s_hdlc, 0, sizeof(s_hdlc));
  hdlc_frame_reset(&s_hdlc);
  nrzi_dec_init(&s_nrzi, 1u);
}

void rx_decode_set_kiss(bool enable) {
  s_kiss = enable;
}

bool rx_decode_kiss(void) {
  return s_kiss;
}

const hdlc_frame_stats_t *rx_decode_stats(void) {
  return &s_hdlc.st;
}

uint32_t rx_decode_ok(void) {
  return s_hdlc.st.ok;
}

uint32_t rx_decode_bad_fcs(void) {
  return s_hdlc.st.bad_fcs;
}

uint32_t rx_decode_abort(void) {
  return s_hdlc.st.abort;
}

uint32_t rx_decode_align_slip(void) {
  return s_hdlc.st.align_slip;
}

uint32_t rx_decode_bits(void) {
  return s_hdlc.st.bits;
}

uint32_t rx_decode_kiss_sent(void) {
  return s_kiss_sent;
}
