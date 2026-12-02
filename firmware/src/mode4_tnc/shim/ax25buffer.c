#include "ax25buffer.h"

#include <stdlib.h>
#include <string.h>

void *axheap_malloc(size_t n) { return calloc(1, n); }
void axheap_free(void *p) { free(p); }

ax25buffer *ax25buffer_alloc(enum ax25buffer_type type, size_t bytes_needed) {
  ax25buffer *b = calloc(1, sizeof(*b));
  if (!b) return NULL;
  b->type = type;
  b->buffer_size = bytes_needed;
  b->data = calloc(1, bytes_needed ? bytes_needed : 1);
  if (!b->data) {
    free(b);
    return NULL;
  }
  return b;
}

void ax25buffer_free(ax25buffer *b) {
  if (!b) return;
  free(b->data);
  free(b);
}

void ax25buffer_put_bytes(ax25buffer *b, const uint8_t *data, size_t len) {
  if (!b || !b->data) return;
  if (b->len + len > b->buffer_size) {
    len = b->buffer_size - b->len;
  }
  memcpy(b->data + b->len, data, len);
  b->len += len;
}

void ax25buffer_put_bit(ax25buffer *b, int bit) {
  if (!b || !b->data) return;
  int byte_i = b->bits_written / 8;
  int bit_i = b->bits_written % 8;
  if ((size_t)byte_i >= b->buffer_size) return;
  if (bit & 1) {
    b->data[byte_i] |= (uint8_t)(1u << bit_i);
  } else {
    b->data[byte_i] &= (uint8_t)~(1u << bit_i);
  }
  b->bits_written++;
  b->len = (size_t)((b->bits_written + 7) / 8);
}

size_t ax25buffer_byte_count(ax25buffer *b) { return b ? b->len : 0; }

void ax25buffer_reset(ax25buffer *b) {
  if (b) b->len = 0;
}
