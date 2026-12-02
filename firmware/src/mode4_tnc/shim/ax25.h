#pragma once
#include "ax25buffer.h"

#ifdef CONFIG_MAX_IFRAME_PAYLOAD
#define MAX_IFRAME_PAYLOAD CONFIG_MAX_IFRAME_PAYLOAD
#else
#ifndef MAX_IFRAME_PAYLOAD
#define MAX_IFRAME_PAYLOAD 256
#endif
#endif

#ifndef MAX_PACKET_OVERHEAD
#define MAX_PACKET_OVERHEAD 64
#endif
