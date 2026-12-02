#pragma once
#include <stdint.h>
#include "pico/time.h"
static inline int64_t k_uptime_get(void) {
  return (int64_t)to_ms_since_boot(get_absolute_time());
}
typedef int atomic_t;
#define ATOMIC_INIT(x) (x)
static inline void atomic_inc(atomic_t *a) { (*a)++; }
static inline void atomic_dec(atomic_t *a) { (*a)--; }
static inline void k_mutex_lock(void *m, int t) { (void)m; (void)t; }
static inline void k_mutex_unlock(void *m) { (void)m; }
struct k_mutex { int unused; };
#define K_MUTEX_DEFINE(name) struct k_mutex name
#define K_FOREVER 0
