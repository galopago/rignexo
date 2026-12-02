/*
 * D56 F1_M1C offline — same tone_burst C path as firmware.
 * Feed Mode1 WAV → 10 ms blocks → burst_n vs known digi count.
 *
 * Usage: rxplan_m1c_offline [wav]
 * Default: mode1_adc_capture_20261122_192633.wav (6 labeled candidates).
 */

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

int main(int argc, char **argv) {
  const char *path =
      (argc > 1) ? argv[1]
                 : "agent-workspaces/tester/live_logs/"
                   "mode1_adc_capture_20261122_192633.wav";
  const unsigned known_bursts = 6; /* aprs_candidates_20261122_192633 */
  int16_t *pcm = NULL;
  unsigned n = 0, rate = 0;
  unsigned block_n;
  float fs;
  tone_burst_sm_t sm;
  unsigned bi;
  unsigned max_in_burst_run = 0;
  unsigned cur_in_burst_run = 0;
  unsigned blocks = 0;

  if (read_wav_mono_s16(path, &pcm, &n, &rate) != 0) {
    fprintf(stderr, "wav_read_fail path=%s\n", path);
    return 1;
  }

  /* 10 ms blocks at native rate (48 kHz → 480). Same Goertzel freqs. */
  fs = (float)rate;
  block_n = (unsigned)((rate + 50u) / 100u); /* ~10 ms */
  if (block_n < 64u) {
    block_n = 64u;
  }
  if (block_n > 512u) {
    block_n = 512u;
  }

  tone_burst_sm_reset(&sm);

  for (bi = 0; bi + block_n <= n; bi += block_n) {
    float x[512];
    tone_block_t tb;
    unsigned i;
    for (i = 0; i < block_n; i++) {
      x[i] = (float)pcm[bi + i];
    }
    tone_burst_analyze_f32(x, block_n, fs, &tb);
    tone_burst_sm_feed(&sm, &tb);
    blocks++;
    if (sm.in_burst) {
      cur_in_burst_run++;
      if (cur_in_burst_run > max_in_burst_run) {
        max_in_burst_run = cur_in_burst_run;
      }
    } else {
      cur_in_burst_run = 0;
    }
  }

  {
    const int delta = (int)sm.burst_n - (int)known_bursts;
    const int ok = (delta <= 1 && delta >= -1) ? 1 : 0;
    printf("rxplan_m1c_offline path=%s rate=%u n=%u block_n=%u blocks=%u\n",
           path, rate, n, block_n, blocks);
    printf("known_bursts=%u burst_n=%lu delta=%d gate=%s\n", known_bursts,
           (unsigned long)sm.burst_n, delta, ok ? "PASS" : "FAIL");
    printf("active_blocks=%lu max_in_burst_run_blocks=%u baseline=%.6g "
           "thr_enter=%.6g thr_exit=%.6g\n",
           (unsigned long)sm.active_blocks, max_in_burst_run,
           (double)sm.baseline, (double)sm.thr_enter, (double)sm.thr_exit);
    printf("note=candidates@19.66,48.61,80.66,108.61,139.87,168.61s "
           "(D51 probe)\n");
    free(pcm);
    return ok ? 0 : 2;
  }
}
