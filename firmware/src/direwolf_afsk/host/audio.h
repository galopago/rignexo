/* Host stub — replaces Direwolf audio.h for offline S1 compile. */
#ifndef AUDIO_H
#define AUDIO_H 1

#include "direwolf.h"

enum modem_t {
  MODEM_AFSK,
  MODEM_BASEBAND,
  MODEM_SCRAMBLE,
  MODEM_QPSK,
  MODEM_8PSK,
  MODEM_OFF,
  MODEM_16_QAM,
  MODEM_64_QAM,
  MODEM_AIS,
  MODEM_EAS
};

enum v26_e { V26_UNSPECIFIED = 0, V26_A, V26_B };

/* Minimal placeholder; hdlc_rec_init not used in S1 offline path. */
struct audio_s {
  int unused;
};

#endif
