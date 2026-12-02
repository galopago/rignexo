/*
 * F3_FRAME1 — HDLC RX (destuff + FCS) and TX bit builder for vectors.
 * Same conventions as src/hdlc_ax25.c (LSB-first).
 */

#include "hdlc_frame.h"

#include <stddef.h>
#include <string.h>

uint16_t hdlc_frame_crc16(const uint8_t *data, size_t len) {
  uint16_t crc = 0xFFFFu;
  size_t i;
  if (data == NULL) {
    return (uint16_t)~crc;
  }
  for (i = 0; i < len; i++) {
    int b;
    crc ^= data[i];
    for (b = 0; b < 8; b++) {
      if (crc & 1u) {
        crc = (uint16_t)((crc >> 1) ^ 0x8408u);
      } else {
        crc = (uint16_t)(crc >> 1);
      }
    }
  }
  return (uint16_t)~crc;
}

void hdlc_frame_reset(hdlc_frame_t *f) {
  if (f == NULL) {
    return;
  }
  f->len = 0;
  f->byte = 0;
  f->bitcount = 0;
  f->ones = 0;
  f->in_frame = 0;
}

static void retract_bits(hdlc_frame_t *f, unsigned n) {
  while (n > 0u) {
    if (f->bitcount == 0u) {
      if (f->len == 0u) {
        return;
      }
      f->len--;
      f->byte = f->buf[f->len];
      f->bitcount = 8u;
    }
    f->bitcount--;
    f->byte = (uint8_t)(f->byte & (uint8_t)((1u << f->bitcount) - 1u));
    n--;
  }
}

static void accumulate(hdlc_frame_t *f, unsigned bit) {
  f->byte = (uint8_t)(f->byte | (bit << f->bitcount));
  f->bitcount++;
  if (f->bitcount >= 8u) {
    if (f->len < sizeof(f->buf)) {
      f->buf[f->len++] = f->byte;
    }
    f->byte = 0;
    f->bitcount = 0;
  }
}

static hdlc_frame_event_t deliver(hdlc_frame_t *f, const uint8_t **payload,
                                  size_t *len) {
  size_t body_len;
  uint16_t calc;
  uint16_t got;

  if (f->bitcount != 0u) {
    f->st.align_slip++;
    return HDLC_FRAME_NONE;
  }
  if (f->len < 2u) {
    return HDLC_FRAME_NONE;
  }
  body_len = f->len - 2u;
  if (body_len > 512u) {
    f->st.abort++;
    return HDLC_FRAME_ABORT;
  }
  calc = hdlc_frame_crc16(f->buf, body_len);
  got = (uint16_t)f->buf[body_len] | ((uint16_t)f->buf[body_len + 1u] << 8);
  if (calc != got) {
    f->st.bad_fcs++;
    return HDLC_FRAME_BAD_FCS;
  }
  if (payload) {
    *payload = f->buf;
  }
  if (len) {
    *len = body_len;
  }
  f->st.ok++;
  return HDLC_FRAME_OK;
}

hdlc_frame_event_t hdlc_frame_bit(hdlc_frame_t *f, unsigned bit,
                                  const uint8_t **payload, size_t *len) {
  bit &= 1u;
  if (payload) {
    *payload = NULL;
  }
  if (len) {
    *len = 0;
  }
  if (f == NULL) {
    return HDLC_FRAME_NONE;
  }
  f->st.bits++;

  if (bit) {
    f->ones++;
    if (f->ones > 6u) {
      hdlc_frame_reset(f);
      f->st.abort++;
      return HDLC_FRAME_ABORT;
    }
    if (f->in_frame && f->ones < 6u) {
      accumulate(f, 1u);
      if (f->len >= sizeof(f->buf) && f->bitcount == 0u) {
        hdlc_frame_reset(f);
        f->st.abort++;
        return HDLC_FRAME_ABORT;
      }
    }
    return HDLC_FRAME_NONE;
  }

  if (f->ones == 5u) {
    f->ones = 0;
    return HDLC_FRAME_NONE; /* stuffed 0 */
  }
  if (f->ones == 6u) {
    hdlc_frame_event_t ev = HDLC_FRAME_NONE;
    if (f->in_frame) {
      retract_bits(f, 6u);
      ev = deliver(f, payload, len);
    }
    f->ones = 0;
    f->in_frame = 1;
    f->len = 0;
    f->byte = 0;
    f->bitcount = 0;
    return ev;
  }

  f->ones = 0;
  if (f->in_frame) {
    accumulate(f, 0u);
    if (f->len >= sizeof(f->buf) && f->bitcount == 0u) {
      hdlc_frame_reset(f);
      f->st.abort++;
      return HDLC_FRAME_ABORT;
    }
  }
  return HDLC_FRAME_NONE;
}

/* ---- TX builder (vectors) ---- */

typedef struct {
  uint8_t *out;
  size_t cap;
  size_t nbits;
  unsigned ones;
} bw_t;

static int bw_push(bw_t *w, unsigned bit, int stuff) {
  if (w->nbits >= w->cap) {
    return 0;
  }
  w->out[w->nbits++] = (uint8_t)(bit & 1u);
  if (!stuff) {
    w->ones = 0;
    return 1;
  }
  if (bit) {
    w->ones++;
    if (w->ones == 5u) {
      if (w->nbits >= w->cap) {
        return 0;
      }
      w->out[w->nbits++] = 0;
      w->ones = 0;
    }
  } else {
    w->ones = 0;
  }
  return 1;
}

static int bw_byte_raw(bw_t *w, uint8_t byte) {
  int i;
  for (i = 0; i < 8; i++) {
    if (!bw_push(w, (byte >> i) & 1u, 0)) {
      return 0;
    }
  }
  return 1;
}

static int bw_byte_stuffed(bw_t *w, uint8_t byte) {
  int i;
  for (i = 0; i < 8; i++) {
    if (!bw_push(w, (byte >> i) & 1u, 1)) {
      return 0;
    }
  }
  return 1;
}

size_t hdlc_frame_tx_build_bits(const uint8_t *payload, size_t payload_len,
                                unsigned opening_flags, unsigned closing_flags,
                                uint8_t *out_bits, size_t out_cap) {
  bw_t w;
  uint16_t fcs;
  unsigned i;
  size_t j;

  if (out_bits == NULL || out_cap == 0) {
    return 0;
  }
  w.out = out_bits;
  w.cap = out_cap;
  w.nbits = 0;
  w.ones = 0;

  for (i = 0; i < opening_flags; i++) {
    if (!bw_byte_raw(&w, 0x7Eu)) {
      return 0;
    }
  }
  fcs = hdlc_frame_crc16(payload, payload_len);
  for (j = 0; j < payload_len; j++) {
    if (!bw_byte_stuffed(&w, payload[j])) {
      return 0;
    }
  }
  if (!bw_byte_stuffed(&w, (uint8_t)(fcs & 0xFFu)) ||
      !bw_byte_stuffed(&w, (uint8_t)((fcs >> 8) & 0xFFu))) {
    return 0;
  }
  w.ones = 0;
  for (i = 0; i < closing_flags; i++) {
    if (!bw_byte_raw(&w, 0x7Eu)) {
      return 0;
    }
  }
  return w.nbits;
}
