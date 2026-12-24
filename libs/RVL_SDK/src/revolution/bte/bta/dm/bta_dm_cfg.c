// High-level C reconstruction of bta_dm_cfg.c (data-only TU).
// BTA device manager compile-time configuration tables.
// Values and layouts recovered from the retail object
// build/us/obj/RVL_SDK/src/revolution/bte/bta/dm/bta_dm_cfg.o

#include "revolution/BTE/bta/dm/bta_dm_int.h"

const tBTA_DM_CFG bta_dm_cfg =
{
    {0x40, 0x02, 0x04},     /* COD */
    BTA_DM_LP_SWITCH | BTA_DM_LP_HOLD | BTA_DM_LP_SNIFF | BTA_DM_LP_PARK,
    0x2000,                 /* page timeout: 8192 * 625us */
    0x1388,                 /* link timeout: 5000 * 625us */
    FALSE                   /* do not avoid scatternet while streaming */
};

const tBTA_DM_RM bta_dm_rm_cfg[] =
{
    {BTA_ID_SYS, 2, BTA_MASTER_ROLE_PREF},  /* number of entries: the last one is not used */
    {0x0E, 0x01, BTA_MASTER_ROLE_ONLY},
    {0x0E, 0x02, BTA_MASTER_ROLE_ONLY},
    {0x12, BTA_ALL_APP_ID, BTA_MASTER_ROLE_PREF}
};

const tBTA_DM_COMPRESS bta_dm_compress_cfg[] =
{
    {BTA_ID_SYS, 5, 0},                     /* number of entries */
    {0x0A, BTA_ALL_APP_ID, BTA_DM_COMPRESS_USE},
    {0x08, BTA_ALL_APP_ID, BTA_DM_COMPRESS_USE},
    {0x06, BTA_ALL_APP_ID, BTA_DM_COMPRESS_USE},
    {0x07, BTA_ALL_APP_ID, BTA_DM_COMPRESS_USE},
    {0x12, BTA_ALL_APP_ID, BTA_DM_COMPRESS_BLOCK}
};

const tBTA_DM_PM_CFG bta_dm_pm_cfg[] =
{
    {BTA_ID_SYS, 0, 0}                      /* number of entries */
};

/* the rows are the BTA_SYS_CONN_* events */
const tBTA_DM_PM_SPEC bta_dm_pm_spec[] =
{
    {
        BTA_DM_PM_PARK | BTA_DM_PM_SNIFF,
        {
            {{BTA_DM_PM_SNIFF, 5000},   {BTA_DM_PM_NO_ACTION, 0}},  /* conn open */
            {{BTA_DM_PM_NO_PREF, 0},    {BTA_DM_PM_NO_ACTION, 0}},  /* conn close */
            {{BTA_DM_PM_NO_ACTION, 0},  {BTA_DM_PM_NO_ACTION, 0}},  /* app open */
            {{BTA_DM_PM_NO_ACTION, 0},  {BTA_DM_PM_NO_ACTION, 0}},  /* app close */
            {{BTA_DM_PM_NO_ACTION, 0},  {BTA_DM_PM_NO_ACTION, 0}},  /* sco open */
            {{BTA_DM_PM_SNIFF, 5000},   {BTA_DM_PM_NO_ACTION, 0}},  /* sco close */
            {{BTA_DM_PM_NO_ACTION, 0},  {BTA_DM_PM_NO_ACTION, 0}},  /* idle */
            {{BTA_DM_PM_NO_ACTION, 0},  {BTA_DM_PM_NO_ACTION, 0}},  /* busy */
            {{BTA_DM_PM_RETRY, 5000},   {BTA_DM_PM_NO_ACTION, 0}}   /* mode change retry */
        }
    }
};

/* max, min, attempt, timeout, mode; indexed by BTA_DM_PM_SNIFF_IDX and BTA_DM_PM_PARK_IDX */
const tBTM_PM_PWR_MD bta_dm_pm_md[] =
{
    {400, 200, 4, 4, BTM_PM_MD_SNIFF},
    {800, 400, 0, 0, BTM_PM_MD_PARK}
};

tBTA_DM_RM *p_bta_dm_rm_cfg = (tBTA_DM_RM *)bta_dm_rm_cfg;
tBTA_DM_COMPRESS *p_bta_dm_compress_cfg = (tBTA_DM_COMPRESS *)bta_dm_compress_cfg;
tBTA_DM_PM_CFG *p_bta_dm_pm_cfg = (tBTA_DM_PM_CFG *)bta_dm_pm_cfg;
tBTA_DM_PM_SPEC *p_bta_dm_pm_spec = (tBTA_DM_PM_SPEC *)bta_dm_pm_spec;
tBTM_PM_PWR_MD *p_bta_dm_pm_md = (tBTM_PM_PWR_MD *)bta_dm_pm_md;
