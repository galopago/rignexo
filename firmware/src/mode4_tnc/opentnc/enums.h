/*
 * Copyright (c) 2023-2025, David C. Platt
 *
 * SPDX-License-Identifier: GPL-3.0-only
 */

// Widely-used enums can go in here (so they can be used by
// other .h files).  Nothing other than enum declarations
// should be here.

#ifndef _H_ENUMS
#define _H_ENUMS

enum modulator {
  // Numbered, user-visible modulators come first.
  PWM_MODULATOR = 0,
  DELTA_SIGMA_MODULATOR_DEPRECATED = 1,
  G3RUH_PWM_MODULATOR = 2,
  V26A_PWM_MODULATOR = 3,
  V26B_PWM_MODULATOR = 4,
  LAST_MODULATOR = 4,
  // Un-numbered modulators follow.  These are for
  // internal use only and should not ever be saved
  // into the TNC operating state.  Typically they
  // are variants aspects of the modulators above,
  // which alter some behavior
};

enum demodulator {
  GOERTZEL_DEMODULATOR_DEPRECATED = 0,
  ZERO_CROSSING_COUNTER_DEMODULATOR_DEPRECATED = 1,
  ZERO_CROSSING_TIME_DEMODULATOR_DEPRECATED = 2,
  DIRECT_SIGN_DEMODULATOR_DEPRECATED = 3,
  BIQUAD_FILTER_DEMODULATOR = 4,
  G3RUH_DEMODULATOR = 5,
  MULTIBAUD_DEMODULATOR = 6,
  DPLL_1200_DEMODULATOR = 7,
  DPLL_300_DEMODULATOR = 8,
  V26_DEMODULATOR = 9,
  LAST_DEMODULATOR = 9
};

enum pactime_mode { PACTIME_AFTER = 0, PACTIME_EVERY = 1, PACTIME_SENDPAC = 2 };

enum carrier_detect_mode {
  CARRIER_DETECT_SOFTWARE = 0,
  CARRIER_DETECT_AUDIO = 1,
  CARRIER_DETECT_SQUELCH = 2
};

enum operating_mode { OPERATING_MODE_NORMAL = 0, OPERATING_MODE_EXPERT = 1 };

enum monitor_mode {
  MONITOR_OFF = 0,
  MONITOR_ON = 1,
  MONITOR_PARTIAL = 2,
  MONITOR_DETAILS = 3,
};

enum lamp_test_mode {
  LAMP_TEST_MODE_OFF = 0,
  LAMP_TEST_MODE_ON = 1,
  LAMP_TEST_MODE_SEQUENCE = 2
};

enum aprs_digipeating_mode {
  APRS_DIGI_MODE_OFF = 0,
  APRS_DIGI_MODE_WIDE1_1 = 1,
  APRS_DIGI_MODE_WIDE2_1 = 2,
  APRS_DIGI_MODE_WIDE2_2 = 3,
};

enum radio_baud_rate {
  RADIO_BAUD_DEFAULT = -1,
  RADIO_BAUD_FIRST = 0,
  RADIO_BAUD_1200 = 0,
  RADIO_BAUD_9600 = 1,
  RADIO_BAUD_300 = 2,
  RADIO_BAUD_V26A = 3,
  RADIO_BAUD_V26B = 4,
  RADIO_BAUD_LAST = 4,
};

enum multibaud_bits {
  MULTIBAUD_NONE = 0,
  MULTIBAUD_1200 = (1 << RADIO_BAUD_1200),
  MULTIBAUD_9600 = (1 << RADIO_BAUD_9600),
  MULTIBAUD_300 = (1 << RADIO_BAUD_300),
  MULTIBAUD_V26 = (1 << RADIO_BAUD_V26A),
  MULTIBAUD_V26B = (1 << RADIO_BAUD_V26B),
};

enum pulse_shape {
  PULSE_SINC = 0,
  PULSE_RAISED_COSINE_050 = 1,
  PULSE_RAISED_COSINE_090 = 2,
  PULSE_RAISED_COSINE_095 = 3,
};

// ekiss mode controls whether the TNC's internal connection/digipeating
// endpoints are to function when the TNC is operating in KISS mode.
// OFF means that they're disabled, and that the KISS interface receives
// all packets (this is traditional KISS mode).  PARTIAL means that they're
// functional, and that the KISS interface should be sent only those
// packets not handled internally.  ALL means that they're functional,
// and that the KISS interface should receive all packets (handled
// internally or not).
enum ekiss_mode {
  EKISS_OFF = 0,
  EKISS_PARTIAL = 1,
  EKISS_ALL = 2,
};

// Transmit pre-equalization characteristic - flat frequency response,
// or high-boost with leading or no or trailing phase adjustment.
enum tx_adjust_phase {
  TX_EQ_FLAT = 0,
  TX_EQ_LEADING = 1,
  TX_EQ_NOSHIFT = 2,
  TX_EQ_TRAILING = 3
};

enum ax25_version { AX25_VERSION_20 = 0, AX25_VERSION_22 = 1 };

enum bridge_mode { BRIDGE_OFF = 0, BRIDGE_V22 = 1, BRIDGE_ALL = 2 };

enum tuning_indicator_mode {
  TUNING_OFF = 0,
  TUNING_AFT = 1,
  TUNING_DISCRIM = 2
};

enum fuzz {
  FUZZ_PACKET_LENGTH = 0x00000001,
  FUZZ_COMPRESSION = 0x00000002,
  FUZZ_RANDOM_DISCONNECTS = 0x00000004,
  FUZZ_CAPTURE_HDLC_RAW = 0x00000008,
};

// Virtual-LED values for LED_GOOD_PACKET.  The standard GPIO
// VLED interface treats these values alike and will blink the
// LED if present.  The WS2812 bindings for the VLEDs can map
// these values to different colors, if desired.

enum good_packet_led {
  GOOD_PACKET = 1,
  GOOD_PACKET_WITH_FX25 = 2,
  GOOD_PACKET_WITH_IL2P = 3,
};

// Authentication requirements for remote consoles.
enum remote_console_auth {
  REMOTE_CONTROL_MIN = 0,
  REMOTE_CONSOLE_OPEN = 0,
  REMOTE_CONSOLE_AUTH_OTA = 1,
  REMOTE_CONSOLE_AUTH_ALL = 2,
  REMOTE_CONTROL_MAX = 2,
};

// Virtual-LED values for the "connected" LED.

enum conn_packet_led {
  LED_DISCONNECTED = 0,
  LED_CONNECTING = 1,
  LED_CONNECTED = 2,
  LED_CONNECTED_FX25 = 3,
  LED_DISCONNECTING = 4,
  LED_KISS_MODE = 5,
  LED_CONNECTED_IL2P = 6,
  LED_AGW_MODE = 7,
};

// Virtual LED values for the PTT LED
enum ptt_led {
  PTT_OFF = 0,
  PTT_ON = 1,
  PTT_HDLC = 2,
  PTT_RAW = 3,  // Raw-bits, typically FX.25-wrapped HDLC
  PTT_OTA = 4,  // Bleeding-raw-bits, nondifferential, typically IL2P
};

// Virtual LED values for the carrier LED
enum carrier_led {
  CARRIER_OFF = 0,
  CARRIER_HDLC_1200 = 1,
  CARRIER_HDLC_9600 = 2,
  CARRIER_AUDIO = 3,
  CARRIER_SQUELCH_OPEN = 4,
  CARRIER_HDLC_300 = 5,
  CARRIER_HDLC_V26 = 6,
};

#endif
