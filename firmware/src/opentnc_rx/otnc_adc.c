#include "otnc_adc.h"

#include "board_config.h"
#include "otnc_rx.h"

#include "hardware/adc.h"
#include "hardware/dma.h"
#include "hardware/irq.h"
#include "hardware/structs/adc.h"

#include <string.h>

/* Ring wrap requires alignment to the ring size (2048 B). */
static int16_t s_set0[OTNC_ADC_SAMPLES] __attribute__((aligned(OTNC_ADC_BUF_BYTES)));
static int16_t s_set1[OTNC_ADC_SAMPLES] __attribute__((aligned(OTNC_ADC_BUF_BYTES)));

static int s_dma0 = -1;
static int s_dma1 = -1;
static dma_channel_config s_cfg0;
static dma_channel_config s_cfg1;

static volatile bool s_ready0;
static volatile bool s_ready1;
static volatile uint32_t s_overruns;
static volatile bool s_running;
static uint32_t s_inject_fill;

static void otnc_adc_arm(int channel, int other, int16_t *buf) {
  dma_channel_config *cfg = (channel == s_dma0) ? &s_cfg0 : &s_cfg1;
  *cfg = dma_channel_get_default_config(channel);
  channel_config_set_read_increment(cfg, false);
  channel_config_set_write_increment(cfg, true);
  channel_config_set_dreq(cfg, DREQ_ADC);
  channel_config_set_transfer_data_size(cfg, DMA_SIZE_16);
  channel_config_set_chain_to(cfg, other);
  channel_config_set_ring(cfg, true, OTNC_ADC_RING_BITS);
  dma_channel_set_config(channel, cfg, false);
  dma_channel_set_read_addr(channel, &adc_hw->fifo, false);
  dma_channel_set_write_addr(channel, buf, false);
  dma_channel_set_trans_count(channel, OTNC_ADC_SAMPLES, false);
  dma_channel_set_irq0_enabled(channel, true);
}

/* OpenTNC sampler_callback: flag + overrun, no Demodulate.
 * TRANS_COUNT / WRITE_ADDR reload on the next chain trigger from the
 * values written in otnc_adc_arm (RP2350 DMA, same as RP2040). */
static void otnc_adc_irq(void) {
  if (s_dma0 >= 0 && dma_channel_get_irq0_status(s_dma0)) {
    dma_channel_acknowledge_irq0(s_dma0);
    if (s_ready0) {
      s_overruns++;
    }
    s_ready0 = true;
    dma_channel_set_irq0_enabled(s_dma0, true);
  }
  if (s_dma1 >= 0 && dma_channel_get_irq0_status(s_dma1)) {
    dma_channel_acknowledge_irq0(s_dma1);
    if (s_ready1) {
      s_overruns++;
    }
    s_ready1 = true;
    dma_channel_set_irq0_enabled(s_dma1, true);
  }
}

void otnc_adc_start(void) {
  if (s_running) {
    return;
  }

  adc_init();
  adc_gpio_init(BOARD_RADIO_AUDIO_IN_GPIO);
  adc_select_input(BOARD_ADC_INPUT_INDEX);
  adc_set_clkdiv(OTNC_ADC_CLKDIV);
  adc_fifo_setup(true, true, 1, true, 0);
  adc_fifo_drain();

  s_ready0 = false;
  s_ready1 = false;

  if (s_dma0 < 0) {
    s_dma0 = dma_claim_unused_channel(true);
    s_dma1 = dma_claim_unused_channel(true);
    irq_set_exclusive_handler(DMA_IRQ_0, otnc_adc_irq);
    irq_set_enabled(DMA_IRQ_0, true);
  }

  otnc_adc_arm(s_dma0, s_dma1, s_set0);
  otnc_adc_arm(s_dma1, s_dma0, s_set1);
  dma_channel_start(s_dma0);
  adc_run(true);
  s_running = true;
}

void otnc_adc_stop(void) {
  if (!s_running && s_dma0 < 0) {
    return;
  }
  adc_run(false);
  if (s_dma0 >= 0) {
    /* board_disable_rx: unchain before abort so a completion cannot
     * retrigger the other channel. */
    channel_config_set_chain_to(&s_cfg0, s_dma0);
    channel_config_set_chain_to(&s_cfg1, s_dma1);
    dma_channel_set_config(s_dma0, &s_cfg0, false);
    dma_channel_set_config(s_dma1, &s_cfg1, false);
    dma_channel_set_irq0_enabled(s_dma0, false);
    dma_channel_set_irq0_enabled(s_dma1, false);
    dma_channel_abort(s_dma0);
    dma_channel_abort(s_dma1);
    dma_channel_acknowledge_irq0(s_dma0);
    dma_channel_acknowledge_irq0(s_dma1);
  }
  s_ready0 = false;
  s_ready1 = false;
  s_running = false;
}

void otnc_adc_drop_ready(void) {
  s_ready0 = false;
  s_ready1 = false;
}

uint32_t otnc_adc_service(void) {
  uint32_t n = 0;
  if (s_ready0) {
    otnc_rx_handle_block(s_set0, OTNC_ADC_SAMPLES);
    s_ready0 = false;
    n += OTNC_ADC_SAMPLES;
  }
  if (s_ready1) {
    otnc_rx_handle_block(s_set1, OTNC_ADC_SAMPLES);
    s_ready1 = false;
    n += OTNC_ADC_SAMPLES;
  }
  return n;
}

uint32_t otnc_adc_overruns(void) {
  return s_overruns;
}

void otnc_adc_inject_reset_fill(void) {
  s_inject_fill = 0;
}

void otnc_adc_inject_bytes(const uint8_t *data, size_t len) {
  if (data == NULL || len == 0u) {
    return;
  }
  while (len > 0u) {
    const uint32_t space = OTNC_ADC_BUF_BYTES - s_inject_fill;
    uint32_t n = (uint32_t)len;
    if (n > space) {
      n = space;
    }
    memcpy((uint8_t *)s_set0 + s_inject_fill, data, n);
    s_inject_fill += n;
    data += n;
    len -= n;
    if (s_inject_fill == OTNC_ADC_BUF_BYTES) {
      otnc_rx_handle_block(s_set0, OTNC_ADC_SAMPLES);
      s_inject_fill = 0;
    }
  }
}
