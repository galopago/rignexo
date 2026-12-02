#pragma once
#include <stdbool.h>
#include <stdint.h>
struct fx25_code {
  uint64_t correlation_tag;
  int codeblock_bytes;
};
static const int fx25_code_count = 0;
static const struct fx25_code fx25_codes[1] = {{0, 0}};
