/*
 * D68 / RXPLAN_F2_WA8LMF1 — WA8LMF TNC Test CD corpus offline harness.
 * Re-demod each WAV with rebuild path (D66). Fs policy: resample → 26400.
 * Probe only (D51) — not product CLOSE.
 */

#ifndef AFSK_BITS_NBITS
#define AFSK_BITS_NBITS 2097152u /* host corpus: ~29 min @ 1200 baud */
#endif

#define AFSK_BITS_HOST 1

#include "afsk_bits.h"
#include "hdlc_frame.h"
#include "nrzi.h"
#include "tone_burst.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  const char *id;
  const char *relpath;
  int expected_packets; /* -1 if unknown */
  int p0;
} track_t;

/* P0 first; paths relative to corpus root. */
/* Order: short P0 first (03), then 04, then long 02. */
static const track_t k_tracks[] = {
    {"03", "tracks/wav/03_100_mice_flat.wav", 100, 1},
    {"04", "tracks/wav/04_drive_test_flat.wav", -1, 1},
    {"02", "tracks/wav/02_100_mice_deemph.wav", -1, 1},
    {"01", "tracks/wav/01_traffic_14439_flat.wav", -1, 0},
};

static const char *discr_name(afsk_bits_discr_t d) {
  switch (d) {
  case AFSK_BITS_DISCR_CORR:
    return "CORR";
  case AFSK_BITS_DISCR_SOFT:
    return "SOFT";
  case AFSK_BITS_DISCR_HARD:
    return "HARD";
  case AFSK_BITS_DISCR_DELAY:
    return "DELAY";
  default:
    return "?";
  }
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
  uint32_t burst_n;
  uint32_t bits_n;
  uint32_t ok;
  uint32_t bad_fcs;
  uint32_t abort_n;
  uint32_t align_slip;
  int capped;
} run_row_t;

static void hdlc_score(const uint8_t *packed, uint32_t nbits, run_row_t *st) {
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

/*
 * D66: re-demod this WAV with this discr (bits from same path).
 * Gate ALL: WA8LMF tracks are already packet AF (not open-squelch Mode1).
 */
static int run_track(const int16_t *pcm_fs, unsigned n_fs, unsigned fs,
                     afsk_bits_discr_t discr, afsk_bits_gate_t gate,
                     unsigned max_s, run_row_t *out) {
  const unsigned block_n = 264u; /* 10 ms @ 26400 */
  tone_burst_sm_t sm;
  unsigned bi;
  bool was_burst = false;
  const uint8_t *packed = NULL;
  uint32_t nbits = 0;
  unsigned n_use = n_fs;

  memset(out, 0, sizeof(*out));
  if (max_s > 0u) {
    unsigned lim = max_s * fs;
    if (lim < n_use) {
      n_use = lim;
    }
  }
  tone_burst_sm_reset(&sm);
  afsk_bits_init();
  afsk_bits_set_sync(AFSK_BITS_SYNC_PLL);
  afsk_bits_set_discr(discr);
  afsk_bits_arm(gate);

  for (bi = 0; bi + block_n <= n_use; bi += block_n) {
    float x[512];
    uint16_t u12[512];
    tone_block_t tb;
    unsigned i;
    bool now;
    bool capture_ok;

    for (i = 0; i < block_n; i++) {
      x[i] = (float)pcm_fs[bi + i];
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
    capture_ok = (gate == AFSK_BITS_GATE_ALL) ? true : now;
    afsk_bits_feed_u12_block(u12, block_n, capture_ok);
    if (!afsk_bits_armed() && afsk_bits_n() >= AFSK_BITS_NBITS) {
      out->capped = 1;
      break;
    }
  }

  afsk_bits_get(&packed, &nbits);
  out->burst_n = sm.burst_n;
  out->bits_n = nbits;
  hdlc_score(packed, nbits, out);
  return 0;
}

static void print_row(const char *track_id, const char *wav_leaf,
                      afsk_bits_discr_t discr, const run_row_t *r,
                      int expected) {
  printf("track=%s file=%s discr=%s bits_n=%lu burst_n=%lu ok=%lu bad_fcs=%lu "
         "abort=%lu align_slip=%lu",
         track_id, wav_leaf, discr_name(discr), (unsigned long)r->bits_n,
         (unsigned long)r->burst_n, (unsigned long)r->ok,
         (unsigned long)r->bad_fcs, (unsigned long)r->abort_n,
         (unsigned long)r->align_slip);
  if (expected > 0) {
    printf(" ok_per_expected=%lu/%d", (unsigned long)r->ok, expected);
  }
  if (r->capped) {
    printf(" capped=1");
  }
  printf("\n");
}

static void usage(const char *argv0) {
  fprintf(stderr,
          "Usage: %s [--root DIR] [--all] [--ab] [--burst] [--max-s N] "
          "[--discr CORR|SOFT|HARD|DELAY]\n"
          "  Default: P0 tracks 03,04,02; discr=CORR; gate=ALL; Fs→26400\n",
          argv0);
}

int main(int argc, char **argv) {
  const char *root = "agent-workspaces/tester/fixtures/wa8lmf_tnc_test";
  int want_all = 0;
  int want_ab = 0;
  unsigned max_s = 0; /* 0 = full track */
  afsk_bits_gate_t gate = AFSK_BITS_GATE_ALL;
  afsk_bits_discr_t discr = AFSK_BITS_DISCR_CORR;
  int i;
  int saw_03 = 0, saw_02 = 0, saw_04 = 0;
  uint32_t ok_03 = 0, ok_02 = 0, ok_04 = 0;

  for (i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--root") == 0 && i + 1 < argc) {
      root = argv[++i];
    } else if (strcmp(argv[i], "--all") == 0) {
      want_all = 1;
    } else if (strcmp(argv[i], "--ab") == 0) {
      want_ab = 1;
    } else if (strcmp(argv[i], "--burst") == 0) {
      gate = AFSK_BITS_GATE_BURST;
    } else if (strcmp(argv[i], "--max-s") == 0 && i + 1 < argc) {
      max_s = (unsigned)strtoul(argv[++i], NULL, 10);
    } else if (strcmp(argv[i], "--discr") == 0 && i + 1 < argc) {
      const char *d = argv[++i];
      if (strcmp(d, "CORR") == 0) {
        discr = AFSK_BITS_DISCR_CORR;
      } else if (strcmp(d, "SOFT") == 0) {
        discr = AFSK_BITS_DISCR_SOFT;
      } else if (strcmp(d, "HARD") == 0) {
        discr = AFSK_BITS_DISCR_HARD;
      } else if (strcmp(d, "DELAY") == 0) {
        discr = AFSK_BITS_DISCR_DELAY;
      } else {
        usage(argv[0]);
        return 1;
      }
    } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
      usage(argv[0]);
      return 0;
    } else {
      usage(argv[0]);
      return 1;
    }
  }

  printf("rxplan_wa8lmf_corpus root=%s\n", root);
  printf("fs_policy=resample_to_%u (WAV native typically 44100)\n",
         (unsigned)AFSK_BITS_FS_HZ);
  printf("d66=re-demod_per_track_per_discr gate=%s nbits_cap=%lu max_s=%u\n",
         (gate == AFSK_BITS_GATE_ALL) ? "ALL" : "BURST",
         (unsigned long)AFSK_BITS_NBITS, max_s);
  printf("note=probe_only_D51; not_product_CLOSE\n");

  for (i = 0; i < (int)(sizeof(k_tracks) / sizeof(k_tracks[0])); i++) {
    const track_t *tr = &k_tracks[i];
    char path[512];
    int16_t *pcm = NULL;
    int16_t *pcm_fs = NULL;
    unsigned n = 0, rate = 0, n_fs = 0;
    afsk_bits_discr_t list[4];
    int nlist = 0;
    int j;
    const char *leaf;

    if (!want_all && !tr->p0) {
      continue;
    }

    snprintf(path, sizeof(path), "%s/%s", root, tr->relpath);
    leaf = strrchr(tr->relpath, '/');
    leaf = leaf ? (leaf + 1) : tr->relpath;

    if (read_wav_mono_s16(path, &pcm, &n, &rate) != 0) {
      printf("track=%s file=%s ERROR=wav_fail\n", tr->id, leaf);
      continue;
    }
    pcm_fs = resample_to(pcm, n, rate, AFSK_BITS_FS_HZ, &n_fs);
    free(pcm);
    if (!pcm_fs) {
      printf("track=%s file=%s ERROR=resample\n", tr->id, leaf);
      continue;
    }
    printf("track=%s src_rate=%u n_src=%u n_fs=%u expected_packets=%d\n", tr->id,
           rate, n, n_fs, tr->expected_packets);

    nlist = 0;
    list[nlist++] = discr;
    if (want_ab) {
      if (discr != AFSK_BITS_DISCR_SOFT) {
        list[nlist++] = AFSK_BITS_DISCR_SOFT;
      }
      if (discr != AFSK_BITS_DISCR_CORR) {
        list[nlist++] = AFSK_BITS_DISCR_CORR;
      }
      if (discr != AFSK_BITS_DISCR_DELAY) {
        list[nlist++] = AFSK_BITS_DISCR_DELAY;
      }
    }

    for (j = 0; j < nlist; j++) {
      run_row_t row;
      run_track(pcm_fs, n_fs, AFSK_BITS_FS_HZ, list[j], gate, max_s, &row);
      print_row(tr->id, leaf, list[j], &row, tr->expected_packets);
      if (list[j] == discr) {
        if (strcmp(tr->id, "03") == 0) {
          saw_03 = 1;
          ok_03 = row.ok;
        }
        if (strcmp(tr->id, "02") == 0) {
          saw_02 = 1;
          ok_02 = row.ok;
        }
        if (strcmp(tr->id, "04") == 0) {
          saw_04 = 1;
          ok_04 = row.ok;
        }
      }
    }
    free(pcm_fs);
  }

  printf("summary discr=%s saw_03=%d ok_03=%lu saw_02=%d ok_02=%lu "
         "saw_04=%d ok_04=%lu\n",
         discr_name(discr), saw_03, (unsigned long)ok_03, saw_02,
         (unsigned long)ok_02, saw_04, (unsigned long)ok_04);
  {
    const int multi =
        (ok_03 >= 1u) && ((ok_02 >= 1u) || (ok_04 >= 1u));
    printf("preair_mechanism_bar=%s (need track03 ok>=1 AND (02|04) ok>=1)\n",
           multi ? "YES" : "NO");
    printf("corpus_label=mechanism_probe_not_product_CLOSE\n");
    /* Exit 0 if table produced for P0; bar YES/NO is printed for tester. */
    if (saw_03 && (saw_02 || saw_04)) {
      return 0;
    }
  }
  return 2;
}
