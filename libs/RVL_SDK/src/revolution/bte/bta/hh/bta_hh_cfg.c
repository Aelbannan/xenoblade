// High-level C reconstruction of bta_hh_cfg.c (data-only TU).
// BTA HID host compile-time configuration.
// Values recovered from the retail object
// build/us/obj/RVL_SDK/src/revolution/bte/bta/hh/bta_hh_cfg.o

#include "revolution/BTE/bta/hh/bta_hh_int.h"

tBTA_HH_SPT_TOD p_devt_list[] =
{
    {BTA_HH_DEVT_MIC, 0x01},
    {BTA_HH_DEVT_KBD, 0x02},
    {BTA_HH_DEVT_JOS, 0x03},
    {BTA_HH_DEVT_COM | 0x01, 0x02},
};

const tBTA_HH_CFG bta_hh_cfg =
{
    sizeof(p_devt_list) / sizeof(p_devt_list[0]),   /* max_devt_spt */
    p_devt_list,
    0x400                                           /* sdp_db_size */
};

tBTA_HH_CFG *p_bta_hh_cfg = (tBTA_HH_CFG *)&bta_hh_cfg;
