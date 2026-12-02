/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "kiss.h"

#include <string.h>

void kiss_parser_init(kiss_parser_t *p, kiss_data_cb cb, void *user) {
  memset(p, 0, sizeof(*p));
  p->on_data = cb;
  p->user = user;
  p->params.txdelay = 50;  /* 500 ms */
  p->params.p = 63;
  p->params.slottime = 10;
  p->params.txtail = 5;
  p->params.fullduplex = 0;
}

void kiss_parser_byte(kiss_parser_t *p, uint8_t b) {
  if (b == KISS_FEND) {
    if (p->in_frame && p->len >= 1) {
      uint8_t cmd = p->buf[0] & 0x0F;
      if (cmd == KISS_CMD_DATA && p->len > 1 && p->on_data) {
        p->on_data(p->buf + 1, p->len - 1, p->user);
      } else if (cmd == KISS_CMD_TXDELAY && p->len >= 2) {
        p->params.txdelay = p->buf[1];
      } else if (cmd == KISS_CMD_P && p->len >= 2) {
        p->params.p = p->buf[1];
      } else if (cmd == KISS_CMD_SLOTTIME && p->len >= 2) {
        p->params.slottime = p->buf[1];
      } else if (cmd == KISS_CMD_TXTAIL && p->len >= 2) {
        p->params.txtail = p->buf[1];
      } else if (cmd == KISS_CMD_FULLDUP && p->len >= 2) {
        p->params.fullduplex = p->buf[1];
      } else if ((p->buf[0] & 0xFF) == KISS_CMD_RETURN) {
        /* host asked to leave KISS — ignored in KISS-only firmware */
      }
    }
    p->in_frame = true;
    p->len = 0;
    p->escaped = false;
    return;
  }

  if (!p->in_frame) {
    return;
  }

  if (p->escaped) {
    p->escaped = false;
    if (b == KISS_TFEND) {
      b = KISS_FEND;
    } else if (b == KISS_TFESC) {
      b = KISS_FESC;
    } else {
      p->in_frame = false;
      return;
    }
  } else if (b == KISS_FESC) {
    p->escaped = true;
    return;
  }

  if (p->len < sizeof(p->buf)) {
    p->buf[p->len++] = b;
  } else {
    p->in_frame = false;
  }
}

size_t kiss_encode_data(uint8_t *out, size_t out_max, const uint8_t *data,
                        size_t len) {
  size_t n = 0;
  if (out_max < 3) {
    return 0;
  }
  out[n++] = KISS_FEND;
  out[n++] = KISS_CMD_DATA;
  for (size_t i = 0; i < len; i++) {
    uint8_t b = data[i];
    if (b == KISS_FEND || b == KISS_FESC) {
      if (n + 2 >= out_max) {
        return 0;
      }
      out[n++] = KISS_FESC;
      out[n++] = (b == KISS_FEND) ? KISS_TFEND : KISS_TFESC;
    } else {
      if (n + 1 >= out_max) {
        return 0;
      }
      out[n++] = b;
    }
  }
  if (n + 1 >= out_max) {
    return 0;
  }
  out[n++] = KISS_FEND;
  return n;
}
