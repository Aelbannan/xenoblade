// Decompiled: bta_hh_utils.c - BTA HID Host utility functions
// High-level C reconstruction of RVL_SDK/src/revolution/bte/bta/hh/bta_hh_utils

#include <string.h>

#include <revolution/BTE/bta/hh/bta_hh_int.h>
#include <revolution/BTE/bta/include/bd.h>
#include <revolution/BTE/bta/include/utl.h>
#include <revolution/BTE/include/bt_trace.h>
#include <revolution/BTE/gki/common/gki.h>

/* ------------------------------------------------------------------ */
/*  bta_hh_find_cb - look up BD address in kdev[], or find free slot   */
/* ------------------------------------------------------------------ */
UINT8 bta_hh_find_cb(BD_ADDR bda)
{
    UINT8 i;

    /* Phase 1: try to match an existing, non-null address */
    for (i = 0; i < BTA_HH_MAX_KNOWN; i++) {
        if (bdcmp(bda, bta_hh_cb.kdev[i].addr) == 0) {
            if (bdcmp(bda, bd_addr_null) != 0) {
                if (appl_trace_level >= 5)
                    LogMsg_2(0x504, "found kdev_cb[%d] hid_handle = %d ",
                             i, bta_hh_cb.kdev[i].hid_handle);
                return i;
            }
        }
        if (appl_trace_level >= 5)
            LogMsg_4(0x504, "in_use ? [%d] kdev[%d].hid_handle = %d state = [%d]",
                     bta_hh_cb.kdev[i].in_use, i,
                     bta_hh_cb.kdev[i].hid_handle,
                     bta_hh_cb.kdev[i].state);
    }

    /* Phase 2: find first unused slot (counted loop to match retail mtctr/bdnz) */
    i = 0;
    while (i < BTA_HH_MAX_KNOWN) {
        if (!bta_hh_cb.kdev[i].in_use) {
            bdcpy(bta_hh_cb.kdev[i].addr, bda);
            break;
        }
        i++;
    }

    if (appl_trace_level >= 5)
        LogMsg_2(0x504, "bta_hh_find_cb:: index = %d while max = %d",
                 i, BTA_HH_MAX_KNOWN);

    return i;
}

/* ------------------------------------------------------------------ */
/*  bta_hh_clean_up_kdev - reset a device control block                */
/* ------------------------------------------------------------------ */
void bta_hh_clean_up_kdev(tBTA_HH_DEV_CB *p_cb)
{
    UINT8 saved_index;

    if (p_cb->hid_handle != BTA_HH_INVALID_HANDLE)
        bta_hh_cb.cb_index[p_cb->hid_handle] = BTA_HH_MAX_KNOWN;

    saved_index = p_cb->index;

    utl_freebuf((void **)&p_cb->dscp_info.dsc_list);

    memset(p_cb, 0, sizeof(*p_cb));

    p_cb->index      = saved_index;
    p_cb->state      = BTA_HH_IDLE_ST;
    p_cb->hid_handle = BTA_HH_INVALID_HANDLE;
}

/* ------------------------------------------------------------------ */
/*  bta_hh_add_device_to_list - populate a device control block        */
/* ------------------------------------------------------------------ */
void bta_hh_add_device_to_list(tBTA_HH_DEV_CB   *p_cb,
                               UINT8             handle,
                               UINT16            attr_mask,
                               tHID_DEV_DSCP_INFO *p_dscp_info,
                               UINT8             sub_class,
                               UINT8             app_id)
{
    if (appl_trace_level >= 5)
        LogMsg_1(0x504, "subclass = 0x%2x", sub_class);

    p_cb->hid_handle = handle;
    p_cb->in_use     = TRUE;
    p_cb->attr_mask  = attr_mask;
    p_cb->sub_class  = sub_class;
    p_cb->app_id     = app_id;

    if (p_dscp_info) {
        utl_freebuf((void **)&p_cb->dscp_info.dsc_list);

        if (p_dscp_info->dl_len != 0) {
            p_cb->dscp_info.dsc_list = (UINT8 *)GKI_getbuf(p_dscp_info->dl_len);
            if (p_cb->dscp_info.dsc_list != NULL) {
                p_cb->dscp_info.dl_len = p_dscp_info->dl_len;
                memcpy(p_cb->dscp_info.dsc_list,
                       p_dscp_info->dsc_list,
                       p_dscp_info->dl_len);
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  bta_hh_tod_spt - check whether a device subclass's TOD is in the  */
/*                   supported-device-type list                        */
/* ------------------------------------------------------------------ */
BOOLEAN bta_hh_tod_spt(tBTA_HH_DEV_CB *p_cb, UINT8 sub_class)
{
    UINT8 xx;
    UINT8 cod = sub_class >> 2;

    for (xx = 0; xx < p_bta_hh_cfg->max_devt_spt; xx++) {
        if (cod == p_bta_hh_cfg->p_devt_list[xx].tod) {
            p_cb->app_id = p_bta_hh_cfg->p_devt_list[xx].app_id;
            return TRUE;
        }
    }
    return FALSE;
}

__declspec(align(4)) char bta_hh_orphan_str_0[] = "bta_hh_parse_keybd_rpt:  (report=%p, report_len=%d) called";
__declspec(align(4)) char bta_hh_orphan_str_1[] = "Alt key pressed";
__declspec(align(4)) char bta_hh_orphan_str_2[] = "Alt key not pressed";
__declspec(align(4)) char bta_hh_orphan_str_3[] = "this_char = %02x";
__declspec(align(4)) char bta_hh_orphan_str_4[] = "BTA_HhParseKeybdRpt:  Cannot interpret scan code                 0x%02x";
__declspec(align(4)) char bta_hh_orphan_str_5[] = "bta_hh_parse_mice_rpt:  bta_keybd_rpt_rcvd(report=%p,                 report_len=%d) called";
__declspec(align(4)) char bta_hh_orphan_str_6[] = "mice button: 0x%2x";
__declspec(align(4)) char bta_hh_orphan_str_7[] = "mice move: x = %d y = %d";

/* ------------------------------------------------------------------ */
/*  bta_hh_trace_dev_db - dump the entire device DB to trace log      */
/* ------------------------------------------------------------------ */
void bta_hh_trace_dev_db(void)
{
    UINT8 xx;

    if (appl_trace_level >= 5)
        LogMsg_0(0x504,
                 "bta_hh_trace_dev_db:: Device DB list********************");

    for (xx = 0; xx < BTA_HH_MAX_KNOWN; xx++) {
        if (appl_trace_level >= 5)
            LogMsg_3(0x504, "kdev[%d] in_use[%d]  handle[%d] ",
                     xx, bta_hh_cb.kdev[xx].in_use,
                     bta_hh_cb.kdev[xx].hid_handle);

        if (appl_trace_level >= 5)
            LogMsg_4(0x504,
                     "\t\t\t attr_mask[%04x] state [%d] sub_class[%02x] index = %d",
                     bta_hh_cb.kdev[xx].attr_mask,
                     bta_hh_cb.kdev[xx].state,
                     bta_hh_cb.kdev[xx].sub_class,
                     bta_hh_cb.kdev[xx].index);
    }

    if (appl_trace_level >= 5)
        LogMsg_0(0x504,
                 "*********************************************************");
}
