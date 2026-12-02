#ifndef HDLC_BRIDGE_H
#define HDLC_BRIDGE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void hdlc_bridge_set_frame_cb(void (*cb)(const uint8_t *, size_t, void *),
                              void *user);
void hdlc_bridge_reset(void);
void hdlc_bridge_dbg(uint32_t *ok, uint32_t *bad, uint32_t *bits,
                     uint32_t *abort_n);
void hdlc_bridge_dbg_clear(void);

#ifdef __cplusplus
}
#endif

#endif
