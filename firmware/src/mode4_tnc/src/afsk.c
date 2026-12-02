/*
 * TX: OpenTNC PWM modulator — pwmtable + DDS + board_set_hdlc polarity,
 * streamed exactly as board_common_rp.c: two chained DMA channels play
 * modulator_buffer_0/1 (2048 B = 512 samples = 4 bauds each) while
 * refill_modulator_buffer() fills whichever buffer just completed
 * (modulator_callback marks it empty; the pump loop refills it). No
 * whole-frame static buffer.
 *
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "afsk.h"

#include <math.h>
#include <string.h>

#include "board.h"
#include "board_pins.h"
#include "demod.h"
#include "globals.h"
#include "hdlc.h"
#include "hardware/adc.h"
#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/pwm.h"
#include "hardware/structs/adc.h"
#include "hdlc_tx.h"
#include "kiss.h"
#include "layer2.h"
#include "opentnc_pwmtable.h"
#include "pico/stdlib.h"
#include "pico/time.h"
#include "tusb.h"

#define TX_FLAGS_LEAD 40
#define TX_FLAGS_TAIL 4
/*
 * OpenTNC allocate 2^11 bytes/half, then adjust_buffer_size with
 * CONFIG_BUFFER_COMPLETION_RATE=200 → 256 bytes = 128 samples, ring_bits=8.
 */
#define RX_HALF_SAMPLES 128
#define RX_HALF_BYTES (RX_HALF_SAMPLES * (int)sizeof(input_sample))
#define RX_RING_BITS 8 /* 2^8 = RX_HALF_BYTES */

/* OpenTNC MODULATOR_BUFFER_BYTES = 1 << CONFIG_OUTPUT_BUFFER_BYTES_LOGARITHM
 * (11) = 2048 B. adjust_buffer_size(153600 sps, 4 B, 2048) with
 * BUFFER_COMPLETION_RATE=200: limit = 614400/200 = 3072 B, so 2048 stays:
 * 512 samples = 4 bauds per buffer, ring_bits = 11 (read side). */
#define MODULATOR_BUFFER_BYTES 2048
#define MODULATOR_ACTIVE_BYTES MODULATOR_BUFFER_BYTES
#define MODULATOR_SAMPLES (MODULATOR_ACTIVE_BYTES / (int)sizeof(uint32_t))
#define MODULATOR_RING_BITS 11

static uint pwm_slice;
static uint pwm_chan;
static volatile bool tx_busy;

static uint32_t scaled_sine_cycles;
static uint32_t scaled_sine_cycles_per_output_sample;

/* OpenTNC modulator_buffer_0/1 — small ping-pong buffers (4 KB total). */
static uint8_t modulator_buffer_0[MODULATOR_BUFFER_BYTES]
    __attribute__((aligned(MODULATOR_BUFFER_BYTES)));
static uint8_t modulator_buffer_1[MODULATOR_BUFFER_BYTES]
    __attribute__((aligned(MODULATOR_BUFFER_BYTES)));
static int tx_dma0 = -1;
static int tx_dma1 = -1;
static int tx_dma_timer = -1;
static dma_channel_config tx_cfg0;
static dma_channel_config tx_cfg1;
static volatile bool tx0_empty;
static volatile bool tx1_empty;
static volatile bool tx_running;
/* Exact TX-end accounting (ISR adds last count; pump aborts at end). */
static volatile uint32_t tx_played_samples;
static volatile uint32_t tx_last_count0;
static volatile uint32_t tx_last_count1;
static volatile uint32_t tx_dma_irqs;
static volatile uint32_t tx_underruns;

/* Ping-pong ADC DMA — OpenTNC board_common_rp Configure_ADC_DMA (ring+chain). */
static input_sample rx_set0[RX_HALF_SAMPLES]
    __attribute__((aligned(RX_HALF_BYTES)));
static input_sample rx_set1[RX_HALF_SAMPLES]
    __attribute__((aligned(RX_HALF_BYTES)));
static int adc_dma0 = -1;
static int adc_dma1 = -1;
static dma_channel_config adc_cfg0;
static dma_channel_config adc_cfg1;
static volatile bool rx0_ready;
static volatile bool rx1_ready;
static volatile bool rx_running;
static volatile uint32_t rx_dma_irqs;
static volatile uint32_t rx_halves_done;
static volatile uint32_t rx_overruns;
static volatile int16_t rx_last_sample;

extern kiss_parser_t g_kiss;

static afsk_frame_cb g_frame_cb;
static void *g_frame_user;

static void board_disable_rx(void);
static void board_enable_rx(void);

void ptt_set(bool on) {
  gpio_put(PIN_PTT, on ? 1 : 0);
  gpio_put(PIN_PTT_LED, on ? 1 : 0);
}

bool afsk_tx_busy(void) { return tx_busy; }

static void on_ax25_from_opentnc(const uint8_t *data, size_t len) {
  if (g_frame_cb) {
    g_frame_cb(data, len, g_frame_user);
  }
}

void afsk_set_rx_callback(afsk_frame_cb cb, void *user) {
  g_frame_cb = cb;
  g_frame_user = user;
  pico_on_ax25_frame = on_ax25_from_opentnc;
}

static void tx_set_freq(uint32_t hz) {
  scaled_sine_cycles_per_output_sample =
      (hz << 16) / OUTPUT_SAMPLES_PER_SECOND;
}

static void board_set_hdlc_tone(uint32_t bit) {
  /* Working polarity on this board (OpenTNC rp2350 mapping). */
  tx_set_freq(bit ? HIGH_TONE : LOW_TONE);
}

static void usb_kick(void) { tud_task(); }

static void pwm_idle(void) {
  pwm_set_chan_level(pwm_slice, pwm_chan, PWM_PERIOD / 2);
  gpio_set_function(PIN_TX_AUDIO, GPIO_FUNC_SIO);
  gpio_set_dir(PIN_TX_AUDIO, GPIO_OUT);
  gpio_put(PIN_TX_AUDIO, 0);
}

/*
 * TX stream cursor: walks the same segments afsk_tx_frame produced before
 * (txdelay tone → NRZI bits → txtail tone), feeding refill_modulator_buffer
 * one buffer at a time. DDS state (scaled_sine_cycles) is continuous across
 * refills, exactly as in OpenTNC.
 */
typedef struct {
  hdlc_tx_t htx;
  size_t bits;
  size_t bit_idx;
  uint32_t delay_left; /* samples */
  uint32_t tail_left;
  uint32_t baud_left; /* samples left in current baud */
  uint32_t tone_hz;   /* nonzero: tone-only mode (no bits/delay/tail) */
  uint32_t tone_left;
} tx_stream_t;

/* Keep out of core0 2 KB stack (hdlc_tx_t is >1 KB). */
static tx_stream_t tx_stream;

/* OpenTNC board_common.c::rationalize (Farey method) for exact DMA timer. */
struct rational {
  uint32_t numerator;
  uint32_t denominator;
};

static struct rational rationalize(float f, uint32_t limit) {
  struct rational left = {.numerator = 0, .denominator = 1};
  struct rational right = {.numerator = 1, .denominator = 1};
  struct rational mediant;
  bool exact_match = false;
  if (f < 0.5f) {
    right.denominator = ((uint32_t)(1.0f / f)) - 1;
  }
  while (left.denominator <= limit && right.denominator <= limit) {
    mediant.numerator = left.numerator + right.numerator;
    mediant.denominator = left.denominator + right.denominator;
    if (mediant.denominator > limit) {
      break;
    }
    float median = ((float)mediant.numerator) / mediant.denominator;
    if (median == f) {
      exact_match = true;
      break;
    }
    if (median < f) {
      left = mediant;
    } else {
      right = mediant;
    }
  }
  if (exact_match) {
    return mediant;
  }
  float left_err = fabsf(f - ((float)left.numerator) / left.denominator);
  float right_err = fabsf(f - ((float)right.numerator) / right.denominator);
  return (left_err < right_err) ? left : right;
}

static bool tx_has_more(const tx_stream_t *st) {
  if (st->tone_hz != 0) {
    return st->tone_left > 0;
  }
  return st->delay_left > 0 || st->bit_idx < st->bits || st->baud_left > 0 ||
         st->tail_left > 0;
}

/* OpenTNC refill_modulator_buffer() — one buffer, PWM_MODULATOR path:
 * per baud set the tone, then OUTPUT_SAMPLES_PER_BAUD DDS samples.
 * Returns samples emitted (0 when the stream is exhausted). */
static uint32_t tx_refill(tx_stream_t *st, uint8_t *buffer) {
  uint32_t out = 0;
  while (out < (uint32_t)MODULATOR_SAMPLES) {
    if (st->tone_hz != 0) {
      if (st->tone_left == 0) {
        break;
      }
      tx_set_freq(st->tone_hz);
      st->tone_left--;
    } else if (st->delay_left > 0) {
      tx_set_freq(LOW_TONE);
      st->delay_left--;
    } else if (st->bit_idx < st->bits) {
      if (st->baud_left == 0) {
        bool level =
            (st->htx.out[st->bit_idx / 8] >> (st->bit_idx % 8)) & 1;
        board_set_hdlc_tone(level ? 1u : 0u);
        st->baud_left = OUTPUT_SAMPLES_PER_BAUD;
      }
      st->baud_left--;
      if (st->baud_left == 0) {
        st->bit_idx++;
      }
    } else if (st->tail_left > 0) {
      tx_set_freq(LOW_TONE);
      st->tail_left--;
    } else {
      break;
    }

    scaled_sine_cycles += scaled_sine_cycles_per_output_sample;
    uint32_t sine_index =
        ((scaled_sine_cycles & 0xFFFF) * PWM_ENTRIES) >> 16;
    uint32_t sine_value = (uint32_t)pwmtable[sine_index];
    *(uint32_t *)(buffer + out * sizeof(uint32_t)) =
        (sine_value << 16) | sine_value;
    out++;
  }
  return out;
}

static void dma_irq0_install(void);

/* OpenTNC Configure_modulator_DMA — one channel, chained to the other,
 * ring on the read side, memory→peripheral (PWM CC). */
static void Configure_modulator_DMA(dma_channel_config *config, int channel,
                                    int other_channel, uint8_t *buffer) {
  channel_config_set_read_increment(config, true);
  channel_config_set_write_increment(config, false);
  channel_config_set_transfer_data_size(config, DMA_SIZE_32);
  channel_config_set_chain_to(config, other_channel);
  channel_config_set_ring(config, false, MODULATOR_RING_BITS);
  dma_channel_set_config(channel, config, false);
  dma_channel_set_read_addr(channel, buffer, false);
  dma_channel_set_write_addr(channel, &pwm_hw->slice[pwm_slice].cc, false);
}

/* OpenTNC board_disable_tx — un-chain, abort, clear. */
static void tx_dma_stop(void) {
  channel_config_set_chain_to(&tx_cfg0, tx_dma0);
  channel_config_set_chain_to(&tx_cfg1, tx_dma1);
  dma_channel_set_config(tx_dma0, &tx_cfg0, false);
  dma_channel_set_config(tx_dma1, &tx_cfg1, false);
  dma_channel_set_irq0_enabled(tx_dma0, false);
  dma_channel_set_irq0_enabled(tx_dma1, false);
  dma_channel_abort(tx_dma0);
  dma_channel_abort(tx_dma1);
  busy_wait_ms(1);
  dma_channel_acknowledge_irq0(tx_dma0);
  dma_channel_acknowledge_irq0(tx_dma1);
  tx_running = false;
  tx0_empty = false;
  tx1_empty = false;
}

/*
 * OpenTNC board_enable_tx → play → board_disable_tx, blocking variant:
 * pre-fill both buffers, start ch0, then refill whichever buffer the
 * modulator_callback marked empty until the stream is played out.
 * Termination is by exact played-sample accounting + abort (chained DMA
 * has no natural idle state).
 */
static void tx_stream_play(tx_stream_t *st) {
  if (tx_dma0 < 0) {
    tx_dma0 = dma_claim_unused_channel(true);
  }
  if (tx_dma1 < 0) {
    tx_dma1 = dma_claim_unused_channel(true);
  }
  if (tx_dma_timer < 0) {
    tx_dma_timer = dma_claim_unused_timer(true);
  }
  dma_irq0_install();

  /* OpenTNC board_enable_tx: PWM on, half-scale. */
  gpio_set_function(PIN_TX_AUDIO, GPIO_FUNC_PWM);
  pwm_config cfg = pwm_get_default_config();
  pwm_config_set_wrap(&cfg, PWM_PERIOD);
  pwm_config_set_clkdiv_int(&cfg, 1);
  pwm_init(pwm_slice, &cfg, false);
  pwm_set_chan_level(pwm_slice, pwm_chan, PWM_PERIOD / 2);
  pwm_set_enabled(pwm_slice, true);

  uint32_t sys = clock_get_hz(clk_sys);
  struct rational dma_timer =
      rationalize((float)OUTPUT_SAMPLES_PER_SECOND / (float)sys, 0xFFFF);
  dma_timer_set_fraction(tx_dma_timer, (uint16_t)dma_timer.numerator,
                         (uint16_t)dma_timer.denominator);

  tx_cfg0 = dma_channel_get_default_config(tx_dma0);
  tx_cfg1 = dma_channel_get_default_config(tx_dma1);
  Configure_modulator_DMA(&tx_cfg0, tx_dma0, tx_dma1, modulator_buffer_0);
  Configure_modulator_DMA(&tx_cfg1, tx_dma1, tx_dma0, modulator_buffer_1);
  channel_config_set_dreq(&tx_cfg0, dma_get_timer_dreq(tx_dma_timer));
  channel_config_set_dreq(&tx_cfg1, dma_get_timer_dreq(tx_dma_timer));
  dma_channel_set_config(tx_dma0, &tx_cfg0, false);
  dma_channel_set_config(tx_dma1, &tx_cfg1, false);

  tx0_empty = false;
  tx1_empty = false;
  tx_played_samples = 0;

  uint32_t n0 = tx_refill(st, modulator_buffer_0);
  uint32_t n1 = tx_refill(st, modulator_buffer_1);
  tx_last_count0 = n0;
  tx_last_count1 = n1;
  if (n0 == 0) {
    return;
  }

  dma_channel_set_read_addr(tx_dma0, modulator_buffer_0, false);
  dma_channel_set_write_addr(tx_dma0, &pwm_hw->slice[pwm_slice].cc, false);
  dma_channel_set_trans_count(tx_dma0, n0, false);
  dma_channel_set_irq0_enabled(tx_dma0, true);
  bool use_ch1 = (n1 > 0);
  if (use_ch1) {
    dma_channel_set_read_addr(tx_dma1, modulator_buffer_1, false);
    dma_channel_set_write_addr(tx_dma1, &pwm_hw->slice[pwm_slice].cc, false);
    dma_channel_set_trans_count(tx_dma1, n1, false);
    dma_channel_set_irq0_enabled(tx_dma1, true);
  } else {
    /* Tiny stream fitting one buffer: no chain partner. */
    channel_config_set_chain_to(&tx_cfg0, tx_dma0);
    dma_channel_set_config(tx_dma0, &tx_cfg0, false);
  }

  uint32_t emitted = n0 + n1;
  tx_running = true;
  dma_channel_start(tx_dma0);

  while (1) {
    usb_kick();
    tight_loop_contents();

    if (tx0_empty) {
      tx0_empty = false;
      if (tx_has_more(st)) {
        uint32_t n = tx_refill(st, modulator_buffer_0);
        tx_last_count0 = n;
        emitted += n;
        dma_channel_set_trans_count(tx_dma0, n, false);
      }
    }
    if (tx1_empty) {
      tx1_empty = false;
      if (tx_has_more(st)) {
        uint32_t n = tx_refill(st, modulator_buffer_1);
        tx_last_count1 = n;
        emitted += n;
        dma_channel_set_trans_count(tx_dma1, n, false);
      }
    }

    if (!tx_has_more(st) && tx_played_samples >= emitted) {
      break;
    }
  }

  tx_dma_stop();
}

void afsk_tx_tone(bool mark_not_space, uint32_t ms) {
  if (tx_busy) {
    return;
  }
  tx_busy = true;
  scaled_sine_cycles = 0;
  board_disable_rx();
  ptt_set(true);

  memset(&tx_stream, 0, sizeof(tx_stream));
  tx_stream.tone_hz = mark_not_space ? LOW_TONE : HIGH_TONE;
  tx_stream.tone_left = (OUTPUT_SAMPLES_PER_SECOND / 1000u) * ms;
  tx_stream_play(&tx_stream);

  ptt_set(false);
  pwm_idle();
  tx_busy = false;
  board_enable_rx();
}

void afsk_tx_frame(const uint8_t *payload, size_t len) {
  if (tx_busy || len == 0 || len > HDLC_MAX_FRAME - 2) {
    return;
  }
  tx_busy = true;
  scaled_sine_cycles = 0;

  /* OpenTNC board_disable_rx before TX */
  board_disable_rx();

  memset(&tx_stream, 0, sizeof(tx_stream));
  tx_stream.bits = hdlc_encode_frame(&tx_stream.htx, payload, len,
                                     TX_FLAGS_LEAD, TX_FLAGS_TAIL);

  uint32_t txdelay_ms = (uint32_t)g_kiss.params.txdelay * 10u;
  uint32_t txtail_ms = (uint32_t)g_kiss.params.txtail * 10u;
  if (txdelay_ms < 250) {
    txdelay_ms = 250;
  }
  tx_stream.delay_left =
      (OUTPUT_SAMPLES_PER_SECOND / 1000u) * txdelay_ms;
  tx_stream.tail_left = (OUTPUT_SAMPLES_PER_SECOND / 1000u) * txtail_ms;

  ptt_set(true);
  tx_stream_play(&tx_stream);
  ptt_set(false);
  pwm_idle();
  /* OpenTNC re-inits demod when returning to RX after TX */
  ReInitDemodulator();
  tx_busy = false;
  board_enable_rx();
}

/*
 * OpenTNC sampler_callback + modulator_callback + Zephyr dma_rpi_pico_isr:
 *   ISR acks, disables channel IRQ0, then callback marks the buffer
 *   ready/empty and re-enables IRQ0. RX and TX share DMA_IRQ_0.
 * Ring wraps WRITE_ADDR (RX); RP2350 TRANS_COUNT RELOAD restores the
 * count on each chain re-trigger — no invented reload of addr/count.
 */
static volatile bool dma_irq0_installed;

static void __isr __time_critical_func(dma_irq0_handler)(void) {
  uint32_t pending = dma_hw->ints0;

  if (pending & (1u << adc_dma0)) {
    dma_hw->ints0 = 1u << adc_dma0;
    dma_channel_set_irq0_enabled(adc_dma0, false);
    if (rx0_ready) {
      rx_overruns++;
    }
    rx0_ready = true;
    rx_dma_irqs++;
    rx_last_sample = rx_set0[RX_HALF_SAMPLES / 2];
    dma_channel_set_irq0_enabled(adc_dma0, true);
  }
  if (pending & (1u << adc_dma1)) {
    dma_hw->ints0 = 1u << adc_dma1;
    dma_channel_set_irq0_enabled(adc_dma1, false);
    if (rx1_ready) {
      rx_overruns++;
    }
    rx1_ready = true;
    rx_dma_irqs++;
    rx_last_sample = rx_set1[RX_HALF_SAMPLES / 2];
    dma_channel_set_irq0_enabled(adc_dma1, true);
  }
  /* OpenTNC modulator_callback: mark the played buffer empty. */
  if (tx_running && tx_dma0 >= 0 && (pending & (1u << tx_dma0))) {
    dma_hw->ints0 = 1u << tx_dma0;
    dma_channel_set_irq0_enabled(tx_dma0, false);
    if (tx0_empty) {
      tx_underruns++;
    }
    tx_played_samples += tx_last_count0;
    tx_dma_irqs++;
    tx0_empty = true;
    dma_channel_set_irq0_enabled(tx_dma0, true);
  }
  if (tx_running && tx_dma1 >= 0 && (pending & (1u << tx_dma1))) {
    dma_hw->ints0 = 1u << tx_dma1;
    dma_channel_set_irq0_enabled(tx_dma1, false);
    if (tx1_empty) {
      tx_underruns++;
    }
    tx_played_samples += tx_last_count1;
    tx_dma_irqs++;
    tx1_empty = true;
    dma_channel_set_irq0_enabled(tx_dma1, true);
  }
}

static void dma_irq0_install(void) {
  if (!dma_irq0_installed) {
    irq_set_exclusive_handler(DMA_IRQ_0, dma_irq0_handler);
    irq_set_enabled(DMA_IRQ_0, true);
    dma_irq0_installed = true;
  }
}

/* OpenTNC Configure_ADC_DMA — ring + chain, exact. */
static void Configure_ADC_DMA(dma_channel_config *config, int channel,
                              int other_channel, input_sample *buffer,
                              int32_t sample_count, int32_t ring_bits) {
  channel_config_set_read_increment(config, false);
  channel_config_set_write_increment(config, true);
  channel_config_set_dreq(config, DREQ_ADC);
  channel_config_set_transfer_data_size(config, DMA_SIZE_16);
  channel_config_set_chain_to(config, other_channel);
  channel_config_set_ring(config, true, ring_bits);
  dma_channel_set_config(channel, config, false);
  dma_channel_set_read_addr(channel, &adc_hw->fifo, false);
  dma_channel_set_write_addr(channel, buffer, false);
  dma_channel_set_trans_count(channel, sample_count, false);
  dma_channel_set_irq0_enabled(channel, true);
}

/* OpenTNC cleanup_my_dma_channel */
static void cleanup_my_dma_channel(unsigned int channel) {
  dma_channel_set_irq0_enabled(channel, false);
  dma_channel_abort(channel);
  busy_wait_ms(1);
  dma_channel_acknowledge_irq0(channel);
}

static void board_disable_rx(void) {
  if (!rx_running) {
    return;
  }
  adc_run(false);
  busy_wait_ms(1);
  channel_config_set_chain_to(&adc_cfg0, adc_dma0);
  channel_config_set_chain_to(&adc_cfg1, adc_dma1);
  dma_channel_set_config(adc_dma0, &adc_cfg0, false);
  dma_channel_set_config(adc_dma1, &adc_cfg1, false);
  cleanup_my_dma_channel((unsigned int)adc_dma0);
  cleanup_my_dma_channel((unsigned int)adc_dma1);
  adc_fifo_drain();
  rx0_ready = false;
  rx1_ready = false;
  rx_running = false;
}

static void board_enable_rx(void) {
  if (rx_running) {
    return;
  }
  /* OpenTNC board_enable_rx → Configure_ADC_DMA ×2, start ch0, adc_run */
  adc_cfg0 = dma_channel_get_default_config(adc_dma0);
  adc_cfg1 = dma_channel_get_default_config(adc_dma1);
  Configure_ADC_DMA(&adc_cfg0, adc_dma0, adc_dma1, rx_set0, RX_HALF_SAMPLES,
                    RX_RING_BITS);
  Configure_ADC_DMA(&adc_cfg1, adc_dma1, adc_dma0, rx_set1, RX_HALF_SAMPLES,
                    RX_RING_BITS);

  dma_irq0_install();

  adc_fifo_drain();
  dma_channel_start(adc_dma0);
  adc_run(true);
  rx_running = true;
}

void afsk_rx_start(void) {
  adc_gpio_init(PIN_RX_ADC);
  adc_init();
  adc_select_input(PIN_ADC_INPUT);
  /* OpenTNC board_common_rp: FIFO + DREQ, flag bad conversions, no byte shift */
  adc_fifo_setup(true, true, 1, true, false);
  adc_set_clkdiv((48000000.0f / (float)SAMPLES_PER_SECOND) - 1.0f);

  if (adc_dma0 < 0) {
    adc_dma0 = dma_claim_unused_channel(true);
  }
  if (adc_dma1 < 0) {
    adc_dma1 = dma_claim_unused_channel(true);
  }

  ReInitDemodulator();
  board_enable_rx();
}

void afsk_rx_poll(void) {
  if (tx_busy) {
    return;
  }
  if (!rx_running) {
    board_enable_rx();
  }
  /* Same as OpenTNC board_transceiver: process whichever half is ready. */
  if (rx0_ready) {
    rx0_ready = false;
    board_handle_samples(rx_set0, RX_HALF_SAMPLES);
    rx_halves_done++;
  }
  if (rx1_ready) {
    rx1_ready = false;
    board_handle_samples(rx_set1, RX_HALF_SAMPLES);
    rx_halves_done++;
  }
}

void afsk_rx_debug_stats(uint32_t *dma_irqs, uint32_t *halves,
                         int16_t *last_sample) {
  if (dma_irqs) {
    *dma_irqs = rx_dma_irqs;
  }
  if (halves) {
    *halves = rx_halves_done;
  }
  if (last_sample) {
    *last_sample = rx_last_sample;
  }
}

uint32_t afsk_rx_overruns(void) { return rx_overruns; }

void afsk_tx_debug_stats(uint32_t *dma_irqs, uint32_t *underruns) {
  if (dma_irqs) {
    *dma_irqs = tx_dma_irqs;
  }
  if (underruns) {
    *underruns = tx_underruns;
  }
}

/*
 * OpenTNC adc_loopback-style stimulus at 38400 sps.
 * amp_shift: 2 = full OpenTNC loopback (<<2); 4 ≈ RF-level peak~200.
 */
static uint32_t demod_selftest_amp(int amp_shift) {
  static const uint8_t payload[] = {
      0x82, 0x86, 0x64, 0x86, 0x86, 0x40, 0x60, 0xA8, 0x8A, 0xA6,
      0xA8, 0x40, 0x40, 0x61, 0x03, 0xF0, 'H',  'I'};
  hdlc_tx_t htx;
  size_t nbits = hdlc_encode_frame(&htx, payload, sizeof(payload), 30, 3);
  uint32_t before = hdlc_context_flat.successfulDecodes +
                    hdlc_context_highboost.successfulDecodes +
                    hdlc_context_highcut.successfulDecodes;

  input_sample buf[RX_HALF_SAMPLES];
  size_t at = 0;
  uint32_t phase = 0;

  ReInitDemodulator();

  for (size_t bi = 0; bi < nbits; bi++) {
    bool nrzi = (htx.out[bi / 8] >> (bi % 8)) & 1;
    uint32_t hz = nrzi ? (uint32_t)LOW_TONE : (uint32_t)HIGH_TONE;
    uint32_t phase_inc = (hz << 16) / (uint32_t)SAMPLES_PER_SECOND;
    for (uint32_t s = 0; s < (uint32_t)SAMPLES_PER_BAUD; s++) {
      phase += phase_inc;
      uint32_t sine_index = ((phase & 0xFFFF) * PWM_ENTRIES) >> 16;
      int32_t ac = (int32_t)pwmtable[sine_index % PWM_ENTRIES] - 128;
      buf[at++] = (input_sample)(0x800 + (ac << amp_shift));
      if (at >= RX_HALF_SAMPLES) {
        board_handle_samples(buf, RX_HALF_SAMPLES);
        at = 0;
      }
    }
  }
  if (at >= OVERSAMPLING) {
    at -= (at % OVERSAMPLING);
    if (at) {
      board_handle_samples(buf, (uint32_t)at);
    }
  }

  uint32_t after = hdlc_context_flat.successfulDecodes +
                   hdlc_context_highboost.successfulDecodes +
                   hdlc_context_highcut.successfulDecodes;
  return after - before;
}

uint32_t afsk_demod_selftest(void) {
  board_disable_rx();
  uint32_t full = demod_selftest_amp(2); /* OpenTNC loopback level */
  uint32_t low = demod_selftest_amp(0);  /* weak ≈ ±128, near RF quiet */
  uint32_t mid = demod_selftest_amp(1);  /* ±256 */
  /* stash mid/low in peak-like side channel via statics read by dbg */
  rx_last_sample = (int16_t)((full & 0xF) | ((mid & 0xF) << 4) | ((low & 0xF) << 8));
  ReInitDemodulator();
  board_enable_rx();
  return full;
}

void afsk_init(void) {
  gpio_init(PIN_PTT);
  gpio_set_dir(PIN_PTT, GPIO_OUT);
  gpio_put(PIN_PTT, 0);
  gpio_init(PIN_PTT_LED);
  gpio_set_dir(PIN_PTT_LED, GPIO_OUT);
  gpio_put(PIN_PTT_LED, 0);

  gpio_disable_pulls(PIN_TX_AUDIO);
  pwm_slice = pwm_gpio_to_slice_num(PIN_TX_AUDIO);
  pwm_chan = pwm_gpio_to_channel(PIN_TX_AUDIO);
  gpio_set_function(PIN_TX_AUDIO, GPIO_FUNC_PWM);

  /* OpenTNC: pwm_config_set_wrap(..., PWM_PERIOD) */
  pwm_config cfg = pwm_get_default_config();
  pwm_config_set_clkdiv_int(&cfg, 1);
  pwm_config_set_wrap(&cfg, PWM_PERIOD);
  pwm_init(pwm_slice, &cfg, true);
  pwm_idle();

  tx_set_freq(LOW_TONE);
  InitDemodulator();
  tx_busy = false;
}
