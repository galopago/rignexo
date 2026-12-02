#ifndef AFSK_BELL202_H
#define AFSK_BELL202_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void afsk_init(void);
void afsk_shutdown(void);

/*
 * Pause OTNC ADC@38400 so rx_capture @ 26400 can own the pin (AIRREC).
 * Resume restores OpenTNC demod-4 path (core1 already up).
 */
void afsk_dw_rx_suspend_for_capture(void);
void afsk_dw_rx_resume_from_capture(void);

/* Queue AX.25 payload without FCS (max 512). Drops newest if queue full while busy. */
bool afsk_tx_queue_frame(const uint8_t *payload, size_t len);

bool afsk_tx_busy(void);

/* True while channel energy / demod activity looks busy (CSMA). */
bool afsk_dcd(void);

/* Call from main loop: CSMA waits, drain RX→KISS, D25 STAT dump. */
void afsk_task(void);

/* D25: clear since-clear counters / latches; request ASCII dump (done in afsk_task). */
void afsk_rx_debug_clear(void);
void afsk_rx_debug_request_dump(void);

/* D52 BITCAP: arm capture / request CDC dump (flush in afsk_task). */
void afsk_bitcap_arm(void);
void afsk_bitcap_request_dump(void);

/* OTNC_INJECT1: core1 held, ADC stopped, demod state cleared. */
void afsk_otnc_inject_prepare(void);
void afsk_otnc_inject_bytes(const uint8_t *data, size_t len);
void afsk_otnc_inject_finish(void);
bool afsk_otnc_inject_active(void);

#ifdef __cplusplus
}
#endif

#endif
