#include "layer2.h"

#include "ax25buffer.h"

/* Filled by main/afsk: deliver decoded AX.25 frame (no FCS) to KISS host. */
void (*pico_on_ax25_frame)(const uint8_t *data, size_t len) = 0;

void layer2_accept_incoming(ax25buffer *b) {
  if (b && pico_on_ax25_frame && b->data && b->len > 0) {
    pico_on_ax25_frame(b->data, b->len);
  }
  ax25buffer_free(b);
}

void layer2_accept_outgoing(ax25buffer *b, void *p) {
  (void)p;
  ax25buffer_free(b);
}
