// Decompiled: bta_dm_pm.c - BTA device management power management
// High-level C reconstruction of RVL_SDK/src/revolution/bte/bta/dm/bta_dm_pm

#include <string.h>

#include <revolution/BTE/gki/common/gki.h>
#include <revolution/BTE/bta/include/bd.h>
#include <revolution/BTE/stack/include/btm_api.h>
#include <revolution/BTE/include/bt_trace.h>
#include <revolution/BTE/bta/dm/bta_dm_int.h>

#define BTA_DM_PM_MODE_TIMER_ID_0   0
#define BTA_DM_PM_MODE_TIMER_ID_1   1
#define BTA_DM_PM_MODE_TIMER_ID_2   2
#define BTA_DM_PM_MODE_TIMER_ID_MAX BTA_DM_NUM_PM_TIMER

tBTA_DM_CONNECTED_SRVCS bta_dm_conn_srvcs;

void bta_dm_pm_cback(tBTA_SYS_CONN_STATUS status, UINT8 id, UINT8 app_id,
                            BD_ADDR peer_addr);
void bta_dm_pm_btm_cback(BD_ADDR bd_addr, tBTM_PM_STATUS status,
                                UINT16 value, UINT8 hci_status);
void bta_dm_pm_set_mode(BD_ADDR peer_addr, BOOLEAN timed_out);
void bta_dm_pm_timer_cback(void *p_tle);

void bta_dm_pm_timer(tBTA_DM_MSG *p_data) {
    bta_dm_pm_set_mode(p_data->pm_timer.bd_addr, 1);
}

void bta_dm_pm_btm_status(tBTA_DM_MSG *p_data)
{
    UINT8 i;

    /* stop the PM timer for this device if one is running */
    for (i = 0; i < BTA_DM_NUM_PM_TIMER; i++) {
        if (bta_dm_cb.pm_timer[i].in_use &&
            !bdcmp(bta_dm_cb.pm_timer[i].peer_bdaddr, p_data->pm_status.bd_addr)) {
            bta_sys_stop_timer(&bta_dm_cb.pm_timer[i].timer);
            bta_dm_cb.pm_timer[i].in_use = FALSE;
            break;
        }
    }

    switch (p_data->pm_status.status) {
    case BTM_PM_STS_ACTIVE:
        if (p_data->pm_status.hci_status != 0) {
            for (i = 0; i < bta_dm_cb.device_list.count; i++) {
                if (!bdcmp(bta_dm_cb.device_list.peer_device[i].peer_bdaddr,
                           p_data->pm_status.bd_addr)) {
                    if (bta_dm_cb.device_list.peer_device[i].pm_mode_attempted &
                        (BTA_DM_PM_PARK | BTA_DM_PM_SNIFF)) {
                        bta_dm_cb.device_list.peer_device[i].pm_mode_failed |=
                            (BTA_DM_PM_PARK | BTA_DM_PM_SNIFF) &
                            bta_dm_cb.device_list.peer_device[i].pm_mode_attempted;
                        bta_dm_pm_set_mode(p_data->pm_status.bd_addr, FALSE);
                    }
                    break;
                }
            }
        } else {
            bta_dm_pm_set_mode(p_data->pm_status.bd_addr, FALSE);
        }
        break;
    default:
        break;
    }
}

void bta_dm_pm_timer_cback(void *p_tle) {
    tBTA_DM_PM_TIMER *p_msg;
    unsigned char timer_id = BTA_DM_PM_MODE_TIMER_ID_0;
    tBTA_DM_CB *p_cb = &bta_dm_cb;

    if (p_cb->pm_timer[BTA_DM_PM_MODE_TIMER_ID_0].in_use &&
        (void *)&p_cb->pm_timer[BTA_DM_PM_MODE_TIMER_ID_0] == p_tle) {
        p_cb->pm_timer[BTA_DM_PM_MODE_TIMER_ID_0].in_use = FALSE;
    } else {
        timer_id = BTA_DM_PM_MODE_TIMER_ID_1;
        if (p_cb->pm_timer[BTA_DM_PM_MODE_TIMER_ID_1].in_use &&
            (void *)&p_cb->pm_timer[BTA_DM_PM_MODE_TIMER_ID_1] == p_tle) {
            p_cb->pm_timer[BTA_DM_PM_MODE_TIMER_ID_1].in_use = FALSE;
        } else {
            timer_id = BTA_DM_PM_MODE_TIMER_ID_2;
            if (p_cb->pm_timer[BTA_DM_PM_MODE_TIMER_ID_2].in_use &&
                (void *)&p_cb->pm_timer[BTA_DM_PM_MODE_TIMER_ID_2] == p_tle) {
                p_cb->pm_timer[BTA_DM_PM_MODE_TIMER_ID_2].in_use = FALSE;
            } else {
                timer_id = BTA_DM_PM_MODE_TIMER_ID_MAX;
            }
        }
    }

    if (timer_id != BTA_DM_PM_MODE_TIMER_ID_MAX) {
        if ((p_msg = (tBTA_DM_PM_TIMER *)GKI_getbuf(sizeof(tBTA_DM_PM_TIMER))) != NULL) {
            p_msg->hdr.event = BTA_DM_PM_TIMER_EVT;
            bdcpy(p_msg->bd_addr, bta_dm_cb.pm_timer[timer_id].peer_bdaddr);
            bta_sys_sendmsg(p_msg);
        }
    }
}

void bta_dm_pm_btm_cback(BD_ADDR bd_addr, tBTM_PM_STATUS status,
                         UINT16 value, UINT8 hci_status) {
    tBTA_DM_PM_BTM_STATUS *p_buf;

    if ((p_buf = (tBTA_DM_PM_BTM_STATUS *)GKI_getbuf(
             sizeof(tBTA_DM_PM_BTM_STATUS))) != NULL) {
        p_buf->hdr.event = BTA_DM_PM_BTM_STATUS_EVT;
        p_buf->status = status;
        p_buf->value = value;
        p_buf->hci_status = hci_status;
        bdcpy(p_buf->bd_addr, bd_addr);
        bta_sys_sendmsg(p_buf);
    }
}

void bta_dm_pm_set_mode(BD_ADDR bd_addr, BOOLEAN timed_out)
{
    UINT8 pm_action = BTA_DM_PM_NO_ACTION;
    UINT16 timeout = 0;
    UINT8 i;
    UINT8 j;
    UINT8 failed_pm = 0;
    tBTA_DM_PEER_DEVICE *p_peer_device = NULL;
    UINT8 allowed_modes = 0;
    UINT8 pref_modes = 0;

    if (!bta_dm_cb.device_list.count) {
        return;
    }

    /* find the peer device */
    for (i = 0; i < bta_dm_cb.device_list.count; i++) {
        if (!bdcmp(bta_dm_cb.device_list.peer_device[i].peer_bdaddr, bd_addr)) {
            p_peer_device = &bta_dm_cb.device_list.peer_device[i];
            failed_pm = p_peer_device->pm_mode_failed;
            break;
        }
    }

    if (p_peer_device == NULL) {
        return;
    }

    /* find all the services for this device and select the action */
    for (i = 0; i < bta_dm_conn_srvcs.count; i++) {
        if (!bdcmp(bta_dm_conn_srvcs.conn_srvc[i].peer_bdaddr, bd_addr)) {
            for (j = 1; j <= p_bta_dm_pm_cfg[0].app_id; j++) {
                if ((p_bta_dm_pm_cfg[j].id == bta_dm_conn_srvcs.conn_srvc[i].id) &&
                    ((p_bta_dm_pm_cfg[j].app_id == BTA_ALL_APP_ID) ||
                     (p_bta_dm_pm_cfg[j].app_id ==
                      bta_dm_conn_srvcs.conn_srvc[i].app_id))) {
                    break;
                }
            }

            allowed_modes |=
                p_bta_dm_pm_spec[p_bta_dm_pm_cfg[j].spec_idx].allow_mask;

            if (!(failed_pm &
                  p_bta_dm_pm_spec[p_bta_dm_pm_cfg[j].spec_idx]
                      .actn_tbl[bta_dm_conn_srvcs.conn_srvc[i].state][0]
                      .power_mode)) {
                pref_modes |=
                    p_bta_dm_pm_spec[p_bta_dm_pm_cfg[j].spec_idx]
                        .actn_tbl[bta_dm_conn_srvcs.conn_srvc[i].state][0]
                        .power_mode;

                if (p_bta_dm_pm_spec[p_bta_dm_pm_cfg[j].spec_idx]
                        .actn_tbl[bta_dm_conn_srvcs.conn_srvc[i].state][0]
                        .power_mode > pm_action) {
                    pm_action =
                        p_bta_dm_pm_spec[p_bta_dm_pm_cfg[j].spec_idx]
                            .actn_tbl[bta_dm_conn_srvcs.conn_srvc[i].state][0]
                            .power_mode;
                    timeout =
                        p_bta_dm_pm_spec[p_bta_dm_pm_cfg[j].spec_idx]
                            .actn_tbl[bta_dm_conn_srvcs.conn_srvc[i].state][0]
                            .timeout;
                }
            } else if (!(failed_pm &
                         p_bta_dm_pm_spec[p_bta_dm_pm_cfg[j].spec_idx]
                             .actn_tbl[bta_dm_conn_srvcs.conn_srvc[i].state][1]
                             .power_mode)) {
                pref_modes |=
                    p_bta_dm_pm_spec[p_bta_dm_pm_cfg[j].spec_idx]
                        .actn_tbl[bta_dm_conn_srvcs.conn_srvc[i].state][1]
                        .power_mode;

                if (p_bta_dm_pm_spec[p_bta_dm_pm_cfg[j].spec_idx]
                        .actn_tbl[bta_dm_conn_srvcs.conn_srvc[i].state][1]
                        .power_mode > pm_action) {
                    pm_action =
                        p_bta_dm_pm_spec[p_bta_dm_pm_cfg[j].spec_idx]
                            .actn_tbl[bta_dm_conn_srvcs.conn_srvc[i].state][1]
                            .power_mode;
                    timeout =
                        p_bta_dm_pm_spec[p_bta_dm_pm_cfg[j].spec_idx]
                            .actn_tbl[bta_dm_conn_srvcs.conn_srvc[i].state][1]
                            .timeout;
                }
            }
        }
    }

    if (pm_action & (BTA_DM_PM_PARK | BTA_DM_PM_SNIFF)) {
        if (!(allowed_modes & pm_action)) {
            pm_action =
                (allowed_modes & (BTA_DM_PM_PARK | BTA_DM_PM_SNIFF) &
                 pref_modes);

            if (pm_action == BTA_DM_PM_NO_ACTION) {
                timeout = 0;
            }
        }
    }

    if (!timed_out && timeout) {
        for (i = 0; i < BTA_DM_NUM_PM_TIMER; i++) {
            if (!bta_dm_cb.pm_timer[i].in_use) {
                bta_dm_cb.pm_timer[i].in_use = TRUE;
                bdcpy(bta_dm_cb.pm_timer[i].peer_bdaddr, bd_addr);
                bta_dm_cb.pm_timer[i].timer.p_cback = bta_dm_pm_timer_cback;
                bta_sys_start_timer(&bta_dm_cb.pm_timer[i].timer, 0, timeout);
                return;
            }
        }

        if (i == BTA_DM_NUM_PM_TIMER) {
            if (appl_trace_level >= 2) {
                LogMsg_0(0x501, "bta_dm_act no more pm timers");
            }
            return;
        }
    }

    if (pm_action == BTA_DM_PM_NO_ACTION) {
    } else if (pm_action == BTA_DM_PM_PARK) {
        tBTM_PM_MODE mode;

        p_peer_device->pm_mode_attempted = BTA_DM_PM_PARK;
        BTM_ReadPowerMode(bd_addr, &mode);
        if (mode != BTM_PM_MD_PARK) {
            BTM_SetPowerMode(bta_dm_cb.pm_id, bd_addr,
                             &p_bta_dm_pm_md[BTA_DM_PM_PARK_IDX]);
        }
    } else if (pm_action == BTA_DM_PM_SNIFF) {
        tBTM_PM_MODE mode;

        p_peer_device->pm_mode_attempted = BTA_DM_PM_SNIFF;
        BTM_ReadPowerMode(bd_addr, &mode);
        if (mode != BTM_PM_MD_SNIFF) {
            BTM_SetPowerMode(bta_dm_cb.pm_id, bd_addr,
                             &p_bta_dm_pm_md[BTA_DM_PM_SNIFF_IDX]);
        }
    } else if (pm_action == BTA_DM_PM_ACTIVE) {
        tBTM_PM_PWR_MD pm;

        pm.mode = BTM_PM_MD_ACTIVE;
        BTM_SetPowerMode(bta_dm_cb.pm_id, bd_addr, &pm);
    }
}

void bta_dm_pm_cback(tBTA_SYS_CONN_STATUS status, UINT8 id, UINT8 app_id,
                     BD_ADDR bd_addr) {
    tBTM_VERSION_INFO version;
    UINT8 i;
    UINT8 j;
    UINT8 k;

    /* Broadcom (0x000F) controller with HCI version < 3.0: clear the SCO
       link policy on SCO open/close. */
    if ((UINT8)BTM_ReadLocalVersion(&version) == BTM_SUCCESS &&
        version.manufacturer == 0x000F && version.hci_version < 0x03) {
        UINT16 link_policy;
        if (status == BTA_SYS_SCO_OPEN) {
            link_policy = bta_dm_cfg.policy_settings & 0x000B;
            BTM_SetLinkPolicy(bd_addr, &link_policy);
        } else if (status == BTA_SYS_SCO_CLOSE) {
            link_policy = bta_dm_cfg.policy_settings;
            BTM_SetLinkPolicy(bd_addr, &link_policy);
        }
    }

    /* find the PM config entry matching this service */
    i = 1;
    while (i <= p_bta_dm_pm_cfg->app_id) {
        if (p_bta_dm_pm_cfg[i].id == id &&
            (p_bta_dm_pm_cfg[i].app_id == BTA_ALL_APP_ID ||
             p_bta_dm_pm_cfg[i].app_id == app_id))
            break;
        i++;
    }
    if (i > p_bta_dm_pm_cfg->app_id)
        return;

    /* stop the PM timer for this device */
    for (k = 0; k < BTA_DM_NUM_PM_TIMER; k++) {
        if (bta_dm_cb.pm_timer[k].in_use != 0 &&
            !bdcmp(bta_dm_cb.pm_timer[k].peer_bdaddr, bd_addr)) {
            bta_sys_stop_timer(&bta_dm_cb.pm_timer[k].timer);
            bta_dm_cb.pm_timer[k].in_use = 0;
            break;
        }
    }

    if (p_bta_dm_pm_spec[p_bta_dm_pm_cfg[i].spec_idx]
            .actn_tbl[status][0].power_mode == BTA_DM_PM_NO_ACTION)
        return;

    /* find the service in the connected-services list */
    j = 0;
    while (j < bta_dm_conn_srvcs.count) {
        if (bta_dm_conn_srvcs.conn_srvc[j].id == id &&
            bta_dm_conn_srvcs.conn_srvc[j].app_id == app_id &&
            !bdcmp(bta_dm_conn_srvcs.conn_srvc[j].peer_bdaddr, bd_addr))
            break;
        j++;
    }

    if (p_bta_dm_pm_spec[p_bta_dm_pm_cfg[i].spec_idx]
            .actn_tbl[status][0].power_mode == BTA_DM_PM_NO_PREF) {
        /* no preference: drop the service from the list */
        if (j != bta_dm_conn_srvcs.count) {
            for (; j < bta_dm_conn_srvcs.count; j++) {
                memcpy(&bta_dm_conn_srvcs.conn_srvc[j].peer_bdaddr,
                       &bta_dm_conn_srvcs.conn_srvc[j + 1].peer_bdaddr,
                       sizeof(tBTA_DM_SRVCS));
            }
            bta_dm_conn_srvcs.count--;
        }
    } else {
        /* other actions: add the service if it is not yet listed */
        if (j == bta_dm_conn_srvcs.count) {
            if (bta_dm_conn_srvcs.count == BTA_DM_NUM_CONN_SRVS) {
                if (appl_trace_level >= 2) {
                    LogMsg_0(0x501,
                             "bta_dm_act no more connected service cbs");
                }
                return;
            }
            bta_dm_conn_srvcs.conn_srvc[j].id = id;
            bta_dm_conn_srvcs.conn_srvc[j].app_id = app_id;
            bdcpy(bta_dm_conn_srvcs.conn_srvc[j].peer_bdaddr, bd_addr);
            bta_dm_conn_srvcs.count++;
        }
    }

    /* clear the failed/attempted power-mode flags for this device */
    for (k = 0; k < bta_dm_cb.device_list.count; k++) {
        if (!bdcmp(bta_dm_cb.device_list.peer_device[k].peer_bdaddr, bd_addr)) {
            bta_dm_cb.device_list.peer_device[k].pm_mode_attempted = 0;
            bta_dm_cb.device_list.peer_device[k].pm_mode_failed = 0;
            break;
        }
    }

    bta_dm_conn_srvcs.conn_srvc[j].state = status;
    bta_dm_pm_set_mode(bd_addr, FALSE);
}

/* ---- bta_dm_pm_set_mode ------------------------------------------------ */
void bta_dm_disable_pm(void) {
    BTM_PmRegister(BTM_PM_DEREG, &bta_dm_cb.pm_id, NULL);
}

void bta_dm_init_pm(void) {
    memset(&bta_dm_conn_srvcs, 0, sizeof(bta_dm_conn_srvcs));

    /* register PM callbacks when PM entries are configured */
    if (p_bta_dm_pm_cfg->app_id) {
        bta_sys_pm_register(bta_dm_pm_cback);
        BTM_PmRegister(BTM_PM_REG_SET | BTM_PM_REG_NOTIF, &bta_dm_cb.pm_id,
                       bta_dm_pm_btm_cback);
    }
}
