#pragma once
#include <stddef.h>
#include <stdint.h>
static inline void console_printline(const char *s) { (void)s; }
static inline void console_printstr(const char *s) { (void)s; }
static inline void hexdump(const void *data, const char *tag, size_t n) {
  (void)data;
  (void)tag;
  (void)n;
}
