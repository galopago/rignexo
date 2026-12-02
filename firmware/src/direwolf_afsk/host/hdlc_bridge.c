/*
 * Bridge Direwolf hdlc_rec_bit → per-slicer NRZI + hdlc_ax25.
 *
 * Direwolf A+ runs MAX_SLICERS parallel thresholds; each needs its own
 * NRZI + HDLC state. A single shared state would xor the bit streams.
 */

#include "hdlc_rec.h"

#include "bitcap.h"
#include "direwolf.h"
#include "hdlc_ax25.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct {
  int nrzi_prev;
  hdlc_rx_ctx_t hdlc;
} slice_rx_t;

static slice_rx_t s_slice[MAX_SLICERS];
static uint32_t s_ok;
static uint32_t s_bad;
static uint32_t s_bits;
static uint32_t s_abort;
static void (*s_frame_cb)(const uint8_t *payload, size_t len, void *user);
static void *s_frame_user;

/* Suppress duplicate KISS from parallel slicers locking the same packet. */
static uint16_t s_dedupe_crc;
static size_t s_dedupe_len;
static uint32_t s_dedupe_bits_at;
static int s_dedupe_valid;

void hdlc_bridge_set_frame_cb(void (*cb)(const uint8_t *, size_t, void *),
                              void *user) {
  s_frame_cb = cb;
  s_frame_user = user;
}

void hdlc_bridge_reset(void) {
  int i;
  for (i = 0; i < MAX_SLICERS; i++) {
    s_slice[i].nrzi_prev = 1;
    hdlc_rx_ctx_reset(&s_slice[i].hdlc);
  }
  s_dedupe_valid = 0;
}

void hdlc_bridge_dbg(uint32_t *ok, uint32_t *bad, uint32_t *bits,
                     uint32_t *abort_n) {
  if (ok) {
    *ok = s_ok;
  }
  if (bad) {
    *bad = s_bad;
  }
  if (bits) {
    *bits = s_bits;
  }
  if (abort_n) {
    *abort_n = s_abort;
  }
}

void hdlc_bridge_dbg_clear(void) {
  s_ok = 0;
  s_bad = 0;
  s_bits = 0;
  s_abort = 0;
  s_dedupe_valid = 0;
  hdlc_rx_dbg_clear();
}

void hdlc_rec_init(struct audio_s *pa) {
  (void)pa;
  hdlc_bridge_reset();
}

static int frame_is_duplicate(const uint8_t *payload, size_t len) {
  uint16_t crc;
  if (payload == NULL || len == 0u) {
    return 0;
  }
  crc = hdlc_crc16(payload, len);
  if (s_dedupe_valid && crc == s_dedupe_crc && len == s_dedupe_len &&
      (s_bits - s_dedupe_bits_at) < 2400u) {
    return 1;
  }
  s_dedupe_crc = crc;
  s_dedupe_len = len;
  s_dedupe_bits_at = s_bits;
  s_dedupe_valid = 1;
  return 0;
}

void hdlc_rec_bit(int chan, int subchan, int slice, int raw, int is_scrambled,
                  int descram_state) {
  unsigned hbit;
  const uint8_t *payload = NULL;
  size_t len = 0;
  hdlc_rx_event_t ev;
  slice_rx_t *sl;

  (void)chan;
  (void)subchan;
  (void)is_scrambled;
  (void)descram_state;

  if (slice < 0 || slice >= MAX_SLICERS) {
    return;
  }
  sl = &s_slice[slice];

  /* NRZI: transition = 0, no transition = 1 (AX.25 / Direwolf). */
  hbit = (raw == sl->nrzi_prev) ? 1u : 0u;
  sl->nrzi_prev = raw;

  /* bitcap only on slice 0 — avoid 9× dump pollution. */
  if (slice == 0) {
    bitcap_push((unsigned)(raw ? 1 : 0), hbit);
  }

  /* Count channel bits once (slice 0) so bits/s stays ≈ baud. */
  if (slice == 0) {
    s_bits++;
  }

  ev = hdlc_rx_ctx_bit(&sl->hdlc, hbit, &payload, &len);
  if (ev == HDLC_RX_FRAME_OK) {
    if (frame_is_duplicate(payload, len)) {
      return;
    }
    s_ok++;
    if (s_frame_cb != NULL && payload != NULL && len > 0) {
      s_frame_cb(payload, len, s_frame_user);
    }
  } else if (ev == HDLC_RX_FRAME_BAD_FCS) {
    s_bad++;
  } else if (ev == HDLC_RX_ABORT) {
    s_abort++;
  }
}

void hdlc_rec_bit_new(int chan, int subchan, int slice, int raw,
                      int is_scrambled, int descram_state,
                      int64_t *pll_nudge_total, int *pll_nudge_count) {
  (void)pll_nudge_total;
  (void)pll_nudge_count;
  hdlc_rec_bit(chan, subchan, slice, raw, is_scrambled, descram_state);
}

int hdlc_rec_gathering(int chan, int subchan, int slice) {
  (void)chan;
  (void)subchan;
  (void)slice;
  return 0;
}

void dcd_change(int chan, int subchan, int slice, int state) {
  (void)chan;
  (void)subchan;
  (void)slice;
  (void)state;
}

int hdlc_rec_data_detect_any(int chan) {
  (void)chan;
  return 0;
}
