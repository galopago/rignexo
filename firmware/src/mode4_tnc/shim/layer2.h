#pragma once
#include <stddef.h>
#include <stdint.h>
#include "ax25buffer.h"
void layer2_accept_incoming(ax25buffer *b);
void layer2_accept_outgoing(ax25buffer *b, void *p);
extern void (*pico_on_ax25_frame)(const uint8_t *data, size_t len);
