/*
 * Mode 4 glue (D87 D-2). Pico-native main loop, split so RIGNEXO owns
 * tusb_init / tud_task. SPDX-License-Identifier: GPL-3.0-only
 */
#ifndef MODE4_TNC_H
#define MODE4_TNC_H

void mode4_init(void);
void mode4_task(void);

#endif
