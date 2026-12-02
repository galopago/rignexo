#include "board.h"

#include "demod.h"
#include "globals.h"
#include "leds.h"

/* OpenTNC board_configure_demodulator — BIQUAD path rate. */
void board_configure_demodulator(struct demodulator_state *state) {
  state->samples_per_second = SAMPLES_PER_SECOND; /* 38400 */
  (void)tnc_state;
}

void board_set_hdlc(uint32_t bit) { (void)bit; }
void board_set_tx_freq(uint32_t hz) { (void)hz; }

uint32_t board_get_random32(void) {
  static uint32_t s = 0xA5A5F00Du;
  s ^= s << 13;
  s ^= s >> 17;
  s ^= s << 5;
  return s;
}

/*
 * Port of OpenTNC board_common_rp.c::handle_samples (pico2 build uses this
 * file, not board_common_rp2350.c).
 */
void board_handle_samples(input_sample *samples, uint32_t count) {
  int i, j;
  set_rx_busy_led(1);
  switch (tnc_state.demodulator) {
    case G3RUH_DEMODULATOR:
    case MULTIBAUD_DEMODULATOR:
    case DPLL_1200_DEMODULATOR:
    case DPLL_300_DEMODULATOR:
    case V26_DEMODULATOR:
      j = (int)count;
      break;
    default:
      for (i = 0, j = 0; i < (int)count; i += OVERSAMPLING, j++) {
#if OVERSAMPLING == 1
        input_sample in = samples[i];
#elif OVERSAMPLING == 2
        input_sample in = (samples[i] + samples[i + 1]) / 2;
#elif OVERSAMPLING == 4
        input_sample in =
            (samples[i] + samples[i + 1] + samples[i + 2] + samples[i + 3]) /
            4;
#else
#error Bad oversampling ratio
#endif
        samples[j] = in;
      }
      break;
  }
  Demodulate(samples, (uint32_t)j);
  set_rx_busy_led(0);
}
