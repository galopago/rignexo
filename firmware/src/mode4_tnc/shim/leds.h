#pragma once
#include <stdint.h>
/* PTT_OFF / PTT_ON live in enums.h (OpenTNC). */
static inline void set_data_1_led(int v) { (void)v; }
static inline void set_data_0_led(int v) { (void)v; }
static inline void set_data_leds(int on) { (void)on; }
static inline void set_hdlc_lock_led(int v) { (void)v; }
static inline void set_good_packet_led(int v) { (void)v; }
static inline void set_rx_busy_led(int v) { (void)v; }
static inline void set_tx_busy_led(int v) { (void)v; }
static inline void set_ptt_led(int v) { (void)v; }
static inline void set_clip_warning_led(int v) { (void)v; }
static inline void set_tune_high_led(int v) { (void)v; }
static inline void set_tune_low_led(int v) { (void)v; }
static inline void set_carrier_led(int v) { (void)v; }
static inline void update_leds(int v) { (void)v; }
