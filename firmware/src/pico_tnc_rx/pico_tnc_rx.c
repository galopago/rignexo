/*
 * Port of amedes/pico_tnc RX demod + HDLC decode (BSD-3).
 * Copyright (c) 2021, Kazuhisa Yokota, JN1DFF — original decode/demod logic.
 * RIGNEXO glue (frame cb, STAT tallies, no AGC): 2026.
 *
 * Upstream: https://github.com/amedes/pico_tnc
 * Commit:   0711f6b6673a0cf8b323b610253152d7a8fd4998
 *
 * D41.1: restore black-box path — fixed ±4096 slice + upstream CDT.
 * No AGC / adaptive B1 / A+ multi-slicer in this module.
 */

#include "pico_tnc_rx.h"

#include "bell202_rx.h"
#include "board_config.h"
#include "filter.h"
#include "tnc_rx_types.h"

#include <string.h>

#define FCS_OK 0x0f47
#define MIN_LEN (7 * 2 + 1 + 1 + 2)
#define AX25_FLAG 0x7e
#define LPF_THRESHOLD (1 << 12)

#define AVERAGE_MUL 256
#define AVERAGE_SHIFT 6
#define CDT_MUL 256
#define CDT_SHIFT 6
#define CDT_THR_LOW 1024
#define CDT_THR_HIGH (CDT_THR_LOW * 2)

#define PLL_STEP ((int)(((1ULL << 32) + SAMPLING_N / 2) / SAMPLING_N))

#define CRC16_POLY 0x10811

static tnc_rx_t s_tnc;
static pico_tnc_frame_cb_t s_frame_cb;
static void *s_frame_user;
static int32_t s_adc_min;
static int32_t s_adc_max;
static bool s_adc_init;
static int32_t s_dem_min;
static int32_t s_dem_max;
static bool s_dem_init;
/* D42: forces demod past CDT early-return; real cdt/cdt_lvl still update. */
static bool s_cdt_bypass = (BOARD_AFSK_CDT_BYPASS != 0);

/* Software CCITT CRC matching pico_tnc ax25_fcs residual check. */
static int ax25_fcs_sw(const uint8_t *packet, int length) {
  int i, j;
  unsigned crc;

  if (length <= 0) {
    return -1;
  }

  crc = 0xffff;
  for (i = 0; i < length; i++) {
    crc ^= packet[i];
    for (j = 0; j < 8; j++) {
      if (crc & 1u) {
        crc ^= CRC16_POLY;
      }
      crc >>= 1;
    }
  }
  crc ^= 0xffff;
  return (int)crc;
}

static void output_packet(tnc_rx_t *tp) {
  int len = (int)tp->data_cnt;
  uint8_t *data = tp->data;

  if (len < MIN_LEN) {
    return;
  }

  if (ax25_fcs_sw(data, len) != FCS_OK) {
    tp->dbg_bad_fcs++;
    return;
  }

  tp->dbg_ok++;
  if (s_frame_cb != NULL && len >= 2) {
    s_frame_cb(data, (size_t)(len - 2), s_frame_user);
  }
}

static void decode_bit(tnc_rx_t *tp, int bit) {
  tp->dbg_bits++;
  tp->flag <<= 1;
  tp->flag |= (uint8_t)(bit & 1);

  switch (tp->state) {
  case FLAG:
    if (tp->flag == AX25_FLAG) {
      tp->state = DATA;
      tp->data_cnt = 0;
      tp->data_bit_cnt = 0;
    }
    break;

  case DATA:
    if ((tp->flag & 0x3f) == 0x3f) {
      output_packet(tp);
      tp->state = FLAG;
      break;
    }

    if ((tp->flag & 0x3f) == 0x3e) {
      break; /* delete stuffed 0 */
    }

    tp->data_byte >>= 1;
    tp->data_byte |= (uint8_t)((bit & 1) << 7);
    tp->data_bit_cnt++;
    if (tp->data_bit_cnt >= 8) {
      if (tp->data_cnt < DATA_LEN) {
        tp->data[tp->data_cnt++] = tp->data_byte;
      } else {
        tp->dbg_abort++;
        tp->state = FLAG;
      }
      tp->data_bit_cnt = 0;
    }
    break;

  default:
    tp->state = FLAG;
    break;
  }
}

/* DireWolf-style digital PLL (upstream decode2). */
static void decode2(tnc_rx_t *tp, int val) {
  int32_t prev_pll = tp->pll_counter >> 31;

  tp->pll_counter += PLL_STEP;

  if ((tp->pll_counter >> 31) < prev_pll) {
    decode_bit(tp, val == tp->nrzi);
    tp->nrzi = (uint8_t)val;
  }

  if (val != tp->pval) {
    tp->dbg_disc_tr++;
    tp->pll_counter -= tp->pll_counter >> 2;
    tp->pval = (uint8_t)val;
  }
}

/*
 * Upstream demodulator() — ADC_BIT 8 raw sample 0…255.
 * CDT gates BPF/slice; fixed ±4096 slice; DECODE_PLL path.
 */
void pico_tnc_rx_process_adc(int adc_u8) {
  tnc_rx_t *tp = &s_tnc;
  int ac;
  int dem;

  if (adc_u8 < 0) {
    adc_u8 = 0;
  } else if (adc_u8 > 255) {
    adc_u8 = 255;
  }

  if (!s_adc_init) {
    s_adc_min = adc_u8;
    s_adc_max = adc_u8;
    s_adc_init = true;
  } else {
    if (adc_u8 < s_adc_min) {
      s_adc_min = adc_u8;
    }
    if (adc_u8 > s_adc_max) {
      s_adc_max = adc_u8;
    }
  }

  tp->avg += (adc_u8 * AVERAGE_MUL - tp->avg) >> AVERAGE_SHIFT;
  ac = adc_u8 - (tp->avg + AVERAGE_MUL / 2) / AVERAGE_MUL;

  tp->cdt_lvl += (ac * ac * CDT_MUL - tp->cdt_lvl) >> CDT_SHIFT;

  if (!tp->cdt && tp->cdt_lvl > CDT_THR_HIGH) {
    tp->cdt = 1;
  } else if (tp->cdt && tp->cdt_lvl < CDT_THR_LOW) {
    tp->cdt = 0;
  }

  /* D42: bypass opens gate for demod only; cdt/cdt_lvl remain truthful. */
  if (!tp->cdt && !s_cdt_bypass) {
    return;
  }

  /* Upstream passes raw adc into bell202_decode (not AC). */
  dem = bell202_decode(tp, adc_u8);

  if (!s_dem_init) {
    s_dem_min = dem;
    s_dem_max = dem;
    s_dem_init = true;
  } else {
    if (dem < s_dem_min) {
      s_dem_min = dem;
    }
    if (dem > s_dem_max) {
      s_dem_max = dem;
    }
  }

  if (dem < -LPF_THRESHOLD) {
    tp->bit = 1;
  } else if (dem >= LPF_THRESHOLD) {
    tp->bit = 0;
  }

  decode2(tp, tp->bit);
}

void pico_tnc_rx_reset(void) {
  tnc_rx_t *tp = &s_tnc;
  filter_t lpf = tp->lpf;
  filter_t bpf = tp->bpf;

  memset(tp, 0, sizeof(*tp));
  tp->lpf = lpf;
  tp->bpf = bpf;
  tp->state = FLAG;
  if (tp->lpf.x) {
    memset(tp->lpf.x, 0, (size_t)((tp->lpf.size + 3) & ~3) * sizeof(int16_t));
    tp->lpf.index = 0;
  }
  if (tp->bpf.x) {
    memset(tp->bpf.x, 0, (size_t)((tp->bpf.size + 3) & ~3) * sizeof(int16_t));
    tp->bpf.index = 0;
  }
  s_adc_init = false;
  s_dem_init = false;
}

void pico_tnc_rx_init(pico_tnc_frame_cb_t cb, void *user) {
  static const filter_param_t flt_lpf = {
      .size = FIR_LPF_N,
      .sampling_freq = SAMPLING_RATE,
      .pass_freq = 0,
      .cutoff_freq = 1200,
  };
  static const filter_param_t flt_bpf = {
      .size = FIR_BPF_N,
      .sampling_freq = SAMPLING_RATE,
      .pass_freq = 900,
      .cutoff_freq = 2500,
  };
  static int16_t *s_lpf_an;
  static int16_t *s_bpf_an;

  s_frame_cb = cb;
  s_frame_user = user;

  if (s_lpf_an == NULL) {
    s_lpf_an = filter_coeff(&flt_lpf);
  }
  if (s_bpf_an == NULL) {
    s_bpf_an = filter_coeff(&flt_bpf);
  }

  memset(&s_tnc, 0, sizeof(s_tnc));
  s_tnc.state = FLAG;
  if (s_lpf_an) {
    filter_init(&s_tnc.lpf, s_lpf_an, FIR_LPF_N);
  }
  if (s_bpf_an) {
    filter_init(&s_tnc.bpf, s_bpf_an, FIR_BPF_N);
  }
  s_adc_init = false;
  s_dem_init = false;
}

bool pico_tnc_rx_cdt(void) {
  return s_tnc.cdt != 0;
}

void pico_tnc_rx_set_cdt_bypass(bool on) {
  s_cdt_bypass = on;
}

bool pico_tnc_rx_cdt_bypass(void) {
  return s_cdt_bypass;
}

void pico_tnc_rx_dbg_get(pico_tnc_rx_dbg_t *out) {
  if (!out) {
    return;
  }
  out->bits = s_tnc.dbg_bits;
  out->ok = s_tnc.dbg_ok;
  out->bad_fcs = s_tnc.dbg_bad_fcs;
  out->abort = s_tnc.dbg_abort;
  out->disc_tr = s_tnc.dbg_disc_tr;
  out->cdt_lvl = s_tnc.cdt_lvl;
  out->adc_min = s_adc_init ? s_adc_min : 0;
  out->adc_max = s_adc_init ? s_adc_max : 0;
  out->dem_min = s_dem_init ? s_dem_min : 0;
  out->dem_max = s_dem_init ? s_dem_max : 0;
  out->cdt = (uint8_t)(s_tnc.cdt ? 1u : 0u);
  out->cdt_byp = s_cdt_bypass ? 1u : 0u;
}

void pico_tnc_rx_dbg_clear(void) {
  s_tnc.dbg_bits = 0;
  s_tnc.dbg_ok = 0;
  s_tnc.dbg_bad_fcs = 0;
  s_tnc.dbg_abort = 0;
  s_tnc.dbg_disc_tr = 0;
  s_adc_init = false;
  s_dem_init = false;
}
