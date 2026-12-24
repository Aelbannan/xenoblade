/*
 * BTA HID Host API functions.
 *
 * These functions allocate a GKI message buffer, populate it with the
 * appropriate event code and parameters, and send it via bta_sys_sendmsg
 * to the BTA HH task for processing.
 */

#include "revolution/BTE/bta/hh/bta_hh_int.h"
#include "revolution/BTE/gki/common/gki.h"
#include "revolution/BTE/bta/include/bd.h"
#include "revolution/BTE/include/bt_trace.h"
#include <string.h>

/* Registration descriptor */
static const tBTA_SYS_REG bta_hh_reg = {
    bta_hh_hdl_event,
    BTA_HhDisable
};

/*******************************************************************************
**
** Function         BTA_HhEnable
**
** Description      Enable HID host and register HID-Host with lower layers.
**
** Parameters       sec_mask  - security mask
**                  p_cback   - HH callback function
**
** Returns          void
**
*******************************************************************************/
void BTA_HhEnable(tBTA_SEC sec_mask, tBTA_HH_CBACK *p_cback)
{
    tBTA_HH_API_ENABLE *p_buf;

    GKI_sched_lock();

    bta_sys_register(BTA_ID_HH, &bta_hh_reg);

    GKI_sched_unlock();

    p_buf = (tBTA_HH_API_ENABLE *)GKI_getbuf(sizeof(tBTA_HH_API_ENABLE));
    if (p_buf != NULL) {
        memset(p_buf, 0, sizeof(tBTA_HH_API_ENABLE));

        p_buf->hdr.event = BTA_HH_API_ENABLE_EVT;
        p_buf->p_cback = p_cback;
        p_buf->sec_mask = sec_mask;

        bta_sys_sendmsg(p_buf);
    }
}

/*******************************************************************************
**
** Function         BTA_HhDisable
**
** Description      Deregister HID host (called when the host is about to
**                  power down).
**
** Returns          void
**
*******************************************************************************/
void BTA_HhDisable(void)
{
    BT_HDR *p_buf;

    p_buf = (BT_HDR *)GKI_getbuf(sizeof(BT_HDR));
    if (p_buf != NULL) {
        p_buf->event = BTA_HH_API_DISABLE_EVT;
        bta_sys_sendmsg(p_buf);
    }
}

/*******************************************************************************
**
** Function         BTA_HhClose
**
** Description      Disconnect the device.
**
** Parameters       dev_handle - device handle
**
** Returns          void
**
*******************************************************************************/
void BTA_HhClose(UINT8 dev_handle)
{
    BT_HDR *p_buf;

    p_buf = (BT_HDR *)GKI_getbuf(sizeof(BT_HDR));
    if (p_buf != NULL) {
        memset(p_buf, 0, sizeof(BT_HDR));

        p_buf->event = BTA_HH_API_CLOSE_EVT;
        p_buf->layer_specific = dev_handle;

        bta_sys_sendmsg(p_buf);
    }
}

/*******************************************************************************
**
** Function         BTA_HhOpen
**
** Description      Open a connection to a HID device.
**
** Parameters       dev_bda  - BD address of the device
**                  mode     - protocol mode (report or boot)
**                  sec_mask - security mask
**
** Returns          void
**
*******************************************************************************/
void BTA_HhOpen(BD_ADDR dev_bda, tBTA_HH_PROTO_MODE mode, tBTA_SEC sec_mask)
{
    tBTA_HH_API_CONN *p_buf;

    p_buf = (tBTA_HH_API_CONN *)GKI_getbuf(sizeof(tBTA_HH_API_CONN));
    if (p_buf != NULL) {
        memset(p_buf, 0, sizeof(tBTA_HH_API_CONN));

        p_buf->hdr.event = BTA_HH_API_OPEN_EVT;
        p_buf->hdr.layer_specific = BTA_HH_INVALID_HANDLE;
        p_buf->sec_mask = sec_mask;
        p_buf->mode = mode;
        bdcpy(p_buf->bd_addr, dev_bda);

        bta_sys_sendmsg(p_buf);
    } else {
        if (appl_trace_level >= BT_TRACE_LEVEL_ERROR) {
            LogMsg_0(TRACE_CTRL_GENERAL | TRACE_LAYER_NONE | TRACE_ORG_APPL | TRACE_TYPE_ERROR,
                     "No resource to send HID host Connect request.");
        }
    }
}

/*******************************************************************************
**
** Function         BTA_HhSendData
**
** Description      Send a data report to a HID device.
**
** Parameters       dev_handle - device handle
**                  p_buf      - pointer to data buffer (BT_HDR)
**
** Returns          void
**
*******************************************************************************/
void BTA_HhSendData(UINT8 dev_handle, BT_HDR *p_buf)
{
    tBTA_HH_CMD_DATA *p_msg;

    p_msg = (tBTA_HH_CMD_DATA *)GKI_getbuf(sizeof(tBTA_HH_CMD_DATA));
    if (p_msg != NULL) {
        memset(p_msg, 0, sizeof(tBTA_HH_CMD_DATA));

        p_msg->hdr.event = BTA_HH_API_WRITE_DEV_EVT;
        p_msg->hdr.layer_specific = dev_handle;
        p_msg->t_type = HID_TRANS_DATA;
        p_msg->data = 0;
        p_msg->param = HID_PAR_REP_TYPE_OUTPUT;
        p_msg->p_data = p_buf;
        p_msg->rpt_id = 0;

        bta_sys_sendmsg(p_msg);
    }
}

/*******************************************************************************
**
** Function         BTA_HhAddDev
**
** Description      Add a virtually cabled device into the HID host device list.
**
** Parameters       bda       - BD address
**                  attr_mask - attribute mask
**                  sub_class - device subclass
**                  app_id    - application ID
**                  dscp_info - device descriptor info
**
** Returns          void
**
*******************************************************************************/
void BTA_HhAddDev(BD_ADDR bda, tBTA_HH_ATTR_MASK attr_mask, UINT8 sub_class,
                  UINT8 app_id, tBTA_HH_DEV_DESCR dscp_info)
{
    tBTA_HH_MAINT_DEV *p_msg;

    p_msg = (tBTA_HH_MAINT_DEV *)GKI_getbuf(sizeof(tBTA_HH_MAINT_DEV));
    if (p_msg != NULL) {
        memset(p_msg, 0, sizeof(tBTA_HH_MAINT_DEV));

        p_msg->hdr.event = BTA_HH_API_MAINT_DEV_EVT;
        p_msg->sub_event = BTA_HH_ADD_DEV_EVT;
        p_msg->hdr.layer_specific = BTA_HH_INVALID_HANDLE;
        p_msg->attr_mask = attr_mask;
        p_msg->sub_class = sub_class;
        p_msg->app_id = app_id;
        memcpy(&p_msg->dscp_info, &dscp_info, sizeof(tBTA_HH_DEV_DESCR));
        bdcpy(p_msg->bda, bda);

        bta_sys_sendmsg(p_msg);
    }
}

/*******************************************************************************
**
** Function         BTA_HhRemoveDev
**
** Description      Remove a device from the HID host devices list.
**
** Parameters       dev_handle - device handle
**
** Returns          void
**
*******************************************************************************/
void BTA_HhRemoveDev(UINT8 dev_handle)
{
    tBTA_HH_MAINT_DEV *p_msg;

    p_msg = (tBTA_HH_MAINT_DEV *)GKI_getbuf(sizeof(tBTA_HH_MAINT_DEV));
    if (p_msg != NULL) {
        memset(p_msg, 0, sizeof(tBTA_HH_MAINT_DEV));

        p_msg->hdr.event = BTA_HH_API_MAINT_DEV_EVT;
        p_msg->sub_event = BTA_HH_RMV_DEV_EVT;
        p_msg->hdr.layer_specific = dev_handle;

        bta_sys_sendmsg(p_msg);
    }
}

/*******************************************************************************
**
** Function         BTA_HhGetAclQueueInfo
**
** Description      Get ACL queue information.
**
** Returns          void
**
*******************************************************************************/
void BTA_HhGetAclQueueInfo(void)
{
    BT_HDR *p_buf;

    p_buf = (BT_HDR *)GKI_getbuf(sizeof(BT_HDR));
    if (p_buf != NULL) {
        memset(p_buf, 0, sizeof(BT_HDR));

        p_buf->event = BTA_HH_API_GET_ACL_Q_EVT;

        bta_sys_sendmsg(p_buf);
    }
}
