#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "board.h"
#include "enums.h"

struct tnc_state {
  enum demodulator demodulator;
  enum modulator modulator;
  enum radio_baud_rate radio_baud_rate;
  uint32_t multibaud;
  bool hdlc_loopback;
  bool kiss_mode;
  bool calibrating;
  bool clip_warning;
  bool squelch_open_detect;
  bool ptt;
  uint8_t lock_threshold;
  int64_t hdlc_hold_until;
  int32_t fuzzing;
  uint32_t pwm_low_tone;
  uint32_t pwm_high_tone;
  enum carrier_led hdlc_locked;
  int32_t audio_peak;
  int64_t time_of_last_carrier;
  int32_t tuning_indicator;
  uint32_t board_bad_ADC_sample_flag;
};

struct tx_push_state {
  uint8_t rotating_fill_pattern;
};

/* Minimal stand-in for OpenTNC ports.radio used by AllocBufferFromHDLC. */
struct ax25port {
  int unused;
};

struct ports {
  struct ax25port radio;
};

extern struct tnc_state tnc_state;
extern struct tx_push_state tx_push;
extern struct ports ports;
extern const uint8_t one_bits[256];

#define MULTIBAUD_1200 (1u << RADIO_BAUD_1200)
#define MULTIBAUD_9600 (1u << RADIO_BAUD_9600)
#define MULTIBAUD_300 (1u << RADIO_BAUD_300)
#define MULTIBAUD_V26 (1u << RADIO_BAUD_V26A)
#define MULTIBAUD_V26B (1u << RADIO_BAUD_V26B)
