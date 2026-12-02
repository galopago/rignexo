/*
 * D64 BITS3 offline — A/B HARD vs SOFT discr (PLL sync) → NRZI A → HDLC/FCS.
 */

#define AFSK_BITS_HOST 1

#include "afsk_bits.h"
#include "hdlc_frame.h"
#include "nrzi.h"
#include "tone_burst.h"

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

typedef struct {
  const char *name;
  uint32_t burst_n;
  uint32_t bits_n;
  uint32_t ok;
  uint32_t bad_fcs;
  uint32_t abort_n;
  uint32_t align_slip;
  float mean_abs_soft;
  float weak_frac;
  float mean_snr;
  uint32_t mid_n;
} run_stats_t;

static void hdlc_score_packed(const uint8_t *packed, uint32_t nbits,
                              run_stats_t *st) {
  nrzi_dec_t nd;
  hdlc_frame_t rx;
  uint32_t i;
  const uint8_t *payload = NULL;
  size_t plen = 0;

  memset(&rx, 0, sizeof(rx));
  hdlc_frame_reset(&rx);
  nrzi_dec_init(&nd, 1u);
  for (i = 0; i < nbits; i++) {
    unsigned raw = (packed[i / 8u] >> (7u - (i % 8u))) & 1u;
    unsigned h = nrzi_dec_bit(&nd, raw);
    (void)hdlc_frame_bit(&rx, h, &payload, &plen);
  }
  st->ok = rx.st.ok;
  st->bad_fcs = rx.st.bad_fcs;
  st->abort_n = rx.st.abort;
  st->align_slip = rx.st.align_slip;
}

static void run_discr(const int16_t *pcm24, unsigned n24,
                      afsk_bits_discr_t discr, run_stats_t *st) {
  const unsigned fs = AFSK_BITS_FS_HZ;
  const unsigned block_n = 264u;
  tone_burst_sm_t sm;
  unsigned bi;
  bool was_burst = false;
  const uint8_t *packed = NULL;
  uint32_t nbits = 0;
  afsk_bits_soft_stats_t sq;

  memset(st, 0, sizeof(*st));
  st->name = (discr == AFSK_BITS_DISCR_HARD) ? "HARD" : "SOFT";

  tone_burst_sm_reset(&sm);
  afsk_bits_init();
  afsk_bits_set_sync(AFSK_BITS_SYNC_PLL);
  afsk_bits_set_discr(discr);
  afsk_bits_arm(AFSK_BITS_GATE_BURST);

  for (bi = 0; bi + block_n <= n24; bi += block_n) {
    float x[512];
    uint16_t u12[512];
    tone_block_t tb;
    unsigned i;
    bool now;

    for (i = 0; i < block_n; i++) {
      x[i] = (float)pcm24[bi + i];
    }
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
    }
    was_burst = now;
    afsk_bits_feed_u12_block(u12, block_n, now);
  }

  afsk_bits_get(&packed, &nbits);
  afsk_bits_soft_stats(&sq);
  st->burst_n = sm.burst_n;
  st->bits_n = nbits;
  st->mean_abs_soft = afsk_bits_mean_abs_soft();
  st->weak_frac = afsk_bits_weak_frac();
  st->mean_snr = afsk_bits_mean_snr();
  st->mid_n = sq.mid_n;
  hdlc_score_packed(packed, nbits, st);
}

static void print_row(const run_stats_t *st) {
  printf("discr=%s burst_n=%lu bits_n=%lu ok=%lu bad_fcs=%lu abort=%lu "
         "align_slip=%lu mean_abs_soft=%.3f weak_frac=%.3f mean_snr=%.3f "
         "mid_n=%lu\n",
         st->name, (unsigned long)st->burst_n, (unsigned long)st->bits_n,
         (unsigned long)st->ok, (unsigned long)st->bad_fcs,
         (unsigned long)st->abort_n, (unsigned long)st->align_slip,
         (double)st->mean_abs_soft, (double)st->weak_frac, (double)st->mean_snr,
         (unsigned long)st->mid_n);
}

int main(int argc, char **argv) {
  const char *path =
      (argc > 1) ? argv[1]
                 : "agent-workspaces/tester/live_logs/"
                   "mode1_adc_capture_20261122_192633.wav";
  int16_t *pcm = NULL;
  int16_t *pcm24 = NULL;
  unsigned n = 0, rate = 0, n24 = 0;
  run_stats_t hard, soft;
  int ok_gate;
  int no_regress;

  if (read_wav_mono_s16(path, &pcm, &n, &rate) != 0) {
    fprintf(stderr, "wav_fail %s\n", path);
    return 1;
  }
  pcm24 = resample_to(pcm, n, rate, AFSK_BITS_FS_HZ, &n24);
  free(pcm);
  if (!pcm24) {
    return 2;
  }

  printf("rxplan_bits3_offline path=%s src_rate=%u dst_fs=%u n24=%u\n", path,
         rate, AFSK_BITS_FS_HZ, n24);
  printf("A/B PLL sync → HARD vs SOFT discr → NRZI A → HDLC/FCS\n");

  run_discr(pcm24, n24, AFSK_BITS_DISCR_HARD, &hard);
  run_discr(pcm24, n24, AFSK_BITS_DISCR_SOFT, &soft);
  free(pcm24);

  print_row(&hard);
  print_row(&soft);

  ok_gate = (soft.ok >= 1u) ? 1 : 0;
  no_regress = (soft.ok >= hard.ok) ? 1 : 0;
  printf("frames_from_offline_wav=%s\n", ok_gate ? "YES" : "NO");
  printf("soft_vs_hard_ok=%s (soft=%lu hard=%lu)\n",
         no_regress ? "NO_REGRESS" : "REGRESS", (unsigned long)soft.ok,
         (unsigned long)hard.ok);
  printf("gate=%s\n", (ok_gate && no_regress) ? "PASS" : "FAIL");

  if (ok_gate && no_regress) {
    return 0;
  }
  return 2;
}
