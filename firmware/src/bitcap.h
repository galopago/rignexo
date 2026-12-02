/**
 * D52 BITCAP — opt-in raw + post-NRZI bit capture (measurement instrument).
 * Capture is O(1) from the bit path; CDC dump runs on core0 only.
 */

#ifndef BITCAP_H
#define BITCAP_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 8192 bits ≈ 6.8 s @ 1200 baud (stop-at-full). */
#ifndef BITCAP_NBITS
#define BITCAP_NBITS 8192u
#endif

void bitcap_arm(void);
void bitcap_disarm(void);
bool bitcap_armed(void);
uint32_t bitcap_n(void);

/* O(1): call from hdlc_rec_bit path (may be core1). */
void bitcap_push(unsigned raw_bit, unsigned hdlc_bit);

/* Request CDC dump from main/afsk_task (core0). */
void bitcap_request_dump(void);
bool bitcap_dump_pending(void);
void bitcap_clear_dump_req(void);

/* Snapshot for core0 dump / host tools (valid after disarm or stop-at-full). */
void bitcap_get(const uint8_t **raw, const uint8_t **hdlc, uint32_t *nbits);

/* Host offline helper: one layer hex lines to FILE*. */
void bitcap_host_write_hex(void *file /* FILE* */, const char *tag /* "raw"|"hdlc" */);

#ifdef __cplusplus
}
#endif

#endif
