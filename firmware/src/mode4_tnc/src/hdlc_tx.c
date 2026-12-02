/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "hdlc_tx.h"

#include <string.h>

/* AX.25 / HDLC FCS: CRC-16-CCITT reflected (poly 0x8408), init/xor 0xFFFF */
static uint16_t crc_update(uint16_t crc, uint8_t data) {
  crc ^= data;
  for (int i = 0; i < 8; i++) {
    if (crc & 1) {
      crc = (crc >> 1) ^ 0x8408;
    } else {
      crc >>= 1;
    }
  }
  return crc;
}

uint16_t hdlc_crc_ccitt(const uint8_t *data, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; i++) {
    crc = crc_update(crc, data[i]);
  }
  return crc ^ 0xFFFF;
}

void hdlc_rx_init(hdlc_rx_t *rx, hdlc_frame_cb cb, void *user) {
  memset(rx, 0, sizeof(*rx));
  rx->on_frame = cb;
  rx->user = user;
  rx->last_nrzi = true;
  rx->crc = 0xFFFF;
}

static void hdlc_rx_byte(hdlc_rx_t *rx, uint8_t b) {
  if (rx->len < HDLC_MAX_FRAME) {
    rx->buf[rx->len++] = b;
    rx->crc = crc_update(rx->crc, b);
  } else {
    rx->receiving = false;
  }
}

void hdlc_rx_bit(hdlc_rx_t *rx, bool raw_bit) {
  /* NRZI: transition = 0, no transition = 1 */
  bool data_bit = (raw_bit == rx->last_nrzi);
  rx->last_nrzi = raw_bit;

  if (data_bit) {
    rx->ones++;
    if (rx->ones > 6) {
      /* seven 1s = abort */
      rx->receiving = false;
      rx->ones = 0;
      rx->bit_count = 0;
      rx->bit_buf = 0;
      return;
    }
  } else {
    if (rx->ones == 5) {
      /* bit stuffing — discard stuffed 0 */
      rx->ones = 0;
      return;
    }
    if (rx->ones == 6) {
      /* FLAG */
      if (rx->receiving && rx->len >= 4) {
        uint16_t frame_crc = (uint16_t)rx->buf[rx->len - 2] |
                             ((uint16_t)rx->buf[rx->len - 1] << 8);
        uint16_t calc = hdlc_crc_ccitt(rx->buf, rx->len - 2);
        if (calc == frame_crc && rx->on_frame) {
          rx->on_frame(rx->buf, rx->len - 2, rx->user);
        }
      }
      rx->receiving = true;
      rx->len = 0;
      rx->bit_count = 0;
      rx->bit_buf = 0;
      rx->ones = 0;
      rx->crc = 0xFFFF;
      return;
    }
    rx->ones = 0;
  }

  if (!rx->receiving) {
    return;
  }

  /* LSB first */
  if (data_bit) {
    rx->bit_buf |= (uint8_t)(1u << rx->bit_count);
  }
  rx->bit_count++;
  if (rx->bit_count >= 8) {
    hdlc_rx_byte(rx, rx->bit_buf);
    rx->bit_buf = 0;
    rx->bit_count = 0;
  }
}

static void hdlc_tx_raw_bit(hdlc_tx_t *tx, bool bit) {
  size_t byte_i = tx->out_len / 8;
  size_t bit_i = tx->out_len % 8;
  if (byte_i >= sizeof(tx->out)) {
    return;
  }
  if (bit) {
    tx->out[byte_i] |= (uint8_t)(1u << bit_i);
  } else {
    tx->out[byte_i] &= (uint8_t)~(1u << bit_i);
  }
  tx->out_len++;
}

static void hdlc_tx_nrzi_bit(hdlc_tx_t *tx, bool data_bit) {
  if (!data_bit) {
    tx->nrzi_level = !tx->nrzi_level;
  }
  hdlc_tx_raw_bit(tx, tx->nrzi_level);

  if (data_bit) {
    tx->ones++;
    if (tx->ones == 5) {
      /* stuff a 0 */
      tx->nrzi_level = !tx->nrzi_level;
      hdlc_tx_raw_bit(tx, tx->nrzi_level);
      tx->ones = 0;
    }
  } else {
    tx->ones = 0;
  }
}

static void hdlc_tx_flag(hdlc_tx_t *tx) {
  const uint8_t flag = HDLC_FLAG;
  tx->ones = 0;
  for (int i = 0; i < 8; i++) {
    bool b = (flag >> i) & 1;
    if (!b) {
      tx->nrzi_level = !tx->nrzi_level;
    }
    hdlc_tx_raw_bit(tx, tx->nrzi_level);
    /* flags are not stuffed */
  }
  tx->ones = 0;
}

static void hdlc_tx_data_byte(hdlc_tx_t *tx, uint8_t b) {
  for (int i = 0; i < 8; i++) {
    hdlc_tx_nrzi_bit(tx, (b >> i) & 1);
  }
}

size_t hdlc_encode_frame(hdlc_tx_t *tx, const uint8_t *payload, size_t len,
                         int leading_flags, int trailing_flags) {
  memset(tx->out, 0, sizeof(tx->out));
  tx->out_len = 0;
  tx->ones = 0;
  tx->nrzi_level = true;

  for (int i = 0; i < leading_flags; i++) {
    hdlc_tx_flag(tx);
  }

  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; i++) {
    crc = crc_update(crc, payload[i]);
    hdlc_tx_data_byte(tx, payload[i]);
  }
  crc ^= 0xFFFF;
  hdlc_tx_data_byte(tx, (uint8_t)(crc & 0xFF));
  hdlc_tx_data_byte(tx, (uint8_t)((crc >> 8) & 0xFF));

  for (int i = 0; i < trailing_flags; i++) {
    hdlc_tx_flag(tx);
  }

  return tx->out_len; /* bit count */
}
