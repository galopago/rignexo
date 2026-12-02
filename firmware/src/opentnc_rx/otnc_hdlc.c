/*
 * OpenTNC-derived HDLC RX (GPL-3.0) — RX path only; Flag → KISS callback.
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright (c) 2023-2024, David C. Platt — adapted for RIGNEXO Mode-4.
 */

#include "otnc_hdlc.h"

#include <string.h>

#ifndef TIME_CRITICAL
#define TIME_CRITICAL(x) x
#endif

#define IIR_FILTER(current, new, damping) \
  (((current) * ((damping) - 1) + (new)) / (damping))

enum bitEvaluatorModes {
  edgeComparison = 0,
  midpointComparison = 1,
  votingComparison = 2
};

#define CHOOSE_HIGH 0x01
#define UNANIMOUS 0x02
#define MAJORITY 0x04
#define BIAS 0x08
#define CHATTER 0x10
#define EDGE_PRESENT 0x20

static const uint32_t slicerTable[16] = {
    UNANIMOUS,
    MAJORITY,
    MAJORITY,
    EDGE_PRESENT + CHOOSE_HIGH,
    MAJORITY,
    CHATTER,
    CHOOSE_HIGH + BIAS,
    CHOOSE_HIGH + MAJORITY,
    MAJORITY,
    BIAS,
    CHOOSE_HIGH + CHATTER,
    CHOOSE_HIGH + MAJORITY,
    EDGE_PRESENT,
    CHOOSE_HIGH + MAJORITY,
    CHOOSE_HIGH + MAJORITY,
    CHOOSE_HIGH + UNANIMOUS};

static const uint16_t hdlc_fcstab[256] = {
    0x0000, 0x1189, 0x2312, 0x329b, 0x4624, 0x57ad, 0x6536, 0x74bf, 0x8c48,
    0x9dc1, 0xaf5a, 0xbed3, 0xca6c, 0xdbe5, 0xe97e, 0xf8f7, 0x1081, 0x0108,
    0x3393, 0x221a, 0x56a5, 0x472c, 0x75b7, 0x643e, 0x9cc9, 0x8d40, 0xbfdb,
    0xae52, 0xdaed, 0xcb64, 0xf9ff, 0xe876, 0x2102, 0x308b, 0x0210, 0x1399,
    0x6726, 0x76af, 0x4434, 0x55bd, 0xad4a, 0xbcc3, 0x8e58, 0x9fd1, 0xeb6e,
    0xfae7, 0xc87c, 0xd9f5, 0x3183, 0x200a, 0x1291, 0x0318, 0x77a7, 0x662e,
    0x54b5, 0x453c, 0xbdcb, 0xac42, 0x9ed9, 0x8f50, 0xfbef, 0xea66, 0xd8fd,
    0xc974, 0x4204, 0x538d, 0x6116, 0x709f, 0x0420, 0x15a9, 0x2732, 0x36bb,
    0xce4c, 0xdfc5, 0xed5e, 0xfcd7, 0x8868, 0x99e1, 0xab7a, 0xbaf3, 0x5285,
    0x430c, 0x7197, 0x601e, 0x14a1, 0x0528, 0x37b3, 0x263a, 0xdecd, 0xcf44,
    0xfddf, 0xec56, 0x98e9, 0x8960, 0xbbfb, 0xaa72, 0x6306, 0x728f, 0x4014,
    0x519d, 0x2522, 0x34ab, 0x0630, 0x17b9, 0xef4e, 0xfec7, 0xcc5c, 0xddd5,
    0xa96a, 0xb8e3, 0x8a78, 0x9bf1, 0x7387, 0x620e, 0x5095, 0x411c, 0x35a3,
    0x242a, 0x16b1, 0x0738, 0xffcf, 0xee46, 0xdcdd, 0xcd54, 0xb9eb, 0xa862,
    0x9af9, 0x8b70, 0x8408, 0x9581, 0xa71a, 0xb693, 0xc22c, 0xd3a5, 0xe13e,
    0xf0b7, 0x0840, 0x19c9, 0x2b52, 0x3adb, 0x4e64, 0x5fed, 0x6d76, 0x7cff,
    0x9489, 0x8500, 0xb79b, 0xa612, 0xd2ad, 0xc324, 0xf1bf, 0xe036, 0x18c1,
    0x0948, 0x3bd3, 0x2a5a, 0x5ee5, 0x4f6c, 0x7df7, 0x6c7e, 0xa50a, 0xb483,
    0x8618, 0x9791, 0xe32e, 0xf2a7, 0xc03c, 0xd1b5, 0x2942, 0x38cb, 0x0a50,
    0x1bd9, 0x6f66, 0x7eef, 0x4c74, 0x5dfd, 0xb58b, 0xa402, 0x9699, 0x8710,
    0xf3af, 0xe226, 0xd0bd, 0xc134, 0x39c3, 0x284a, 0x1ad1, 0x0b58, 0x7fe7,
    0x6e6e, 0x5cf5, 0x4d7c, 0xc60c, 0xd785, 0xe51e, 0xf497, 0x8028, 0x91a1,
    0xa33a, 0xb2b3, 0x4a44, 0x5bcd, 0x6956, 0x78df, 0x0c60, 0x1de9, 0x2f72,
    0x3efb, 0xd68d, 0xc704, 0xf59f, 0xe416, 0x90a9, 0x8120, 0xb3bb, 0xa232,
    0x5ac5, 0x4b4c, 0x79d7, 0x685e, 0x1ce1, 0x0d68, 0x3ff3, 0x2e7a, 0xe70e,
    0xf687, 0xc41c, 0xd595, 0xa12a, 0xb0a3, 0x8238, 0x93b1, 0x6b46, 0x7acf,
    0x4854, 0x59dd, 0x2d62, 0x3ceb, 0x0e70, 0x1ff9, 0xf78f, 0xe606, 0xd49d,
    0xc514, 0xb1ab, 0xa022, 0x92b9, 0x8330, 0x7bc7, 0x6a4e, 0x58d5, 0x495c,
    0x3de3, 0x2c6a, 0x1ef1, 0x0f78};

struct otnc_hdlc_rcv otnc_hdlc_flat;
struct otnc_hdlc_rcv otnc_hdlc_highboost;
struct otnc_hdlc_rcv otnc_hdlc_highcut;

static otnc_frame_cb_t s_frame_cb;
static void *s_frame_user;
static uint32_t s_ok;
static uint32_t s_bad;
static uint32_t s_abort;
static uint32_t s_bits;
static uint16_t s_dedupe_crc;
static size_t s_dedupe_len;
static uint32_t s_dedupe_at;
static int s_dedupe_valid;

/* CRC-16/X.25 for dedupe key (payload without FCS). */
static uint16_t payload_crc(const uint8_t *data, size_t len) {
  uint16_t crc = 0xFFFFu;
  size_t i;
  for (i = 0; i < len; i++) {
    crc ^= data[i];
    for (int b = 0; b < 8; b++) {
      if (crc & 1u) {
        crc = (uint16_t)((crc >> 1) ^ 0x8408u);
      } else {
        crc = (uint16_t)(crc >> 1);
      }
    }
  }
  return (uint16_t)~crc;
}

void otnc_hdlc_set_frame_cb(otnc_frame_cb_t cb, void *user) {
  s_frame_cb = cb;
  s_frame_user = user;
}

void otnc_hdlc_dbg_get(uint32_t *ok, uint32_t *bad, uint32_t *bits,
                       uint32_t *abort_n) {
  if (ok) {
    *ok = s_ok;
  }
  if (bad) {
    *bad = s_bad;
  }
  if (bits) {
    *bits = s_bits;
  }
  if (abort_n) {
    *abort_n = s_abort;
  }
}

void otnc_hdlc_dbg_clear(void) {
  s_ok = s_bad = s_bits = s_abort = 0;
  s_dedupe_valid = 0;
}

void otnc_hdlc_init(struct otnc_hdlc_rcv *context, const char *name) {
  uint32_t successfulDecodes = context->successfulDecodes;
  memset(context, 0, sizeof(*context));
  context->successfulDecodes = successfulDecodes;
  context->name = name;
  context->bitCaptureTime = 5;
  context->maxLockConfidence = 64;
  context->minLockConfidence = 0;
  context->lockThreshold = 16; /* OpenTNC default class */
  context->transitionTimeout = 8 * 8;
  context->bitEvaluatorMode = votingComparison;
  context->fcs = 0xFFFF;
  context->fcsfast = 0xFFFF;
  context->previousBit = 1;
}

static void TIME_CRITICAL(FCS)(struct otnc_hdlc_rcv *context, int theBit) {
  int shifted = context->fcs >> 15;
  context->fcs = (uint16_t)(context->fcs << 1);
  if (theBit != shifted) {
    context->fcs ^= 0x1021;
  }
}

static void TIME_CRITICAL(TakeDataBit)(struct otnc_hdlc_rcv *context,
                                       int theBit) {
  context->outputPattern = (context->outputPattern >> 1) | (theBit << 7);
  context->dataBits++;
  if (context->dataBits == 8) {
    context->dataBits = 0;
    context->fcsfast =
        (uint16_t)((context->fcsfast >> 8) ^
                   hdlc_fcstab[0xFF & (context->outputPattern ^ context->fcsfast)]);
    if (context->bytes_received < (int)OTNC_HDLC_MAX_PACKET) {
      context->bytes[context->bytes_received++] =
          (uint8_t)context->outputPattern;
    }
    context->fcsGood = (context->fcsfast == 0xF0B8) ? 1 : 0;
  }
}

static bool Flag(struct otnc_hdlc_rcv *context) {
  bool result = false;
  if (context->fcsGood) {
    size_t body = (size_t)context->bytes_received;
    if (body >= 2u) {
      body -= 2u;
    } else {
      body = 0;
    }
    if (body > 0u && body <= 512u) {
      uint16_t crc = payload_crc(context->bytes, body);
      if (!(s_dedupe_valid && crc == s_dedupe_crc && body == s_dedupe_len &&
            (s_bits - s_dedupe_at) < 2400u)) {
        s_dedupe_crc = crc;
        s_dedupe_len = body;
        s_dedupe_at = s_bits;
        s_dedupe_valid = 1;
        context->successfulDecodes++;
        s_ok++;
        if (s_frame_cb) {
          s_frame_cb(context->bytes, body, s_frame_user);
        }
        result = true;
      }
    }
  } else if (context->bytes_received >= 4) {
    s_bad++;
  }
  context->fcsGood = false;
  context->dataBits = 0;
  context->fcs = 0xFFFF;
  context->fcsfast = 0xFFFF;
  context->bytes_received = 0;
  return result;
}

static void Abort(struct otnc_hdlc_rcv *context) {
  context->dataBits = 0;
  s_abort++;
}

static bool TIME_CRITICAL(ConsumeDataBit)(struct otnc_hdlc_rcv *context,
                                          int dataBit) {
  bool result = false;
  if (dataBit == 0) {
    switch (context->oneBits) {
      case 0:
      case 1:
      case 2:
      case 3:
      case 4:
        FCS(context, 0);
        TakeDataBit(context, 0);
        break;
      case 5:
        break;
      case 6:
        result = Flag(context);
        break;
      default:
        break;
    }
    context->oneBits = 0;
  } else {
    context->oneBits++;
    if (context->oneBits <= 5) {
      FCS(context, 1);
      TakeDataBit(context, 1);
    } else if (context->oneBits == 7) {
      Abort(context);
    }
  }
  return result;
}

static bool TIME_CRITICAL(ConsumeReceiverBit)(struct otnc_hdlc_rcv *context,
                                              int nrziBit) {
  int dataBit = nrziBit ^ context->previousBit ^ 1;
  context->previousBit = nrziBit;
  /* Count ≈baud once (flat path only) — three EQ chains share the channel. */
  if (context == &otnc_hdlc_flat) {
    s_bits++;
  }
  return ConsumeDataBit(context, dataBit);
}

bool TIME_CRITICAL(otnc_consume_subbit)(struct otnc_hdlc_rcv *context,
                                        uint32_t outputBit) {
  uint8_t edgeCapture;
  bool result = false;
  context->bitPattern = ((context->bitPattern << 1) & 0xE) | (int)outputBit;
  if (slicerTable[context->bitPattern] & EDGE_PRESENT) {
    edgeCapture = (uint8_t)slicerTable[context->bitPattern];
    int32_t bitPhaseDelta = context->bitPhase;
    if (bitPhaseDelta >= 4) {
      bitPhaseDelta = 8 - bitPhaseDelta;
    }
    context->jitter =
        IIR_FILTER(context->jitter, int32_to_fp32(bitPhaseDelta), 256);
    if (context->jitter_tolerant &&
        (context->bitPhase == 2 || context->bitPhase >= 6)) {
      (void)0;
    } else if (context->bitPhase <= 2 &&
               context->lock_confidence < context->maxLockConfidence) {
      context->lock_confidence++;
    } else if (context->lock_confidence > context->minLockConfidence) {
      context->lock_confidence--;
    }
    context->bitPhase = 1;
    context->transitionTime = 0;
  } else {
    edgeCapture = 0;
    context->transitionTime++;
    if (context->lock_confidence > context->minLockConfidence) {
      if (context->transitionTime > context->transitionTimeout ||
          (slicerTable[context->bitPattern] & CHATTER)) {
        context->lock_confidence--;
      }
    }
  }
  if (context->bitPhase == context->bitCaptureTime) {
    switch (context->bitEvaluatorMode) {
      case edgeComparison:
        context->thisDatabit = edgeCapture & CHOOSE_HIGH;
        break;
      case midpointComparison:
        context->thisDatabit = (int)outputBit;
        break;
      case votingComparison:
      default:
        context->thisDatabit = slicerTable[context->bitPattern] & CHOOSE_HIGH;
        break;
    }
    result = ConsumeReceiverBit(context, context->thisDatabit);
  }
  context->bitPhase = (context->bitPhase + 1) % 8;
  return result;
}
