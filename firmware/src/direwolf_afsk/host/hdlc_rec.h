/* Host stub header — matches Direwolf hdlc_rec.h surface used by demod_afsk. */
#ifndef HDLC_REC_H_HOST
#define HDLC_REC_H_HOST 1

#include <stdint.h>
#include "audio.h"

void hdlc_rec_init(struct audio_s *pa);
void hdlc_rec_bit(int chan, int subchan, int slice, int raw, int is_scrambled,
                  int descram_state);
void hdlc_rec_bit_new(int chan, int subchan, int slice, int raw,
                      int is_scrambled, int descram_state,
                      int64_t *pll_nudge_total, int *pll_nudge_count);
int hdlc_rec_gathering(int chan, int subchan, int slice);
void dcd_change(int chan, int subchan, int slice, int state);
int hdlc_rec_data_detect_any(int chan);

#endif
