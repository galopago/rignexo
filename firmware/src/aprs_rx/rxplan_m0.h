/**
 * RXPLAN STATUS (D60 BITS1).
 */

#ifndef RXPLAN_M0_H
#define RXPLAN_M0_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef RGNX_RXPLAN_BUILD_ID
#define RGNX_RXPLAN_BUILD_ID "RXPLAN_RX_LIVE1"
#endif

void rxplan_m0_request_status(void);
bool rxplan_m0_status_pending(void);
void rxplan_m0_status_dump_now(void);

#ifdef __cplusplus
}
#endif

#endif
