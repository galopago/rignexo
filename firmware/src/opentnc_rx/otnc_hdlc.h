/*
 * OpenTNC-derived HDLC RX (GPL-3.0) — KISS-only trim for RIGNEXO.
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright (c) 2023-2024, David C. Platt (logic from OpenTNC hdlc.c)
 */

#ifndef OTNC_HDLC_H
#define OTNC_HDLC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "fp32.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef OTNC_HDLC_MAX_PACKET
#define OTNC_HDLC_MAX_PACKET 514u
#endif

struct otnc_hdlc_rcv {
  const char *name;
  int dataBits;
  uint16_t fcs;
  uint16_t fcsfast;
  int fcsGood;
  int oneBits;
  int previousBit;
  int bitPhase;
  int bitPattern;
  int thisDatabit;
  int outputPattern;
  int bitEvaluatorMode;
  int bitCaptureTime;
  uint32_t successfulDecodes;
  uint32_t lock_confidence;
  uint32_t minLockConfidence;
  uint32_t maxLockConfidence;
  uint32_t lockThreshold;
  int transitionTimeout;
  int transitionTime;
  int bytes_received;
  bool jitter_tolerant;
  fp32_t amplitude;
  fp32_t jitter;
  uint8_t bytes[OTNC_HDLC_MAX_PACKET];
};

typedef void (*otnc_frame_cb_t)(const uint8_t *payload, size_t len, void *user);

void otnc_hdlc_set_frame_cb(otnc_frame_cb_t cb, void *user);
void otnc_hdlc_init(struct otnc_hdlc_rcv *ctx, const char *name);
bool otnc_consume_subbit(struct otnc_hdlc_rcv *ctx, uint32_t outputBit);
static inline bool otnc_hdlc_locked(const struct otnc_hdlc_rcv *ctx) {
  return ctx->lock_confidence >= ctx->lockThreshold;
}
static inline void otnc_hdlc_set_amplitude(struct otnc_hdlc_rcv *ctx,
                                           fp32_t amp) {
  ctx->amplitude = amp;
}

extern struct otnc_hdlc_rcv otnc_hdlc_flat;
extern struct otnc_hdlc_rcv otnc_hdlc_highboost;
extern struct otnc_hdlc_rcv otnc_hdlc_highcut;

void otnc_hdlc_dbg_get(uint32_t *ok, uint32_t *bad, uint32_t *bits,
                       uint32_t *abort_n);
void otnc_hdlc_dbg_clear(void);

#ifdef __cplusplus
}
#endif

#endif
