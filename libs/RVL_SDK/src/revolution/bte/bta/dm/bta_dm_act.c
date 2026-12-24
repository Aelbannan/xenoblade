// RVL_SDK/src/revolution/bte/bta/dm/bta_dm_act
// Device manager action functions (Broadcom BTE).

#include <string.h>

#include <revolution/BTE/include/bt_target.h>
#include <revolution/BTE/gki/common/gki.h>
#include <revolution/BTE/stack/include/l2c_api.h>
#include <revolution/BTE/stack/include/sdp_api.h>
#include <revolution/BTE/stack/include/btu.h>
#include <revolution/BTE/stack/btm/btm_int.h>
#include <revolution/BTE/bta/include/bd.h>
#include <revolution/BTE/bta/sys/bta_sys_int.h>
#include <revolution/BTE/bta/dm/bta_dm_int.h>
#include <revolution/BTE/include/bt_trace.h>

/* callbacks defined below */
void bta_dm_inq_results_cb(tBTM_INQ_RESULTS *p_inq, UINT8 *p_eir);
void bta_dm_inq_cmpl_cb(void *p_result);
void bta_dm_service_search_remname_cback(BD_ADDR bd_addr, DEV_CLASS dc, tBTM_BD_NAME bd_name);
void bta_dm_remname_cback(void *p);
void bta_dm_disc_remname_cback(void *p);
void bta_dm_find_services(BD_ADDR bd_addr);
void bta_dm_discover_next_device(void);
void bta_dm_sdp_callback(UINT16 sdp_status);
void bta_dm_search_timer_cback(void *p_tle);
void bta_dm_disable_timer_cback(void *p_tle);
void bta_dm_disable_conn_down_timer_cback(void *p_tle);
void bta_dm_signal_strength_timer_cback(void *p_tle);
void bta_dm_rssi_cback(void *p_result);
void bta_dm_link_quality_cback(void *p_result);
void bta_dm_pinname_cback(void *p_data);
void bta_dm_local_addr_cback(void *p_result);
void bta_dm_acl_change_cback(BD_ADDR p_bda, DEV_CLASS p_dc, BD_NAME p_bdn, BD_FEATURES features, BOOLEAN is_new);
void bta_dm_rm_cback(tBTA_SYS_CONN_STATUS status, UINT8 id, UINT8 app_id, BD_ADDR peer_addr);
void bta_dm_compress_cback(tBTA_SYS_CONN_STATUS status, UINT8 id, UINT8 app_id, BD_ADDR peer_addr);
UINT8 bta_dm_l2cap_server_compress_cback(BD_ADDR bd_addr, UINT8 server_id, UINT8 client_id, UINT8 *p_data, UINT32 data_len, UINT8 *p_data2, UINT32 data_len2, UINT8 **pp_memory, UINT32 *p_memory_size);

/* hcicmds.c */
extern void btsnd_hcic_write_scan_enable(void *p, UINT8 mode);

/* wbt_ext.c */
extern BOOLEAN WBT_ExtCreateRecord(void);

extern tBTA_DM_COMPRESS_SRVCS bta_dm_compress_srvcs[5];

void bta_dm_enable(tBTA_DM_MSG *p_data) {
    DEV_CLASS dev_class;

    memset(&bta_dm_search_cb, 0, sizeof(bta_dm_search_cb));
    memset(&bta_dm_conn_srvcs, 0, sizeof(bta_dm_conn_srvcs));
    memcpy(dev_class, bta_dm_cfg.dev_class, sizeof(dev_class));
    BTM_SetDeviceClass(dev_class);
    bta_dm_cb.p_sec_cback = p_data->enable.p_sec_cback;
    BTM_SecRegister((tBTM_APPL_INFO *)&bta_security);
    BTM_SetDefaultLinkSuperTout(bta_dm_cfg.link_timeout);
    BTM_WritePageTimeout(bta_dm_cfg.page_timeout);
    BTM_SetDefaultLinkPolicy(bta_dm_cfg.policy_settings);
    BTM_AclRegisterForChanges(bta_dm_acl_change_cback);
    BTM_ReadLocalDeviceAddr(bta_dm_local_addr_cback);
    bta_sys_rm_register(bta_dm_rm_cback);
    bta_sys_compress_register(bta_dm_compress_cback);
    bta_dm_init_pm();
    memset(bta_dm_compress_srvcs, 0, sizeof(bta_dm_compress_srvcs));
    bta_sys_compress_register(bta_dm_compress_cback);
    L2CA_RegisterCompression(bta_dm_l2cap_server_compress_cback, 0);
    WBT_ExtCreateRecord();
}


void bta_dm_disable(tBTA_DM_MSG *p_data) {
    L2CA_SetIdleTimeoutByBdAddr((UINT8 *)BT_BD_ANY, 0);
    bta_sys_disable();
    BTM_SetDiscoverability(0, 0, 0);
    BTM_SetConnectability(0, 0, 0);
    bta_dm_disable_pm();
    if (BTM_GetNumAclLinks() == 0) {
        bta_dm_cb.disable_timer.p_cback = bta_dm_disable_conn_down_timer_cback;
        bta_sys_start_timer(&bta_dm_cb.disable_timer, 0, 1000);
    } else {
        bta_dm_cb.disabling = 1;
        bta_dm_cb.disable_timer.p_cback = bta_dm_disable_timer_cback;
        bta_sys_start_timer(&bta_dm_cb.disable_timer, 0, 5000);
    }
}

/* Disable timeout expired: if ACL links are still up (and we are not
   keeping them), drop every peer device, otherwise report the disable. */
void bta_dm_disable_timer_cback(void *p_tle) {
    UINT8 i;

    if (appl_trace_level >= 4)
        LogMsg_0(0x503, " bta_dm_disable_timer_cback  ");
    if (BTM_GetNumAclLinks() != 0 && bta_dm_cb.keep_acl == 0) {
        for (i = 0; i < bta_dm_cb.device_list.count; i++) {
            btm_remove_acl(bta_dm_cb.device_list.peer_device[i].peer_bdaddr);
        }
    } else {
        bta_dm_cb.disabling = 0;
        bta_dm_cb.p_sec_cback(BTA_DM_DISABLE_EVT, NULL);
    }
}

void bta_dm_set_dev_name(tBTA_DM_MSG *p_data) {
    BTM_SetLocalDeviceName(p_data->set_name.name);
}

void bta_dm_set_visibility(tBTA_DM_MSG *p_data) {
    BTM_SetDiscoverability(p_data->set_visibility.disc_mode, 0, 0);
    BTM_SetConnectability(p_data->set_visibility.conn_mode, 0, 0);
}

void bta_dm_bond(tBTA_DM_MSG *p_data) {
    UINT32 trusted_mask[BTM_SEC_SERVICE_ARRAY_SIZE];
    UINT32 *current_trusted_mask;

    current_trusted_mask = btm_read_trusted_mask(p_data->bond.bd_addr);

    if (current_trusted_mask)
        memcpy(trusted_mask, current_trusted_mask, sizeof(trusted_mask));
    else
        memset(trusted_mask, 0, sizeof(trusted_mask));

    BTM_SecBond(p_data->bond.bd_addr, p_data->bond.pin_len, p_data->bond.p_pin,
                trusted_mask);
}

void bta_dm_pin_reply(tBTA_DM_MSG *p_data) {
    UINT32 trusted_mask[BTM_SEC_SERVICE_ARRAY_SIZE];
    UINT32 *current_trusted_mask;

    current_trusted_mask = btm_read_trusted_mask(p_data->pin_reply.bd_addr);

    if (current_trusted_mask)
        memcpy(trusted_mask, current_trusted_mask, sizeof(trusted_mask));
    else
        memset(trusted_mask, 0, sizeof(trusted_mask));

    if (p_data->pin_reply.accept) {
        BTM_PINCodeReply(p_data->pin_reply.bd_addr, 0, p_data->pin_reply.pin_len,
                         p_data->pin_reply.p_pin, trusted_mask);
    } else {
        BTM_PINCodeReply(p_data->pin_reply.bd_addr, 0xb, 0, NULL, trusted_mask);
    }
}

void bta_dm_auth_reply(tBTA_DM_MSG *p_data) {
    UINT32 trusted_mask[BTM_SEC_SERVICE_ARRAY_SIZE];
    UINT8 btm_mask_index = 0;
    UINT32 *current_trusted_mask;

    current_trusted_mask = btm_read_trusted_mask(p_data->auth_reply.bd_addr);

    if (current_trusted_mask)
        memcpy(trusted_mask, current_trusted_mask, sizeof(trusted_mask));
    else
        memset(trusted_mask, 0, sizeof(trusted_mask));

    if (p_data->auth_reply.response != BTA_DM_NOT_AUTH) {
        if (p_data->auth_reply.response == BTA_DM_AUTH_PERM) {
            if (p_data->auth_reply.service <= BTA_MAX_SERVICE_ID) {
                /* convert BTA service id to BTM mask */
                btm_mask_index =
                    (UINT8)(bta_service_id_to_btm_srv_id_lkup_tbl
                                        [p_data->auth_reply.service] /
                                    32);
                trusted_mask[btm_mask_index] |= (UINT32)(
                    1 << (bta_service_id_to_btm_srv_id_lkup_tbl
                              [p_data->auth_reply.service] -
                          (UINT32)(btm_mask_index * 32)));
            }
        }
        BTM_DeviceAuthorized(p_data->auth_reply.bd_addr, 0, trusted_mask);
    } else {
        BTM_DeviceAuthorized(p_data->auth_reply.bd_addr, 0xb, trusted_mask);
    }
}

void bta_dm_search_start(tBTA_DM_MSG *p_data) {
    BTM_ClearInqDb(NULL);
    /* save search params */
    bta_dm_search_cb.p_search_cback = p_data->search.p_cback;
    bta_dm_search_cb.services = p_data->search.services;

    BTM_StartInquiry((tBTM_INQ_PARMS *)&p_data->search.inq_params, bta_dm_inq_results_cb,
                     bta_dm_inq_cmpl_cb);
}

void bta_dm_search_cancel(tBTA_DM_MSG *p_data) {
    tBTA_DM_MSG *p_msg;

    BTM_ClearInqDb(NULL);

    if (BTM_IsInquiryActive() != 0) {
        BTM_CancelInquiry();
        bta_dm_search_cancel_notify(p_data);

        p_msg = (tBTA_DM_MSG *)GKI_getbuf(sizeof(tBTA_DM_MSG));
        if (p_msg != NULL) {
            p_msg->hdr.event = BTA_DM_SEARCH_CMPL_EVT;
            bta_sys_sendmsg(p_msg);
        }
    } else if (bta_dm_search_cb.services == 0) {
        /* no service search going on: cancel the pending remote name request */
        BTM_CancelRemoteDeviceName();
    }
}

void bta_dm_discover(tBTA_DM_MSG *p_data) {
    tBTA_DM_MSG *p_buf;

    /* save the search condition */
    bta_dm_search_cb.p_search_cback = p_data->discover.p_cback;
    bta_dm_search_cb.services = p_data->discover.services;
    bta_dm_search_cb.services_to_search = bta_dm_search_cb.services;
    bta_dm_search_cb.service_index = 0;
    bta_dm_search_cb.services_found = 0;
    bta_dm_search_cb.peer_name[0] = 0;
    BTM_SecAddRmtNameNotifyCallback(bta_dm_service_search_remname_cback);
    bdcpy(bta_dm_search_cb.peer_bdaddr, p_data->discover.bd_addr);

    if (bta_dm_search_cb.services != 0) {
        bta_dm_find_services(bta_dm_search_cb.peer_bdaddr);
    } else {
        if (btm_cb.devcb.page_timeout < 30000) {
            bta_sys_start_timer(&bta_dm_search_cb.rmt_name_timer, BTA_DM_REMT_NAME_TOUT_EVT,
                                btm_cb.devcb.page_timeout + 100);
        }

        if ((UINT8)BTM_ReadRemoteDeviceName(
                bta_dm_search_cb.peer_bdaddr,
                bta_dm_disc_remname_cback) == 1) {
            return;
        }

        bta_sys_stop_timer(&bta_dm_search_cb.rmt_name_timer);
        p_buf = (tBTA_DM_MSG *)GKI_getbuf(sizeof(tBTA_DM_MSG));
        if (p_buf != NULL) {
            bdcpy(p_buf->disc_result.result.disc_res.bd_addr, bta_dm_search_cb.peer_bdaddr);
            p_buf->disc_result.result.disc_res.bd_name[0] = 0;
            p_buf->hdr.event = BTA_DM_REMT_NAME_EVT;
            bta_sys_sendmsg(p_buf);
        }
    }
}

void bta_dm_inq_cmpl(tBTA_DM_MSG *p_data) {
    tBTA_DM_SEARCH search;
    tBTA_DM_SEARCH result;
    UINT8 *p_rem_addr;
    tBTA_DM_MSG *p_msg;
    UINT8 found = 1;

    if ((bta_dm_search_cb.p_btm_inq_info = (tBTM_INQ_INFO *)BTM_InqDbFirst()) != NULL) {
        found = 0;

        if (bta_dm_search_cb.services != 0) {
            if (BTM_IsAclConnectionUp(bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr) != 0) {
                bta_dm_search_cb.wait_disc = 0;
            } else {
                bta_dm_search_cb.wait_disc = 1;
            }
            bta_dm_search_cb.sdp_results = 0;
            BTM_SecAddRmtNameNotifyCallback(bta_dm_service_search_remname_cback);
            bta_dm_search_cb.service_index = 0;
            bta_dm_search_cb.services_found = 0;
            bta_dm_search_cb.services_to_search = bta_dm_search_cb.services;
            bta_dm_search_cb.peer_name[0] = 0;
            bdcpy(bta_dm_search_cb.peer_bdaddr,
                  bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr);
            bta_dm_find_services(
                bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr);
        } else {
            found = 1;

            while (bta_dm_search_cb.p_btm_inq_info != NULL) {
                if (bta_dm_search_cb.p_btm_inq_info->appl_knows_rem_name != 0) {
                    bdcpy(result.disc_res.bd_addr,
                          bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr);
                    result.disc_res.bd_name[0] = 0;
                    result.disc_res.services = 0;
                    bta_dm_search_cb.p_search_cback(BTA_DM_DISC_RES_EVT, &result);
                } else {
                    if (btm_cb.devcb.page_timeout < 30000) {
                        bta_sys_start_timer(&bta_dm_search_cb.rmt_name_timer, BTA_DM_REMT_NAME_TOUT_EVT,
                                            btm_cb.devcb.page_timeout + 100);
                    }
                    if ((UINT8)BTM_ReadRemoteDeviceName(
                            bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr,
                            bta_dm_remname_cback) != 1) {
                        bta_sys_stop_timer(&bta_dm_search_cb.rmt_name_timer);
                        p_rem_addr =
                            bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr;
                        p_msg = (tBTA_DM_MSG *)GKI_getbuf(sizeof(tBTA_DM_MSG));
                        if (p_msg != NULL) {
                            bdcpy(p_msg->disc_result.result.disc_res.bd_addr, p_rem_addr);
                            p_msg->disc_result.result.disc_res.bd_name[0] = 0;
                            p_msg->hdr.event = BTA_DM_REMT_NAME_EVT;
                            bta_sys_sendmsg(p_msg);
                        }
                    }
                    found = 0;
                    break;
                }
                bta_dm_search_cb.p_btm_inq_info =
                    (tBTM_INQ_INFO *)BTM_InqDbNext(bta_dm_search_cb.p_btm_inq_info);
            }
        }
    }

    if (found != 0) {
        /* no more devices to discover: report search complete */
        bta_dm_search_cb.services = 0;

        p_msg = (tBTA_DM_MSG *)GKI_getbuf(sizeof(tBTA_DM_MSG));
        if (p_msg != NULL) {
            p_msg->hdr.event = BTA_DM_SEARCH_CMPL_EVT;
            bta_sys_sendmsg(p_msg);
        }
    }

    /* The complete-payload local is a full tBTA_DM_SEARCH union: retail's
       frame reserves the disc-result size (0x108) for it. */
    search.inq_cmpl.num_resps = p_data->inq_cmpl.num;
    bta_dm_search_cb.p_search_cback(BTA_DM_INQ_CMPL_EVT, &search);
}

/* Discovery remote-name transaction walk. If the database is
   exhausted, finalize with a DISC_RESULT message, then report the result of
   this message's device to the app. */
void bta_dm_rmt_name(tBTA_DM_MSG *p_data) {
    UINT8 *p_rem_addr;
    tBTA_DM_MSG *p_buf;
    UINT8 found = 1;
    tBTA_DM_SEARCH result;

    while ((bta_dm_search_cb.p_btm_inq_info =
                (tBTM_INQ_INFO *)BTM_InqDbNext(bta_dm_search_cb.p_btm_inq_info)) != NULL) {
        if (bta_dm_search_cb.p_btm_inq_info->appl_knows_rem_name != 0) {
            bdcpy(result.disc_res.bd_addr, bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr);
            result.disc_res.bd_name[0] = 0;
            result.disc_res.services = 0;
            bta_dm_search_cb.p_search_cback(BTA_DM_DISC_RES_EVT, &result);
        } else {
            if (btm_cb.devcb.page_timeout < 30000) {
                bta_sys_start_timer(&bta_dm_search_cb.rmt_name_timer, BTA_DM_REMT_NAME_TOUT_EVT,
                                    btm_cb.devcb.page_timeout + 100);
            }
            if ((UINT8)BTM_ReadRemoteDeviceName(
                    bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr,
                    bta_dm_remname_cback) != 1) {
                bta_sys_stop_timer(&bta_dm_search_cb.rmt_name_timer);
                p_rem_addr = bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr;
                p_buf = (tBTA_DM_MSG *)GKI_getbuf(sizeof(tBTA_DM_MSG));
                if (p_buf != NULL) {
                    bdcpy(p_buf->disc_result.result.disc_res.bd_addr, p_rem_addr);
                    p_buf->disc_result.result.disc_res.bd_name[0] = 0;
                    p_buf->hdr.event = BTA_DM_REMT_NAME_EVT;
                    bta_sys_sendmsg(p_buf);
                }
            }
            found = 0;
            break;
        }
    }
    if (found != 0) {
        p_buf = (tBTA_DM_MSG *)GKI_getbuf(sizeof(tBTA_DM_MSG));
        if (p_buf != NULL) {
            p_buf->hdr.event = BTA_DM_SEARCH_CMPL_EVT;
            bta_sys_sendmsg(p_buf);
        }
    }
    bta_dm_search_cb.p_search_cback(BTA_DM_DISC_RES_EVT, &p_data->disc_result.result);
}

/* Discovery remote-name transaction complete: report a discovery result
   with no services to the app and send the search machine a DISC_RESULT. */
void bta_dm_disc_rmt_name(tBTA_DM_MSG *p_data) {
    tBTA_DM_MSG *p_buf;

    p_buf = (tBTA_DM_MSG *)GKI_getbuf(sizeof(tBTA_DM_MSG));
    if (p_buf != NULL) {
        p_buf->hdr.event = BTA_DM_SEARCH_CMPL_EVT;
        bta_sys_sendmsg(p_buf);
    }
    p_data->disc_result.result.disc_res.services = 0;
    bta_dm_search_cb.p_search_cback(BTA_DM_DISC_RES_EVT, &p_data->disc_result.result);
}

/* SDP discovery result: on success, check whether the searched service was
   found in the DB (an HDP record needs the 0x8001 attribute present) and set
   the services_found bit; then free the SDP DB and continue with the next
   service or report a discovery-complete message. On failure, stop the
   discovery and report the result to the search state machine. */
void bta_dm_sdp_result(tBTA_DM_MSG *p_data) {
    tBTA_DM_MSG *p_msg;
    UINT8 found;
    void *p_rec;
    UINT16 uuid;
    UINT16 status;
    UINT8 *p_name;

    found = 0;
    status = p_data->sdp_event.sdp_result;
    p_rec = NULL;

    if (status == 0 || status == 0xfff0 || status == 0xfff4) {
        /* successful SDP transaction for the current service */
        uuid = bta_service_id_to_uuid_lkup_tbl[bta_dm_search_cb.service_index - 1];
        if (status != 0xfff4) {
            p_rec = (void *)SDP_FindServiceInDb(bta_dm_search_cb.p_sdp_db, uuid, NULL);
            if (p_rec == NULL) {
                goto sdp_db_cleanup;
            }
        }
        if (uuid == 0x1200) {
            if (p_rec != NULL) {
                if (SDP_FindAttributeInRec(p_rec, 0x8001) != NULL) {
                    found = 1;
                }
            }
        } else {
            found = 1;
        }
        if (found != 0) {
            bta_dm_search_cb.services_found |=
                1u << (bta_dm_search_cb.service_index - 1);
        }
    sdp_db_cleanup:
        GKI_freebuf(bta_dm_search_cb.p_sdp_db);
        bta_dm_search_cb.p_sdp_db = NULL;
        if (bta_dm_search_cb.services_to_search != 0) {
            bta_dm_find_services(bta_dm_search_cb.peer_bdaddr);
            return;
        }
        BTM_SecDeleteRmtNameNotifyCallback(bta_dm_service_search_remname_cback);
        p_msg = (tBTA_DM_MSG *)GKI_getbuf(sizeof(tBTA_DM_MSG));
        if (p_msg != NULL) {
            p_msg->hdr.event = BTA_DM_DISCOVERY_RESULT_EVT;
            p_msg->disc_result.result.disc_res.result = 0;
            p_msg->disc_result.result.disc_res.services = bta_dm_search_cb.services_found;
            bdcpy(p_msg->disc_result.result.disc_res.bd_addr, bta_dm_search_cb.peer_bdaddr);
            p_name = (UINT8 *)bta_dm_search_cb.peer_name;
            if (bta_dm_search_cb.peer_name[0] == 0) {
                UINT8 *p_sec_name;
                p_sec_name = (UINT8 *)BTM_SecReadDevName(bta_dm_search_cb.peer_bdaddr);
                if (p_sec_name != NULL) {
                    p_name = p_sec_name;
                }
            }
            strncpy((char *)p_msg->disc_result.result.disc_res.bd_name, (const char *)p_name, 0x20);
            bta_sys_sendmsg(p_msg);
        }
    } else {
        tBTA_DM_MSG *p_msg2;
        /* SDP failed for the current service */
        if (status == 0xfff1 || (UINT16)(status + 0xa) <= 1) {
            bta_dm_search_cb.wait_disc = 0;
        }
        GKI_freebuf(bta_dm_search_cb.p_sdp_db);
        bta_dm_search_cb.p_sdp_db = NULL;
        BTM_SecDeleteRmtNameNotifyCallback(bta_dm_service_search_remname_cback);
        p_msg2 = (tBTA_DM_MSG *)GKI_getbuf(sizeof(tBTA_DM_MSG));
        if (p_msg2 != NULL) {
            p_msg2->hdr.event = BTA_DM_DISCOVERY_RESULT_EVT;
            p_msg2->disc_result.result.disc_res.result = 1;
            p_msg2->disc_result.result.disc_res.services = bta_dm_search_cb.services_found;
            bdcpy(p_msg2->disc_result.result.disc_res.bd_addr, bta_dm_search_cb.peer_bdaddr);
            p_name = (UINT8 *)bta_dm_search_cb.peer_name;
            if (bta_dm_search_cb.peer_name[0] == 0) {
                UINT8 *p_sec_name;
                p_sec_name = (UINT8 *)BTM_SecReadDevName(bta_dm_search_cb.peer_bdaddr);
                if (p_sec_name != NULL) {
                    p_name = p_sec_name;
                }
            }
            strncpy((char *)p_msg2->disc_result.result.disc_res.bd_name, (const char *)p_name, 0x20);
            bta_sys_sendmsg(p_msg2);
        }
    }
}

/* Target 1: dispatches BTA_DM_DISC_CMPL_EVT (3) with NULL data to the search callback */
void bta_dm_search_cmpl(tBTA_DM_MSG *p_data) {
    bta_dm_search_cb.p_search_cback(BTA_DM_DISC_CMPL_EVT, NULL);
}

/* Discovery result: reports BTA_DM_DISC_RES_EVT to the app, then sends a
   queued DISC_RESULT message (0x207) to the search state machine. */
void bta_dm_disc_result(tBTA_DM_MSG *p_data) {
    tBTA_DM_MSG *p_buf;

    bta_dm_search_cb.p_search_cback(BTA_DM_DISC_RES_EVT, &p_data->disc_result.result);
    p_buf = (tBTA_DM_MSG *)GKI_getbuf(sizeof(tBTA_DM_MSG));
    if (p_buf != NULL) {
        p_buf->hdr.event = BTA_DM_SEARCH_CMPL_EVT;
        bta_sys_sendmsg(p_buf);
    }
}

void bta_dm_search_result(tBTA_DM_MSG *p_data) {
    if (p_data->disc_result.result.disc_res.services != 0) {
        bta_dm_search_cb.p_search_cback(BTA_DM_DISC_RES_EVT,
                                        &p_data->disc_result.result);
    }
    if (bta_dm_search_cb.wait_disc == 0) {
        bta_dm_search_cb.wait_disc = 0;
        bta_dm_discover_next_device();
    } else {
        bta_dm_search_cb.sdp_results = 1;
        bta_dm_search_cb.search_timer.p_cback = bta_dm_search_timer_cback;
        bta_sys_start_timer(&bta_dm_search_cb.search_timer, 0, 0xbb8);
    }
}

void bta_dm_search_timer_cback(void *p_tle) {
    if (appl_trace_level >= 4)
        LogMsg_0(0x503, " bta_dm_search_timer_cback  ");
    bta_dm_search_cb.wait_disc = 0;
    bta_dm_discover_next_device();
}

/* Free the SDP database buffer if it exists */
void bta_dm_free_sdp_db(tBTA_DM_MSG *p_data) {
    if (bta_dm_search_cb.p_sdp_db != NULL) {
        GKI_freebuf(bta_dm_search_cb.p_sdp_db);
        bta_dm_search_cb.p_sdp_db = NULL;
    }
}

void bta_dm_queue_search(tBTA_DM_MSG *p_data) {
    bta_dm_search_cb.p_search_queue = (tBTA_DM_MSG *)GKI_getbuf(sizeof(tBTA_DM_API_SEARCH));
    memcpy(bta_dm_search_cb.p_search_queue, p_data, sizeof(tBTA_DM_API_SEARCH));
}

void bta_dm_queue_disc(tBTA_DM_MSG *p_data) {
    bta_dm_search_cb.p_search_queue = (tBTA_DM_MSG *)GKI_getbuf(sizeof(tBTA_DM_API_DISCOVER));
    memcpy(bta_dm_search_cb.p_search_queue, p_data, sizeof(tBTA_DM_API_DISCOVER));
}

void bta_dm_search_clear_queue(tBTA_DM_MSG *p_data) {
    if (bta_dm_search_cb.p_search_queue != NULL) {
        GKI_freebuf(bta_dm_search_cb.p_search_queue);
        bta_dm_search_cb.p_search_queue = NULL;
    }
}

void bta_dm_search_cancel_cmpl(tBTA_DM_MSG *p_data) {
    if (bta_dm_search_cb.p_search_queue != NULL) {
        bta_sys_sendmsg(bta_dm_search_cb.p_search_queue);
        bta_dm_search_cb.p_search_queue = NULL;
    }
}

void bta_dm_search_cancel_transac_cmpl(tBTA_DM_MSG *p_data) {
    if (bta_dm_search_cb.p_sdp_db != NULL) {
        GKI_freebuf(bta_dm_search_cb.p_sdp_db);
        bta_dm_search_cb.p_sdp_db = NULL;
    }
    bta_dm_search_cb.p_search_cback(BTA_DM_SEARCH_CANCEL_CMPL_EVT, NULL);
}

void bta_dm_search_cancel_notify(tBTA_DM_MSG *p_data) {
    bta_dm_search_cb.p_search_cback(BTA_DM_SEARCH_CANCEL_CMPL_EVT, NULL);
}

void bta_dm_find_services(BD_ADDR bd_addr) {
    UINT8 *p_name;
    UINT16 attr_list[2] = {0x0001, 0x8001};
    tSDP_UUID uuid;
    tBTA_DM_MSG *p_msg;
    UINT8 num_attrs;

    num_attrs = 1;

    while (bta_dm_search_cb.service_index < BTA_MAX_SERVICE_ID) {
        if ((bta_dm_search_cb.services_to_search &
             (1u << bta_dm_search_cb.service_index)) != 0) {
            bta_dm_search_cb.p_sdp_db = GKI_getbuf(0xfa);
            if (bta_dm_search_cb.p_sdp_db != NULL) {
                bta_dm_search_cb.services_to_search &=
                    ~(1u << bta_dm_search_cb.service_index);
                uuid.len = 2;
                uuid.uu.uuid16 = bta_service_id_to_uuid_lkup_tbl[bta_dm_search_cb.service_index];
                if (uuid.uu.uuid16 == 0x1200) {
                    num_attrs = 2;
                }
                SDP_InitDiscoveryDb(bta_dm_search_cb.p_sdp_db, 0xfa, 1, &uuid,
                                    num_attrs, attr_list);
                if (SDP_ServiceSearchAttributeRequest(
                        bd_addr, bta_dm_search_cb.p_sdp_db,
                        bta_dm_sdp_callback) == 0) {
                    GKI_freebuf(bta_dm_search_cb.p_sdp_db);
                    bta_dm_search_cb.p_sdp_db = NULL;
                    bta_dm_search_cb.service_index = BTA_MAX_SERVICE_ID;
                } else {
                    bta_dm_search_cb.service_index++;
                    return;
                }
            }
        }
        bta_dm_search_cb.service_index++;
    }

    /* all services done: report a discovery-complete message */
    if (bta_dm_search_cb.service_index >= BTA_MAX_SERVICE_ID) {
        p_msg = (tBTA_DM_MSG *)GKI_getbuf(sizeof(tBTA_DM_MSG));
        if (p_msg != NULL) {
        p_msg->hdr.event = BTA_DM_DISCOVERY_RESULT_EVT;
        p_msg->disc_result.result.disc_res.services = bta_dm_search_cb.services_found;
        bdcpy(p_msg->disc_result.result.disc_res.bd_addr, bta_dm_search_cb.peer_bdaddr);
        p_name = (UINT8 *)bta_dm_search_cb.peer_name;
        if (bta_dm_search_cb.peer_name[0] == 0) {
            UINT8 *p_sec_name;
            p_sec_name = (UINT8 *)BTM_SecReadDevName(bta_dm_search_cb.peer_bdaddr);
            if (p_sec_name != NULL) {
                p_name = p_sec_name;
            }
        }
        strncpy((char *)p_msg->disc_result.result.disc_res.bd_name, (const char *)p_name, 0x20);
        bta_sys_sendmsg(p_msg);
        }
    }
}

void bta_dm_discover_next_device(void) {
    tBTA_DM_MSG *p_msg;

    if ((bta_dm_search_cb.p_btm_inq_info = (tBTM_INQ_INFO *)BTM_InqDbNext(
             bta_dm_search_cb.p_btm_inq_info)) != NULL) {
        if (BTM_IsAclConnectionUp(bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr) != 0) {
            bta_dm_search_cb.wait_disc = 0;
        } else {
            bta_dm_search_cb.wait_disc = 1;
        }
        bta_dm_search_cb.sdp_results = 0;
        BTM_SecAddRmtNameNotifyCallback(bta_dm_service_search_remname_cback);
        bta_dm_search_cb.service_index = 0;
        bta_dm_search_cb.services_found = 0;
        bta_dm_search_cb.peer_name[0] = 0;
        bta_dm_search_cb.services_to_search = bta_dm_search_cb.services;
        bdcpy(bta_dm_search_cb.peer_bdaddr,
              bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr);
        bta_dm_find_services(bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr);
    } else {
        bta_dm_search_cb.services = 0;

        p_msg = (tBTA_DM_MSG *)GKI_getbuf(sizeof(tBTA_DM_MSG));
        if (p_msg != NULL) {
            p_msg->hdr.event = BTA_DM_SEARCH_CMPL_EVT;
            bta_sys_sendmsg(p_msg);
        }
    }
}

/* SDP discovery complete callback: forwards the status to the search state
   machine as a SDP_RESULT message (0x206). */
void bta_dm_sdp_callback(UINT16 sdp_status) {
    tBTA_DM_SDP_RESULT *p_msg;

    p_msg = (tBTA_DM_SDP_RESULT *)GKI_getbuf(sizeof(tBTA_DM_SDP_RESULT));
    if (p_msg != NULL) {
        p_msg->hdr.event = BTA_DM_SDP_RESULT_EVT;
        p_msg->sdp_result = sdp_status;
        bta_sys_sendmsg(p_msg);
    }
}

void bta_dm_inq_results_cb(tBTM_INQ_RESULTS *p_results,
                           UINT8 *p_eir) {
    tBTA_DM_SEARCH data;
    tBTM_INQ_INFO *p_info;

    bdcpy(data.inq_res.bd_addr, p_results->remote_bd_addr);
    memcpy(data.inq_res.dev_class, p_results->dev_class, 3);
    data.inq_res.rssi = p_results->rssi;

    p_info = (tBTM_INQ_INFO *)BTM_InqDbRead(p_results->remote_bd_addr);
    if (p_info != NULL) {
        data.inq_res.device_type = 0;
    }

    bta_dm_search_cb.p_search_cback(BTA_DM_INQ_RES_EVT, &data);

    if (p_info != NULL) {
        p_info->appl_knows_rem_name = data.inq_res.device_type;
    }
}

/* Inquiry complete callback: forwards the number of responses to the search
   state machine as a INQUIRY_CMPL message (0x203). */
void bta_dm_inq_cmpl_cb(void *p_result) {
    tBTM_INQUIRY_CMPL *p_results = (tBTM_INQUIRY_CMPL *)p_result;
    tBTA_DM_INQUIRY_CMPL *p_msg;

    p_msg = (tBTA_DM_INQUIRY_CMPL *)GKI_getbuf(sizeof(tBTA_DM_MSG));
    if (p_msg != NULL) {
        p_msg->hdr.event = BTA_DM_INQUIRY_CMPL_EVT;
        p_msg->num = p_results->num_resp;
        bta_sys_sendmsg(p_msg);
    }
}

void bta_dm_service_search_remname_cback(BD_ADDR bd_addr,
                                         UINT8 *dev_class,
                                         UINT8 *bd_name) {
    strncpy(bta_dm_search_cb.peer_name, (const char *)bd_name, 0x1f);
    BTM_SecDeleteRmtNameNotifyCallback(bta_dm_service_search_remname_cback);
}

void bta_dm_remname_cback(void *p) {
    tBTM_REMOTE_DEV_NAME *p_remote_name = (tBTM_REMOTE_DEV_NAME *)p;
    tBTA_DM_MSG *p_msg;

    bta_sys_stop_timer(&bta_dm_search_cb.rmt_name_timer);

    p_msg = (tBTA_DM_MSG *)GKI_getbuf(sizeof(tBTA_DM_MSG));
    if (p_msg != NULL) {
        bdcpy(p_msg->disc_result.result.disc_res.bd_addr, bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr);
        strncpy((char *)p_msg->disc_result.result.disc_res.bd_name,
                (const char *)p_remote_name->remote_bd_name, 0x20);
        p_msg->hdr.event = BTA_DM_REMT_NAME_EVT;
        bta_sys_sendmsg(p_msg);
    }
}
/* Remote name request complete during a discovery: same as above but the
   address comes from the discovery control block. */
void bta_dm_disc_remname_cback(void *p) {
    tBTM_REMOTE_DEV_NAME *p_remote_name = (tBTM_REMOTE_DEV_NAME *)p;
    tBTA_DM_MSG *p_buf;

    bta_sys_stop_timer(&bta_dm_search_cb.rmt_name_timer);
    p_buf = (tBTA_DM_MSG *)GKI_getbuf(sizeof(tBTA_DM_MSG));
    if (p_buf != NULL) {
        bdcpy(p_buf->disc_result.result.disc_res.bd_addr, bta_dm_search_cb.peer_bdaddr);
        strncpy((char *)p_buf->disc_result.result.disc_res.bd_name,
                (const char *)p_remote_name->remote_bd_name, 0x20);
        p_buf->hdr.event = BTA_DM_REMT_NAME_EVT;
        bta_sys_sendmsg(p_buf);
    }
}
void bta_dm_cancel_rmt_name(tBTA_DM_MSG *p_data) { BTM_CancelRemoteDeviceName(); }
/* Target: us-802e2c1c (0xc8): BTM authorization callback. Looks up the BTA
   service id for the requested BTM service and reports BTA_DM_AUTHORIZE_EVT. */
UINT8 bta_dm_authorize_cback(BD_ADDR bd_addr, UINT8 *dev_class,
                           UINT8 *bd_name, UINT8 *p_service_name,
                           UINT8 service_id, UINT8 is_authorized) {
    UINT8 service;
    tBTA_DM_SEC sec_event;

    service = 1;
    bdcpy(sec_event.authorize.bd_addr, bd_addr);
    strncpy((char *)sec_event.authorize.bd_name, (char *)bd_name, 0x20);

    while (service <= BTA_MAX_SERVICE_ID) {
        if (bta_service_id_to_btm_srv_id_lkup_tbl[service] == service_id) {
            sec_event.authorize.service = service;
            break;
        }
        service++;
    }

    if (bta_dm_cb.p_sec_cback != NULL && service <= BTA_MAX_SERVICE_ID) {
        bta_dm_cb.p_sec_cback(BTA_DM_AUTHORIZE_EVT, &sec_event);
        return 1;
    }
    return 0xb;
}
/* Target: us-802e2ce4 (0xc0): PIN request remote-name callback. Builds a
   tBTA_DM_PIN_REQ from the stored pin bd addr/class and the name buffer. */
void bta_dm_pinname_cback(void *p_data) {
    tBTM_REMOTE_DEV_NAME *p_remote_name = (tBTM_REMOTE_DEV_NAME *)p_data;
    tBTA_DM_PIN_REQ pin_req;

    bdcpy(pin_req.bd_addr, bta_dm_cb.pin_bd_addr);
    pin_req.dev_class[0] = bta_dm_cb.pin_dev_class[0];
    pin_req.dev_class[1] = bta_dm_cb.pin_dev_class[1];
    pin_req.dev_class[2] = bta_dm_cb.pin_dev_class[2];

    if (p_remote_name != NULL && p_remote_name->status == 0) {
        memcpy(pin_req.bd_name, p_remote_name->remote_bd_name,
               (p_remote_name->length < 0x20) ? p_remote_name->length : 0x20);
        pin_req.bd_name[0x20] = 0;
    } else {
        pin_req.bd_name[0] = 0;
    }

    bta_dm_cb.p_sec_cback(BTA_DM_PIN_REQ_EVT, (tBTA_DM_SEC *)&pin_req);
}
/* PIN request callback: if the remote name is empty, kick a name request;
   otherwise report it immediately. */
UINT8 bta_dm_pin_cback(BD_ADDR bd_addr, UINT8 *dev_class,
                               UINT8 *bd_name) {
    tBTA_DM_SEC sec_event;

    if (bta_dm_cb.p_sec_cback == NULL) {
        return 0xb;
    }
    if (bd_name[0] == 0) {
        bdcpy(bta_dm_cb.pin_bd_addr, bd_addr);
        bta_dm_cb.pin_dev_class[0] = dev_class[0];
        bta_dm_cb.pin_dev_class[1] = dev_class[1];
        bta_dm_cb.pin_dev_class[2] = dev_class[2];
        if ((UINT8)BTM_ReadRemoteDeviceName(
                bd_addr, bta_dm_pinname_cback) == 1) {
            return 1;
        }
        if (appl_trace_level >= 2)
            LogMsg_0(0x501, " bta_dm_pin_cback() -> Failed to start Remote Name Request  ");
    }
    bdcpy(sec_event.pin_req.bd_addr, bd_addr);
    sec_event.pin_req.dev_class[0] = dev_class[0];
    sec_event.pin_req.dev_class[1] = dev_class[1];
    sec_event.pin_req.dev_class[2] = dev_class[2];
    strncpy((char *)sec_event.pin_req.bd_name, (const char *)bd_name, 0x20);
    sec_event.pin_req.bd_name[0x20] = 0;
    bta_dm_cb.p_sec_cback(BTA_DM_PIN_REQ_EVT, &sec_event);
    return 1;
}

UINT8 bta_dm_link_key_request_cback(BD_ADDR bd_addr,
                                             LINK_KEY key) { return 0xb; }
/* Target: us-802e2edc (0x9c): new link key notification. Reports
   BTA_DM_AUTH_CMPL_EVT with the new key and key type. */
UINT8 bta_dm_new_link_key_cback(BD_ADDR bd_addr, UINT8 *dev_class,
                                        UINT8 *bd_name, UINT8 *key,
                                        UINT8 key_type) {
    tBTA_DM_AUTH_CMPL auth_cmpl;

    bdcpy(auth_cmpl.bd_addr, bd_addr);
    memcpy(auth_cmpl.bd_name, bd_name, 0x1f);
    auth_cmpl.bd_name[0x1f] = 0;
    memcpy(auth_cmpl.key, key, 0x10);
    auth_cmpl.key_present = 1;
    auth_cmpl.key_type = 1;

    if (bta_dm_cb.p_sec_cback != NULL)
        bta_dm_cb.p_sec_cback(BTA_DM_AUTH_CMPL_EVT, (tBTA_DM_SEC *)&auth_cmpl);

    return 1;
}

UINT8 bta_dm_authentication_complete_cback(BD_ADDR bd_addr, UINT8 *dev_class,
                                                   UINT8 *bd_name, int result) {
    tBTA_DM_AUTH_CMPL auth_cmpl;

    if (result) {
        bdcpy(auth_cmpl.bd_addr, bd_addr);
        memcpy(auth_cmpl.bd_name, bd_name, 0x1f);
        auth_cmpl.bd_name[0x1f] = 0;
        auth_cmpl.key_type = 0;
        auth_cmpl.key_present = 0;

        if (bta_dm_cb.p_sec_cback != NULL)
            bta_dm_cb.p_sec_cback(BTA_DM_AUTH_CMPL_EVT, (tBTA_DM_SEC *)&auth_cmpl);
    }
    return 0;
}

void bta_dm_local_addr_cback(void *p_result) {
    if (bta_dm_cb.p_sec_cback != NULL) {
        bta_dm_cb.p_sec_cback(BTA_DM_ENABLE_EVT, (tBTA_DM_SEC *)p_result);
    }
}
/* Start/stop periodic signal-strength polling; start=1 kicks the first read. */
void bta_dm_signal_strength(tBTA_DM_MSG *p_data) {
    tBTA_DM_API_SIG_STRENGTH *d = &p_data->sig_strength;
    if (d->start) {
        bta_dm_cb.signal_strength_mask = d->mask;
        bta_dm_cb.signal_strength_period = d->period;
        bta_dm_signal_strength_timer_cback(NULL);
    } else {
        bta_sys_stop_timer(&bta_dm_cb.signal_strength_timer);
    }
}

void bta_dm_signal_strength_timer_cback(void *p_tle) {
    UINT8 i;

    if (bta_dm_cb.signal_strength_mask & BTA_SIG_STRENGTH_RSSI_MASK) {
        for (i = 0; i < bta_dm_cb.device_list.count; i++) {
            BTM_ReadRSSI(bta_dm_cb.device_list.peer_device[i].peer_bdaddr, bta_dm_rssi_cback);
        }
    }
    if (bta_dm_cb.signal_strength_mask & BTA_SIG_STRENGTH_LINK_QUALITY_MASK) {
        for (i = 0; i < bta_dm_cb.device_list.count; i++) {
            BTM_ReadLinkQuality(bta_dm_cb.device_list.peer_device[i].peer_bdaddr,
                                bta_dm_link_quality_cback);
        }
    }
    if (bta_dm_cb.signal_strength_period != 0) {
        bta_dm_cb.signal_strength_timer.p_cback = bta_dm_signal_strength_timer_cback;
        bta_sys_start_timer(&bta_dm_cb.signal_strength_timer, 0,
                            bta_dm_cb.signal_strength_period * 1000);
    }
}
/* ACL database change callback: forward a BTA_DM_ACL_CHANGE_EVT message
   with the changed address and add/remove flag. */
void bta_dm_acl_change_cback(BD_ADDR p_bda, DEV_CLASS p_dc, BD_NAME p_bdn,
                             BD_FEATURES features, BOOLEAN is_new) {
    tBTA_DM_ACL_CHANGE *p_msg;

    p_msg = (tBTA_DM_ACL_CHANGE *)GKI_getbuf(sizeof(tBTA_DM_ACL_CHANGE));
    if (p_msg != NULL) {
        bdcpy(p_msg->bd_addr, p_bda);
        p_msg->is_new = is_new;
        p_msg->hdr.event = BTA_DM_ACL_CHANGE_EVT;
        bta_sys_sendmsg(p_msg);
    }
}
/* ACL up/down: track peer devices; if disable is pending, complete it. */
void bta_dm_acl_change(tBTA_DM_MSG *p_data) {
    tBTA_DM_SEC sec_event;
    UINT8 *p_bd_addr = p_data->acl_change.bd_addr;
    UINT8 i;

    if (p_data->acl_change.is_new != 0) {
        /* device connected */
        for (i = 0; i < bta_dm_cb.device_list.count; i++) {
            if (bdcmp(bta_dm_cb.device_list.peer_device[i].peer_bdaddr, p_bd_addr) == 0) {
                break;
            }
        }
        if (i == bta_dm_cb.device_list.count) {
            bdcpy(bta_dm_cb.device_list.peer_device[bta_dm_cb.device_list.count].peer_bdaddr, p_bd_addr);
            bta_dm_cb.device_list.count++;
        }
        bta_dm_cb.device_list.peer_device[i].conn_state = BTA_DM_CONNECTED;
        bta_dm_cb.device_list.peer_device[i].pref_role = 0;
        bdcpy(sec_event.link_up.bd_addr, p_bd_addr);
        bta_dm_cb.p_sec_cback(BTA_DM_LINK_UP_EVT, &sec_event);
    } else {
        /* device disconnected */
        for (i = 0; i < bta_dm_cb.device_list.count; i++) {
            if (bdcmp(bta_dm_cb.device_list.peer_device[i].peer_bdaddr, p_bd_addr) == 0) {
                while (i < bta_dm_cb.device_list.count) {
                    memcpy(&bta_dm_cb.device_list.peer_device[i], &bta_dm_cb.device_list.peer_device[i + 1],
                           sizeof(tBTA_DM_PEER_DEVICE));
                    i++;
                }
                break;
            }
        }
        bta_dm_cb.device_list.count--;
        if (bta_dm_search_cb.wait_disc != 0 &&
            bdcmp(bta_dm_search_cb.peer_bdaddr, p_bd_addr) == 0) {
            bta_dm_search_cb.wait_disc = 0;
            if (bta_dm_search_cb.sdp_results != 0) {
                if (appl_trace_level >= 4)
                    LogMsg_0(0x503, " timer stopped  ");
                bta_sys_stop_timer(&bta_dm_search_cb.search_timer);
                bta_dm_discover_next_device();
            }
        }
        if (bta_dm_cb.disabling != 0) {
            if (BTM_GetNumAclLinks() == 0) {
                bta_dm_cb.disabling = 0;
                bta_sys_stop_timer(&bta_dm_cb.disable_timer);
                bta_dm_cb.disable_timer.p_cback = bta_dm_disable_conn_down_timer_cback;
                bta_sys_start_timer(&bta_dm_cb.disable_timer, 0, 1000);
            }
        }
        bdcpy(sec_event.link_down.bd_addr, p_bd_addr);
        sec_event.link_down.status = (UINT8)btm_get_acl_disc_reason_code();
        bta_dm_cb.p_sec_cback(BTA_DM_LINK_DOWN_EVT, &sec_event);
    }
}

void bta_dm_disable_conn_down_timer_cback(void *p_tle) {
    (void)p_tle;
    bta_dm_cb.p_sec_cback(BTA_DM_DISABLE_EVT, NULL);
}
/* Target: us-802e3460 (0x6c): RSSI read result callback. Reports
   BTA_DM_SIG_STRENGTH_EVT when the read succeeded. */
void bta_dm_rssi_cback(void *p_result) {
    tBTM_RSSI_RESULTS *p_rssi = (tBTM_RSSI_RESULTS *)p_result;
    tBTA_DM_SIG_STRENGTH sig_strength;

    if (p_rssi->status == 0) {
        bdcpy(sig_strength.bd_addr, p_rssi->rem_bda);
        sig_strength.mask = BTA_SIG_STRENGTH_RSSI_MASK;
        sig_strength.rssi_value = p_rssi->rssi;
        bta_dm_cb.p_sec_cback(BTA_DM_SIG_STRENGTH_EVT, (tBTA_DM_SEC *)&sig_strength);
    }
}
/* Target: us-802e34cc (0x6c): link quality read result callback. Reports
   BTA_DM_SIG_STRENGTH_EVT when the read succeeded. */
void bta_dm_link_quality_cback(void *p_result) {
    tBTM_LINK_QUALITY_RESULTS *p_lq = (tBTM_LINK_QUALITY_RESULTS *)p_result;
    tBTA_DM_SIG_STRENGTH sig_strength;

    if (p_lq->status == 0) {
        bdcpy(sig_strength.bd_addr, p_lq->rem_bda);
        sig_strength.mask = BTA_SIG_STRENGTH_LINK_QUALITY_MASK;
        sig_strength.link_quality_value = p_lq->link_quality;
        bta_dm_cb.p_sec_cback(BTA_DM_SIG_STRENGTH_EVT, (tBTA_DM_SEC *)&sig_strength);
    }
}
/* L2CAP server compress callback: look up the peer and allocate compress
   memory via the co layer. Unused client/data pointers are accepted. */
UINT8 bta_dm_l2cap_server_compress_cback(
        BD_ADDR bd_addr, UINT8 server_id, UINT8 client_id,
        UINT8 *p_data, UINT32 data_len, UINT8 *p_data2,
        UINT32 data_len2, UINT8 **pp_memory,
        UINT32 *p_memory_size) {
    tBTA_DM_COMPRESS_SRVCS *p_srvc = bta_dm_compress_srvcs;
    tBTA_DM_COMPRESS_SRVCS *q_srvc = bta_dm_compress_srvcs;
    UINT8 result = 0;
    int i;

    for (i = 0; i < 5; i++, p_srvc++, q_srvc++) {
        if (p_srvc->in_use == 1 &&
            bdcmp(q_srvc->bd_addr, bd_addr) == 0) {
            if (appl_trace_level >= 4)
                LogMsg_1(0x503, "bta_dm_l2cap_server_compress_cback, BTA ID %d",
                         bta_dm_compress_srvcs[i].id);
            result = bta_dm_co_get_compress_memory(
                bta_dm_compress_srvcs[i].id, pp_memory, p_memory_size);
            break;
        }
    }
    return result;
}
void bta_dm_compress_cback(tBTA_SYS_CONN_STATUS status, UINT8 id, UINT8 app_id,
                           BD_ADDR peer_addr) {
    tBTA_DM_COMPRESS *p_cfg;
    UINT8 i;
    UINT8 j;
    UINT8 k;
    UINT8 found;

    if (status == BTA_SYS_CONN_OPEN) {
        UINT8 num;

        p_cfg = p_bta_dm_compress_cfg;
        num = p_cfg[0].app_id;
        for (i = 1; i <= num; i++) {
            if (p_cfg[i].app_id == app_id || p_cfg[i].app_id == BTA_ALL_APP_ID) {
                if (p_cfg[i].id == id && p_cfg[i].cfg == BTA_DM_COMPRESS_USE) {
                    found = 0;
                    for (j = 1; j <= p_cfg[0].app_id; j++) {
                        if (p_cfg[j].cfg == BTA_DM_COMPRESS_BLOCK) {
                            for (k = 0; k < bta_dm_conn_srvcs.count; k++) {
                                if (bta_dm_conn_srvcs.conn_srvc[k].id == p_cfg[j].id)
                                    found = 1;
                            }
                        }
                    }
                    if (!found) {
                        bta_dm_compress_srvcs[i - 1].app_id = app_id;
                        bta_dm_compress_srvcs[i - 1].id = id;
                        bdcpy(bta_dm_compress_srvcs[i - 1].bd_addr, peer_addr);
                        bta_dm_compress_srvcs[i - 1].in_use = 1;
                        if (appl_trace_level >= 4)
                            LogMsg_3(0x503,
                                     "bta_dm_compress_cback open app_id %d, BTA id %d, state %d",
                                     bta_dm_compress_srvcs[i - 1].app_id,
                                     bta_dm_compress_srvcs[i - 1].id,
                                     bta_dm_compress_srvcs[i - 1].in_use);
                    }
                    break;
                }
            }
        }
    } else if (status == BTA_SYS_CONN_CLOSE) {
        p_cfg = p_bta_dm_compress_cfg;
        for (i = 1; i <= p_cfg[0].app_id; i++) {
            if (p_cfg[i].app_id == app_id || p_cfg[i].app_id == BTA_ALL_APP_ID) {
                if (p_cfg[i].id == id) {
                    bta_dm_compress_srvcs[i - 1].in_use = 0;
                    if (appl_trace_level >= 4)
                        LogMsg_3(0x503,
                                 "bta_dm_compress_cback close app_id %d, BTA id %d, state %d",
                                 bta_dm_compress_srvcs[i - 1].app_id,
                                 bta_dm_compress_srvcs[i - 1].id,
                                 bta_dm_compress_srvcs[i - 1].in_use);
                    break;
                }
            }
        }
    }
}
/* Role-management callback: update peer policy from the RM config table. */
void bta_dm_rm_cback(tBTA_SYS_CONN_STATUS status, UINT8 id, UINT8 app_id,
                     BD_ADDR peer_addr) {
    tBTA_DM_RM *p_cfg;
    UINT8 i;
    UINT8 j;
    if (status == BTA_SYS_CONN_OPEN) {
        for (i = 0; i < bta_dm_cb.device_list.count; i++) {
            if (bdcmp(bta_dm_cb.device_list.peer_device[i].peer_bdaddr, peer_addr) == 0) {
                bta_dm_cb.device_list.peer_device[i].conn_state = BTA_DM_CONNECTED;
                p_cfg = p_bta_dm_rm_cfg;
                j = 1;
                while (j <= p_cfg[0].app_id) {
                    if (p_cfg[j].app_id == app_id || p_cfg[j].app_id == BTA_ALL_APP_ID) {
                        if (p_cfg[j].id == id) {
                            UINT8 cfg_val = p_cfg[j].cfg;
                            if (cfg_val > bta_dm_cb.device_list.peer_device[i].pref_role) {
                                bta_dm_cb.device_list.peer_device[i].pref_role = cfg_val;
                            }
                            break;
                        }
                    }
                    j++;
                }
                break;
            }
        }
    }
}
void bta_dm_keep_acl(tBTA_DM_MSG *p_data) {
    bta_dm_cb.keep_acl = (UINT8)p_data->hdr.layer_specific;

    if (bta_dm_cb.keep_acl != 0) {
        L2CA_SetIdleTimeoutByBdAddr((UINT8 *)BT_BD_ANY, 0xffff);
        L2CA_SetIdleTimeout(0, 0xffff, 1);
    } else {
        L2CA_SetIdleTimeoutByBdAddr((UINT8 *)BT_BD_ANY, 2);
        L2CA_SetIdleTimeout(0, 2, 1);
    }
}
void bta_dm_immediate_disable(void) {
    bta_dm_cb.p_sec_cback(BTA_DM_DISABLE_EVT, NULL);
}

void bta_dm_reset_complete(void) {}
/* Send an HCI reset: mark reset pending, disable scanning until the reset
   completes, then ask BTM to send the reset command. */
void bta_dm_send_hci_reset(tBTA_DM_MSG *p_data) {
    void *p_buf;

    bta_sys_cb.immediate_disable = TRUE;
    p_buf = GKI_getpoolbuf(2);
    if (p_buf != NULL) {
        btsnd_hcic_write_scan_enable(p_buf, 0);
    }
    BTM_SendHciReset(bta_dm_reset_complete);
}

// Retail data owned by this TU (link undefineds; contents from the retail
// split object). .rodata order matches retail: uuid table, btm table,
// security block (nm offsets 0x00/0x30/0x90).
const UINT16 bta_service_id_to_uuid_lkup_tbl[24] = {
    0x1200, 0x1101, 0x1103, 0x1111, 0x1102, 0x1108, 0x111e, 0x1105,
    0x1106, 0x1109, 0x1110, 0x1104, 0x1118, 0x111b, 0x1115, 0x1116,
    0x1117, 0x112d, 0x110b, 0x110e, 0x1124, 0x1304, 0x112f, 0x0000,
};
const UINT32 bta_service_id_to_btm_srv_id_lkup_tbl[24] = {
    0x00000000,
    0x00000001,
    0x00000003,
    0x0000000b,
    0x00000002,
    0x0000000c,
    0x0000001d,
    0x00000006,
    0x00000007,
    0x00000009,
    0x0000000a,
    0x00000004,
    0x00000016,
    0x00000023,
    0x00000019,
    0x0000001b,
    0x0000001a,
    0x00000028,
    0x00000025,
    0x00000027,
    0x00000020,
    0x00000025,
    0x0000002c,
    0x00000000,
};
const tBTM_APPL_INFO bta_security = {
    bta_dm_authorize_cback,
    bta_dm_pin_cback,
    bta_dm_new_link_key_cback,
    bta_dm_link_key_request_cback,
    bta_dm_authentication_complete_cback,
    NULL
};
tBTA_DM_COMPRESS_SRVCS bta_dm_compress_srvcs[5];
