#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <zephyr/sys/dlist.h>
#include "enums.h"
#include "fp32.h"

enum ax25buffer_type { AX25_FRAME, AX25_RAW, AX25_PAYLOAD, AX25_OTA, AX25_AGW };

typedef struct ax25port ax25port;
typedef struct ax25buffer ax25buffer;
typedef void (*buffer_callback)(ax25buffer *);

struct ax25buffer {
  sys_dnode_t node;
  enum ax25buffer_type type;
  ax25port *from_port;
  size_t buffer_size;
  int64_t time_start;
  int64_t time_end;
  int32_t bits_written;
  int32_t bits_read;
  uint8_t command;
  int fx25_code;
  int priority;
  bool bad;
  int pid;
  bool fx25;
  bool il2p;
  bool il2p_type1_seen;
  bool il2p_type1_ok;
  bool loopback;
  bool start_t1;
  bool extended_sequence;
  uint8_t *data;
  void *context;
  buffer_callback callback;
  void *conn;
  void *owner;
  void *callback_data;
  uint32_t opaque_data;
  enum radio_baud_rate baud_rate;
  fp32_t amplitude;
  fp32_t jitter;
  const char *trace_tag;
  size_t len;
};

void *axheap_malloc(size_t n);
void axheap_free(void *p);
ax25buffer *ax25buffer_alloc(enum ax25buffer_type type, size_t bytes_needed);
void ax25buffer_free(ax25buffer *b);
void ax25buffer_put_bytes(ax25buffer *b, const uint8_t *data, size_t len);
void ax25buffer_put_bit(ax25buffer *b, int bit);
size_t ax25buffer_byte_count(ax25buffer *b);
void ax25buffer_reset(ax25buffer *b);
