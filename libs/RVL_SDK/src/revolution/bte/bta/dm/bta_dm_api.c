// Decompiled BTA device-manager API layer (bta_dm_api.c).
//
// The message-driven APIs allocate a GKI buffer, stamp the DM/Search event
// code and parameters into it, and hand it to the state machines via
// bta_sys_sendmsg.  BTA_DmIsDeviceUp / BTA_DmAddDevice / BTA_DmRemoveDevice
// execute directly under the GKI scheduler lock.

#include <string.h>

#include <revolution/BTE/gki/common/gki.h>
#include <revolution/BTE/bta/include/bd.h>
#include <revolution/BTE/stack/include/btm_api.h>
#include <revolution/BTE/bta/dm/bta_dm_int.h>

static const tBTA_SYS_REG bta_dm_reg = {
    bta_dm_sm_execute,
    NULL
};

static const tBTA_SYS_REG bta_dm_search_reg = {
    bta_dm_search_sm_execute,
    NULL
};

/*******************************************************************************
**
** Function         BTA_EnableBluetooth
**
** Description      Initializes BTA and prepares BTA and the Bluetooth
**                  protocol stack for use.  Must be called before any other
**                  API function.
**
** Returns          BTA_SUCCESS if successful, BTA_FAILURE if internal failure.
**
*******************************************************************************/
tBTA_STATUS BTA_EnableBluetooth(tBTA_DM_SEC_CBACK *p_cback)
{
    tBTA_DM_API_ENABLE *p_msg;

    memset(&bta_dm_cb, 0, sizeof(bta_dm_cb));

    GKI_sched_lock();
    bta_sys_register(BTA_ID_DM, &bta_dm_reg);
    bta_sys_register(BTA_ID_DM_SEARCH, &bta_dm_search_reg);
    GKI_sched_unlock();

    if ((p_msg = (tBTA_DM_API_ENABLE *)GKI_getbuf(
             sizeof(tBTA_DM_API_ENABLE))) != NULL) {
        p_msg->hdr.event = BTA_DM_API_ENABLE_EVT;
        p_msg->p_sec_cback = p_cback;
        bta_sys_sendmsg(p_msg);
        return BTA_SUCCESS;
    }

    return BTA_FAILURE;
}

/*******************************************************************************
**
** Function         BTA_DisableBluetooth
**
** Description      Disables BTA and the Bluetooth protocol stack.
**
** Returns          void
**
*******************************************************************************/
void BTA_DisableBluetooth(void)
{
    BT_HDR *p_msg;

    if ((p_msg = (BT_HDR *)GKI_getbuf(
             sizeof(BT_HDR))) != NULL) {
        p_msg->event = BTA_DM_API_DISABLE_EVT;
        bta_sys_sendmsg(p_msg);
    }
}

/*******************************************************************************
**
** Function         BTA_DmIsDeviceUp
**
** Description      Tests whether the Bluetooth module is up and ready.
**                  Direct execution function that may lock task scheduling.
**
** Returns          TRUE if the module is ready, FALSE otherwise.
**
*******************************************************************************/
BOOLEAN BTA_DmIsDeviceUp(void)
{
    BOOLEAN ret;

    GKI_sched_lock();
    ret = BTM_IsDeviceUp();
    GKI_sched_unlock();
    return ret;
}

/*******************************************************************************
**
** Function         BTA_DmSetDeviceName
**
** Description      Sets the Bluetooth name of the local device.
**
** Returns          void
**
*******************************************************************************/
void BTA_DmSetDeviceName(char *p_name)
{
    tBTA_DM_API_SET_NAME *p_msg;

    if ((p_msg = (tBTA_DM_API_SET_NAME *)GKI_getbuf(
             sizeof(tBTA_DM_API_SET_NAME))) != NULL) {
        p_msg->hdr.event = BTA_DM_API_SET_NAME_EVT;
        strncpy(p_msg->name, p_name, sizeof(p_msg->name));
        bta_sys_sendmsg(p_msg);
    }
}

/*******************************************************************************
**
** Function         BTA_DmSetVisibility
**
** Description      Sets the Bluetooth connectable and discoverable modes of
**                  the local device.
**
** Returns          void
**
*******************************************************************************/
void BTA_DmSetVisibility(tBTA_DM_DISC disc_mode, tBTA_DM_CONN conn_mode)
{
    tBTA_DM_API_SET_VISIBILITY *p_msg;

    if ((p_msg = (tBTA_DM_API_SET_VISIBILITY *)GKI_getbuf(
             sizeof(tBTA_DM_MSG))) != NULL) {
        p_msg->hdr.event = BTA_DM_API_SET_VISIBILITY_EVT;
        p_msg->disc_mode = (UINT8)disc_mode;
        p_msg->conn_mode = (UINT8)conn_mode;
        bta_sys_sendmsg(p_msg);
    }
}

/*******************************************************************************
**
** Function         BTA_DmSearch
**
** Description      Searches for peer Bluetooth devices: performs an inquiry,
**                  gets the remote name of each device found, and optionally
**                  does service discovery for the specified services.
**
** Returns          void
**
*******************************************************************************/
void BTA_DmSearch(tBTA_DM_INQ *p_dm_inq, tBTA_SERVICE_MASK services,
                  tBTA_DM_SEARCH_CBACK *p_cback)
{
    tBTA_DM_API_SEARCH *p_msg;

    if ((p_msg = (tBTA_DM_API_SEARCH *)GKI_getbuf(
             sizeof(tBTA_DM_API_SEARCH))) != NULL) {
        p_msg->hdr.event = BTA_DM_API_SEARCH_EVT;
        memcpy(&p_msg->inq_params, p_dm_inq, sizeof(tBTA_DM_INQ));
        p_msg->services = services;
        p_msg->p_cback = p_cback;
        bta_sys_sendmsg(p_msg);
    }
}

/*******************************************************************************
**
** Function         BTA_DmSearchCancel
**
** Description      Cancels a search initiated by BTA_DmSearch().
**
** Returns          void
**
*******************************************************************************/
void BTA_DmSearchCancel(void)
{
    BT_HDR *p_msg;

    if ((p_msg = (BT_HDR *)GKI_getbuf(
             sizeof(BT_HDR))) != NULL) {
        p_msg->event = BTA_DM_API_SEARCH_CANCEL_EVT;
        bta_sys_sendmsg(p_msg);
    }
}

/*******************************************************************************
**
** Function         BTA_DmPinReply
**
** Description      Provides a PIN when one is requested by DM during a
**                  bonding procedure.
**
** Returns          void
**
*******************************************************************************/
void BTA_DmPinReply(BD_ADDR bd_addr, UINT8 accept,
                    UINT8 pin_len, UINT8 *p_pin)
{
    tBTA_DM_API_PIN_REPLY *p_msg;

    if ((p_msg = (tBTA_DM_API_PIN_REPLY *)GKI_getbuf(
             sizeof(tBTA_DM_API_PIN_REPLY))) != NULL) {
        p_msg->hdr.event = BTA_DM_API_PIN_REPLY_EVT;
        bdcpy(p_msg->bd_addr, bd_addr);
        p_msg->accept = accept;
        if (accept) {
            p_msg->pin_len = pin_len;
            memcpy(p_msg->p_pin, p_pin, pin_len);
        }
        bta_sys_sendmsg(p_msg);
    }
}

/*******************************************************************************
**
** Function         BTA_DmAddDevice
**
** Description      Adds a device to the security database list of peer
**                  devices.  Direct execution function that may lock task
**                  scheduling.
**
** Returns          BTA_SUCCESS if successful, BTA_FAILURE if operation failed.
**
*******************************************************************************/
tBTA_STATUS BTA_DmAddDevice(BD_ADDR bd_addr, LINK_KEY link_key,
                            UINT32 trusted_mask, UINT8 is_trusted)
{
    UINT32 trusted_mask_array[2];
    UINT32 srv_id;
    UINT8 i = 0;
    BOOLEAN status;

    memset(trusted_mask_array, 0, sizeof(trusted_mask_array));

    /* Convert the BTA service-id bitmask into the BTM security trusted-mask
       array.  Each BTM service id maps to word (id >> 5) and bit (id & 0x1f);
       the bit is expressed the way the retail source did: id - (id & 0x1FE0),
       which MWCC lowers to rlwinm + subf (equivalent to id & 0x1f). */
    if (is_trusted) {
        for (; trusted_mask && (i < BTA_MAX_SERVICE_ID); i++) {
            if (trusted_mask & (1 << i)) {
                trusted_mask &= ~(1 << i);
                srv_id = bta_service_id_to_btm_srv_id_lkup_tbl[i];
                trusted_mask_array[(srv_id >> 5) & 0xFF] |=
                    (1 << (srv_id - (srv_id & 0x1FE0)));
            }
        }
    }

    GKI_sched_lock();
    status = BTM_SecAddDevice(bd_addr, NULL, NULL, NULL, trusted_mask_array,
                              link_key);
    GKI_sched_unlock();

    return !status;
}

/*******************************************************************************
**
** Function         BTA_DmRemoveDevice
**
** Description      Removes a device from the security database.  Direct
**                  execution function that may lock task scheduling.
**
** Returns          BTA_SUCCESS if successful, BTA_FAILURE if operation failed.
**
*******************************************************************************/
tBTA_STATUS BTA_DmRemoveDevice(BD_ADDR bd_addr)
{
    BOOLEAN status;

    GKI_sched_lock();
    status = BTM_SecDeleteDevice(bd_addr);
    GKI_sched_unlock();

    return !status;
}

/*******************************************************************************
**
** Function         BTA_DmSendHciReset
**
** Description      Sends an HCI_RESET command to the Bluetooth controller.
**
** Returns          void
**
*******************************************************************************/
void BTA_DmSendHciReset(void)
{
    BT_HDR *p_msg;

    if ((p_msg = (BT_HDR *)GKI_getbuf(
             sizeof(BT_HDR))) != NULL) {
        p_msg->event = BTA_DM_API_RESET_HCI_EVT;
        bta_sys_sendmsg(p_msg);
    }
}
