/*
 * D60 BITS1 offline — same afsk_bits + tone_burst path as firmware.
 * Resample Mode1 WAV → 26400, gate bits with F1 in_burst, print rate + hex.
 */

#define AFSK_BITS_HOST 1

#include "afsk_bits.h"
#include "tone_burst.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

static int16_t *resample_to(const int16_t *in, unsigned n_in, unsigned rate_in,
                            unsigned rate_out, unsigned *n_out) {
  const double scale = (double)rate_in / (double)rate_out;
  unsigned n = (unsigned)((double)n_in / scale);
  int16_t *out;
  unsigned i;
  out = (int16_t *)malloc(n * sizeof(int16_t));
  if (!out) {
    return NULL;
  }
  for (i = 0; i < n; i++) {
    unsigned src = (unsigned)((double)i * scale);
    if (src >= n_in) {
      src = n_in - 1;
    }
    out[i] = in[src];
  }
  *n_out = n;
  return out;
}

int main(int argc, char **argv) {
  const char *path =
      (argc > 1) ? argv[1]
                 : "agent-workspaces/tester/live_logs/"
                   "mode1_adc_capture_20261122_192633.wav";
  int16_t *pcm = NULL;
  int16_t *pcm24 = NULL;
  unsigned n = 0, rate = 0, n24 = 0;
  const unsigned fs = AFSK_BITS_FS_HZ;
  const unsigned block_n = 264u; /* 10 ms @ 26400 */
  tone_burst_sm_t sm;
  unsigned bi;
  uint32_t bits_at_burst_start = 0;
  uint32_t bits_in_bursts = 0;
  double burst_ms = 0.0;
  bool was_burst = false;

  if (read_wav_mono_s16(path, &pcm, &n, &rate) != 0) {
    fprintf(stderr, "wav_fail %s\n", path);
    return 1;
  }
  pcm24 = resample_to(pcm, n, rate, fs, &n24);
  free(pcm);
  if (!pcm24) {
    return 2;
  }

  tone_burst_sm_reset(&sm);
  afsk_bits_init();
  afsk_bits_arm(AFSK_BITS_GATE_BURST);

  for (bi = 0; bi + block_n <= n24; bi += block_n) {
    float x[512];
    uint16_t u12[512];
    tone_block_t tb;
    unsigned i;
    float mean = 0.0f;
    bool now;

    for (i = 0; i < block_n; i++) {
      x[i] = (float)pcm24[bi + i];
      mean += x[i];
    }
    mean /= (float)block_n;
    /* Map float PCM to fake 12-bit around 2048 for u12 path. */
    for (i = 0; i < block_n; i++) {
      int v = (int)(2048.0f + x[i] / 16.0f);
      if (v < 0) {
        v = 0;
      }
      if (v > 4095) {
        v = 4095;
      }
      u12[i] = (uint16_t)v;
    }

    tone_burst_analyze_f32(x, block_n, (float)fs, &tb);
    tone_burst_sm_feed(&sm, &tb);
    now = sm.in_burst;
    if (!was_burst && now) {
      afsk_bits_on_burst_enter();
      bits_at_burst_start = afsk_bits_n();
    }
    if (was_burst && !now) {
      bits_in_bursts += afsk_bits_n() - bits_at_burst_start;
      burst_ms += 10.0; /* approximate: count blocks later */
    }
    was_burst = now;
    afsk_bits_feed_u12_block(u12, block_n, now);
    (void)mean;
  }

  {
    const uint8_t *packed;
    uint32_t nbits;
    double bit_s = 0.0;
    /* Estimate in-burst duration from active_blocks * 10 ms is wrong;
     * use bits/1200 as implied digi seconds if rate ok. */
    afsk_bits_get(&packed, &nbits);
    if (sm.burst_n > 0) {
      /* Prefer: bits / known baud during gated capture. */
      bit_s = (double)nbits / 1200.0;
    }
    printf("rxplan_bits1_offline path=%s src_rate=%u dst_fs=%u n24=%u\n", path,
           rate, fs, n24);
    printf("burst_n=%lu bits_n=%lu spb=%u\n", (unsigned long)sm.burst_n,
           (unsigned long)nbits, (unsigned)AFSK_BITS_SPB);
    printf("implied_s_at_1200baud=%.3f bits_per_burst_avg=%.1f\n", bit_s,
           (sm.burst_n > 0) ? ((double)nbits / (double)sm.burst_n) : 0.0);
    printf("expect_bits_per_~1.17s_burst≈1404; gate=PASS if avg in 900..1700\n");
    {
      const double avg =
          (sm.burst_n > 0) ? ((double)nbits / (double)sm.burst_n) : 0.0;
      const int ok = (sm.burst_n >= 1 && avg >= 900.0 && avg <= 1700.0) ? 1 : 0;
      printf("gate=%s\n", ok ? "PASS" : "FAIL");
      afsk_bits_dump_now();
      free(pcm24);
      return ok ? 0 : 3;
    }
  }
}
