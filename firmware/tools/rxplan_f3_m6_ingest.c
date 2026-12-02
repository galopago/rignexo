/*
 * F3_M6 — ingest RGNXDBG BITS hex from a BITS1 air log → NRZI quality A/B.
 *
 * Usage: rxplan_f3_m6_ingest [log_path]
 */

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

/* Unpack MSB-first bytes into 0/1 bits. */
static uint8_t *unpack_bits(const uint8_t *bytes, uint32_t nbytes,
                            uint32_t nbits) {
  uint8_t *bits = (uint8_t *)malloc(nbits);
  uint32_t i;
  (void)nbytes;
  if (!bits) {
    return NULL;
  }
  for (i = 0; i < nbits; i++) {
    const uint32_t bi = i / 8u;
    const uint32_t sh = 7u - (i % 8u);
    bits[i] = (uint8_t)((bytes[bi] >> sh) & 1u);
  }
  return bits;
}

static uint8_t *invert_bits(const uint8_t *in, uint32_t n) {
  uint8_t *out = (uint8_t *)malloc(n);
  uint32_t i;
  if (!out) {
    return NULL;
  }
  for (i = 0; i < n; i++) {
    out[i] = in[i] ? 0u : 1u;
  }
  return out;
}

static uint8_t *nrzi_decode_stream(const uint8_t *raw, uint32_t n,
                                   unsigned prev) {
  nrzi_dec_t d;
  uint8_t *h = (uint8_t *)malloc(n);
  uint32_t i;
  if (!h) {
    return NULL;
  }
  nrzi_dec_init(&d, prev);
  for (i = 0; i < n; i++) {
    h[i] = (uint8_t)nrzi_dec_bit(&d, raw[i]);
  }
  return h;
}

static void print_quality(const char *pol, const nrzi_quality_t *q) {
  printf("polarity=%s bits_n=%lu flag_n=%lu abort_n=%lu gap_n=%lu "
         "gap_mod8_bad=%lu gap_mod8_bad_pct=%.1f\n",
         pol, (unsigned long)q->bits_n, (unsigned long)q->flag_n,
         (unsigned long)q->abort_n, (unsigned long)q->gap_n,
         (unsigned long)q->gap_mod8_bad, (double)q->gap_mod8_bad_pct);
}

/*
 * Verdict heuristic (documented — not marketing):
 * YES: flag_n>=2 and gap_mod8_bad_pct < 40 and not all-abort noise
 * NO: flag_n==0 or gap_mod8_bad_pct > 90 with gap_n>=2
 * else UNCLEAR
 */
static const char *verdict(const nrzi_quality_t *a, const nrzi_quality_t *b) {
  const nrzi_quality_t *best = a;
  if (b->flag_n > a->flag_n) {
    best = b;
  } else if (b->flag_n == a->flag_n && b->gap_mod8_bad_pct < a->gap_mod8_bad_pct) {
    best = b;
  }
  if (best->flag_n == 0u) {
    return "NO";
  }
  if (best->flag_n >= 2u && best->gap_n >= 1u &&
      best->gap_mod8_bad_pct < 40.0f && best->abort_n < best->bits_n / 20u) {
    return "YES";
  }
  if (best->flag_n >= 1u && best->gap_mod8_bad_pct > 90.0f) {
    return "NO";
  }
  return "UNCLEAR";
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

int main(int argc, char **argv) {
  const char *path =
      (argc > 1) ? argv[1]
                 : "agent-workspaces/tester/live_logs/"
                   "bits1_stats_20261124_230912.log";
  uint8_t *bytes = NULL;
  uint32_t nbytes = 0, nbits = 0;
  uint8_t *raw = NULL;
  uint8_t *raw_inv = NULL;
  uint8_t *hdlc_a = NULL;
  uint8_t *hdlc_b = NULL;
  nrzi_quality_t qa, qb;
  const char *v;

  if (load_bits_hex_from_log(path, &bytes, &nbytes, &nbits) != 0) {
    fprintf(stderr, "ingest_fail path=%s\n", path);
    return 1;
  }
  printf("rxplan_f3_m6_ingest path=%s nbytes=%lu nbits=%lu\n", path,
         (unsigned long)nbytes, (unsigned long)nbits);

  raw = unpack_bits(bytes, nbytes, nbits);
  raw_inv = invert_bits(raw, nbits);
  if (!raw || !raw_inv) {
    fprintf(stderr, "oom\n");
    return 2;
  }
  /* A: NRZI(raw). B1: NRZI(~raw) — often ≈A (NRZI absorbs channel invert). */
  hdlc_a = nrzi_decode_stream(raw, nbits, 1);
  hdlc_b = nrzi_decode_stream(raw_inv, nbits, 1);
  if (!hdlc_a || !hdlc_b) {
    fprintf(stderr, "oom\n");
    return 2;
  }

  {
    nrzi_quality_t q_raw_inv;
    uint8_t *hdlc_flip = invert_bits(hdlc_a, nbits);
    nrzi_quality_t q_flip;

    nrzi_quality_scan(hdlc_a, nbits, &qa);
    nrzi_quality_scan(hdlc_b, nbits, &q_raw_inv);
    print_quality("A_NRZI(raw)", &qa);
    print_quality("B_NRZI(~raw)", &q_raw_inv);

    if (!hdlc_flip) {
      fprintf(stderr, "oom\n");
      return 2;
    }
    nrzi_quality_scan(hdlc_flip, nbits, &q_flip);
    print_quality("C_invert_after_NRZI", &q_flip);
    /* Meaningful polarity for HDLC flag sense = A vs C. */
    qb = q_flip;
    v = verdict(&qa, &qb);
    printf("decoder_grade=%s\n", v);
    printf("note=A_vs_B_NRZI(~raw) often similar; gate uses A vs "
           "C_invert_after_NRZI; BITS1 rate≠decoder claim\n");
    free(hdlc_flip);
  }

  free(bytes);
  free(raw);
  free(raw_inv);
  free(hdlc_a);
  free(hdlc_b);
  return 0;
}
