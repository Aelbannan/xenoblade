// HID host API: device table, SDP lookup and the calls of the upper layer.

/* First service id of the security registration */
#define HID_SERVICE_ID      0x20

#include <harness_catalog.h>
#include <revolution/bte/gki/common/gki.h>
#include <revolution/bte/stack/include/btu.h>
#include <revolution/bte/stack/include/sdp_api.h>
#include <revolution/bte/stack/include/btm_api.h>
#include <revolution/bte/stack/hid/hidh_int.h>
#include <revolution/bte/include/bt_trace.h>

// Retail .bss is 0x404 (hh_cb only): raw MATCH with no pad bytes.
// (Old rule padded to 0x408 via 4 trailing pad uchars + drop_nobits_range;
// deleted 2026-09-09.)
tHID_HOST_CTB hh_cb;

void hidh_search_callback(u16 result, void *p_data);

tHID_STATUS HID_HostGetSDPRecord (BD_ADDR addr, tSDP_DISCOVERY_DB *p_db,
                                  UINT32 len, tHID_HOST_SDP_CALLBACK *p_cback)
{
    tSDP_UUID uuid;

    if (hh_cb.sdp_busy) {
        return (HID_ERR_SDP_BUSY);
    }

    hh_cb.p_sdp_db = p_db;

    uuid.len = LEN_UUID_16;
    uuid.uu.uuid16 = UUID_SERVCLASS_HUMAN_INTERFACE;

    SDP_InitDiscoveryDb(p_db, len, 1, &uuid, 0, NULL);

    if (SDP_ServiceSearchRequest(addr, p_db,
                                 (tSDP_DISC_CMPL_CB *)hidh_search_callback)) {
        hh_cb.sdp_cback = p_cback;
        hh_cb.sdp_busy = TRUE;
        return (HID_SUCCESS);
    } else {
        return (HID_ERR_NO_RESOURCES);
    }
}

/* SDP service-search completion callback (registered via
   SDP_ServiceSearchRequest). Scans the discovery database for the HID
   service record and copies the device attributes into hh_cb.sdp_rec before
   notifying the upper layer through the callback stored in hh_cb.sdp_cback. */
void hidh_search_callback(u16 result, void *p_data)
{
    tSDP_DISC_REC *p_rec;
    tSDP_DISC_ATTR *p_attr;
    tHID_DEV_SDP_INFO *p_sdp_info;
    tSDP_DISCOVERY_DB *p_db;
    u16 attr_mask = 0;
    u16 len;
    tBT_UUID uuid;

    p_sdp_info = &hh_cb.sdp_rec;
    uuid.len = LEN_UUID_16;
    p_db = hh_cb.p_sdp_db;
    uuid.uu.uuid16 = UUID_SERVCLASS_HUMAN_INTERFACE;

    hh_cb.sdp_busy = 0;
    if (result != 0) {
        hh_cb.sdp_cback(result, 0, NULL);
        return;
    }

    p_rec = SDP_FindServiceUUIDInDb(p_db, &uuid, NULL);
    if (p_rec == NULL) {
        hh_cb.sdp_cback(HID_SDP_NO_SERV_UUID, 0, NULL);
        return;
    }

    memset(p_sdp_info, 0, sizeof(tHID_DEV_SDP_INFO));

    /* HID virtual cable: the attribute value is a data element sequence
       whose second element is the cable descriptor text string. */
    p_attr = SDP_FindAttributeInRec(p_rec, ATTR_ID_HID_DESCRIPTOR_LIST);
    if (p_attr == NULL ||
        SDP_DISC_ATTR_TYPE(p_attr->attr_len_type) != DATA_ELE_SEQ_DESC_TYPE ||
        (p_attr = p_attr->attr_value.v.p_sub_attr) == NULL ||
        SDP_DISC_ATTR_TYPE(p_attr->attr_len_type) != DATA_ELE_SEQ_DESC_TYPE ||
        (p_attr = p_attr->attr_value.v.p_sub_attr) == NULL ||
        (p_attr = p_attr->p_next_attr) == NULL ||
        SDP_DISC_ATTR_TYPE(p_attr->attr_len_type) != TEXT_STR_DESC_TYPE) {
        hh_cb.sdp_cback(HID_SDP_MANDATORY_MISSING, 0, NULL);
        return;
    }
    p_sdp_info->dscp_info.dl_len = SDP_DISC_ATTR_LEN(p_attr->attr_len_type);
    if (p_sdp_info->dscp_info.dl_len != 0) {
        p_sdp_info->dscp_info.dsc_list = p_attr->attr_value.v.array;
    }

    /* Supported feature flags (HID attribute presence). */
    p_attr = SDP_FindAttributeInRec(p_rec, ATTR_ID_HID_VIRTUAL_CABLE);
    if (p_attr != NULL && p_attr->attr_value.v.u8 != 0) {
        attr_mask |= HID_VIRTUAL_CABLE;
    }
    p_attr = SDP_FindAttributeInRec(p_rec, ATTR_ID_HID_RECONNECT_INITIATE);
    if (p_attr != NULL && p_attr->attr_value.v.u8 != 0) {
        attr_mask |= HID_RECONN_INIT;
    }
    p_attr = SDP_FindAttributeInRec(p_rec, ATTR_ID_HID_NORMALLY_CONNECTABLE);
    if (p_attr != NULL && p_attr->attr_value.v.u8 != 0) {
        attr_mask |= HID_NORMALLY_CONNECTABLE;
    }
    p_attr = SDP_FindAttributeInRec(p_rec, ATTR_ID_HID_SDP_DISABLE);
    if (p_attr != NULL && p_attr->attr_value.v.u8 != 0) {
        attr_mask |= HID_SDP_DISABLE;
    }
    p_attr = SDP_FindAttributeInRec(p_rec, ATTR_ID_HID_BATTERY_POWER);
    if (p_attr != NULL && p_attr->attr_value.v.u8 != 0) {
        attr_mask |= HID_BATTERY_POWER;
    }
    p_attr = SDP_FindAttributeInRec(p_rec, ATTR_ID_HID_REMOTE_WAKE);
    if (p_attr != NULL && p_attr->attr_value.v.u8 != 0) {
        attr_mask |= HID_REMOTE_WAKE;
    }

    /* Device / vendor / product names. */
    p_attr = SDP_FindAttributeInRec(p_rec, ATTR_ID_SERVICE_NAME);
    if (p_attr != NULL) {
        len = SDP_DISC_ATTR_LEN(p_attr->attr_len_type);
        if (len < 0x20) {
            memcpy(p_sdp_info->svc_name, p_attr->attr_value.v.array, len);
            p_sdp_info->svc_name[len] = 0;
        } else {
            memcpy(p_sdp_info->svc_name, p_attr->attr_value.v.array, 0x1F);
            p_sdp_info->svc_name[0x20] = 0;
        }
    } else {
        p_sdp_info->svc_name[0] = 0;
    }

    p_attr = SDP_FindAttributeInRec(p_rec, ATTR_ID_SERVICE_DESCRIPTION);
    if (p_attr != NULL) {
        len = SDP_DISC_ATTR_LEN(p_attr->attr_len_type);
        if (len < 0x20) {
            memcpy(p_sdp_info->svc_descr, p_attr->attr_value.v.array, len);
            p_sdp_info->svc_descr[len] = 0;
        } else {
            memcpy(p_sdp_info->svc_descr, p_attr->attr_value.v.array, 0x1F);
            p_sdp_info->svc_descr[0x20] = 0;
        }
    } else {
        p_sdp_info->svc_descr[0] = 0;
    }

    p_attr = SDP_FindAttributeInRec(p_rec, ATTR_ID_PROVIDER_NAME);
    if (p_attr != NULL) {
        len = SDP_DISC_ATTR_LEN(p_attr->attr_len_type);
        if (len < 0x20) {
            memcpy(p_sdp_info->prov_name, p_attr->attr_value.v.array, len);
            p_sdp_info->prov_name[len] = 0;
        } else {
            memcpy(p_sdp_info->prov_name, p_attr->attr_value.v.array, 0x1F);
            p_sdp_info->prov_name[0x20] = 0;
        }
    } else {
        p_sdp_info->prov_name[0] = 0;
    }

    p_attr = SDP_FindAttributeInRec(p_rec, ATTR_ID_HID_DEVICE_RELNUM);
    if (p_attr != NULL) {
        p_sdp_info->rel_num = p_attr->attr_value.v.u16;
    }
    p_attr = SDP_FindAttributeInRec(p_rec, ATTR_ID_HID_COUNTRY_CODE);
    if (p_attr != NULL) {
        p_sdp_info->ctry_code = p_attr->attr_value.v.u8;
    }
    p_attr = SDP_FindAttributeInRec(p_rec, ATTR_ID_HID_DEVICE_SUBCLASS);
    if (p_attr != NULL) {
        p_sdp_info->sub_class = p_attr->attr_value.v.u8;
    }
    p_attr = SDP_FindAttributeInRec(p_rec, ATTR_ID_HID_PARSER_VERSION);
    if (p_attr != NULL) {
        p_sdp_info->hpars_ver = p_attr->attr_value.v.u16;
    }
    p_attr = SDP_FindAttributeInRec(p_rec, ATTR_ID_HID_LINK_SUPERVISION_TO);
    if (p_attr != NULL) {
        attr_mask |= HID_SUP_TOUT_AVLBL;
        p_sdp_info->sup_timeout = p_attr->attr_value.v.u16;
    }

    hh_cb.sdp_rec.p_sdp_layer_rec = p_rec;
    hh_cb.sdp_cback(0, attr_mask, &hh_cb.sdp_rec);
}

void HID_HostInit(void)
{
    memset(&hh_cb, 0, sizeof(tHID_HOST_CTB));
    hh_cb.trace_level = 0;
}

tHID_STATUS HID_HostRegister(tHID_HOST_DEV_CALLBACK *dev_cback)
{
    if (hh_cb.reg_flag) {
        return HID_ERR_ALREADY_REGISTERED;
    }
    if (!dev_cback) {
        return HID_ERR_INVALID_PARAM;
    }
    {
        tHID_STATUS status = hidh_conn_reg();
        if (status) {
            return status;
        }
    }
    hh_cb.callback = dev_cback;
    hh_cb.reg_flag = 1;
    return HID_SUCCESS;
}

tHID_STATUS HID_HostDeregister(void)
{
    u8 i;

    if (!hh_cb.reg_flag) {
        return HID_ERR_NOT_REGISTERED;
    }

    for (i = 0; i < HID_HOST_MAX_DEVICES; i++) {
        if (hh_cb.reg_flag && i <= HID_HOST_MAX_DEVICES &&
            hh_cb.devices[i].in_use) {
            if (hh_cb.reg_flag && i <= HID_HOST_MAX_DEVICES &&
                hh_cb.devices[i].in_use) {
                hh_cb.devices[i].conn_tries = 1;
                btu_stop_timer(&hh_cb.devices[i].conn.timer_entry);
                if (hh_cb.devices[i].state == HID_DEV_CONNECTED) {
                    hh_cb.devices[i].conn_tries = 1;
                    hidh_conn_disconnect(i);
                }
            }
            hh_cb.devices[i].in_use = 0;
            hh_cb.devices[i].conn.conn_state = 0;
            hh_cb.devices[i].conn.intr_cid = 0;
            hh_cb.devices[i].conn.ctrl_cid = 0;
        }
    }

    hidh_conn_dereg();
    hh_cb.reg_flag = 0;
    return HID_SUCCESS;
}

tHID_STATUS HID_HostAddDev(BD_ADDR addr, UINT16 attr_mask, UINT8 *handle)
{
    int i;

    if (!hh_cb.reg_flag) {
        return HID_ERR_NOT_REGISTERED;
    }

    for (i = 0; i < HID_HOST_MAX_DEVICES; i++) {
        if (memcmp(addr, hh_cb.devices[i].addr, BD_ADDR_LEN) == 0) {
            break;
        }
    }

    if (i == HID_HOST_MAX_DEVICES) {
        for (i = 0; i < HID_HOST_MAX_DEVICES; i++) {
            if (!hh_cb.devices[i].in_use) {
                break;
            }
        }
    }

    if (i == HID_HOST_MAX_DEVICES) {
        return HID_ERR_NO_RESOURCES;
    }

    if (!hh_cb.devices[i].in_use) {
        hh_cb.devices[i].in_use = 1;
        memcpy(hh_cb.devices[i].addr, addr, BD_ADDR_LEN);
        hh_cb.devices[i].state = 0;
        hh_cb.devices[i].conn_tries = 0;
    }

    hh_cb.devices[i].attr_mask = attr_mask;
    *handle = i;

    return HID_SUCCESS;
}

tHID_STATUS HID_HostRemoveDev (UINT8 dev_handle)
{
    tHID_HOST_DEV_CTB *p_dev;

    if (!hh_cb.reg_flag) {
        return (HID_ERR_NOT_REGISTERED);
    }

    if ((dev_handle > HID_HOST_MAX_DEVICES) ||
        (!hh_cb.devices[dev_handle].in_use)) {
        return (HID_ERR_INVALID_PARAM);
    }

    p_dev = &hh_cb.devices[dev_handle];

    if (hh_cb.reg_flag && (dev_handle <= HID_HOST_MAX_DEVICES) &&
        hh_cb.devices[dev_handle].in_use) {
        hh_cb.devices[dev_handle].conn_tries = 1;
        btu_stop_timer(&hh_cb.devices[dev_handle].conn.timer_entry);

        if (hh_cb.devices[dev_handle].state == HID_DEV_CONNECTED) {
            hh_cb.devices[dev_handle].conn_tries = 1;
            hidh_conn_disconnect(dev_handle);
        }
    }

    p_dev->in_use = 0;
    hh_cb.devices[dev_handle].conn.conn_state = 0;
    hh_cb.devices[dev_handle].conn.intr_cid = 0;
    hh_cb.devices[dev_handle].conn.ctrl_cid = 0;

    return (HID_SUCCESS);
}

tHID_STATUS HID_HostOpenDev(u8 dev_handle)
{
    if (!hh_cb.reg_flag) {
        return HID_ERR_NOT_REGISTERED;
    }
    if (dev_handle > HID_HOST_MAX_DEVICES || !hh_cb.devices[dev_handle].in_use) {
        return HID_ERR_INVALID_PARAM;
    }
    if (hh_cb.devices[dev_handle].state != 0) {
        return HID_ERR_ALREADY_CONN;
    }
    hh_cb.devices[dev_handle].conn_tries = 1;
    return hidh_conn_initiate(dev_handle);
}

tHID_STATUS HID_HostWriteDev(u8 dev_handle, u8 t_type, u8 param, u16 data,
                             u8 report_id, BT_HDR *pbuf)
{
    tHID_STATUS status = HID_SUCCESS;

    if (!hh_cb.reg_flag) {
        HIDH_TRACE_ERROR0("HID_ERR_NOT_REGISTERED");
        status = HID_ERR_NOT_REGISTERED;
    }

    if (dev_handle > HID_HOST_MAX_DEVICES || !hh_cb.devices[dev_handle].in_use) {
        HIDH_TRACE_ERROR0("HID_ERR_INVALID_PARAM");
        status = HID_ERR_INVALID_PARAM;
    }

    if (hh_cb.devices[dev_handle].state != HID_DEV_CONNECTED) {
        HIDH_TRACE_ERROR1("HID_ERR_NO_CONNECTION dev_handle %d", dev_handle);
        status = HID_ERR_NO_CONNECTION;
    }

    if (status != HID_SUCCESS) {
        if (pbuf) {
            GKI_freebuf(pbuf);
        }
    } else {
        status = hidh_conn_snd_data(dev_handle, t_type, param, data, report_id,
                                    pbuf);
    }

    return status;
}

tHID_STATUS HID_HostCloseDev(u8 dev_handle)
{
    if (!hh_cb.reg_flag) {
        return HID_ERR_NOT_REGISTERED;
    }
    if (dev_handle > HID_HOST_MAX_DEVICES || !hh_cb.devices[dev_handle].in_use) {
        return HID_ERR_INVALID_PARAM;
    }
    hh_cb.devices[dev_handle].conn_tries = 1;
    btu_stop_timer(&hh_cb.devices[dev_handle].conn.timer_entry);
    if (hh_cb.devices[dev_handle].state != 1) {
        return HID_ERR_NO_CONNECTION;
    }
    hh_cb.devices[dev_handle].conn_tries = 1;
    return hidh_conn_disconnect(dev_handle);
}

tHID_STATUS HID_HostSetSecurityLevel (char *p_name, UINT8 sec_lvl)
{
    if (!BTM_SetSecurityLevel(FALSE, p_name, HID_SERVICE_ID, sec_lvl,
                              HID_PSM_CONTROL, BTM_SEC_PROTO_HID, 1)) {
        HIDH_TRACE_ERROR0("Security Registration 1 failed");
        return (HID_ERR_NO_RESOURCES);
    }

    if (!BTM_SetSecurityLevel(TRUE, p_name, HID_SERVICE_ID, sec_lvl,
                              HID_PSM_CONTROL, BTM_SEC_PROTO_HID, 1)) {
        HIDH_TRACE_ERROR0("Security Registration 2 failed");
        return (HID_ERR_NO_RESOURCES);
    }

    if (!BTM_SetSecurityLevel(FALSE, p_name, HID_SERVICE_ID + 1, 0,
                              HID_PSM_CONTROL, BTM_SEC_PROTO_HID, 2)) {
        HIDH_TRACE_ERROR0("Security Registration 3 failed");
        return (HID_ERR_NO_RESOURCES);
    }

    if (!BTM_SetSecurityLevel(TRUE, p_name, HID_SERVICE_ID + 1, 0,
                              HID_PSM_CONTROL, BTM_SEC_PROTO_HID, 2)) {
        HIDH_TRACE_ERROR0("Security Registration 4 failed");
        return (HID_ERR_NO_RESOURCES);
    }

    if (!BTM_SetSecurityLevel(TRUE, p_name, HID_SERVICE_ID + 2, 0,
                              HID_PSM_INTERRUPT, BTM_SEC_PROTO_HID, 0)) {
        HIDH_TRACE_ERROR0("Security Registration 5 failed");
        return (HID_ERR_NO_RESOURCES);
    }

    if (!BTM_SetSecurityLevel(FALSE, p_name, HID_SERVICE_ID + 2, 0,
                              HID_PSM_INTERRUPT, BTM_SEC_PROTO_HID, 0)) {
        HIDH_TRACE_ERROR0("Security Registration 6 failed");
        return (HID_ERR_NO_RESOURCES);
    }

    return (HID_SUCCESS);
}
