/*
 * D83 — OpenTNC demod-4 offline on AIRREC (host gcc).
 * Feed: WAV/u16 → resample to 38400 → avg×4 → biquad×3 → HDLC.
 */

#include "otnc_rx.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  unsigned n;
} frames_t;

static frames_t s_frames;

static void on_frame(const uint8_t *payload, size_t len, void *user) {
  frames_t *f = (frames_t *)user;
  (void)payload;
  (void)len;
  f->n++;
}

static int read_wav_mono_s16(const char *path, int16_t **out, unsigned *nframes,
                             unsigned *rate) {
  FILE *fp = fopen(path, "rb");
  uint8_t hdr[12];
  uint16_t fmt = 0, ch = 0, bps = 0;
  uint32_t sr = 0, data_sz = 0;
  int16_t *buf;
  size_t nsamp;

  if (!fp) {
    return -1;
  }
  if (fread(hdr, 1, 12, fp) != 12 || memcmp(hdr, "RIFF", 4) != 0 ||
      memcmp(hdr + 8, "WAVE", 4) != 0) {
    fclose(fp);
    return -2;
  }
  for (;;) {
    uint8_t chdr[8];
    uint32_t csz;
    if (fread(chdr, 1, 8, fp) != 8) {
      fclose(fp);
      return -3;
    }
    csz = (uint32_t)chdr[4] | ((uint32_t)chdr[5] << 8) |
          ((uint32_t)chdr[6] << 16) | ((uint32_t)chdr[7] << 24);
    if (memcmp(chdr, "fmt ", 4) == 0) {
      uint8_t fmtb[16];
      if (csz < 16 || fread(fmtb, 1, 16, fp) != 16) {
        fclose(fp);
        return -4;
      }
      if (csz > 16) {
        fseek(fp, (long)(csz - 16), SEEK_CUR);
      }
      fmt = (uint16_t)fmtb[0] | ((uint16_t)fmtb[1] << 8);
      ch = (uint16_t)fmtb[2] | ((uint16_t)fmtb[3] << 8);
      sr = (uint32_t)fmtb[4] | ((uint32_t)fmtb[5] << 8) |
           ((uint32_t)fmtb[6] << 16) | ((uint32_t)fmtb[7] << 24);
      bps = (uint16_t)fmtb[14] | ((uint16_t)fmtb[15] << 8);
    } else if (memcmp(chdr, "data", 4) == 0) {
      data_sz = csz;
      break;
    } else {
      fseek(fp, (long)csz + (csz & 1u), SEEK_CUR);
    }
  }
  if (fmt != 1 || ch < 1 || bps != 16 || data_sz < 2) {
    fclose(fp);
    return -5;
  }
  nsamp = data_sz / (size_t)(2u * ch);
  buf = (int16_t *)malloc(nsamp * sizeof(int16_t));
  if (!buf) {
    fclose(fp);
    return -6;
  }
  for (size_t i = 0; i < nsamp; i++) {
    int16_t frame[8];
    if (fread(frame, 2, ch, fp) != ch) {
      free(buf);
      fclose(fp);
      return -7;
    }
    buf[i] = frame[0];
  }
  fclose(fp);
  *out = buf;
  *nframes = (unsigned)nsamp;
  *rate = sr;
  return 0;
}

static int read_u16_adc(const char *path, int16_t **out, unsigned *nframes) {
  FILE *fp = fopen(path, "rb");
  uint16_t *raw = NULL;
  int16_t *pcm = NULL;
  long sz;
  size_t n, i;

  if (!fp) {
    return -1;
  }
  if (fseek(fp, 0, SEEK_END) != 0) {
    fclose(fp);
    return -2;
  }
  sz = ftell(fp);
  if (sz < 2 || (sz & 1)) {
    fclose(fp);
    return -3;
  }
  rewind(fp);
  n = (size_t)sz / 2u;
  raw = (uint16_t *)malloc(n * sizeof(uint16_t));
  pcm = (int16_t *)malloc(n * sizeof(int16_t));
  if (!raw || !pcm) {
    free(raw);
    free(pcm);
    fclose(fp);
    return -4;
  }
  if (fread(raw, 2, n, fp) != n) {
    free(raw);
    free(pcm);
    fclose(fp);
    return -5;
  }
  fclose(fp);
  for (i = 0; i < n; i++) {
    pcm[i] = (int16_t)(raw[i] & 0xFFFu);
  }
  free(raw);
  *out = pcm;
  *nframes = (unsigned)n;
  return 0;
}

static int path_is_u16(const char *path) {
  size_t n;
  if (!path) {
    return 0;
  }
  n = strlen(path);
  return (n >= 4 && strcmp(path + n - 4, ".u16") == 0) ? 1 : 0;
}

static void feed_to_otnc(const int16_t *pcm, unsigned n, unsigned rate,
                          FILE *dump) {
  const unsigned dst = (unsigned)OTNC_ADC_RATE_HZ;
  unsigned i;
  int16_t *block;
  unsigned n_out;
  unsigned feed_n;

  if (rate == dst) {
    n_out = n;
    block = (int16_t *)malloc((size_t)n_out * sizeof(int16_t));
    if (!block) {
      return;
    }
    memcpy(block, pcm, (size_t)n_out * sizeof(int16_t));
  } else {
    const double scale = (double)rate / (double)dst;
    n_out = (unsigned)((double)n / scale);
    block = (int16_t *)malloc((size_t)n_out * sizeof(int16_t));
    if (!block) {
      return;
    }
    for (i = 0; i < n_out; i++) {
      const double pos = (double)i * scale;
      unsigned i0 = (unsigned)pos;
      unsigned i1;
      double frac;
      float s0, s1, y;
      int32_t v;
      if (i0 >= n) {
        i0 = n - 1u;
      }
      i1 = i0 + 1u;
      if (i1 >= n) {
        i1 = n - 1u;
      }
      frac = pos - (double)i0;
      s0 = (float)pcm[i0];
      s1 = (float)pcm[i1];
      y = s0 + (float)frac * (s1 - s0);
      v = (int32_t)lroundf(y);
      if (v < -32768) {
        v = -32768;
      }
      if (v > 32767) {
        v = 32767;
      }
      block[i] = (int16_t)v;
    }
  }

  /* Bytes that enter handle_block, before the in-place average. */
  feed_n = n_out - (n_out % (unsigned)OTNC_OVERSAMPLING);
  if (dump != NULL) {
    size_t wr = fwrite(block, sizeof(int16_t), feed_n, dump);
    printf("otnc_s1 dump_bytes=%lu samples=%u\n",
           (unsigned long)(wr * sizeof(int16_t)), feed_n);
    if (wr != feed_n) {
      fprintf(stderr, "dump_short wr=%lu feed_n=%u\n", (unsigned long)wr,
              feed_n);
    }
  }

  /* OpenTNC handle_samples: avg×4 in place, then Demodulate. */
  otnc_rx_handle_block(block, feed_n);
  free(block);
}

int main(int argc, char **argv) {
  const char *path = NULL;
  const char *dump_path = NULL;
  int16_t *pcm = NULL;
  unsigned n = 0, rate = 0;
  uint32_t ok = 0, bad = 0, bits = 0, abort_n = 0;
  int rc;
  int i;
  int u16;
  FILE *dump = NULL;

  for (i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--dump-int16") == 0 && (i + 1) < argc) {
      dump_path = argv[++i];
    } else if (path == NULL) {
      path = argv[i];
    }
  }
  if (path == NULL) {
    path = "agent-workspaces/tester/live_logs/airrec_20261126_040303.wav";
  }

  u16 = path_is_u16(path);
  if (u16) {
    rate = 26400;
    rc = read_u16_adc(path, &pcm, &n);
    if (rc != 0) {
      fprintf(stderr, "u16_open_fail=%d path=%s\n", rc, path);
      return 2;
    }
  } else {
    rc = read_wav_mono_s16(path, &pcm, &n, &rate);
    if (rc != 0) {
      fprintf(stderr, "wav_open_fail=%d path=%s\n", rc, path);
      return 2;
    }
    /* Map pcm16 → 12-bit midscale like device ADC domain. */
    for (unsigned k = 0; k < n; k++) {
      int32_t v = ((int32_t)pcm[k] / 16) + 2048;
      if (v < 0) {
        v = 0;
      }
      if (v > 4095) {
        v = 4095;
      }
      pcm[k] = (int16_t)v;
    }
  }

  memset(&s_frames, 0, sizeof(s_frames));
  otnc_rx_init(on_frame, &s_frames);
  if (dump_path != NULL) {
    dump = fopen(dump_path, "wb");
    if (dump == NULL) {
      fprintf(stderr, "dump_open_fail path=%s\n", dump_path);
      free(pcm);
      return 2;
    }
  }
  feed_to_otnc(pcm, n, rate, dump);
  if (dump != NULL) {
    fclose(dump);
  }
  free(pcm);

  otnc_rx_dbg_get(&ok, &bad, &bits, &abort_n);
  printf("otnc_s1 %s=%s rate_in=%u profile=demod4\n", u16 ? "u16" : "wav", path,
         rate);
  printf("otnc_s1 ok=%lu bad_fcs=%lu bits=%lu abort=%lu frames_cb=%u\n",
         (unsigned long)ok, (unsigned long)bad, (unsigned long)bits,
         (unsigned long)abort_n, s_frames.n);
  printf("otnc_s1_gate=%s\n", (ok >= 1u) ? "PASS" : "FAIL");
  printf("otnc_s1_feed=adc12 → resample_%uHz → avg×%d → biquad×3 @ %uHz\n",
         (unsigned)OTNC_ADC_RATE_HZ, OTNC_OVERSAMPLING,
         (unsigned)OTNC_DEMOD_RATE_HZ);
  return (ok >= 1u) ? 0 : 1;
}
