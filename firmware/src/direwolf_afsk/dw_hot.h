/**
 * Pico: place AFSK hot path in SRAM (avoid XIP). Host offline: no-op.
 * Include pico.h (not pico/platform.h) when on device.
 */
#ifndef DW_HOT_H
#define DW_HOT_H

#if defined(PICO_ON_DEVICE) && PICO_ON_DEVICE
#include "pico.h"
#else
#ifndef __not_in_flash_func
#define __not_in_flash_func(func_name) func_name
#endif
#endif

#endif
