#pragma once
#include "hdlc.h"
#if CONFIG_IL2P_SUPPORT
void il2p_accept_bit(struct hdlc_rcv *ctx, int bit);
#else
static inline void il2p_accept_bit(struct hdlc_rcv *ctx, int bit) {
  (void)ctx;
  (void)bit;
}
#endif
