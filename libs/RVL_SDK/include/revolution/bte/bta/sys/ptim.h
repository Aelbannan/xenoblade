// Protocol timer services
#ifndef PTIM_H
#define PTIM_H

#include "revolution/BTE/gki/common/gki.h"

/* protocol timer control block */
typedef struct {
    TIMER_LIST_Q timer_queue; /* 0x00 list of running timers */
    INT32 period;             /* 0x0C period in milliseconds */
    UINT8 timer_id;           /* 0x10 GKI timer */
} tPTIM_CB;                   /* size 0x14 */

#ifdef __cplusplus
extern "C" {
#endif

void ptim_init(tPTIM_CB *p_cb, INT32 period, UINT8 timer_id);
void ptim_timer_update(tPTIM_CB *p_cb);
void ptim_start_timer(tPTIM_CB *p_cb, TIMER_LIST_ENT *p_tle, UINT16 type,
                      INT32 timeout);
void ptim_stop_timer(tPTIM_CB *p_cb, TIMER_LIST_ENT *p_tle);

#ifdef __cplusplus
}
#endif

#endif /* PTIM_H */
