// Decompiled high-level C for libs/RVL_SDK/src/revolution/bte/bta/hh/bta_hh_main

#include <string.h>

#include <revolution/BTE/bta/hh/bta_hh_int.h>
#include <revolution/BTE/bta/include/bd.h>
#include <revolution/BTE/include/bt_trace.h>

/* actions of the state machine, in the order of bta_hh_action[] */
enum
{
    BTA_HH_API_DISC_ACT,
    BTA_HH_OPEN_ACT,
    BTA_HH_CLOSE_ACT,
    BTA_HH_DATA_ACT,
    BTA_HH_CTRL_DAT_ACT,
    BTA_HH_HANDSK_ACT,
    BTA_HH_START_SDP,
    BTA_HH_SDP_CMPL,
    BTA_HH_WRITE_DEV_ACT,
    BTA_HH_GET_DSCP_ACT,
    BTA_HH_MAINT_DEV_ACT,
    BTA_HH_OPEN_CMPL_ACT,
    BTA_HH_IGNORE,
    BTA_HH_NUM_ACTIONS = BTA_HH_IGNORE
};

/* columns of the state tables */
enum
{
    BTA_HH_ACTION,
    BTA_HH_NEXT_STATE,
    BTA_HH_NUM_COLS
};

typedef void (*tBTA_HH_ACTION)(tBTA_HH_DEV_CB *p_cb, tBTA_HH_DATA *p_data);

tBTA_HH_CB bta_hh_cb;

const tBTA_HH_ACTION bta_hh_action[BTA_HH_NUM_ACTIONS] =
{
    bta_hh_api_disc_act,
    bta_hh_open_act,
    bta_hh_close_act,
    bta_hh_data_act,
    bta_hh_ctrl_dat_act,
    bta_hh_handsk_act,
    bta_hh_start_sdp,
    bta_hh_sdp_cmpl,
    bta_hh_write_dev_act,
    bta_hh_get_dscp_act,
    bta_hh_maint_dev_act,
    bta_hh_open_cmpl_act
};

const UINT8 bta_hh_st_idle[][BTA_HH_NUM_COLS] =
{
    /* API_OPEN       */ { BTA_HH_START_SDP,       BTA_HH_W4_CONN_ST },
    /* API_CLOSE      */ { BTA_HH_IGNORE,          BTA_HH_IDLE_ST },
    /* INT_OPEN       */ { BTA_HH_OPEN_ACT,        BTA_HH_W4_CONN_ST },
    /* INT_CLOSE      */ { BTA_HH_CLOSE_ACT,       BTA_HH_IDLE_ST },
    /* INT_DATA       */ { BTA_HH_IGNORE,          BTA_HH_IDLE_ST },
    /* INT_CTRL_DATA  */ { BTA_HH_IGNORE,          BTA_HH_IDLE_ST },
    /* INT_HANDSK     */ { BTA_HH_IGNORE,          BTA_HH_IDLE_ST },
    /* SDP_CMPL       */ { BTA_HH_IGNORE,          BTA_HH_IDLE_ST },
    /* API_WRITE_DEV  */ { BTA_HH_IGNORE,          BTA_HH_IDLE_ST },
    /* API_GET_DSCP   */ { BTA_HH_IGNORE,          BTA_HH_IDLE_ST },
    /* API_MAINT_DEV  */ { BTA_HH_MAINT_DEV_ACT,   BTA_HH_IDLE_ST },
    /* OPEN_CMPL      */ { BTA_HH_IGNORE,          BTA_HH_IDLE_ST },
};

const UINT8 bta_hh_st_w4_conn[][BTA_HH_NUM_COLS] =
{
    /* API_OPEN       */ { BTA_HH_IGNORE,          BTA_HH_W4_CONN_ST },
    /* API_CLOSE      */ { BTA_HH_IGNORE,          BTA_HH_IDLE_ST },
    /* INT_OPEN       */ { BTA_HH_OPEN_ACT,        BTA_HH_W4_CONN_ST },
    /* INT_CLOSE      */ { BTA_HH_CLOSE_ACT,       BTA_HH_IDLE_ST },
    /* INT_DATA       */ { BTA_HH_IGNORE,          BTA_HH_W4_CONN_ST },
    /* INT_CTRL_DATA  */ { BTA_HH_IGNORE,          BTA_HH_W4_CONN_ST },
    /* INT_HANDSK     */ { BTA_HH_IGNORE,          BTA_HH_W4_CONN_ST },
    /* SDP_CMPL       */ { BTA_HH_SDP_CMPL,        BTA_HH_W4_CONN_ST },
    /* API_WRITE_DEV  */ { BTA_HH_IGNORE,          BTA_HH_W4_CONN_ST },
    /* API_GET_DSCP   */ { BTA_HH_IGNORE,          BTA_HH_W4_CONN_ST },
    /* API_MAINT_DEV  */ { BTA_HH_MAINT_DEV_ACT,   BTA_HH_IDLE_ST },
    /* OPEN_CMPL      */ { BTA_HH_OPEN_CMPL_ACT,   BTA_HH_CONN_ST },
};

const UINT8 bta_hh_st_connected[][BTA_HH_NUM_COLS] =
{
    /* API_OPEN       */ { BTA_HH_IGNORE,          BTA_HH_CONN_ST },
    /* API_CLOSE      */ { BTA_HH_API_DISC_ACT,    BTA_HH_CONN_ST },
    /* INT_OPEN       */ { BTA_HH_OPEN_ACT,        BTA_HH_CONN_ST },
    /* INT_CLOSE      */ { BTA_HH_CLOSE_ACT,       BTA_HH_IDLE_ST },
    /* INT_DATA       */ { BTA_HH_DATA_ACT,        BTA_HH_CONN_ST },
    /* INT_CTRL_DATA  */ { BTA_HH_CTRL_DAT_ACT,    BTA_HH_CONN_ST },
    /* INT_HANDSK     */ { BTA_HH_HANDSK_ACT,      BTA_HH_CONN_ST },
    /* SDP_CMPL       */ { BTA_HH_IGNORE,          BTA_HH_CONN_ST },
    /* API_WRITE_DEV  */ { BTA_HH_WRITE_DEV_ACT,   BTA_HH_CONN_ST },
    /* API_GET_DSCP   */ { BTA_HH_GET_DSCP_ACT,    BTA_HH_CONN_ST },
    /* API_MAINT_DEV  */ { BTA_HH_MAINT_DEV_ACT,   BTA_HH_CONN_ST },
    /* OPEN_CMPL      */ { BTA_HH_IGNORE,          BTA_HH_CONN_ST },
};

typedef const UINT8 (*tBTA_HH_ST_TBL)[BTA_HH_NUM_COLS];

/* indexed by the state of the device - 1 */
const tBTA_HH_ST_TBL bta_hh_st_tbl[] =
{
    bta_hh_st_idle,
    bta_hh_st_w4_conn,
    bta_hh_st_connected,
    NULL
};

const char *bta_hh_evt_code(UINT16 event);

/* State name strings used in trace */
static const char *bta_hh_state_name(UINT8 state)
{
    switch (state) {
    case BTA_HH_NULL_ST:
        return "BTA_HH_NULL_ST";
    case BTA_HH_IDLE_ST:
        return "BTA_HH_IDLE_ST";
    case BTA_HH_W4_CONN_ST:
        return "BTA_HH_W4_CONN_ST";
    case BTA_HH_CONN_ST:
        return "BTA_HH_CONN_ST";
    default:
        return "unknown HID Host state";
    }
}

/* ---- bta_hh_sm_execute ------------------------------------------------ */
void bta_hh_sm_execute(tBTA_HH_DEV_CB *p_cb, UINT16 event, tBTA_HH_DATA *p_data)
{
    tBTA_HH_ST_TBL state_table;
    UINT8 action;
    tBTA_HH cback_data;
    tBTA_HH_EVT cback_event;
    tBTA_HH_STATE old_state;
    tBTA_HH_STATE new_state;
    const char *evt_str;
    const char *state_str;
    const char *new_state_str;

    cback_event = 0;
    memset(&cback_data, 0, sizeof(cback_data));

    if (p_cb == NULL) {
        /* no control block belongs to the event: tell the application */
        if (bta_hh_cb.p_cback) {
            switch (event) {
            case BTA_HH_API_OPEN_EVT:
                cback_event = BTA_HH_OPEN_EVT;
                bdcpy(cback_data.conn.bda, p_data->api_conn.bd_addr);
                cback_data.conn.status = BTA_HH_ERR_DB_FULL;
                cback_data.conn.handle = BTA_HH_INVALID_HANDLE;
                break;
            case BTA_HH_API_MAINT_DEV_EVT:
                cback_event = p_data->api_maintdev.sub_event;
                if (p_data->api_maintdev.sub_event == BTA_HH_ADD_DEV_EVT) {
                    bdcpy(cback_data.dev_info.bda, p_data->api_maintdev.bda);
                    cback_data.dev_info.status = BTA_HH_ERR_DB_FULL;
                    cback_data.dev_info.handle = BTA_HH_INVALID_HANDLE;
                } else {
                    cback_data.dev_info.status = BTA_HH_ERR_HDL;
                    cback_data.dev_info.handle = (UINT8)p_data->api_maintdev.hdr.layer_specific;
                }
                break;
            case BTA_HH_API_WRITE_DEV_EVT:
                cback_event = p_data->api_sndcmd.t_type - BTA_HH_FST_BTE_TRANS_EVT +
                              BTA_HH_FST_TRANS_CB_EVT;
                if (p_data->api_sndcmd.t_type == HID_TRANS_SET_PROTOCOL ||
                    p_data->api_sndcmd.t_type == HID_TRANS_SET_REPORT ||
                    p_data->api_sndcmd.t_type == HID_TRANS_SET_IDLE) {
                    cback_data.dev_status.status = BTA_HH_ERR_HDL;
                    cback_data.dev_status.handle = (UINT8)p_data->api_sndcmd.hdr.layer_specific;
                } else if (p_data->api_sndcmd.t_type != HID_TRANS_DATA &&
                           p_data->api_sndcmd.t_type != HID_TRANS_CONTROL) {
                    cback_data.hs_data.handle = (UINT8)p_data->api_sndcmd.hdr.layer_specific;
                    cback_data.hs_data.status = BTA_HH_ERR_HDL;
                }
                break;
            case BTA_HH_API_CLOSE_EVT:
                cback_data.dev_status.status = BTA_HH_ERR_HDL;
                cback_event = BTA_HH_CLOSE_EVT;
                cback_data.dev_status.handle = (UINT8)p_data->hdr.layer_specific;
                break;
            default:
                if (appl_trace_level >= 1) {
                    LogMsg_1(0x500, "wrong device handle: [%d]",
                             p_data->hdr.layer_specific);
                }
                break;
            }
            if (cback_event) {
                bta_hh_cb.p_cback(cback_event, &cback_data);
            }
        }
        return;
    }

    old_state = p_cb->state;

    if (appl_trace_level >= 4) {
        state_str = bta_hh_state_name(old_state);
        evt_str = bta_hh_evt_code(event);
        LogMsg_3(0x503, "bta_hh_sm_execute: State 0x%02x [%s], Event [%s]",
                 old_state, (UINT32)state_str, (UINT32)evt_str);
    }

    event &= 0xFF;
    state_table = bta_hh_st_tbl[p_cb->state - 1];
    new_state = state_table[event][BTA_HH_NEXT_STATE];
    p_cb->state = new_state;

    if ((action = state_table[event][BTA_HH_ACTION]) != BTA_HH_IGNORE) {
        bta_hh_action[action](p_cb, p_data);
    }

    if (old_state != p_cb->state) {
        if (appl_trace_level >= 5) {
            state_str = bta_hh_state_name(old_state);
            new_state_str = bta_hh_state_name(p_cb->state);
            evt_str = bta_hh_evt_code(event);
            LogMsg_3(0x504, "HH State Change: [%s] -> [%s] after Event [%s]",
                     (UINT32)state_str, (UINT32)new_state_str, (UINT32)evt_str);
        }
    }
}

/* ---- bta_hh_hdl_event ------------------------------------------------- */
BOOLEAN bta_hh_hdl_event(BT_HDR *p_msg)
{
    tBTA_HH_DEV_CB *p_cb;
    UINT8 index;

    p_cb = NULL;
    index = BTA_HH_MAX_KNOWN;

    switch (p_msg->event) {
    case BTA_HH_API_ENABLE_EVT:
        bta_hh_api_enable((tBTA_HH_DATA *)p_msg);
        break;
    case BTA_HH_API_DISABLE_EVT:
        bta_hh_api_disable();
        break;
    case BTA_HH_DISC_CMPL_EVT:
        bta_hh_disc_cmpl();
        break;
    case BTA_HH_API_GET_ACL_Q_EVT:
        bta_hh_get_acl_q_info();
        break;
    default:
        if (p_msg->event == BTA_HH_API_OPEN_EVT) {
            index = bta_hh_find_cb(((tBTA_HH_API_CONN *)p_msg)->bd_addr);
        } else if (p_msg->event == BTA_HH_API_MAINT_DEV_EVT) {
            if (((tBTA_HH_MAINT_DEV *)p_msg)->sub_event == BTA_HH_ADD_DEV_EVT) {
                index = bta_hh_find_cb(((tBTA_HH_MAINT_DEV *)p_msg)->bda);
            } else {
                index = bta_hh_cb.cb_index[p_msg->layer_specific];
            }
        } else if (p_msg->layer_specific < BTA_HH_MAX_KNOWN) {
            index = bta_hh_cb.cb_index[p_msg->layer_specific];
        }

        if (index != BTA_HH_MAX_KNOWN) {
            p_cb = &bta_hh_cb.kdev[index];
        }

        if (appl_trace_level >= 5) {
            LogMsg_2(0x504, "bta_hh_hdl_event:: handle = %d dev_cb[%d] ",
                     p_msg->layer_specific, index);
        }

        bta_hh_sm_execute(p_cb, p_msg->event, (tBTA_HH_DATA *)p_msg);
        break;
    }

    return TRUE;
}

/* ---- bta_hh_evt_code -------------------------------------------------- */
const char *bta_hh_evt_code(UINT16 event)
{
    switch (event) {
    case BTA_HH_API_DISABLE_EVT: return "BTA_HH_API_DISABLE_EVT";
    case BTA_HH_API_ENABLE_EVT: return "BTA_HH_API_ENABLE_EVT";
    case BTA_HH_API_OPEN_EVT: return "BTA_HH_API_OPEN_EVT";
    case BTA_HH_API_CLOSE_EVT: return "BTA_HH_API_CLOSE_EVT";
    case BTA_HH_INT_OPEN_EVT: return "BTA_HH_INT_OPEN_EVT";
    case BTA_HH_INT_CLOSE_EVT: return "BTA_HH_INT_CLOSE_EVT";
    case BTA_HH_INT_HANDSK_EVT: return "BTA_HH_INT_HANDSK_EVT";
    case BTA_HH_INT_DATA_EVT: return "BTA_HH_INT_DATA_EVT";
    case BTA_HH_INT_CTRL_DATA: return "BTA_HH_INT_CTRL_DATA";
    case BTA_HH_API_WRITE_DEV_EVT: return "BTA_HH_API_WRITE_DEV_EVT";
    case BTA_HH_SDP_CMPL_EVT: return "BTA_HH_SDP_CMPL_EVT";
    case BTA_HH_DISC_CMPL_EVT: return "BTA_HH_DISC_CMPL_EVT";
    case BTA_HH_API_MAINT_DEV_EVT: return "BTA_HH_API_MAINT_DEV_EVT";
    case BTA_HH_API_GET_DSCP_EVT: return "BTA_HH_API_GET_DSCP_EVT";
    case BTA_HH_OPEN_CMPL_EVT: return "BTA_HH_OPEN_CMPL_EVT";
    case BTA_HH_API_GET_ACL_Q_EVT: return "BTA_HH_API_GET_ACL_Q_EVT";
    default: return "unknown HID Host event code";
    }
}

