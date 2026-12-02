/*
 * KISS framing over USB CDC.
 * SPDX-License-Identifier: GPL-3.0-only
 */
#ifndef PICO_NATIVE_KISS_H
#define PICO_NATIVE_KISS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define KISS_FEND  0xC0
#define KISS_FESC  0xDB
#define KISS_TFEND 0xDC
#define KISS_TFESC 0xDD

#define KISS_CMD_DATA      0x00
#define KISS_CMD_TXDELAY   0x01
#define KISS_CMD_P         0x02
#define KISS_CMD_SLOTTIME  0x03
#define KISS_CMD_TXTAIL    0x04
#define KISS_CMD_FULLDUP   0x05
#define KISS_CMD_SETHARDW  0x06
#define KISS_CMD_RETURN    0xFF

typedef struct {
  uint8_t txdelay;   /* 10 ms units */
  uint8_t p;         /* persistence */
  uint8_t slottime;  /* 10 ms units */
  uint8_t txtail;    /* 10 ms units */
  uint8_t fullduplex;
} kiss_params_t;

typedef void (*kiss_data_cb)(const uint8_t *data, size_t len, void *user);

typedef struct {
  uint8_t buf[512];
  size_t len;
  bool escaped;
  bool in_frame;
  kiss_params_t params;
  kiss_data_cb on_data;
  void *user;
} kiss_parser_t;

void kiss_parser_init(kiss_parser_t *p, kiss_data_cb cb, void *user);
void kiss_parser_byte(kiss_parser_t *p, uint8_t b);

/* Write a KISS data frame to out buffer; returns bytes written. */
size_t kiss_encode_data(uint8_t *out, size_t out_max, const uint8_t *data,
                        size_t len);

#endif
