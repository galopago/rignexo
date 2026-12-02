/*
 * Minimal AX.25 HDLC framer/deframer for AFSK1200 KISS TNC.
 * SPDX-License-Identifier: GPL-3.0-only
 */
#ifndef PICO_NATIVE_HDLC_H
#define PICO_NATIVE_HDLC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define HDLC_MAX_FRAME 512
#define HDLC_FLAG 0x7E

typedef void (*hdlc_frame_cb)(const uint8_t *data, size_t len, void *user);

typedef struct {
  uint8_t buf[HDLC_MAX_FRAME];
  size_t len;
  uint8_t bit_buf;
  uint8_t bit_count;
  uint8_t ones;
  bool receiving;
  bool last_nrzi;
  uint16_t crc;
  hdlc_frame_cb on_frame;
  void *user;
} hdlc_rx_t;

typedef struct {
  uint8_t out[HDLC_MAX_FRAME * 2];
  size_t out_len;
  uint8_t ones;
  bool nrzi_level;
  uint16_t crc;
} hdlc_tx_t;

void hdlc_rx_init(hdlc_rx_t *rx, hdlc_frame_cb cb, void *user);
void hdlc_rx_bit(hdlc_rx_t *rx, bool bit);

/* Encode complete frame (payload without FCS) into stuffed NRZI bitstream
 * stored as bytes of 8 bits each in tx->out. Returns bit count. */
size_t hdlc_encode_frame(hdlc_tx_t *tx, const uint8_t *payload, size_t len,
                         int leading_flags, int trailing_flags);

uint16_t hdlc_crc_ccitt(const uint8_t *data, size_t len);

#endif
