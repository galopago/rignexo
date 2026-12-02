/*
 * pico-native OpenTNC variant — KISS AFSK1200 modem (no Zephyr).
 * SPDX-License-Identifier: GPL-3.0-only
 *
 * USB CDC enumerates as a raw KISS serial port for Direwolf / Xastir / etc.
 *
 * D87: adapted from pico-native src/main.c.
 * D-1: STATUS xor replaced by mode_led_pio packet hold.
 * D-2: no stdio_init_all; no tud_task (RIGNEXO main.c owns it).
 */
#include <stdio.h>
#include <string.h>

#include "afsk.h"
#include "board_config.h"
#include "board_pins.h"
#include "globals.h"
#include "hdlc.h"
#include "hdlc_tx.h"
#include "kiss.h"
#include "mode4_tnc.h"
#include "mode_led_pio.h"
#include "pico/stdlib.h"
#include "pico/time.h"
#include "tusb.h"

kiss_parser_t g_kiss;

static uint8_t tx_queue[HDLC_MAX_FRAME];
static volatile size_t tx_queue_len;
static volatile bool tx_pending;

static absolute_time_t next_dbg;
static bool said_hello;
static bool s_hold_armed;
static absolute_time_t s_hold_until;

static void on_hdlc_frame(const uint8_t *data, size_t len, void *user) {
  (void)user;
  uint8_t out[600];
  size_t n = kiss_encode_data(out, sizeof(out), data, len);
  if (n == 0 || !tud_cdc_connected()) {
    return;
  }
  uint32_t sent = 0;
  while (sent < n) {
    uint32_t chunk = tud_cdc_write(out + sent, (uint32_t)(n - sent));
    sent += chunk;
    tud_cdc_write_flush();
    tud_task();
    if (chunk == 0) {
      break;
    }
  }
  mode_led_pio_set_af_good(true);
  s_hold_until = make_timeout_time_ms(BOARD_MODE4_AF_HOLD_MS);
  s_hold_armed = true;
}

static void on_kiss_data(const uint8_t *data, size_t len, void *user) {
  (void)user;
  if (len == 0 || len > sizeof(tx_queue) || tx_pending) {
    return;
  }
  memcpy(tx_queue, data, len);
  tx_queue_len = len;
  tx_pending = true;
}

static void cdc_print(const char *s) {
  if (!tud_cdc_connected()) {
    return;
  }
  size_t n = strlen(s);
  tud_cdc_write(s, (uint32_t)n);
  tud_cdc_write_flush();
}

void mode4_init(void) {
  kiss_parser_init(&g_kiss, on_kiss_data, NULL);
  afsk_init();
  afsk_set_rx_callback(on_hdlc_frame, NULL);
  afsk_rx_start();

  next_dbg = make_timeout_time_ms(2000);
  said_hello = false;
  s_hold_armed = false;
}

void mode4_task(void) {
  afsk_rx_poll();

  if (tud_cdc_connected() && !said_hello) {
    cdc_print("#boot pico-native rx128+ring tx128pp\r\n");
    said_hello = true;
  }

  while (tud_cdc_available()) {
    uint8_t b;
    if (tud_cdc_read(&b, 1) == 1) {
      kiss_parser_byte(&g_kiss, b);
    }
  }

  if (tx_pending && !afsk_tx_busy()) {
    size_t n = tx_queue_len;
    tx_pending = false;
    afsk_tx_frame(tx_queue, n);
  }

  if (s_hold_armed &&
      absolute_time_diff_us(get_absolute_time(), s_hold_until) <= 0) {
    mode_led_pio_set_af_good(false);
    s_hold_armed = false;
  }

  if (absolute_time_diff_us(get_absolute_time(), next_dbg) <= 0) {
    if (tud_cdc_connected()) {
      uint32_t irqs = 0, halves = 0, tx_irqs = 0, tx_ur = 0;
      int16_t sample = 0;
      afsk_rx_debug_stats(&irqs, &halves, &sample);
      afsk_tx_debug_stats(&tx_irqs, &tx_ur);
      char line[128];
      int n = snprintf(
          line, sizeof(line),
          "#dbg irq=%lu half=%lu ov=%lu samp=%d peak=%ld dec=%lu/%lu/%lu "
          "tx=%lu/%lu\r\n",
          (unsigned long)irqs, (unsigned long)halves,
          (unsigned long)afsk_rx_overruns(), (int)sample,
          (long)tnc_state.audio_peak,
          (unsigned long)hdlc_context_flat.successfulDecodes,
          (unsigned long)hdlc_context_highboost.successfulDecodes,
          (unsigned long)hdlc_context_highcut.successfulDecodes,
          (unsigned long)tx_irqs, (unsigned long)tx_ur);
      if (n > 0) {
        tud_cdc_write(line, (uint32_t)n);
        tud_cdc_write_flush();
      }
    }
    next_dbg = make_timeout_time_ms(2000);
  }
}
