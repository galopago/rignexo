/* Shared stub — Direwolf textcolor / dw_printf (host offline + device).
 * Silent: avoids stderr/float-printf cost on RP2350 during demod_afsk_init. */
#ifndef TEXTCOLOR_H
#define TEXTCOLOR_H 1

#include <stdarg.h>

enum { DW_COLOR_ERROR = 0, DW_COLOR_DEBUG = 1, DW_COLOR_INFO = 2 };

static inline void text_color_set(int c) { (void)c; }

static inline void dw_printf(const char *fmt, ...) {
  (void)fmt;
}

#endif
