#include "hdlc_ax25.h"

#include <stdbool.h>
#include <string.h>

uint16_t hdlc_crc16(const uint8_t *data, size_t len) {
  uint16_t crc = 0xFFFFu;
  if (data == NULL) {
    return (uint16_t)~crc;
  }

  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int b = 0; b < 8; b++) {
      if (crc & 1u) {
        crc = (uint16_t)((crc >> 1) ^ 0x8408u);
      } else {
        crc = (uint16_t)(crc >> 1);
      }
    }
  }
  return (uint16_t)~crc;
}

typedef struct {
  uint8_t *out;
  size_t cap;
  size_t nbits;
  unsigned ones;
} bit_writer_t;

static bool bw_push(bit_writer_t *w, unsigned bit, bool stuff) {
  if (w->nbits >= w->cap) {
    return false;
  }
  w->out[w->nbits++] = (uint8_t)(bit & 1u);

  if (!stuff) {
    w->ones = 0;
    return true;
  }

  if (bit) {
    w->ones++;
    if (w->ones == 5u) {
      if (w->nbits >= w->cap) {
        return false;
      }
      w->out[w->nbits++] = 0;
      w->ones = 0;
    }
  } else {
    w->ones = 0;
  }
  return true;
}

static bool bw_byte_raw(bit_writer_t *w, uint8_t byte) {
  for (int i = 0; i < 8; i++) {
    if (!bw_push(w, (byte >> i) & 1u, false)) {
      return false;
    }
  }
  return true;
}

static bool bw_byte_stuffed(bit_writer_t *w, uint8_t byte) {
  for (int i = 0; i < 8; i++) {
    if (!bw_push(w, (byte >> i) & 1u, true)) {
      return false;
    }
  }
  return true;
}

size_t hdlc_tx_build_bits(const uint8_t *payload, size_t payload_len,
                          unsigned opening_flags, unsigned closing_flags,
                          uint8_t *out_bits, size_t out_cap) {
  bit_writer_t w = {.out = out_bits, .cap = out_cap, .nbits = 0, .ones = 0};
  uint16_t fcs;
  unsigned i;

  if (out_bits == NULL || out_cap == 0) {
    return 0;
  }
  if (payload == NULL && payload_len != 0) {
    return 0;
  }

  for (i = 0; i < opening_flags; i++) {
    if (!bw_byte_raw(&w, 0x7Eu)) {
      return 0;
    }
  }

  fcs = hdlc_crc16(payload, payload_len);
  for (i = 0; i < payload_len; i++) {
    if (!bw_byte_stuffed(&w, payload[i])) {
      return 0;
    }
  }
  if (!bw_byte_stuffed(&w, (uint8_t)(fcs & 0xFFu))) {
    return 0;
  }
  if (!bw_byte_stuffed(&w, (uint8_t)((fcs >> 8) & 0xFFu))) {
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

//--------------------------------------------------------------------+
 // HDLC RX streaming (LSB-first) — multi-ctx for A+ slicers
 //--------------------------------------------------------------------

void hdlc_rx_ctx_reset(hdlc_rx_ctx_t *ctx) {
  if (ctx == NULL) {
    return;
  }
  ctx->len = 0;
  ctx->byte = 0;
  ctx->bitcount = 0;
  ctx->ones = 0;
  ctx->in_frame = false;
}

static void hdlc_rx_ctx_retract_bits(hdlc_rx_ctx_t *ctx, unsigned n) {
  while (n > 0u) {
    if (ctx->bitcount == 0u) {
      if (ctx->len == 0u) {
        return;
      }
      ctx->len--;
      ctx->byte = ctx->buf[ctx->len];
      ctx->bitcount = 8u;
    }
    ctx->bitcount--;
    ctx->byte = (uint8_t)(ctx->byte & (uint8_t)((1u << ctx->bitcount) - 1u));
    n--;
  }
}

static void hdlc_rx_ctx_accumulate(hdlc_rx_ctx_t *ctx, unsigned bit) {
  ctx->byte = (uint8_t)(ctx->byte | (bit << ctx->bitcount));
  ctx->bitcount++;
  if (ctx->bitcount >= 8u) {
    if (ctx->len < HDLC_RX_BUF_MAX) {
      ctx->buf[ctx->len++] = ctx->byte;
    }
    ctx->byte = 0;
    ctx->bitcount = 0;
  }
}

static hdlc_rx_event_t hdlc_rx_ctx_deliver(hdlc_rx_ctx_t *ctx,
                                           const uint8_t **payload,
                                           size_t *len) {
  if (ctx->bitcount != 0u) {
    return HDLC_RX_NONE;
  }
  if (ctx->len < 2u) {
    return HDLC_RX_NONE;
  }
  if (ctx->len > HDLC_RX_BUF_MAX) {
    return HDLC_RX_ABORT;
  }

  const size_t body_len = ctx->len - 2u;
  if (body_len > 512u) {
    return HDLC_RX_ABORT;
  }

  const uint16_t calc = hdlc_crc16(ctx->buf, body_len);
  const uint16_t got =
      (uint16_t)ctx->buf[body_len] | ((uint16_t)ctx->buf[body_len + 1u] << 8);

  if (calc != got) {
    return HDLC_RX_FRAME_BAD_FCS;
  }

  if (payload) {
    *payload = ctx->buf;
  }
  if (len) {
    *len = body_len;
  }
  return HDLC_RX_FRAME_OK;
}

hdlc_rx_event_t hdlc_rx_ctx_bit(hdlc_rx_ctx_t *ctx, unsigned bit,
                                const uint8_t **payload, size_t *len) {
  if (ctx == NULL) {
    return HDLC_RX_NONE;
  }

  bit &= 1u;
  if (payload) {
    *payload = NULL;
  }
  if (len) {
    *len = 0;
  }

  if (bit) {
    ctx->ones++;
    if (ctx->ones > 6u) {
      hdlc_rx_ctx_reset(ctx);
      return HDLC_RX_ABORT;
    }
    if (ctx->in_frame && ctx->ones < 6u) {
      hdlc_rx_ctx_accumulate(ctx, 1u);
      if (ctx->len >= HDLC_RX_BUF_MAX && ctx->bitcount == 0u) {
        hdlc_rx_ctx_reset(ctx);
        return HDLC_RX_ABORT;
      }
    }
    return HDLC_RX_NONE;
  }

  if (ctx->ones == 5u) {
    ctx->ones = 0;
    return HDLC_RX_NONE;
  }

  if (ctx->ones == 6u) {
    hdlc_rx_event_t ev = HDLC_RX_NONE;
    if (ctx->in_frame) {
      hdlc_rx_ctx_retract_bits(ctx, 6u);
      ev = hdlc_rx_ctx_deliver(ctx, payload, len);
    }
    ctx->ones = 0;
    ctx->in_frame = true;
    ctx->len = 0;
    ctx->byte = 0;
    ctx->bitcount = 0;
    return ev;
  }

  ctx->ones = 0;
  if (ctx->in_frame) {
    hdlc_rx_ctx_accumulate(ctx, 0u);
    if (ctx->len >= HDLC_RX_BUF_MAX && ctx->bitcount == 0u) {
      hdlc_rx_ctx_reset(ctx);
      return HDLC_RX_ABORT;
    }
  }
  return HDLC_RX_NONE;
}

//--------------------------------------------------------------------+
 // Legacy single-stream wrappers (dbg tallies for non-DW callers)
 //--------------------------------------------------------------------

static hdlc_rx_ctx_t s_rx;
static hdlc_rx_dbg_t s_dbg;

void hdlc_rx_dbg_get(hdlc_rx_dbg_t *out) {
  if (out) {
    *out = s_dbg;
  }
}

void hdlc_rx_dbg_clear(void) {
  memset(&s_dbg, 0, sizeof(s_dbg));
}

void hdlc_rx_reset(void) {
  hdlc_rx_ctx_reset(&s_rx);
}

hdlc_rx_event_t hdlc_rx_bit(unsigned bit, const uint8_t **payload, size_t *len) {
  hdlc_rx_event_t ev;

  s_dbg.bits++;
  ev = hdlc_rx_ctx_bit(&s_rx, bit, payload, len);
  if (ev == HDLC_RX_FRAME_OK) {
    s_dbg.ok++;
  } else if (ev == HDLC_RX_FRAME_BAD_FCS) {
    s_dbg.bad_fcs++;
  } else if (ev == HDLC_RX_ABORT) {
    s_dbg.abort++;
  } else if (ev == HDLC_RX_NONE && s_rx.bitcount != 0u && s_rx.ones == 0u &&
             s_rx.in_frame) {
    /* align_slip only on flag-close path with partial byte — kept best-effort */
    (void)0;
  }
  return ev;
}
