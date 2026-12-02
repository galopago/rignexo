/**
 * RXPLAN F3_FRAME1 — HDLC assemble + AX.25 FCS (rebuild tree).
 * Bits after NRZI; LSB-first within bytes (AX.25). Portable C.
 */

#ifndef APRS_RX_HDLC_FRAME_H
#define APRS_RX_HDLC_FRAME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
  HDLC_FRAME_NONE = 0,
  HDLC_FRAME_ABORT,
  HDLC_FRAME_OK,
  HDLC_FRAME_BAD_FCS,
} hdlc_frame_event_t;

typedef struct {
  uint32_t bits;
  uint32_t abort;
  uint32_t bad_fcs;
  uint32_t ok;
  uint32_t align_slip;
} hdlc_frame_stats_t;

typedef struct {
  uint8_t buf[514];
  size_t len;
  uint8_t byte;
  unsigned bitcount;
  unsigned ones;
  int in_frame;
  hdlc_frame_stats_t st;
} hdlc_frame_t;

/* CRC-16/X.25 (AX.25 FCS), init 0xFFFF, final XOR 0xFFFF. */
uint16_t hdlc_frame_crc16(const uint8_t *data, size_t len);

void hdlc_frame_reset(hdlc_frame_t *f);
hdlc_frame_event_t hdlc_frame_bit(hdlc_frame_t *f, unsigned bit,
                                  const uint8_t **payload, size_t *len);

/* TX helper for vectors: opening/closing flags + stuffed payload+FCS. */
size_t hdlc_frame_tx_build_bits(const uint8_t *payload, size_t payload_len,
                                unsigned opening_flags, unsigned closing_flags,
                                uint8_t *out_bits, size_t out_cap);

#ifdef __cplusplus
}
#endif

#endif
