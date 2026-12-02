/*
 * D52 BITCAP — finite raw/hdlc bit window for L2 discrimination.
 * Default: stop-at-full after ARM (coherent window).
 * CDC dump lives in afsk_bell202 (core0 + TinyUSB); this file is host-safe.
 */

#include "bitcap.h"

#include <stdio.h>
#include <string.h>

#define BITCAP_NBYTES ((BITCAP_NBITS + 7u) / 8u)

static uint8_t s_raw[BITCAP_NBYTES];
static uint8_t s_hdlc[BITCAP_NBYTES];
static volatile uint32_t s_n;
static volatile bool s_arm;
static volatile bool s_dump_req;

static void bitcap_pack_bit(uint8_t *buf, uint32_t idx, unsigned bit) {
  const uint32_t bi = idx / 8u;
  const uint32_t sh = 7u - (idx % 8u);
  if (bit & 1u) {
    buf[bi] = (uint8_t)(buf[bi] | (uint8_t)(1u << sh));
  }
}

void bitcap_arm(void) {
  memset(s_raw, 0, sizeof(s_raw));
  memset(s_hdlc, 0, sizeof(s_hdlc));
  s_n = 0;
  s_dump_req = false;
  s_arm = true;
}

void bitcap_disarm(void) {
  s_arm = false;
}

bool bitcap_armed(void) {
  return s_arm;
}

uint32_t bitcap_n(void) {
  return s_n;
}

void bitcap_push(unsigned raw_bit, unsigned hdlc_bit) {
  uint32_t n;

  if (!s_arm) {
    return;
  }
  n = s_n;
  if (n >= BITCAP_NBITS) {
    s_arm = false;
    return;
  }
  bitcap_pack_bit(s_raw, n, raw_bit);
  bitcap_pack_bit(s_hdlc, n, hdlc_bit);
  n++;
  s_n = n;
  if (n >= BITCAP_NBITS) {
    s_arm = false; /* stop-at-full */
  }
}

void bitcap_request_dump(void) {
  s_dump_req = true;
}

bool bitcap_dump_pending(void) {
  return s_dump_req;
}

void bitcap_clear_dump_req(void) {
  s_dump_req = false;
}

void bitcap_get(const uint8_t **raw, const uint8_t **hdlc, uint32_t *nbits) {
  if (raw) {
    *raw = s_raw;
  }
  if (hdlc) {
    *hdlc = s_hdlc;
  }
  if (nbits) {
    *nbits = s_n;
  }
}

static void bitcap_hex_line(char *out, size_t out_sz, const uint8_t *data,
                            uint32_t nbytes) {
  static const char H[] = "0123456789abcdef";
  size_t o = 0;
  uint32_t i;

  for (i = 0; i < nbytes && (o + 2u) < out_sz; i++) {
    out[o++] = H[(data[i] >> 4) & 0xFu];
    out[o++] = H[data[i] & 0xFu];
  }
  out[o] = '\0';
}

static void bitcap_host_layer(FILE *fp, const char *name, const uint8_t *buf,
                              uint32_t nbits) {
  const uint32_t nbytes = (nbits + 7u) / 8u;
  uint32_t off = 0;

  while (off < nbytes) {
    uint32_t chunk = nbytes - off;
    char hex[65];
    if (chunk > 32u) {
      chunk = 32u;
    }
    bitcap_hex_line(hex, sizeof(hex), buf + off, chunk);
    fprintf(fp, "RGNXDBG BIT%s %s\n", name, hex);
    off += chunk;
  }
}

void bitcap_host_write_hex(void *file, const char *tag) {
  FILE *fp = (FILE *)file;
  const uint32_t n = s_n;

  (void)tag;
  if (!fp) {
    return;
  }
  fprintf(fp, "RGNXDBG BITCAP raw_n=%lu hdlc_n=%lu fs_bit=1200 cap=%lu\n",
          (unsigned long)n, (unsigned long)n, (unsigned long)BITCAP_NBITS);
  bitcap_host_layer(fp, "raw", s_raw, n);
  bitcap_host_layer(fp, "hdlc", s_hdlc, n);
  fprintf(fp, "RGNXDBG BITEND\n");
}
