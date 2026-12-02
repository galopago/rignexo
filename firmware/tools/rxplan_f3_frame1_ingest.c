/*
 * F3_FRAME1 — BITS1 air log → NRZI polarity A → HDLC destuff + FCS.
 * Exit 0 if ok≥1; exit 2 if ok=0 (documented NO — not a tool crash).
 */

#include "hdlc_frame.h"
#include "nrzi.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int hex_nibble(char c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'a' && c <= 'f') {
    return 10 + (c - 'a');
  }
  if (c >= 'A' && c <= 'F') {
    return 10 + (c - 'A');
  }
  return -1;
}

static int load_bits_hex_from_log(const char *path, uint8_t **bytes_out,
                                  uint32_t *nbytes_out, uint32_t *nbits_out) {
  FILE *fp = fopen(path, "r");
  char line[512];
  uint8_t *buf = NULL;
  size_t cap = 0;
  size_t len = 0;
  uint32_t nbits_hdr = 0;
  int in_bits = 0;

  if (!fp) {
    return -1;
  }
  while (fgets(line, sizeof(line), fp)) {
    if (strncmp(line, "RGNXDBG BITS id=", 16) == 0) {
      const char *p = strstr(line, "nbits=");
      if (p) {
        nbits_hdr = (uint32_t)strtoul(p + 6, NULL, 10);
      }
      in_bits = 1;
      continue;
    }
    if (strncmp(line, "RGNXDBG BITSEND", 15) == 0) {
      break;
    }
    if (strncmp(line, "RGNXDBG BITS note=", 18) == 0) {
      continue;
    }
    if (in_bits && strncmp(line, "RGNXDBG BITS ", 13) == 0) {
      const char *hex = line + 13;
      while (*hex && *hex != '\n' && *hex != '\r') {
        int hi, lo;
        while (*hex == ' ') {
          hex++;
        }
        if (!isxdigit((unsigned char)hex[0]) ||
            !isxdigit((unsigned char)hex[1])) {
          break;
        }
        hi = hex_nibble(hex[0]);
        lo = hex_nibble(hex[1]);
        hex += 2;
        if (len + 1 > cap) {
          size_t ncap = cap ? cap * 2 : 1024;
          uint8_t *nb = (uint8_t *)realloc(buf, ncap);
          if (!nb) {
            free(buf);
            fclose(fp);
            return -2;
          }
          buf = nb;
          cap = ncap;
        }
        buf[len++] = (uint8_t)((hi << 4) | lo);
      }
    }
  }
  fclose(fp);
  if (len == 0 || nbits_hdr == 0) {
    free(buf);
    return -3;
  }
  *bytes_out = buf;
  *nbytes_out = (uint32_t)len;
  *nbits_out = nbits_hdr;
  if (*nbits_out > (*nbytes_out) * 8u) {
    *nbits_out = (*nbytes_out) * 8u;
  }
  return 0;
}

static uint8_t *unpack_msb(const uint8_t *bytes, uint32_t nbits) {
  uint8_t *bits = (uint8_t *)malloc(nbits);
  uint32_t i;
  if (!bits) {
    return NULL;
  }
  for (i = 0; i < nbits; i++) {
    bits[i] = (uint8_t)((bytes[i / 8u] >> (7u - (i % 8u))) & 1u);
  }
  return bits;
}

static void print_hex(const uint8_t *p, size_t n, size_t maxn) {
  size_t i;
  size_t lim = (n < maxn) ? n : maxn;
  for (i = 0; i < lim; i++) {
    printf("%02x", p[i]);
  }
  if (n > maxn) {
    printf("...");
  }
}

int main(int argc, char **argv) {
  const char *path =
      (argc > 1) ? argv[1]
                 : "agent-workspaces/tester/live_logs/"
                   "bits1_stats_20261124_230912.log";
  int invert = 0;
  uint8_t *bytes = NULL;
  uint32_t nbytes = 0, nbits = 0;
  uint8_t *raw = NULL;
  nrzi_dec_t nd;
  hdlc_frame_t rx;
  uint32_t i;
  unsigned prev = 1;
  const uint8_t *payload = NULL;
  size_t plen = 0;
  int printed_ok = 0;

  if (argc > 2 && strcmp(argv[2], "--invert") == 0) {
    invert = 1;
  }

  if (load_bits_hex_from_log(path, &bytes, &nbytes, &nbits) != 0) {
    fprintf(stderr, "ingest_fail path=%s\n", path);
    return 1;
  }
  raw = unpack_msb(bytes, nbits);
  if (!raw) {
    return 1;
  }
  if (invert) {
    for (i = 0; i < nbits; i++) {
      raw[i] = raw[i] ? 0u : 1u;
    }
  }

  printf("rxplan_f3_frame1_ingest path=%s nbits=%lu polarity=%s\n", path,
         (unsigned long)nbits, invert ? "B_inv_raw" : "A_NRZI(raw)");

  memset(&rx, 0, sizeof(rx));
  hdlc_frame_reset(&rx);
  nrzi_dec_init(&nd, prev);
  for (i = 0; i < nbits; i++) {
    unsigned h = nrzi_dec_bit(&nd, raw[i]);
    hdlc_frame_event_t ev = hdlc_frame_bit(&rx, h, &payload, &plen);
    if (ev == HDLC_FRAME_OK && printed_ok < 4) {
      printf("OK_FRAME#%d len=%zu hex=", printed_ok + 1, plen);
      print_hex(payload, plen, 48);
      printf("\n");
      printed_ok++;
    }
  }

  printf("ok=%lu bad_fcs=%lu abort=%lu bits=%lu align_slip=%lu\n",
         (unsigned long)rx.st.ok, (unsigned long)rx.st.bad_fcs,
         (unsigned long)rx.st.abort, (unsigned long)rx.st.bits,
         (unsigned long)rx.st.align_slip);

  if (rx.st.ok >= 1u) {
    printf("frames_from_air_dump=YES\n");
    free(bytes);
    free(raw);
    return 0;
  }
  printf("frames_from_air_dump=NO\n");
  free(bytes);
  free(raw);
  return 2;
}
