/*
 * D44 S1 offline — feed WAV PCM into Direwolf Profile A → FCS ok count.
 * D52: optional --bitcap out.txt (probe packing; D51 ≠ product truth).
 */

#include "bitcap.h"
#include "dw_afsk.h"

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

/*
 * Continuous stream into Profile A — same class as Direwolf realtime.
 * No burst detect, no mid-stream reset. Rate change = linear interpolation
 * (nearest-neighbor 26400→24000 was measured ok=2 vs atest 4 on AIRREC).
 */
static void feed_pcm(const int16_t *pcm, unsigned n, unsigned rate) {
  const unsigned dst = (unsigned)DW_AFSK_SAMPLE_RATE_HZ;
  unsigned i;

  if (rate == dst) {
    for (i = 0; i < n; i++) {
      dw_afsk_process_sample((float)pcm[i] / 32768.0f);
    }
    return;
  }
  {
    const double scale = (double)rate / (double)dst;
    const unsigned n_out = (unsigned)((double)n / scale);
    for (i = 0; i < n_out; i++) {
      const double pos = (double)i * scale;
      unsigned i0 = (unsigned)pos;
      unsigned i1;
      double frac;
      float s0, s1, y;
      if (i0 >= n) {
        i0 = n - 1u;
      }
      i1 = i0 + 1u;
      if (i1 >= n) {
        i1 = n - 1u;
      }
      frac = pos - (double)i0;
      s0 = (float)pcm[i0] / 32768.0f;
      s1 = (float)pcm[i1] / 32768.0f;
      y = s0 + (float)frac * (s1 - s0);
      dw_afsk_process_sample(y);
    }
  }
}

/* Device Mode4 domain: pcm16 = (raw12-2048)<<4 (dw_afsk_process_adc12). */
static int read_u16_adc(const char *path, int16_t **out, unsigned *nframes) {
  FILE *fp = fopen(path, "rb");
  uint16_t *raw = NULL;
  int16_t *pcm = NULL;
  long sz;
  size_t n;
  size_t i;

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
    int32_t v = ((int32_t)(raw[i] & 0xFFFu) - 2048) << 4;
    if (v > 32767) {
      v = 32767;
    } else if (v < -32768) {
      v = -32768;
    }
    pcm[i] = (int16_t)v;
  }
  free(raw);
  *out = pcm;
  *nframes = (unsigned)n;
  return 0;
}

static int path_is_u16(const char *path) {
  size_t n;
  if (path == NULL) {
    return 0;
  }
  n = strlen(path);
  return (n >= 4 && strcmp(path + n - 4, ".u16") == 0) ? 1 : 0;
}

int main(int argc, char **argv) {
  const char *path = NULL;
  const char *bitcap_path = NULL;
  int16_t *pcm = NULL;
  unsigned n = 0, rate = 0;
  uint32_t ok = 0, bad = 0, bits = 0, abort_n = 0;
  int rc;
  int i;
  int u16;

  for (i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--bitcap") == 0 && (i + 1) < argc) {
      bitcap_path = argv[++i];
    } else if (path == NULL) {
      path = argv[i];
    }
  }
  if (path == NULL) {
    path = "agent-workspaces/tester/fixtures/afsk_rx_bench_2min.wav";
  }

  u16 = path_is_u16(path);
  if (u16) {
    /* AIRREC lossless ADC @ 26400 → same pcm16 scale as device, then → 24 kHz. */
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
  }

  memset(&s_frames, 0, sizeof(s_frames));
  dw_afsk_init(on_frame, &s_frames);
  if (bitcap_path != NULL) {
    bitcap_arm();
  }
  feed_pcm(pcm, n, rate);
  free(pcm);

  dw_afsk_dbg_get(&ok, &bad, &bits, &abort_n);

  printf("dw_s1 %s=%s rate_in=%u samples_fed=%lu profile=%c\n",
         u16 ? "u16" : "wav", path, rate, (unsigned long)dw_afsk_samples_seen(),
         dw_afsk_profile());
  printf("dw_s1 ok=%lu bad_fcs=%lu bits=%lu abort=%lu frames_cb=%u "
         "s0_check=%d bitcap_n=%lu\n",
         (unsigned long)ok, (unsigned long)bad, (unsigned long)bits,
         (unsigned long)abort_n, s_frames.n, dw_afsk_s0_self_check(),
         (unsigned long)bitcap_n());
  printf("dw_s1_gate=%s\n", (ok >= 1u) ? "PASS" : "FAIL");
  printf("dw_s1_feed=pcm16 → resample_to_adc_%uHz → decimate×%d → "
         "Profile_A @ demod_%uHz n_slicers=%d (D77 DEC2)\n",
         (unsigned)DW_AFSK_ADC_RATE_HZ, dw_afsk_decimate(),
         (unsigned)DW_AFSK_DEMOD_RATE_HZ, dw_afsk_num_slicers());

  if (bitcap_path != NULL) {
    FILE *fp = fopen(bitcap_path, "w");
    if (!fp) {
      fprintf(stderr, "bitcap_open_fail path=%s\n", bitcap_path);
      return 3;
    }
    bitcap_disarm();
    bitcap_host_write_hex(fp, NULL);
    fclose(fp);
    printf("dw_s1 bitcap_wrote=%s n=%lu\n", bitcap_path,
           (unsigned long)bitcap_n());
  }

  return (ok >= 1u) ? 0 : 1;
}
