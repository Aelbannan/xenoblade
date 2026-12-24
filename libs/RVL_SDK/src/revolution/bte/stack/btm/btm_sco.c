#include <harness_catalog.h>

#include "revolution/BTE/include/bt_target.h"
#include "revolution/BTE/stack/include/bt_types.h"
#include "revolution/BTE/gki/common/gki.h"
#include "revolution/BTE/stack/include/hcidefs.h"

#include "revolution/BTE/stack/btm/btm_int.h"

extern void LogMsg_0(UINT32 trace_set_mask, const char *fmt_str);
extern void LogMsg_1(UINT32 trace_set_mask, const char *fmt_str, UINT32 p1);
extern void LogMsg_2(UINT32 trace_set_mask, const char *fmt_str, UINT32 p1,
                     UINT32 p2);
extern void LogMsg_6(UINT32 trace_set_mask, const char *fmt_str, UINT32 p1,
                     UINT32 p2, UINT32 p3, UINT32 p4, UINT32 p5, UINT32 p6);

/* HCI command builders (hcicmds unit, declared locally like btm_acl.c) */
extern BOOLEAN btsnd_hcic_disconnect(UINT16 handle, UINT8 reason);
extern BOOLEAN btsnd_hcic_add_SCO_conn(UINT16 handle, UINT16 packet_types);
extern BOOLEAN btsnd_hcic_setup_esco_conn(UINT16 handle, UINT32 tx_bw,
                                          UINT32 rx_bw, UINT16 max_latency,
                                          UINT16 voice_contfmt,
                                          UINT8 retrans_effort,
                                          UINT16 packet_types);
extern BOOLEAN btsnd_hcic_change_conn_type(UINT16 handle, UINT16 pkt_types);
extern void btsnd_hcic_accept_conn(BT_HDR *p_buf, BD_ADDR bd_addr, UINT8 role);
extern void btsnd_hcic_reject_conn(BT_HDR *p_buf, BD_ADDR bd_addr,
                                   UINT8 reason);
extern void btsnd_hcic_accept_esco_conn(BT_HDR *p_buf, BD_ADDR bd_addr,
                                        UINT32 tx_bw, UINT32 rx_bw,
                                        UINT16 max_latency, UINT16 voice_contfmt,
                                        UINT8 retrans_effort,
                                        UINT16 packet_types);
extern void btsnd_hcic_reject_esco_conn(BT_HDR *p_buf, BD_ADDR bd_addr,
                                        UINT8 reason);

/* The default eSCO parameters */
const tBTM_ESCO_PARAMS btm_esco_defaults =
{
    BTM_64KBITS_RATE,               /* TX bandwidth */
    BTM_64KBITS_RATE,               /* RX bandwidth */
    0x000a,                         /* 10 ms (HV3/EV3 can use this) */
    0x0060,                         /* Inp Linear, Air CVSD, 2s Comp, 16bit */
    BTM_SCO_LINK_ALL_PKT_MASK,      /* All of the SCO and eSCO packet types */
    BTM_ESCO_RETRANS_POWER          /* Retransmission effort */
};

void btm_sco_init(void)
{
    btm_cb.sco_cb.sco_disc_reason = 0xffff;
    btm_cb.sco_cb.def_esco_parms = btm_esco_defaults;
    btm_cb.sco_cb.desired_sco_mode = BTM_DEFAULT_SCO_MODE;
}

/* SCO control-block states (retail values; btm_int.h does not define them) */
#define SCO_ST_UNUSED           0
#define SCO_ST_LISTENING        1
#define SCO_ST_W4_CONN_RSP      2
#define SCO_ST_CONNECTING       3
#define SCO_ST_CONNECTED        4
#define SCO_ST_DISCONNECTING    5
#define SCO_ST_PEND_UNPARK      6

void btm_esco_conn_rsp(UINT16 sco_inx, UINT8 hci_status, BD_ADDR bda,
                       tBTM_ESCO_PARAMS *p_parms)
{
    tSCO_CONN *p_sco = NULL;
    tBTM_ESCO_PARAMS *p_setup;
    BT_HDR *p_buf;
    UINT16 temp_pkt_types;

    if ((p_buf = GKI_getpoolbuf(2)) == NULL) {
        if (btm_cb.trace_level >= BT_TRACE_LEVEL_ERROR)
            LogMsg_0(TRACE_CTRL_GENERAL | TRACE_LAYER_BTM | TRACE_ORG_STACK |
                     TRACE_TYPE_ERROR, "btm_esco_conn_rsp -> No Resources");
        return;
    }

    if (sco_inx < BTM_MAX_SCO_LINKS)
        p_sco = &btm_cb.sco_cb.sco_db[sco_inx];

    if (hci_status != HCI_SUCCESS) {
        if (p_sco)
            p_sco->state = (p_sco->state == SCO_ST_W4_CONN_RSP)
                               ? SCO_ST_LISTENING
                               : SCO_ST_UNUSED;

        if (!btm_cb.sco_cb.esco_supported)
            btsnd_hcic_reject_conn(p_buf, bda, hci_status);
        else
            btsnd_hcic_reject_esco_conn(p_buf, bda, hci_status);
    } else {
        btm_chg_all_acl_pkt_types(TRUE);
        p_sco->state = SCO_ST_CONNECTING;

        if (btm_cb.sco_cb.esco_supported && p_sco->esco.data.link_type == BTM_LINK_TYPE_ESCO) {
            p_setup = &p_sco->esco.setup;

            if (p_parms)
                *p_setup = *p_parms;

            p_setup->packet_types = btm_cb.sco_cb.def_esco_parms.packet_types;

            temp_pkt_types =
                BTM_SCO_SUPPORTED_PKTS_MASK & p_setup->packet_types &
                btm_cb.btm_sco_pkt_types_supported;

            if (!(temp_pkt_types & (HCI_ESCO_PKT_TYPES_MASK_EV3 |
                                    HCI_ESCO_PKT_TYPES_MASK_EV4 |
                                    HCI_ESCO_PKT_TYPES_MASK_EV5)))
                temp_pkt_types |= HCI_ESCO_PKT_TYPES_MASK_EV3;

            if (btm_cb.devcb.local_version.hci_version >= HCI_PROTO_VERSION_2_0) {
                temp_pkt_types |=
                    (p_setup->packet_types & BTM_SCO_EXCEPTION_PKTS_MASK) |
                    (btm_cb.btm_sco_pkt_types_supported &
                     BTM_SCO_EXCEPTION_PKTS_MASK);
            }

            btsnd_hcic_accept_esco_conn(
                p_buf, bda, p_setup->tx_bw, p_setup->rx_bw,
                p_setup->max_latency, p_setup->voice_contfmt,
                p_setup->retrans_effort, temp_pkt_types);

            p_setup->packet_types = temp_pkt_types;
        } else {
            btsnd_hcic_accept_conn(p_buf, bda, HCI_ROLE_MASTER);
        }
    }
}

/* BTM_CreateSco, btm_accept_sco_link, BTM_SetEScoMode and BTM_ReadEScoLinkParms:
   nothing in the game calls them, so retail's linker dropped the code, but
   their trace strings are still in .data, in this order. Bodies follow the
   Broadcom stack on this file's types. */
void btm_accept_sco_link(UINT16 sco_inx, tBTM_ESCO_PARAMS *p_setup,
                         tBTM_SCO_CB *p_conn_cb, tBTM_SCO_CB *p_disc_cb)
{
    tSCO_CONN *p_sco;

    if (sco_inx >= BTM_MAX_SCO_LINKS)
        return;

    p_sco = &btm_cb.sco_cb.sco_db[sco_inx];
    p_sco->p_conn_cb = p_conn_cb;
    p_sco->p_disc_cb = p_disc_cb;
    p_sco->esco.data.link_type = BTM_LINK_TYPE_ESCO; /* Accept with all supported types */

    if (btm_cb.trace_level >= BT_TRACE_LEVEL_DEBUG)
        LogMsg_1(TRACE_CTRL_GENERAL | TRACE_LAYER_BTM | TRACE_ORG_STACK |
                 TRACE_TYPE_DEBUG, "TCS accept SCO: Packet Types 0x%04x",
                 p_setup->packet_types);

    btm_esco_conn_rsp(sco_inx, HCI_SUCCESS, p_sco->esco.data.bd_addr, p_setup);
}

static tBTM_STATUS btm_send_connect_request(UINT16 acl_handle,
                                               tBTM_ESCO_PARAMS *p_setup)
{
    UINT16 temp_pkt_types;

    btm_chg_all_acl_pkt_types(TRUE);

    if (!btm_cb.sco_cb.esco_supported) {
        if (!btsnd_hcic_add_SCO_conn(acl_handle,
                                     BTM_ESCO_2_SCO(p_setup->packet_types))) {
            return BTM_NO_RESOURCES;
        }
    } else {
        temp_pkt_types = BTM_SCO_SUPPORTED_PKTS_MASK & p_setup->packet_types &
                         btm_cb.btm_sco_pkt_types_supported;

        if (btm_cb.devcb.local_version.hci_version >= HCI_PROTO_VERSION_2_0) {
            temp_pkt_types |=
                (p_setup->packet_types & BTM_SCO_EXCEPTION_PKTS_MASK) |
                (btm_cb.btm_sco_pkt_types_supported & BTM_SCO_EXCEPTION_PKTS_MASK);
        }

        if (btm_cb.trace_level >= BT_TRACE_LEVEL_API) {
            LogMsg_6(TRACE_CTRL_GENERAL | TRACE_LAYER_BTM | TRACE_ORG_STACK |
                     TRACE_TYPE_API,
                     "      txbw 0x%x, rxbw 0x%x, lat 0x%x, voice 0x%x, retrans 0x%02x, pkt 0x%04x",
                     p_setup->tx_bw, p_setup->rx_bw, p_setup->max_latency,
                     p_setup->voice_contfmt, p_setup->retrans_effort,
                     temp_pkt_types);
        }

        if (!btsnd_hcic_setup_esco_conn(acl_handle, p_setup->tx_bw,
                                        p_setup->rx_bw, p_setup->max_latency,
                                        p_setup->voice_contfmt,
                                        p_setup->retrans_effort,
                                        temp_pkt_types)) {
            return BTM_NO_RESOURCES;
        } else {
            p_setup->packet_types = temp_pkt_types;
        }
    }

    return BTM_CMD_STARTED;
}

tBTM_STATUS BTM_CreateSco(BD_ADDR remote_bda, BOOLEAN is_orig, UINT16 pkt_types,
                          UINT16 *p_sco_inx, tBTM_SCO_CB *p_conn_cb,
                          tBTM_SCO_CB *p_disc_cb)
{
    tBTM_ESCO_PARAMS *p_setup;
    tSCO_CONN *p = &btm_cb.sco_cb.sco_db[0];
    UINT16 xx;
    UINT16 acl_handle = 0;
    tBTM_PM_MODE md;
    tBTM_PM_PWR_MD pm;

    *p_sco_inx = BTM_INVALID_SCO_INDEX;

    /* If originating, ensure that there is an ACL connection to the BD Address */
    if (is_orig) {
        if (!remote_bda ||
            (acl_handle = BTM_GetHCIConnHandle(remote_bda)) == HCI_INVALID_HANDLE)
            return (BTM_UNKNOWN_ADDR);
    }

    if (remote_bda) {
        /* If any SCO is being established to the remote BD address, refuse this */
        for (xx = 0; xx < BTM_MAX_SCO_LINKS; xx++, p++) {
            if ((p->state == SCO_ST_CONNECTING || p->state == SCO_ST_LISTENING ||
                 p->state == SCO_ST_PEND_UNPARK) &&
                memcmp(p->esco.data.bd_addr, remote_bda, BD_ADDR_LEN) == 0)
                return (BTM_BUSY);
        }
    } else {
        /* Support only 1 wildcard BD address at a time */
        for (xx = 0; xx < BTM_MAX_SCO_LINKS; xx++, p++) {
            if (p->state == SCO_ST_LISTENING && !p->rem_bd_known)
                return (BTM_BUSY);
        }
    }

    /* Try to find an unused control block, and kick off the SCO establishment */
    for (xx = 0, p = &btm_cb.sco_cb.sco_db[0]; xx < BTM_MAX_SCO_LINKS; xx++, p++) {
        if (p->state == SCO_ST_UNUSED) {
            if (remote_bda) {
                if (is_orig) {
                    /* can not create SCO link if in park mode */
                    if (BTM_ReadPowerMode(remote_bda, &md) == BTM_SUCCESS &&
                        md == BTM_PM_MD_PARK) {
                        memset(&pm, 0, sizeof(pm));
                        pm.mode = BTM_PM_MD_ACTIVE;
                        BTM_SetPowerMode(BTM_PM_SET_ONLY_ID, remote_bda, &pm);
                        p->state = SCO_ST_PEND_UNPARK;
                    }
                }
                memcpy(p->esco.data.bd_addr, remote_bda, BD_ADDR_LEN);
                p->rem_bd_known = TRUE;
            } else {
                p->rem_bd_known = FALSE;
            }

            if (pkt_types == BTM_IGNORE_SCO_PKT_TYPE)
                pkt_types = btm_cb.sco_cb.def_esco_parms.packet_types;

            p_setup = &p->esco.setup;
            *p_setup = btm_cb.sco_cb.def_esco_parms;
            p_setup->packet_types =
                (btm_cb.sco_cb.desired_sco_mode == BTM_LINK_TYPE_SCO)
                    ? (pkt_types & BTM_SCO_LINK_ONLY_MASK)
                    : pkt_types;

            p->p_conn_cb = p_conn_cb;
            p->p_disc_cb = p_disc_cb;
            p->hci_handle = HCI_INVALID_HANDLE;
            p->is_orig = is_orig;

            if (p->state != SCO_ST_PEND_UNPARK) {
                if (is_orig) {
                    if (btm_cb.trace_level >= BT_TRACE_LEVEL_API)
                        LogMsg_2(TRACE_CTRL_GENERAL | TRACE_LAYER_BTM |
                                 TRACE_ORG_STACK | TRACE_TYPE_API,
                                 "BTM_CreateSco -> (e)SCO Link for ACL handle 0x%04x, Desired Type %d",
                                 acl_handle, btm_cb.sco_cb.desired_sco_mode);

                    if (btm_send_connect_request(acl_handle, p_setup) !=
                        BTM_CMD_STARTED)
                        return (BTM_NO_RESOURCES);

                    p->state = SCO_ST_CONNECTING;
                } else {
                    p->state = SCO_ST_LISTENING;
                }
            }

            *p_sco_inx = xx;
            return (BTM_CMD_STARTED);
        }
    }

    /* If here, all SCO blocks in use */
    return (BTM_NO_RESOURCES);
}

void btm_sco_chk_pend_unpark(UINT8 hci_status, UINT16 hci_handle, UINT8 mode)
{
    UINT16 xx;
    UINT16 acl_handle;
    tSCO_CONN *p = &btm_cb.sco_cb.sco_db[0];

    for (xx = 0; xx < BTM_MAX_SCO_LINKS; xx++, p++) {
        if ((p->state == SCO_ST_PEND_UNPARK) && (mode == HCI_MODE_ACTIVE) &&
            (hci_status == HCI_SUCCESS) &&
            ((acl_handle = BTM_GetHCIConnHandle(p->esco.data.bd_addr)) == hci_handle)) {
            if (btm_cb.trace_level >= BT_TRACE_LEVEL_API) {
                LogMsg_2(TRACE_CTRL_GENERAL | TRACE_LAYER_BTM | TRACE_ORG_STACK |
                         TRACE_TYPE_API,
                         "btm_sco_chk_pend_unpark -> (e)SCO Link for ACL handle 0x%04x, Desired Type %d",
                         acl_handle, btm_cb.sco_cb.desired_sco_mode);
            }

            if ((btm_send_connect_request(acl_handle, &p->esco.setup)) == BTM_CMD_STARTED)
                p->state = SCO_ST_CONNECTING;
        }
    }
}

void btm_sco_conn_req(BD_ADDR bda, DEV_CLASS dev_class, UINT8 link_type)
{
    tSCO_CONN *p = &btm_cb.sco_cb.sco_db[0];
    UINT16 xx;
    tBTM_ESCO_CONN_REQ_EVT_DATA evt_data;

    for (xx = 0; xx < BTM_MAX_SCO_LINKS; xx++, p++) {
        if (((p->state == SCO_ST_LISTENING && p->rem_bd_known) ||
             p->state == SCO_ST_CONNECTING) &&
            memcmp(p->esco.data.bd_addr, bda, BD_ADDR_LEN) == 0) {
            p->rem_bd_known = TRUE;
            p->esco.data.link_type = link_type;
            memcpy(p->esco.data.bd_addr, bda, BD_ADDR_LEN);

            if (!p->esco.p_esco_cback) {
                btm_esco_conn_rsp(xx, HCI_SUCCESS, bda, NULL);
            } else {
                memcpy(evt_data.bd_addr, bda, BD_ADDR_LEN);
                memcpy(evt_data.dev_class, dev_class, DEV_CLASS_LEN);
                evt_data.link_type = link_type;
                p->state = SCO_ST_W4_CONN_RSP;
                evt_data.sco_inx = xx;
                (*p->esco.p_esco_cback)(BTM_ESCO_CONN_REQ_EVT,
                                   (tBTM_ESCO_EVT_DATA *)&evt_data);
            }
            return;
        }
    }

    if (btm_cb.sco_cb.app_sco_ind_cb) {
        for (xx = 0, p = &btm_cb.sco_cb.sco_db[0]; xx < BTM_MAX_SCO_LINKS; xx++, p++) {
            if (p->state == SCO_ST_UNUSED) {
                p->is_orig = FALSE;
                p->state = SCO_ST_LISTENING;
                p->esco.data.link_type = link_type;
                memcpy(p->esco.data.bd_addr, bda, BD_ADDR_LEN);
                p->rem_bd_known = TRUE;
                break;
            }
        }

        if (xx < BTM_MAX_SCO_LINKS) {
            (*btm_cb.sco_cb.app_sco_ind_cb)(xx);
            return;
        }
    }

    if (btm_cb.trace_level >= BT_TRACE_LEVEL_WARNING)
        LogMsg_0(TRACE_CTRL_GENERAL | TRACE_LAYER_BTM | TRACE_ORG_STACK |
                 TRACE_TYPE_WARNING,
                 "btm_sco_conn_req: No one wants this SCO connection; rejecting it");

    btm_esco_conn_rsp(BTM_MAX_SCO_LINKS, HCI_ERR_HOST_REJECT_RESOURCES, bda, NULL);
}

void btm_sco_connected(UINT8 hci_status, BD_ADDR bda, UINT16 hci_handle,
                       tBTM_ESCO_DATA *p_esco_data)
{
    tSCO_CONN *p = btm_cb.sco_cb.sco_db;
    UINT16 xx;
    UINT16 state;
    BOOLEAN is_conn_cback = FALSE;
    tBTM_CHG_ESCO_PARAMS parms;

    btm_cb.sco_cb.sco_disc_reason = hci_status;

    for (xx = 0; xx < BTM_MAX_SCO_LINKS; xx++, p++) {
        state = p->state;
        if ((UINT16)(state + 0xFFFF) <= 2) {
            if (!p->rem_bd_known)
                continue;
            if (bda && memcmp(p->esco.data.bd_addr, bda, BD_ADDR_LEN))
                continue;

            if (hci_status != HCI_SUCCESS) {
                if (state == SCO_ST_CONNECTING) {
                    if (hci_status != HCI_ERR_LMP_ERR_TRANS_COLLISION) {
                        p->state = SCO_ST_UNUSED;
                        (*p->p_disc_cb)(xx);
                    }
                } else {
                    p->state = SCO_ST_LISTENING;
                }
                return;
            }

            if (state == SCO_ST_LISTENING)
                is_conn_cback = TRUE;

            p->state = SCO_ST_CONNECTED;
            p->hci_handle = hci_handle;

            if (!btm_cb.sco_cb.esco_supported) {
                p->esco.data.link_type = BTM_LINK_TYPE_SCO;
                if (is_conn_cback) {
                    parms.packet_types = p->esco.setup.packet_types;
                    /* Keep the other parameters the same for SCO */
                    parms.max_latency = p->esco.setup.max_latency;
                    parms.retrans_effort = p->esco.setup.retrans_effort;

                    BTM_ChangeEScoLinkParms(xx, &parms);
                }
            } else {
                if (p_esco_data)
                    p->esco.data = *p_esco_data;
            }

            (*p->p_conn_cb)(xx);

            return;
        }
    }
}

/* btm_remove_sco_links calls BTM_RemoveSco; -ipa file must not inline the
   body or the caller's bl call site disappears (same pattern as
   BTM_ChangeEScoLinkParms above). */
#pragma auto_inline off  // noinline-ok: -ipa off loses 6 fns, -inline noauto loses btm_sco_chk_pend_unpark (needs inlining)
tBTM_STATUS BTM_RemoveSco(UINT16 sco_inx)
{
    tSCO_CONN *p = &btm_cb.sco_cb.sco_db[sco_inx];
    UINT16 tempstate;

    /* Validity check */
    if (sco_inx >= BTM_MAX_SCO_LINKS || (tempstate = p->state) == SCO_ST_UNUSED)
        return (BTM_UNKNOWN_ADDR);

    /* If no HCI handle, simply drop the connection and return */
    if (p->hci_handle == HCI_INVALID_HANDLE || tempstate == SCO_ST_PEND_UNPARK) {
        p->hci_handle = HCI_INVALID_HANDLE;
        p->state = SCO_ST_UNUSED;
        p->esco.p_esco_cback = NULL;
        return (BTM_SUCCESS);
    }

    p->state = SCO_ST_DISCONNECTING;

    if (!btsnd_hcic_disconnect(p->hci_handle, HCI_ERR_PEER_USER)) {
        p->state = tempstate;
        return (BTM_NO_RESOURCES);
    }

    return (BTM_CMD_STARTED);
}

void btm_remove_sco_links(BD_ADDR bda)
{
    /* Remove every known-address SCO link towards bda */
    tSCO_CONN *p = btm_cb.sco_cb.sco_db;
    UINT16 i;

    i = 0;
    while (i < BTM_MAX_SCO_LINKS) {
        if (p->rem_bd_known != 0 && memcmp(p->esco.data.bd_addr, bda, 6) == 0) {
            BTM_RemoveSco((UINT16)i);
        }
        i++;
        p++;
    }
}

void btm_sco_removed(UINT16 hci_handle, UINT8 reason)
{
    tSCO_CONN *p;
    UINT16 xx;

    btm_cb.sco_cb.sco_disc_reason = reason;

    if (btm_num_sco_links_active() <= 1)
        btm_chg_all_acl_pkt_types(FALSE);

    p = btm_cb.sco_cb.sco_db;

    for (xx = 0; xx < BTM_MAX_SCO_LINKS; xx++, p++) {
        if (p->state != SCO_ST_UNUSED && p->state != SCO_ST_LISTENING &&
            p->hci_handle == hci_handle) {
            p->state = SCO_ST_UNUSED;
            p->hci_handle = HCI_INVALID_HANDLE;
            p->rem_bd_known = FALSE;
            p->esco.p_esco_cback = NULL;
            (*p->p_disc_cb)(xx);
            break;
        }
    }
}

void btm_sco_acl_removed(BD_ADDR bda)
{
    /* Clear any active SCO link towards bda (all links when bda is NULL)
       and notify its disconnect callback */
    tSCO_CONN *p = btm_cb.sco_cb.sco_db;
    UINT32 i;

    i = 0;
    do {
        if (p->state != 0) {
            if (bda == NULL ||
                (memcmp(p->esco.data.bd_addr, bda, 6) == 0 && p->rem_bd_known != 0)) {
                p->state = 0;
                p->esco.p_esco_cback = NULL;
                (*p->p_disc_cb)((UINT16)i);
            }
        }
        i++;
        p++;
    } while (i < BTM_MAX_SCO_LINKS);
}

void btm_route_sco_data(BT_HDR* p_msg)
{
    GKI_freebuf(p_msg);
}
tBTM_STATUS BTM_SetEScoMode(tBTM_SCO_TYPE sco_mode, tBTM_ESCO_PARAMS *p_parms)
{
    tBTM_ESCO_PARAMS *p_def = &btm_cb.sco_cb.def_esco_parms;

    if (btm_cb.sco_cb.esco_supported) {
        if (p_parms)
            *p_def = *p_parms;

        btm_cb.sco_cb.desired_sco_mode = sco_mode;

        if (btm_cb.trace_level >= BT_TRACE_LEVEL_API)
            LogMsg_1(TRACE_CTRL_GENERAL | TRACE_LAYER_BTM | TRACE_ORG_STACK |
                     TRACE_TYPE_API, "BTM_SetEScoMode -> mode %d", sco_mode);
    } else {
        btm_cb.sco_cb.desired_sco_mode = BTM_LINK_TYPE_SCO;
        p_def->packet_types &= BTM_SCO_LINK_ONLY_MASK;
        p_def->retrans_effort = 0;

        if (btm_cb.trace_level >= BT_TRACE_LEVEL_API)
            LogMsg_0(TRACE_CTRL_GENERAL | TRACE_LAYER_BTM | TRACE_ORG_STACK |
                     TRACE_TYPE_API,
                     "BTM_SetEScoMode -> mode SCO (eSCO not supported)");
    }

    if (btm_cb.trace_level >= BT_TRACE_LEVEL_DEBUG)
        LogMsg_6(TRACE_CTRL_GENERAL | TRACE_LAYER_BTM | TRACE_ORG_STACK |
                 TRACE_TYPE_DEBUG,
                 "    txbw 0x%08x, rxbw 0x%08x, max_lat 0x%04x, voice 0x%04x, pkt 0x%04x, rtx effort 0x%02x",
                 p_def->tx_bw, p_def->rx_bw, p_def->max_latency,
                 p_def->voice_contfmt, p_def->packet_types,
                 p_def->retrans_effort);

    return (BTM_SUCCESS);
}

tBTM_STATUS BTM_ReadEScoLinkParms(UINT16 sco_inx, tBTM_ESCO_DATA *p_parms)
{
    tSCO_CONN *p_sco;

    if (btm_cb.trace_level >= BT_TRACE_LEVEL_API)
        LogMsg_1(TRACE_CTRL_GENERAL | TRACE_LAYER_BTM | TRACE_ORG_STACK |
                 TRACE_TYPE_API, "BTM_ReadEScoLinkParms -> sco_inx 0x%04x",
                 sco_inx);

    if (sco_inx < BTM_MAX_SCO_LINKS && btm_cb.sco_cb.sco_db[sco_inx].state >= SCO_ST_CONNECTED) {
        p_sco = &btm_cb.sco_cb.sco_db[sco_inx];
        p_parms->rx_pkt_len = p_sco->esco.data.rx_pkt_len;
        p_parms->tx_pkt_len = p_sco->esco.data.tx_pkt_len;
        memcpy(p_parms->bd_addr, p_sco->esco.data.bd_addr, BD_ADDR_LEN);
        p_parms->link_type = p_sco->esco.data.link_type;
        p_parms->tx_interval = p_sco->esco.data.tx_interval;
        p_parms->retrans_window = p_sco->esco.data.retrans_window;
        p_parms->air_mode = p_sco->esco.data.air_mode;
        return (BTM_SUCCESS);
    }

    memset(p_parms, 0, sizeof(tBTM_ESCO_DATA));
    return (BTM_WRONG_MODE);
}

tBTM_STATUS BTM_ChangeEScoLinkParms(UINT16 sco_inx, tBTM_CHG_ESCO_PARAMS* p_parms)
{
    tSCO_CONN *p_sco;
    UINT16 temp_pkt_types;
    tBTM_ESCO_PARAMS *p_setup;

    if (sco_inx >= BTM_MAX_SCO_LINKS || btm_cb.sco_cb.sco_db[sco_inx].state != SCO_ST_CONNECTED)
        return (BTM_WRONG_MODE);

    p_sco = &btm_cb.sco_cb.sco_db[sco_inx];
    p_setup = &p_sco->esco.setup;

    if (p_sco->esco.data.link_type == BTM_LINK_TYPE_SCO || !btm_cb.sco_cb.esco_supported) {
        temp_pkt_types = p_parms->packet_types &
                         (btm_cb.btm_sco_pkt_types_supported &
                          BTM_SCO_LINK_ONLY_MASK);

        p_setup->packet_types = temp_pkt_types;

        if (btm_cb.trace_level >= BT_TRACE_LEVEL_API) {
            LogMsg_2(TRACE_CTRL_GENERAL | TRACE_LAYER_BTM | TRACE_ORG_STACK |
                     TRACE_TYPE_API,
                     "BTM_ChangeEScoLinkParms -> SCO Link for handle 0x%04x, pkt 0x%04x",
                     p_sco->hci_handle, p_setup->packet_types);
        }

        if (!btsnd_hcic_change_conn_type(
                p_sco->hci_handle, BTM_ESCO_2_SCO(p_setup->packet_types)))
            return (BTM_NO_RESOURCES);
    } else {
        temp_pkt_types = p_parms->packet_types &
                         btm_cb.btm_sco_pkt_types_supported;
        temp_pkt_types &= BTM_SCO_SUPPORTED_PKTS_MASK;

        if (btm_cb.devcb.local_version.hci_version >= HCI_PROTO_VERSION_2_0) {
            temp_pkt_types |=
                (p_parms->packet_types & BTM_SCO_EXCEPTION_PKTS_MASK) |
                (btm_cb.btm_sco_pkt_types_supported &
                 BTM_SCO_EXCEPTION_PKTS_MASK);
        }

        if (btm_cb.trace_level >= BT_TRACE_LEVEL_API) {
            LogMsg_1(TRACE_CTRL_GENERAL | TRACE_LAYER_BTM | TRACE_ORG_STACK |
                     TRACE_TYPE_API,
                     "BTM_ChangeEScoLinkParms -> eSCO Link for handle 0x%04x",
                     p_sco->hci_handle);
        }

        if (btm_cb.trace_level >= BT_TRACE_LEVEL_API) {
            LogMsg_6(TRACE_CTRL_GENERAL | TRACE_LAYER_BTM | TRACE_ORG_STACK |
                     TRACE_TYPE_API,
                     "      txbw 0x%x, rxbw 0x%x, lat 0x%x, voice 0x%x, retrans 0x%02x, pkt 0x%04x",
                     p_setup->tx_bw, p_setup->rx_bw, p_parms->max_latency,
                     p_setup->voice_contfmt, p_parms->retrans_effort,
                     temp_pkt_types);
        }

        if (!btsnd_hcic_setup_esco_conn(p_sco->hci_handle, p_setup->tx_bw,
                                        p_setup->rx_bw, p_parms->max_latency,
                                        p_setup->voice_contfmt,
                                        p_parms->retrans_effort,
                                        temp_pkt_types))
            return (BTM_NO_RESOURCES);
        else
            p_parms->packet_types = temp_pkt_types;
    }

    return (BTM_CMD_STARTED);
}

#pragma auto_inline on

void btm_esco_proc_conn_chg(UINT8 status, UINT16 handle, UINT8 tx_interval,
                            UINT8 retrans_window, UINT16 rx_pkt_len,
                            UINT16 tx_pkt_len)
{
    tSCO_CONN *p = btm_cb.sco_cb.sco_db;
    tBTM_CHG_ESCO_EVT_DATA data;
    UINT16 xx;

    if (btm_cb.trace_level >= BT_TRACE_LEVEL_EVENT) {
        LogMsg_2(TRACE_CTRL_GENERAL | TRACE_LAYER_BTM | TRACE_ORG_STACK |
                 TRACE_TYPE_EVENT,
                 "btm_esco_proc_conn_chg -> handle 0x%04x, status 0x%02x",
                 (UINT32)handle, (UINT32)status);
    }

    for (xx = 0; xx < BTM_MAX_SCO_LINKS; xx++, p++) {
        /* SCO_ST_CONNECTED == 4 */
        if (p->state == 4 && handle == p->hci_handle) {
            /* If upper layer wants notification */
            if (p->esco.p_esco_cback) {
                memcpy(data.bd_addr, p->esco.data.bd_addr, BD_ADDR_LEN);
                data.hci_status = status;
                data.sco_inx = xx;
                data.rx_pkt_len = p->esco.data.rx_pkt_len = rx_pkt_len;
                data.tx_pkt_len = p->esco.data.tx_pkt_len = tx_pkt_len;
                data.tx_interval = p->esco.data.tx_interval = tx_interval;
                data.retrans_window = p->esco.data.retrans_window = retrans_window;
                (*p->esco.p_esco_cback)(BTM_ESCO_CHG_EVT,
                                   (tBTM_ESCO_EVT_DATA *)&data);
            }
            return;
        }
    }
}

BOOLEAN btm_is_sco_active(UINT16 handle)
{
    /* The link is active if any entry is CONNECTED with this HCI handle */
    tSCO_CONN *p = btm_cb.sco_cb.sco_db;
    UINT16 xx;

    for (xx = 0; xx < BTM_MAX_SCO_LINKS; xx++, p++) {
        if (handle == p->hci_handle && p->state == SCO_ST_CONNECTED) {
            return TRUE;
        }
    }
    return FALSE;
}

UINT8 btm_num_sco_links_active(void)
{
    tSCO_CONN *p = btm_cb.sco_cb.sco_db;
    UINT16 xx;
    UINT8 num_active = 0;

    /* Retail counts SCO links in states [SCO_ST_W4_CONN_RSP, SCO_ST_PEND_UNPARK]
       (2..6); MWCC unrolls the pointer loop and lowers each dense switch range
       to cmpwi 7/cmpwi 2 checks, folding the offsets to base displacements. */
    for (xx = 0; xx < BTM_MAX_SCO_LINKS; xx++, p++) {
        switch (p->state) {
        case SCO_ST_W4_CONN_RSP:
        case SCO_ST_CONNECTING:
        case SCO_ST_CONNECTED:
        case SCO_ST_DISCONNECTING:
        case SCO_ST_PEND_UNPARK:
            num_active++;
            break;
        default:
            break;
        }
    }

    return num_active;
}

BOOLEAN btm_is_sco_active_by_bdaddr(BD_ADDR remote_bda)
{
    /* The link is active if any CONNECTED entry has this remote address */
    UINT16 xx;
    tSCO_CONN *p;

    p = btm_cb.sco_cb.sco_db;
    xx = 0;
    while (xx < BTM_MAX_SCO_LINKS) {
        if (memcmp(p->esco.data.bd_addr, remote_bda, 6) == 0) {
            if (p->state == SCO_ST_CONNECTED) {
                return TRUE;
            }
        }
        xx++;
        p++;
    }
    return FALSE;
}
#pragma auto_inline on
