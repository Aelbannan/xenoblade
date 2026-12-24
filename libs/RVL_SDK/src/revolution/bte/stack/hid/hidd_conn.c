#include "revolution/BTE/stack/hid/hidd_int.h"

/*******************************************************************************
**
** Function         hidd_conn_initiate
**
** Description      This function is called to initiate a HID connection.
**
** Returns          tHID_STATUS
**
*******************************************************************************/
UINT8 hidd_conn_initiate(void)
{
    tHID_CONN *p_conn = &hd_cb.conn;

    HIDD_TRACE_EVENT0("HID - Originate started");

    p_conn->ctrl_cid = 0;
    p_conn->intr_cid = 0;
    p_conn->conn_flags = HID_CONN_FLAGS_IS_ORIG;

    if ((p_conn->ctrl_cid = L2CA_ConnectReq(HID_PSM_CONTROL, hd_cb.host_addr)) == 0)
    {
        HIDD_TRACE_WARNING0("HID - Originate failed");
        return HID_ERR_L2CAP_FAILED;
    }

    p_conn->conn_state = HID_CONN_STATE_CONNECTING_CTRL;
    return HID_SUCCESS;
}
