/*
 * D73/D74 — re-demod AIRREC .u16; A/B levers for DEMOD_AIR1.
 */

#define AFSK_BITS_HOST 1

#include "afsk_bits.h"
#include "hdlc_frame.h"
#include "nrzi.h"
#include "tone_burst.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef AIRREC_FS_HZ
#define AIRREC_FS_HZ 26400u
#endif
#ifndef AIRREC_BLOCK_N
#define AIRREC_BLOCK_N 264u
#endif

typedef struct {
  nrzi_dec_t nrzi;
  hdlc_frame_t hdlc;
  uint32_t bits_n;
} score_t;

typedef struct {
  int burst_gate;
  int burst_enter;
  int rst_hdlc;
  int nudge;
  int corr_agc;
  unsigned phase_slip;
  const char *label;
} run_cfg_t;

static score_t s_sc;

static void on_hard_bit(unsigned hard_bit, void *user) {
  unsigned h;
  const uint8_t *payload = NULL;
  size_t plen = 0;
  (void)user;
  h = nrzi_dec_bit(&s_sc.nrzi, hard_bit & 1u);
  (void)hdlc_frame_bit(&s_sc.hdlc, h, &payload, &plen);
  s_sc.bits_n++;
}

static int read_u16_le(const char *path, uint16_t **out, size_t *nsamp) {
  FILE *fp = fopen(path, "rb");
  long sz;
  size_t n, got;
  uint16_t *buf;
  if (!fp) {
    return -1;
  }
  fseek(fp, 0, SEEK_END);
  sz = ftell(fp);
  rewind(fp);
  if (sz < 2 || (sz & 1)) {
    fclose(fp);
    return -2;
  }
  n = (size_t)sz / 2u;
  buf = (uint16_t *)malloc(n * sizeof(uint16_t));
  if (!buf) {
    fclose(fp);
    return -3;
  }
  got = fread(buf, 2, n, fp);
  fclose(fp);
  if (got != n) {
    free(buf);
    return -4;
  }
  *out = buf;
  *nsamp = n;
  return 0;
}

static void run_cfg(const uint16_t *u12_in, size_t nsamp_in, const run_cfg_t *cfg) {
  const unsigned block_n = AIRREC_BLOCK_N;
  const uint16_t *u12 = u12_in;
  size_t nsamp = nsamp_in;
  tone_burst_sm_t sm;
  size_t bi;
  bool was_burst = false;

  if (cfg->phase_slip > 0u && cfg->phase_slip < nsamp) {
    u12 += cfg->phase_slip;
    nsamp -= cfg->phase_slip;
  }

  memset(&s_sc, 0, sizeof(s_sc));
  hdlc_frame_reset(&s_sc.hdlc);
  nrzi_dec_init(&s_sc.nrzi, 1u);

  tone_burst_sm_reset(&sm);
  afsk_bits_init();
  afsk_bits_set_sync(AFSK_BITS_SYNC_PLL);
  afsk_bits_set_discr(AFSK_BITS_DISCR_CORR);
  afsk_bits_set_sink(on_hard_bit, NULL);
  afsk_bits_set_live(true);
  afsk_bits_set_live_burst_gate(cfg->burst_gate != 0);
  afsk_bits_set_pll_nudge(cfg->nudge != 0);
  afsk_bits_set_corr_agc(cfg->corr_agc != 0);

  for (bi = 0; bi + block_n <= nsamp; bi += block_n) {
    tone_block_t tb;
    uint16_t blk[AIRREC_BLOCK_N];
    float xf[AIRREC_BLOCK_N];
    unsigned j;
    bool now;

    for (j = 0; j < block_n; j++) {
      blk[j] = (uint16_t)(u12[bi + j] & 0xFFFu);
      xf[j] = ((float)blk[j] - 2048.0f) * 16.0f;
    }
    tone_burst_analyze_f32(xf, block_n, (float)AIRREC_FS_HZ, &tb);
    tone_burst_sm_feed(&sm, &tb);
    now = sm.in_burst;
    if (!was_burst && now) {
      if (cfg->burst_enter) {
        afsk_bits_on_burst_enter();
      }
      if (cfg->rst_hdlc) {
        hdlc_frame_reset(&s_sc.hdlc);
        nrzi_dec_init(&s_sc.nrzi, 1u);
      }
    }
    was_burst = now;
    afsk_bits_feed_u12_block(blk, block_n, now);
  }

  printf("run=%-28s gate=%u agc=%u nudge=%u "
         "ok=%lu bad=%lu abort=%lu slip=%lu bits=%lu burst=%lu\n",
         cfg->label, cfg->burst_gate ? 1u : 0u, cfg->corr_agc ? 1u : 0u,
         cfg->nudge ? 1u : 0u, (unsigned long)s_sc.hdlc.st.ok,
         (unsigned long)s_sc.hdlc.st.bad_fcs,
         (unsigned long)s_sc.hdlc.st.abort,
         (unsigned long)s_sc.hdlc.st.align_slip, (unsigned long)s_sc.bits_n,
         (unsigned long)sm.burst_n);
}

int main(int argc, char **argv) {
  const char *path = NULL;
  int matrix = 0;
  uint16_t *u12 = NULL;
  size_t nsamp = 0;
  int i;
  run_cfg_t c;

  for (i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--ab") == 0 || strcmp(argv[i], "--matrix") == 0) {
      matrix = 1;
    } else if (argv[i][0] != '-') {
      path = argv[i];
    }
  }
  if (!path) {
    fprintf(stderr, "Usage: %s <airrec.u16> [--ab]\n", argv[0]);
    return 2;
  }
  if (read_u16_le(path, &u12, &nsamp) != 0) {
    fprintf(stderr, "read fail %s\n", path);
    return 1;
  }

  printf("rxplan_airrec_offline id=RXPLAN_DEMOD_AIR1 file=%s samples=%zu\n",
         path, nsamp);
  printf("note=CORR_TED+optional_burst_gate D74 probe_not_CLOSE\n");

  memset(&c, 0, sizeof(c));
  c.burst_gate = 0;
  c.burst_enter = 1;
  c.rst_hdlc = 0;
  c.nudge = 1;
  c.corr_agc = 0;
  c.phase_slip = 0;
  c.label = "A_legacy";
  run_cfg(u12, nsamp, &c);

  c.label = "B_gate";
  c.burst_gate = 1;
  c.rst_hdlc = 1;
  run_cfg(u12, nsamp, &c);

  c.label = "C_gate+agc";
  c.corr_agc = 1;
  run_cfg(u12, nsamp, &c);

  c.label = "D_gate+agc+nudge0";
  c.nudge = 0;
  run_cfg(u12, nsamp, &c);

  c.label = "E_agc_only_live_all";
  c.burst_gate = 0;
  c.rst_hdlc = 0;
  c.nudge = 1;
  c.corr_agc = 1;
  run_cfg(u12, nsamp, &c);

  if (matrix) {
    c.label = "F_gate+agc+nudge0_rpt";
    c.burst_gate = 1;
    c.rst_hdlc = 1;
    c.nudge = 0;
    c.corr_agc = 1;
    c.burst_enter = 1;
    run_cfg(u12, nsamp, &c);
  }

  free(u12);
  return 0;
}
