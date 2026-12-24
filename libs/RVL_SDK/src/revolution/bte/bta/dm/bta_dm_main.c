// Decompiled state machine dispatch tables and executors for BTA device manager.

#include <revolution/BTE/bta/dm/bta_dm_int.h>

tBTA_DM_CB bta_dm_cb;
tBTA_DM_SEARCH_CB bta_dm_search_cb;

typedef void (*tBTA_DM_ACTION)(tBTA_DM_MSG *p_data);

/* ---- device manager state machine ------------------------------------- */

#define BTA_DM_NUM_ACTIONS  2
#define BTA_DM_NUM_COLS     3

/* actions, in the order of bta_dm_action[] */
enum
{
    BTA_DM_ACT_ENABLE,
    BTA_DM_ACT_DISABLE,
    BTA_DM_ACT_SET_DEV_NAME,
    BTA_DM_ACT_SET_VISIBILITY,
    BTA_DM_ACT_BOND,
    BTA_DM_ACT_PIN_REPLY,
    BTA_DM_ACT_AUTH_REPLY,
    BTA_DM_ACT_SIGNAL_STRENGTH,
    BTA_DM_ACT_ACL_CHANGE,
    BTA_DM_ACT_PM_BTM_STATUS,
    BTA_DM_ACT_PM_TIMER,
    BTA_DM_ACT_KEEP_ACL,
    BTA_DM_ACT_SEND_HCI_RESET,
    BTA_DM_MAX_ACTION
};

/* ends the list of actions of an event */
#define BTA_DM_IGNORE       BTA_DM_MAX_ACTION

const tBTA_DM_ACTION bta_dm_action[] =
{
    bta_dm_enable,
    bta_dm_disable,
    bta_dm_set_dev_name,
    bta_dm_set_visibility,
    bta_dm_bond,
    bta_dm_pin_reply,
    bta_dm_auth_reply,
    bta_dm_signal_strength,
    bta_dm_acl_change,
    bta_dm_pm_btm_status,
    bta_dm_pm_timer,
    bta_dm_keep_acl,
    bta_dm_send_hci_reset
};

/* the actions of each event; the state machine has one state */
const UINT8 bta_dm_st_table[][BTA_DM_NUM_COLS] =
{
    /* API_ENABLE         */ { BTA_DM_ACT_ENABLE, BTA_DM_IGNORE, 0 },
    /* API_DISABLE        */ { BTA_DM_ACT_DISABLE, BTA_DM_IGNORE, 0 },
    /* API_SET_NAME       */ { BTA_DM_ACT_SET_DEV_NAME, BTA_DM_IGNORE, 0 },
    /* API_SET_VISIBILITY */ { BTA_DM_ACT_SET_VISIBILITY, BTA_DM_IGNORE, 0 },
    /* API_SIG_STRENGTH   */ { BTA_DM_ACT_SIGNAL_STRENGTH, BTA_DM_IGNORE, 0 },
    /* ACL_CHANGE         */ { BTA_DM_ACT_ACL_CHANGE, BTA_DM_IGNORE, 0 },
    /* API_BOND           */ { BTA_DM_ACT_BOND, BTA_DM_IGNORE, 0 },
    /* API_PIN_REPLY      */ { BTA_DM_ACT_PIN_REPLY, BTA_DM_IGNORE, 0 },
    /* API_AUTH_REPLY     */ { BTA_DM_ACT_AUTH_REPLY, BTA_DM_IGNORE, 0 },
    /* PM_BTM_STATUS      */ { BTA_DM_ACT_PM_BTM_STATUS, BTA_DM_IGNORE, 0 },
    /* PM_TIMER           */ { BTA_DM_ACT_PM_TIMER, BTA_DM_IGNORE, 0 },
    /* API_KEEP_ACL       */ { BTA_DM_ACT_KEEP_ACL, BTA_DM_IGNORE, 0 },
    /* API_RESET_HCI      */ { BTA_DM_ACT_SEND_HCI_RESET, BTA_DM_IGNORE, 0 }
};

/* ---- search state machine --------------------------------------------- */

#define BTA_DM_SEARCH_NUM_ACTIONS  2
#define BTA_DM_SEARCH_NEXT_STATE   2
#define BTA_DM_SEARCH_NUM_COLS     3

/* actions, in the order of bta_dm_search_action[] */
enum
{
    BTA_DM_ACT_SEARCH_START,
    BTA_DM_ACT_SEARCH_CANCEL,
    BTA_DM_ACT_DISCOVER,
    BTA_DM_ACT_INQ_CMPL,
    BTA_DM_ACT_RMT_NAME,
    BTA_DM_ACT_SDP_RESULT,
    BTA_DM_ACT_SEARCH_CMPL,
    BTA_DM_ACT_FREE_SDP_DB,
    BTA_DM_ACT_DISC_RESULT,
    BTA_DM_ACT_SEARCH_RESULT,
    BTA_DM_ACT_QUEUE_SEARCH,
    BTA_DM_ACT_QUEUE_DISC,
    BTA_DM_ACT_SEARCH_CLEAR_QUEUE,
    BTA_DM_ACT_SEARCH_CANCEL_CMPL,
    BTA_DM_ACT_SEARCH_CANCEL_NOTIFY,
    BTA_DM_ACT_SEARCH_CANCEL_TRANSAC_CMPL,
    BTA_DM_ACT_DISC_RMT_NAME,
    BTA_DM_ACT_CANCEL_RMT_NAME,
    BTA_DM_SEARCH_MAX_ACTION
};

/* ends the list of actions of an event */
#define BTA_DM_SEARCH_IGNORE    BTA_DM_SEARCH_MAX_ACTION

const tBTA_DM_ACTION bta_dm_search_action[] =
{
    bta_dm_search_start,
    bta_dm_search_cancel,
    bta_dm_discover,
    bta_dm_inq_cmpl,
    bta_dm_rmt_name,
    bta_dm_sdp_result,
    bta_dm_search_cmpl,
    bta_dm_free_sdp_db,
    bta_dm_disc_result,
    bta_dm_search_result,
    bta_dm_queue_search,
    bta_dm_queue_disc,
    bta_dm_search_clear_queue,
    bta_dm_search_cancel_cmpl,
    bta_dm_search_cancel_notify,
    bta_dm_search_cancel_transac_cmpl,
    bta_dm_disc_rmt_name,
    bta_dm_cancel_rmt_name
};

static const UINT8 bta_dm_search_idle_st_table[][BTA_DM_SEARCH_NUM_COLS] =
{
    /* API_SEARCH        */ { BTA_DM_ACT_SEARCH_START, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_ACTIVE },
    /* API_SEARCH_CANCEL */ { BTA_DM_ACT_SEARCH_CANCEL_NOTIFY, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IDLE },
    /* API_DISCOVER      */ { BTA_DM_ACT_DISCOVER, BTA_DM_SEARCH_IGNORE, BTA_DM_DISCOVER_ACTIVE },
    /* INQUIRY_CMPL      */ { BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IDLE },
    /* REMT_NAME         */ { BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IDLE },
    /* REMT_NAME_TOUT    */ { BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IDLE },
    /* SDP_RESULT        */ { BTA_DM_ACT_FREE_SDP_DB, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IDLE },
    /* SEARCH_CMPL       */ { BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IDLE },
    /* DISCOVERY_RESULT  */ { BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IDLE }
};

static const UINT8 bta_dm_search_search_active_st_table[][BTA_DM_SEARCH_NUM_COLS] =
{
    /* API_SEARCH        */ { BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_ACTIVE },
    /* API_SEARCH_CANCEL */ { BTA_DM_ACT_SEARCH_CANCEL, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_CANCELLING },
    /* API_DISCOVER      */ { BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_ACTIVE },
    /* INQUIRY_CMPL      */ { BTA_DM_ACT_INQ_CMPL, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_ACTIVE },
    /* REMT_NAME         */ { BTA_DM_ACT_RMT_NAME, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_ACTIVE },
    /* REMT_NAME_TOUT    */ { BTA_DM_ACT_CANCEL_RMT_NAME, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_ACTIVE },
    /* SDP_RESULT        */ { BTA_DM_ACT_SDP_RESULT, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_ACTIVE },
    /* SEARCH_CMPL       */ { BTA_DM_ACT_SEARCH_CMPL, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IDLE },
    /* DISCOVERY_RESULT  */ { BTA_DM_ACT_SEARCH_RESULT, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_ACTIVE }
};

static const UINT8 bta_dm_search_search_cancelling_st_table[][BTA_DM_SEARCH_NUM_COLS] =
{
    /* API_SEARCH        */ { BTA_DM_ACT_QUEUE_SEARCH, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_CANCELLING },
    /* API_SEARCH_CANCEL */ { BTA_DM_ACT_SEARCH_CLEAR_QUEUE, BTA_DM_ACT_SEARCH_CANCEL_NOTIFY, BTA_DM_SEARCH_CANCELLING },
    /* API_DISCOVER      */ { BTA_DM_ACT_QUEUE_DISC, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_CANCELLING },
    /* INQUIRY_CMPL      */ { BTA_DM_ACT_SEARCH_CANCEL_CMPL, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IDLE },
    /* REMT_NAME         */ { BTA_DM_ACT_SEARCH_CANCEL_TRANSAC_CMPL, BTA_DM_ACT_SEARCH_CANCEL_CMPL, BTA_DM_SEARCH_IDLE },
    /* REMT_NAME_TOUT    */ { BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_CANCELLING },
    /* SDP_RESULT        */ { BTA_DM_ACT_SEARCH_CANCEL_TRANSAC_CMPL, BTA_DM_ACT_SEARCH_CANCEL_CMPL, BTA_DM_SEARCH_IDLE },
    /* SEARCH_CMPL       */ { BTA_DM_ACT_SEARCH_CANCEL_CMPL, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IDLE },
    /* DISCOVERY_RESULT  */ { BTA_DM_ACT_SEARCH_CANCEL_CMPL, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IDLE }
};

static const UINT8 bta_dm_search_disc_active_st_table[][BTA_DM_SEARCH_NUM_COLS] =
{
    /* API_SEARCH        */ { BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IGNORE, BTA_DM_DISCOVER_ACTIVE },
    /* API_SEARCH_CANCEL */ { BTA_DM_ACT_SEARCH_CANCEL_NOTIFY, BTA_DM_SEARCH_IGNORE, BTA_DM_DISCOVER_ACTIVE },
    /* API_DISCOVER      */ { BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IGNORE, BTA_DM_DISCOVER_ACTIVE },
    /* INQUIRY_CMPL      */ { BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IGNORE, BTA_DM_DISCOVER_ACTIVE },
    /* REMT_NAME         */ { BTA_DM_ACT_DISC_RMT_NAME, BTA_DM_SEARCH_IGNORE, BTA_DM_DISCOVER_ACTIVE },
    /* REMT_NAME_TOUT    */ { BTA_DM_ACT_CANCEL_RMT_NAME, BTA_DM_SEARCH_IGNORE, BTA_DM_DISCOVER_ACTIVE },
    /* SDP_RESULT        */ { BTA_DM_ACT_SDP_RESULT, BTA_DM_SEARCH_IGNORE, BTA_DM_DISCOVER_ACTIVE },
    /* SEARCH_CMPL       */ { BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IGNORE, BTA_DM_SEARCH_IDLE },
    /* DISCOVERY_RESULT  */ { BTA_DM_ACT_DISC_RESULT, BTA_DM_SEARCH_IGNORE, BTA_DM_DISCOVER_ACTIVE }
};

typedef const UINT8 (*tBTA_DM_ST_TBL)[BTA_DM_SEARCH_NUM_COLS];

/* indexed by the state */
const tBTA_DM_ST_TBL bta_dm_search_st_tbl[] =
{
    bta_dm_search_idle_st_table,
    bta_dm_search_search_active_st_table,
    bta_dm_search_search_cancelling_st_table,
    bta_dm_search_disc_active_st_table
};

/*
 * bta_dm_sm_execute: DM state machine event handler.
 * Iterates over action slots in the DM state table for the given event.
 * Stops at the first BTA_DM_IGNORE slot.
 */
BOOLEAN bta_dm_sm_execute(BT_HDR *p_msg)
{
    const UINT8 (*state_table)[BTA_DM_NUM_COLS] = bta_dm_st_table;
    UINT8 action;
    int i;

    for (i = 0; i < BTA_DM_NUM_ACTIONS; i++)
    {
        action = state_table[p_msg->event & 0xff][i];
        if (action == BTA_DM_IGNORE)
            break;
        bta_dm_action[action]((tBTA_DM_MSG *)p_msg);
    }

    return TRUE;
}

/*
 * bta_dm_search_sm_execute: Search state machine event handler.
 * Looks up the per-state table for the current state, updates the state
 * from the NEXT_STATE column, then executes action slots until BTA_DM_SEARCH_IGNORE.
 */
BOOLEAN bta_dm_search_sm_execute(BT_HDR *p_msg)
{
    tBTA_DM_ST_TBL state_table;
    UINT8 action;
    int i;

    /* Look up the state table for the current state */
    state_table = bta_dm_search_st_tbl[bta_dm_search_cb.state];

    /* Update state from the NEXT_STATE column (column 2) of row[event] */
    bta_dm_search_cb.state = state_table[p_msg->event & 0xff][BTA_DM_SEARCH_NEXT_STATE];

    /* Execute action functions */
    for (i = 0; i < BTA_DM_SEARCH_NUM_ACTIONS; i++)
    {
        action = state_table[p_msg->event & 0xff][i];
        if (action == BTA_DM_SEARCH_IGNORE)
            break;
        bta_dm_search_action[action]((tBTA_DM_MSG *)p_msg);
    }

    return TRUE;
}
