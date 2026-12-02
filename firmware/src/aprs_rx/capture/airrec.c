/*
 * D72 / RXPLAN_AIRREC1B — SPSC ring → CDC; resumable frozen BEGIN/END.
 * Partial tud_cdc_write is normal — never restart a banner from byte 0.
 * No USB in ADC alarm path. Drop-newest if ring full.
 */

#include "airrec.h"

#include "afsk_bell202.h"
#include "rx_decode.h"

#include "pico/stdlib.h"
#include "tusb.h"

#include <stdio.h>
#include <string.h>

typedef enum {
  AIRREC_IDLE = 0,
  AIRREC_NEED_BEGIN,
  AIRREC_STREAM,
  AIRREC_NEED_END,
  AIRREC_ABORT,
} airrec_phase_t;

static uint16_t s_ring[AIRREC_RING_BLOCKS][RX_CAPTURE_BLOCK_N];
static uint16_t s_head;
static uint16_t s_tail;
static uint16_t s_count;

static airrec_phase_t s_phase;
static bool s_status_req;
static bool s_kiss_was;
static uint32_t s_seconds;
static uint32_t s_samples_expect;
static uint32_t s_samples_pushed;
static uint32_t s_samples_sent;
static uint32_t s_drop_blocks;
static uint32_t s_ring_hwm;
static uint32_t s_overruns0;
static uint32_t s_t0_ms;
static uint16_t s_tx_off;
static bool s_have_tx;
static bool s_stop_req;
static uint16_t s_tx_blk[RX_CAPTURE_BLOCK_N];

/* Frozen ASCII banner + resume offset (D72 — never restart mid-string). */
static char s_ban[192];
static size_t s_ban_len;
static size_t s_ban_off;
static bool s_ban_active;
static bool s_begin_frozen;
static bool s_end_frozen;

static bool airrec_cdc_write(const void *data, size_t n, size_t *wrote) {
  const uint8_t *p = (const uint8_t *)data;
  size_t off = 0;

  if (wrote) {
    *wrote = 0;
  }
  if (!tud_cdc_connected() || data == NULL || n == 0u) {
    return false;
  }
  while (off < n) {
    uint32_t avail = tud_cdc_write_available();
    uint32_t chunk;
    if (avail == 0u) {
      tud_cdc_write_flush();
      tud_task();
      break;
    }
    chunk = (uint32_t)(n - off);
    if (chunk > avail) {
      chunk = avail;
    }
    if (tud_cdc_write(p + off, chunk) != chunk) {
      break;
    }
    off += chunk;
  }
  if (off > 0u) {
    tud_cdc_write_flush();
  }
  if (wrote) {
    *wrote = off;
  }
  return off == n;
}

static void airrec_ban_clear(void) {
  s_ban_len = 0;
  s_ban_off = 0;
  s_ban_active = false;
}

static void airrec_ban_freeze(const char *s) {
  size_t n;

  if (s == NULL) {
    airrec_ban_clear();
    return;
  }
  n = strlen(s);
  if (n >= sizeof(s_ban)) {
    n = sizeof(s_ban) - 1u;
  }
  memcpy(s_ban, s, n);
  s_ban[n] = '\0';
  s_ban_len = n;
  s_ban_off = 0;
  s_ban_active = (n > 0u);
}

/* Resume frozen banner; true when fully shipped. */
static bool airrec_ban_poll(void) {
  size_t wrote = 0;
  size_t left;

  if (!s_ban_active) {
    return true;
  }
  left = s_ban_len - s_ban_off;
  if (left == 0u) {
    s_ban_active = false;
    return true;
  }
  (void)airrec_cdc_write(s_ban + s_ban_off, left, &wrote);
  s_ban_off += wrote;
  if (s_ban_off >= s_ban_len) {
    s_ban_active = false;
    return true;
  }
  return false;
}

static void airrec_ring_reset(void) {
  s_head = 0;
  s_tail = 0;
  s_count = 0;
  s_have_tx = false;
  s_tx_off = 0;
}

static void airrec_finish_idle(void) {
  s_phase = AIRREC_IDLE;
  airrec_ring_reset();
  airrec_ban_clear();
  s_begin_frozen = false;
  s_end_frozen = false;
  s_stop_req = false;
  rx_decode_set_kiss(s_kiss_was);
  /* D75: release 26400 capture ADC; restore DW Profile A @ 24 kHz. */
  rx_capture_stop();
  afsk_dw_rx_resume_from_capture();
}

void airrec_init(void) {
  airrec_ring_reset();
  airrec_ban_clear();
  s_phase = AIRREC_IDLE;
  s_status_req = false;
  s_kiss_was = true;
  s_seconds = 0;
  s_samples_expect = 0;
  s_samples_pushed = 0;
  s_samples_sent = 0;
  s_drop_blocks = 0;
  s_ring_hwm = 0;
  s_overruns0 = 0;
  s_t0_ms = 0;
  s_stop_req = false;
  s_begin_frozen = false;
  s_end_frozen = false;
}

void airrec_arm(uint32_t seconds) {
  rx_capture_snap_t snap;

  if (seconds == 0u) {
    seconds = AIRREC_DEFAULT_SECONDS;
  }
  if (seconds > 600u) {
    seconds = 600u;
  }

  /* Re-arm cancels any wedged session. */
  airrec_ring_reset();
  airrec_ban_clear();
  s_seconds = seconds;
  s_samples_expect = seconds * RX_CAPTURE_FS_HZ;
  s_samples_pushed = 0;
  s_samples_sent = 0;
  s_drop_blocks = 0;
  s_ring_hwm = 0;
  s_stop_req = false;
  s_begin_frozen = false;
  s_end_frozen = false;
  s_t0_ms = to_ms_since_boot(get_absolute_time());

  /* D75: DW owns ADC @ 24 kHz — suspend, then start capture @ 26400. */
  afsk_dw_rx_suspend_for_capture();
  rx_capture_start();

  rx_capture_get(&snap);
  s_overruns0 = snap.adc_overruns;

  s_kiss_was = rx_decode_kiss();
  rx_decode_set_kiss(false);

  s_phase = AIRREC_NEED_BEGIN;
}

void airrec_stop(void) {
  if (s_phase == AIRREC_IDLE) {
    return;
  }
  s_stop_req = true;
  /* Discard queued PCM — force IDLE path via short ABORT banner. */
  airrec_ring_reset();
  airrec_ban_freeze("RGNX AIRREC ABORT\n");
  s_begin_frozen = false;
  s_end_frozen = false;
  s_phase = AIRREC_ABORT;
}

bool airrec_armed(void) {
  return s_phase != AIRREC_IDLE;
}

bool airrec_quiet(void) {
  return s_phase != AIRREC_IDLE;
}

void airrec_push_block(const uint16_t *blk, unsigned n) {
  uint16_t t;
  unsigned i;

  if (s_phase != AIRREC_STREAM && s_phase != AIRREC_NEED_BEGIN) {
    return;
  }
  if (s_stop_req) {
    return;
  }
  if (s_samples_pushed >= s_samples_expect) {
    if (s_phase == AIRREC_STREAM) {
      s_phase = AIRREC_NEED_END;
    } else {
      s_stop_req = true; /* BEGIN path will go NEED_END after banner */
    }
    return;
  }
  if (blk == NULL || n != RX_CAPTURE_BLOCK_N) {
    return;
  }
  if (s_count >= AIRREC_RING_BLOCKS) {
    s_drop_blocks++;
    return;
  }

  t = s_tail;
  for (i = 0; i < RX_CAPTURE_BLOCK_N; i++) {
    s_ring[t][i] = blk[i];
  }
  s_tail = (uint16_t)((t + 1u) % AIRREC_RING_BLOCKS);
  s_count++;
  if (s_count > s_ring_hwm) {
    s_ring_hwm = s_count;
  }
  s_samples_pushed += RX_CAPTURE_BLOCK_N;

  if (s_samples_pushed >= s_samples_expect) {
    if (s_phase == AIRREC_STREAM) {
      s_phase = AIRREC_NEED_END;
    } else {
      s_stop_req = true;
    }
  }
}

static void airrec_try_begin(void) {
  if (!s_begin_frozen) {
    char line[160];
    snprintf(line, sizeof(line),
             "RGNX AIRREC BEGIN id=RXPLAN_AIRREC1B fs_hz=%u format=u16le_u12 "
             "samples_expect=%lu ring_blocks=%u\n",
             (unsigned)RX_CAPTURE_FS_HZ, (unsigned long)s_samples_expect,
             (unsigned)AIRREC_RING_BLOCKS);
    airrec_ban_freeze(line);
    s_begin_frozen = true;
  }
  if (!airrec_ban_poll()) {
    return;
  }
  if (s_stop_req || s_samples_pushed >= s_samples_expect) {
    s_phase = AIRREC_NEED_END;
  } else {
    s_phase = AIRREC_STREAM;
  }
}

static void airrec_freeze_end_once(void) {
  char line[200];
  rx_capture_snap_t snap;
  uint32_t now_ms;
  uint32_t dur_ms;
  uint32_t ov;

  if (s_end_frozen) {
    return;
  }
  rx_capture_get(&snap);
  now_ms = to_ms_since_boot(get_absolute_time());
  dur_ms = (now_ms >= s_t0_ms) ? (now_ms - s_t0_ms) : 0u;
  ov = (snap.adc_overruns >= s_overruns0) ? (snap.adc_overruns - s_overruns0)
                                          : snap.adc_overruns;

  snprintf(line, sizeof(line),
           "RGNX AIRREC END samples=%lu adc_overruns=%lu airrec_drop=%lu "
           "fs_hz_meas=%lu duration_ms=%lu ring_hwm=%lu samples_pushed=%lu\n",
           (unsigned long)s_samples_sent, (unsigned long)ov,
           (unsigned long)s_drop_blocks, (unsigned long)snap.fs_hz_meas,
           (unsigned long)dur_ms, (unsigned long)s_ring_hwm,
           (unsigned long)s_samples_pushed);
  airrec_ban_freeze(line);
  s_end_frozen = true;
}

static void airrec_try_end(void) {
  /* Drain ring + latched block before freezing END. */
  if (s_count > 0u || s_have_tx) {
    return;
  }
  airrec_freeze_end_once();
  if (airrec_ban_poll()) {
    airrec_finish_idle();
  }
}

static void airrec_stream_bytes(void) {
  size_t wrote = 0;
  const uint8_t *p;
  size_t left;

  if (!s_have_tx) {
    uint16_t h;
    unsigned i;
    if (s_count == 0u) {
      return;
    }
    h = s_head;
    for (i = 0; i < RX_CAPTURE_BLOCK_N; i++) {
      s_tx_blk[i] = s_ring[h][i];
    }
    s_head = (uint16_t)((h + 1u) % AIRREC_RING_BLOCKS);
    s_count--;
    s_have_tx = true;
    s_tx_off = 0;
  }

  p = (const uint8_t *)s_tx_blk + s_tx_off;
  left = (size_t)(RX_CAPTURE_BLOCK_N * sizeof(uint16_t)) - (size_t)s_tx_off;
  (void)airrec_cdc_write(p, left, &wrote);
  s_tx_off = (uint16_t)(s_tx_off + wrote);
  if (s_tx_off >= (uint16_t)(RX_CAPTURE_BLOCK_N * sizeof(uint16_t))) {
    s_samples_sent += RX_CAPTURE_BLOCK_N;
    s_have_tx = false;
    s_tx_off = 0;
  }
}

void airrec_poll(void) {
  /* More CDC progress per turn when host is draining (D72). */
  unsigned budget = 32u;

  if (s_phase == AIRREC_IDLE) {
    return;
  }

  while (budget-- > 0u) {
    if (s_phase == AIRREC_NEED_BEGIN) {
      airrec_try_begin();
      if (s_phase == AIRREC_NEED_BEGIN) {
        break; /* banner incomplete — wait for more CDC space */
      }
      continue;
    }
    if (s_phase == AIRREC_STREAM) {
      if (s_count == 0u && !s_have_tx) {
        break;
      }
      airrec_stream_bytes();
      if (tud_cdc_write_available() == 0u) {
        tud_task();
        break;
      }
      continue;
    }
    if (s_phase == AIRREC_NEED_END) {
      if (s_count > 0u || s_have_tx) {
        airrec_stream_bytes();
        if (tud_cdc_write_available() == 0u) {
          tud_task();
          break;
        }
        continue;
      }
      airrec_try_end();
      if (s_phase == AIRREC_NEED_END) {
        break;
      }
      continue;
    }
    if (s_phase == AIRREC_ABORT) {
      if (airrec_ban_poll()) {
        airrec_finish_idle();
      }
      break;
    }
    break;
  }
}

void airrec_request_status(void) {
  s_status_req = true;
}

bool airrec_status_pending(void) {
  return s_status_req;
}

void airrec_status_dump_now(void) {
  char line[200];
  rx_capture_snap_t snap;
  const char *ph = "IDLE";

  s_status_req = false;
  if (s_phase != AIRREC_IDLE) {
    /* Never inject into PCM / mid-banner stream. */
    return;
  }

  rx_capture_get(&snap);
  snprintf(line, sizeof(line),
           "RGNX AIRREC STATUS id=RXPLAN_AIRREC1B phase=%s armed=%u "
           "samples_pushed=%lu samples_sent=%lu adc_overruns=%lu "
           "airrec_drop=%lu ring_hwm=%lu ring_count=%u fs_hz_meas=%lu "
           "ring_blocks=%u\n",
           ph, 0u, (unsigned long)s_samples_pushed,
           (unsigned long)s_samples_sent, (unsigned long)snap.adc_overruns,
           (unsigned long)s_drop_blocks, (unsigned long)s_ring_hwm,
           (unsigned)s_count, (unsigned long)snap.fs_hz_meas,
           (unsigned)AIRREC_RING_BLOCKS);
  {
    size_t wrote = 0;
    (void)airrec_cdc_write(line, strlen(line), &wrote);
  }
}

uint32_t airrec_samples_pushed(void) {
  return s_samples_pushed;
}

uint32_t airrec_samples_sent(void) {
  return s_samples_sent;
}

uint32_t airrec_drop_blocks(void) {
  return s_drop_blocks;
}

uint32_t airrec_ring_hwm(void) {
  return s_ring_hwm;
}
