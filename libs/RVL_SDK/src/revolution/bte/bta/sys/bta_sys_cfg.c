// BTA system manager compile-time configuration.

#include "revolution/bte/bta/sys/bta_sys.h"
#include "revolution/bte/gki/common/gki.h"

const tBTA_SYS_CFG bta_sys_cfg =
{
    TASK_MBOX_2_EVT_MASK,   /* mbox_evt    */
    TASK_MBOX_2,            /* mbox        */
    TIMER_1,                /* timer       */
    0                       /* trace_level */
};

tBTA_SYS_CFG *p_bta_sys_cfg = (tBTA_SYS_CFG *)&bta_sys_cfg;
