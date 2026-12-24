/* sdp_main.c - SDP connections (BTE stack)
 */

#include <types.h>
#include <string.h>

#include "revolution/BTE/stack/include/btm_api.h"
#include "revolution/BTE/stack/sdp/sdp_int.h"

tSDP_CB sdp_cb;

void sdp_connect_ind(BD_ADDR bd_addr, UINT16 l2cap_cid, UINT16 psm,
                     UINT8 l2cap_status);
void sdp_connect_cfm(UINT16 l2cap_cid, UINT16 result);
void sdp_config_ind(UINT16 l2cap_cid, tL2CAP_CFG_INFO *p_cfg);
void sdp_config_cfm(UINT16 l2cap_cid, tL2CAP_CFG_INFO *p_cfg);
void sdp_disconnect_ind(UINT16 cid, BOOLEAN is_connected);
void sdp_disconnect_cfm(UINT16 cid);
void sdp_data_ind(UINT16 cid, BT_HDR *p_msg);

/*******************************************************************************
**
** Function         sdp_init
**
** Description      This function initializes the SDP service: it zeroes the
**                  control block, registers the service with the security
**                  manager (server and client) and registers the SDP
**                  callbacks with L2CAP.
**
*******************************************************************************/
void sdp_init(void)
{
    /* Zero out the control block and set the default settings */
    memset(&sdp_cb, 0, sizeof(sdp_cb));

    sdp_cb.l2cap_my_cfg.mtu_present = TRUE;
    sdp_cb.l2cap_my_cfg.mtu = SDP_MTU_SIZE;
    sdp_cb.l2cap_my_cfg.flush_to_present = TRUE;
    sdp_cb.l2cap_my_cfg.flush_to = SDP_FLUSH_TO;
    sdp_cb.max_attr_list_size = 0xF0;
    sdp_cb.max_recs_per_search = SDP_MAX_DISC_SERVER_RECS;

    /* Register the server side with the security manager */
    if (BTM_SetSecurityLevel(FALSE, SDP_SERVICE_NAME, 0, SDP_SECURITY_LEVEL, SDP_PSM, 0, 0)
        == FALSE) {
        SDP_TRACE_ERROR0("Security Registration Server failed");
        return;
    }

    /* Register the client side with the security manager */
    if (BTM_SetSecurityLevel(TRUE, SDP_SERVICE_NAME, 0, SDP_SECURITY_LEVEL, SDP_PSM, 0, 0)
        == FALSE) {
        SDP_TRACE_ERROR0("Security Registration for Client failed");
        return;
    }

    /* Register with L2CAP */
    sdp_cb.trace_level = 0;
    sdp_cb.reg_info.pL2CA_ConnectInd_Cb = sdp_connect_ind;
    sdp_cb.reg_info.pL2CA_ConnectCfm_Cb = sdp_connect_cfm;
    sdp_cb.reg_info.pL2CA_ConnectPnd_Cb = NULL;
    sdp_cb.reg_info.pL2CA_ConfigInd_Cb = sdp_config_ind;
    sdp_cb.reg_info.pL2CA_ConfigCfm_Cb = sdp_config_cfm;
    sdp_cb.reg_info.pL2CA_DisconnectInd_Cb = sdp_disconnect_ind;
    sdp_cb.reg_info.pL2CA_DisconnectCfm_Cb =
        (tL2CA_DISCONNECT_CFM_CB *)sdp_disconnect_cfm;
    sdp_cb.reg_info.pL2CA_QoSViolationInd_Cb = NULL;
    sdp_cb.reg_info.pL2CA_DataInd_Cb = sdp_data_ind;
    sdp_cb.reg_info.pL2CA_CongestionStatus_Cb = NULL;

    if (L2CA_Register(SDP_PSM, &sdp_cb.reg_info) == FALSE)
        SDP_TRACE_ERROR0("SDP Registration failed");
}

/*******************************************************************************
**
** Function         sdp_connect_ind
**
** Description      This function handles an L2CAP connect indication event.
**
*******************************************************************************/
void sdp_connect_ind(BD_ADDR bd_addr, UINT16 l2cap_cid, UINT16 psm,
                     UINT8 l2cap_status)
{
    tCONN_CB *p_ccb;

    /* Allocate a new CCB. Return if no memory. */
    if ((p_ccb = sdpu_allocate_ccb()) == NULL)
        return;

    /* We accept the connection. */
    p_ccb->con_state = SDP_STATE_CFG_SETUP;
    memcpy(p_ccb->device_address, bd_addr, BD_ADDR_LEN);
    p_ccb->connection_id = l2cap_cid;

    /* Send response to the L2CAP layer. */
    L2CA_ConnectRsp(bd_addr, l2cap_status, l2cap_cid, 0, 0);

    /* Send a configuration request. */
    L2CA_ConfigReq(l2cap_cid, &sdp_cb.l2cap_my_cfg);

    SDP_TRACE_EVENT1("SDP - Rcvd L2CAP conn ind, sent config req, CID 0x%x",
                     p_ccb->connection_id);
}

/*******************************************************************************
**
** Function         sdp_connect_cfm
**
** Description      This function handles a connect confirm from the L2CAP
**                  layer.  If the connection succeeded and the ccb is still
**                  in the setup state, a configuration request is sent.
**                  Otherwise the failed connection attempt is reported to
**                  the discovery callback and the ccb is released.
**
*******************************************************************************/
void sdp_connect_cfm(UINT16 l2cap_cid, UINT16 result)
{
    tCONN_CB *p_ccb;

    /* Find the CCB */
    if ((p_ccb = sdpu_find_ccb_by_cid(l2cap_cid)) == NULL) {
        SDP_TRACE_WARNING1("SDP - Rcvd conn cnf for unknown CID 0x%x",
                           l2cap_cid);
        return;
    }

    /* If the connection succeeded, send a configuration request */
    if ((result == 0) && (p_ccb->con_state == SDP_STATE_CONN_SETUP)) {
        p_ccb->con_state = SDP_STATE_CFG_SETUP;

        L2CA_ConfigReq(l2cap_cid, &sdp_cb.l2cap_my_cfg);

        SDP_TRACE_EVENT1("SDP - got conn cnf, sent cfg req, CID: 0x%x",
                         p_ccb->connection_id);
    } else {
        SDP_TRACE_WARNING2("SDP - Rcvd conn cnf with error: 0x%x  CID 0x%x",
                           result, p_ccb->connection_id);

        if (p_ccb->p_cb) {
            if ((result == 0x0E) || (result == 0x05) || (result == 0x18) ||
                (result == 0x29) || (result == 0x06))
                (*p_ccb->p_cb)(SDP_SECURITY_ERR);
            else if (result == 0x0F)
                (*p_ccb->p_cb)(SDP_CONN_REJECTED);
            else
                (*p_ccb->p_cb)(SDP_CONN_FAILED);
        }

        sdpu_release_ccb(p_ccb);
    }
}

/*******************************************************************************
**
** Function         sdp_config_ind
**
** Description      This function handles a config indication from the
**                  L2CAP layer.  The remote MTU is validated against the
**                  SDP limit, the peer configuration is acknowledged, and
**                  the connection is promoted to CONNECTED once both sides
**                  have finished negotiating.
**
*******************************************************************************/
void sdp_config_ind(UINT16 l2cap_cid, tL2CAP_CFG_INFO *p_cfg)
{
    tCONN_CB *p_ccb;

    /* Find the CCB */
    if ((p_ccb = sdpu_find_ccb_by_cid(l2cap_cid)) == NULL) {
        SDP_TRACE_WARNING1("SDP - Rcvd L2CAP cfg ind, unknown CID: 0x%x",
                           l2cap_cid);
        return;
    }

    /* If the MTU is not present, or is too large, cap it */
    if (!p_cfg->mtu_present)
        p_ccb->rem_mtu_size = SDP_MTU_SIZE;
    else if (p_cfg->mtu > SDP_MTU_SIZE)
        p_ccb->rem_mtu_size = SDP_MTU_SIZE;
    else
        p_ccb->rem_mtu_size = p_cfg->mtu;

    /* Send a config response with the parameters cleared */
    p_cfg->flush_to_present = FALSE;
    p_cfg->mtu_present = FALSE;
    p_cfg->result = 0;

    L2CA_ConfigRsp(l2cap_cid, p_cfg);

    SDP_TRACE_EVENT1("SDP - Rcvd cfg ind, sent cfg cfm, CID: 0x%x", l2cap_cid);

    /* If both sides have finished config, the connection is established */
    if ((p_ccb->con_flags |= SDP_FLAGS_HIS_CFG_DONE) & SDP_FLAGS_MY_CFG_DONE) {
        p_ccb->con_state = SDP_STATE_CONNECTED;

        if (p_ccb->con_flags & SDP_FLAGS_IS_ORIG)
            sdp_disc_connected(p_ccb);
        else
            btu_start_timer(&p_ccb->timer_entry, BTU_TTYPE_SDP, SDP_INACT_TIMEOUT);
    }
}

/*******************************************************************************
**
** Function         sdp_config_cfm
**
** Description      This function handles a config confirm from the L2CAP
**                  layer.  If the configuration failed, the connection is
**                  dropped (or the pending connection attempt aborted).
**                  Otherwise the connection is promoted to CONNECTED once
**                  both sides have finished negotiating.
**
*******************************************************************************/
void sdp_config_cfm(UINT16 l2cap_cid, tL2CAP_CFG_INFO *p_cfg)
{
    tCONN_CB *p_ccb;

    SDP_TRACE_EVENT2("SDP - Rcvd cfg cfm, CID: 0x%x  Result: %d", l2cap_cid,
                     p_cfg->result);

    /* Find the CCB */
    if ((p_ccb = sdpu_find_ccb_by_cid(l2cap_cid)) == NULL) {
        SDP_TRACE_WARNING1("SDP - Rcvd L2CAP cfg ind, unknown CID: 0x%x",
                           l2cap_cid);
        return;
    }

    /* If the configuration succeeded and both sides are done, connect */
    if (p_cfg->result == 0) {
        if ((p_ccb->con_flags |= SDP_FLAGS_MY_CFG_DONE) & SDP_FLAGS_HIS_CFG_DONE) {
            p_ccb->con_state = SDP_STATE_CONNECTED;

            if (p_ccb->con_flags & SDP_FLAGS_IS_ORIG)
                sdp_disc_connected(p_ccb);
            else
                btu_start_timer(&p_ccb->timer_entry, BTU_TTYPE_SDP, SDP_INACT_TIMEOUT);
        }
    } else {
        /* Configuration failed - drop the connection */
        SDP_TRACE_EVENT1("SDP - disconnect  CID: 0x%x", p_ccb->connection_id);

        if (p_ccb->con_state != SDP_STATE_CONN_SETUP) {
            L2CA_DisconnectReq(p_ccb->connection_id);
            p_ccb->disconnect_reason = SDP_CFG_FAILED;
        } else {
            if (p_ccb->p_cb)
                (*p_ccb->p_cb)(SDP_CFG_FAILED);

            sdpu_release_ccb(p_ccb);
        }
    }
}

/*******************************************************************************
**
** Function         sdp_disconnect_ind
**
** Description      This function handles a disconnect indication from the
**                  L2CAP layer.
**
*******************************************************************************/
void sdp_disconnect_ind(UINT16 cid, BOOLEAN is_connected)
{
    tCONN_CB *p_ccb;

    /* Find the CCB */
    if ((p_ccb = sdpu_find_ccb_by_cid(cid)) == NULL) {
        SDP_TRACE_WARNING1("SDP - Rcvd L2CAP disc, unknown CID: 0x%x", cid);
        return;
    }

    if (is_connected)
        L2CA_DisconnectRsp(cid);

    SDP_TRACE_EVENT1("SDP - Rcvd L2CAP disc, CID: 0x%x", cid);

    if (p_ccb->p_cb)
        (*p_ccb->p_cb)(p_ccb->con_state == SDP_STATE_CONNECTED ? SDP_SUCCESS
                                                                : SDP_CONN_FAILED);

    sdpu_release_ccb(p_ccb);
}

/*******************************************************************************
**
** Function         sdp_data_ind
**
** Description      This function handles a data indication from the L2CAP
**                  layer. This could be a server side request or a client
**                  side response.  If it's a client response, it could be
**                  a response to a search or to a service attribute request.
**
*******************************************************************************/
void sdp_data_ind(UINT16 cid, BT_HDR *p_msg)
{
    tCONN_CB *p_ccb;

    /* Find the CCB */
    if ((p_ccb = sdpu_find_ccb_by_cid(cid)) != NULL) {
        if (p_ccb->con_state == SDP_STATE_CONNECTED) {
            if (p_ccb->con_flags & SDP_FLAGS_IS_ORIG)
                sdp_disc_server_rsp(p_ccb, p_msg);
            else
                sdp_server_handle_client_req(p_ccb, p_msg);
        } else {
            SDP_TRACE_WARNING2("SDP - Ignored L2CAP data while in state: %d, CID: 0x%x",
                               p_ccb->con_state, cid);
        }
    } else {
        SDP_TRACE_WARNING1("SDP - Rcvd L2CAP data, unknown CID: 0x%x", cid);
    }

    GKI_freebuf(p_msg);
}

/*******************************************************************************
**
** Function         sdp_conn_originate
**
** Description      This function is called by the SDP client to originate a
**                  connection to a peer device.  A CCB is allocated, the
**                  connection request is sent to L2CAP, and the CCB is
**                  returned to the caller once the request is accepted.
**
*******************************************************************************/
tCONN_CB *sdp_conn_originate(BD_ADDR bd_addr)
{
    tCONN_CB *p_ccb;
    UINT16 cid;

    /* Allocate a new CCB. Return if no memory. */
    if ((p_ccb = sdpu_allocate_ccb()) == NULL) {
        SDP_TRACE_WARNING0("SDP - no spare CCB for orig");
        return NULL;
    }

    SDP_TRACE_EVENT0("SDP - Originate started");

    /* We are the originator of this connection */
    p_ccb->con_flags |= SDP_FLAGS_IS_ORIG;
    memcpy(p_ccb->device_address, bd_addr, BD_ADDR_LEN);
    p_ccb->con_state = SDP_STATE_CONN_SETUP;

    /* Send the connect request to L2CAP */
    if ((cid = L2CA_ConnectReq(SDP_PSM, bd_addr)) != 0) {
        p_ccb->connection_id = cid;
        return p_ccb;
    }

    SDP_TRACE_WARNING0("SDP - Originate failed");

    sdpu_release_ccb(p_ccb);
    return NULL;
}

/*******************************************************************************
**
** Function         sdp_disconnect
**
** Description      This function handles a disconnect indication from the
**                  L2CAP layer.  If the disconnect is for an active
**                  connection, then the callback is invoked.  If the
**                  disconnect is for a connection that is still in the
**                  process of being established, then the connection
**                  attempt is aborted.
**
*******************************************************************************/
void sdp_disconnect(tCONN_CB *p_ccb, UINT16 reason)
{
    SDP_TRACE_EVENT1("SDP - disconnect  CID: 0x%x", p_ccb->connection_id);

    /* Check ccb state */
    if (p_ccb->con_state != SDP_STATE_CONN_SETUP) {
        /* Send disconnect request to L2CAP */
        L2CA_DisconnectReq(p_ccb->connection_id);

        /* Save the reason */
        p_ccb->disconnect_reason = reason;
    } else {
        /* Connection attempt is being aborted */
        if (p_ccb->p_cb)
            (*p_ccb->p_cb)(reason);

        sdpu_release_ccb(p_ccb);
    }
}

/*******************************************************************************
**
** Function         sdp_disconnect_cfm
**
** Description      This function handles a disconnect confirm from the
**                  L2CAP layer.
**
*******************************************************************************/
void sdp_disconnect_cfm(UINT16 cid)
{
    tCONN_CB *p_ccb = sdpu_find_ccb_by_cid(cid);

    if (p_ccb == NULL) {
        SDP_TRACE_WARNING1("SDP - Rcvd L2CAP disc cfm, unknown CID: 0x%x",
                           cid);
    } else {
        SDP_TRACE_EVENT1("SDP - Rcvd L2CAP disc cfm, CID: 0x%x", cid);

        if (p_ccb->p_cb)
            (*p_ccb->p_cb)(p_ccb->disconnect_reason);

        sdpu_release_ccb(p_ccb);
    }
}

/*******************************************************************************
**
** Function         sdp_conn_timeout
**
** Description      This function handles a timeout.  Currently, this is
**                  only used during the connection setup state.
**
*******************************************************************************/
void sdp_conn_timeout(tCONN_CB *p_ccb)
{
    SDP_TRACE_EVENT2("SDP - CCB timeout in state: %d  CID: 0x%x",
                     p_ccb->con_state, p_ccb->connection_id);

    L2CA_DisconnectReq(p_ccb->connection_id);

    if (p_ccb->p_cb)
        (*p_ccb->p_cb)(SDP_CONN_FAILED);

    sdpu_release_ccb(p_ccb);
}
