/*
 * D56 — STATUS: id, uptime, capture Fs/overrun + tone burst_n.
 */

#include "rxplan_m0.h"

#include "board_config.h"
#include "mode_store.h"
#include "rx_capture.h"

#include "pico/stdlib.h"
#include "tusb.h"

#include <stdio.h>
#include <string.h>

static volatile bool s_status_req;

void rxplan_m0_request_status(void) {
  s_status_req = true;
}

bool rxplan_m0_status_pending(void) {
  return s_status_req;
}

static bool m0_cdc_write_str(const char *s) {
  size_t off;
  size_t n;

  if (s == NULL || !tud_cdc_connected()) {
    return false;
  }
  n = strlen(s);
  off = 0;
  while (off < n) {
    const uint32_t avail = tud_cdc_write_available();
    uint32_t chunk;
    if (avail == 0u) {
      tud_cdc_write_flush();
      tud_task();
      continue;
    }
    chunk = (uint32_t)(n - off);
    if (chunk > avail) {
      chunk = avail;
    }
    if (tud_cdc_write(s + off, chunk) != chunk) {
      return false;
    }
    off += chunk;
    tud_cdc_write_flush();
    tud_task();
  }
  return true;
}

void rxplan_m0_status_dump_now(void) {
  char line[168];
  const uint32_t up_ms = to_ms_since_boot(get_absolute_time());
  const device_mode_t mode = device_mode_get();
  rx_capture_snap_t cap;

  s_status_req = false;
  rx_capture_get(&cap);

  snprintf(line, sizeof(line),
           "RGNXDBG STATUS id=%s uptime_ms=%lu mode=%u\n", RGNX_RXPLAN_BUILD_ID,
           (unsigned long)up_ms, (unsigned)mode);
  (void)m0_cdc_write_str(line);

  snprintf(line, sizeof(line),
           "RGNXDBG STATUS adc_gpio=%u adc_in=%u af_out_gpio=%u\n",
           (unsigned)BOARD_RADIO_AUDIO_IN_GPIO, (unsigned)BOARD_ADC_INPUT_INDEX,
           (unsigned)BOARD_RADIO_AUDIO_OUT_GPIO);
  (void)m0_cdc_write_str(line);

  snprintf(line, sizeof(line),
           "RGNXDBG STATUS adc_blocks=%lu adc_overruns=%lu samples=%lu "
           "fs_hz_meas=%lu\n",
           (unsigned long)cap.adc_blocks, (unsigned long)cap.adc_overruns,
           (unsigned long)cap.samples, (unsigned long)cap.fs_hz_meas);
  (void)m0_cdc_write_str(line);

  snprintf(line, sizeof(line),
           "RGNXDBG STATUS burst_n=%lu in_burst=%u snap_n=%lu snap_drop=%lu "
           "tone_score=%.3g snr_like=%.3g\n",
           (unsigned long)cap.burst_n, cap.in_burst ? 1u : 0u,
           (unsigned long)cap.burst_snap_n, (unsigned long)cap.burst_snap_drop,
           (double)cap.tone_score, (double)cap.snr_like);
  (void)m0_cdc_write_str(line);

  snprintf(line, sizeof(line),
           "RGNXDBG STATUS capture_run=%u live=1 next=air_transfer_120s "
           "live_window_s=120\n",
           cap.running ? 1u : 0u);
  (void)m0_cdc_write_str(line);

  (void)m0_cdc_write_str("RGNXDBG STATUSEND\n");
}
