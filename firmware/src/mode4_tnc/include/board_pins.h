/*
 * Custom RP2350 / Pico 2 pinout for pico-native OpenTNC variant.
 * SPDX-License-Identifier: GPL-3.0-only
 */
#ifndef PICO_NATIVE_BOARD_PINS_H
#define PICO_NATIVE_BOARD_PINS_H

#define PIN_TX_AUDIO   2   /* PWM AFSK out */
#define PIN_RX_ADC     28  /* ADC2 */
#define PIN_ADC_INPUT  2   /* adc_select_input(2) — never assume reset default */
#define PIN_PTT        14
#define PIN_PTT_LED    27
#define PIN_STATUS     0

#endif
