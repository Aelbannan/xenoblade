/* hidd_pm.c - HID device: power modes of the link */

#include <string.h>

#include "revolution/BTE/stack/hid/hidd_int.h"

static int hidd_pm_set_now(tBTM_PM_PWR_MD *p_params)
{
    UINT8 status;
    tBTM_PM_PWR_MD zero_md = {0};

    status = 0;

    if (hd_cb.pm_pending ||
        (p_params->mode == hd_cb.curr_mode &&
         (p_params->mode == BTM_PM_MD_ACTIVE ||
          (hd_cb.curr_interval >= p_params->min && hd_cb.curr_interval <= p_params->max))))
    {
        hd_cb.next_pm.mode = 0xFF;
        return 1;
    }

    switch (p_params->mode)
    {
    case BTM_PM_MD_ACTIVE:
        if (hd_cb.curr_mode == BTM_PM_MD_SNIFF)
        {
            status = BTM_SetPowerMode(BTM_PM_SET_ONLY_ID, hd_cb.host_addr, &zero_md);
            hd_cb.pm_pending = TRUE;
        }
        else if (hd_cb.curr_mode == BTM_PM_MD_PARK)
        {
            status = BTM_SetPowerMode(BTM_PM_SET_ONLY_ID, hd_cb.host_addr, &zero_md);
            hd_cb.pm_pending = TRUE;
        }
        break;

    case BTM_PM_MD_SNIFF:
        if (hd_cb.curr_mode != BTM_PM_MD_ACTIVE)
        {
            hidd_pm_set_now(&zero_md);
        }
        else
        {
            status = BTM_SetPowerMode(BTM_PM_SET_ONLY_ID, hd_cb.host_addr, p_params);
            hd_cb.pm_pending = TRUE;
        }
        break;

    case BTM_PM_MD_PARK:
        if (hd_cb.curr_mode != BTM_PM_MD_ACTIVE)
        {
            hidd_pm_set_now(&zero_md);
        }
        else
        {
            status = BTM_SetPowerMode(BTM_PM_SET_ONLY_ID, hd_cb.host_addr, p_params);
            hd_cb.pm_pending = TRUE;
        }
        break;
    }

    if (status <= 1)
        return 1;

    status += 0x37;
    if (hd_cb.app_cback != NULL)
        hd_cb.app_cback(4, hd_cb.is_idle, (UINT32)&status);

    return 0;
}

void hidd_pm_proc_mode_change(UINT8 hci_status, UINT8 mode, UINT16 interval)
{
    if (hd_cb.reg_flag == 0)
        return;

    hd_cb.pm_pending = FALSE;

    if (hci_status != 0)
    {
        if (hd_cb.app_cback != NULL)
            hd_cb.app_cback(4, hd_cb.is_idle, (UINT32)&hci_status);
        return;
    }

    hd_cb.curr_mode    = mode;
    hd_cb.curr_interval = interval;

    if (hd_cb.next_pm.mode != 0xFF)
    {
        /* Go on until the wanted mode is reached. */
        if (hd_cb.next_pm.mode != mode ||
            (hd_cb.next_pm.mode != BTM_PM_MD_ACTIVE &&
             (interval < hd_cb.next_pm.min || interval > hd_cb.next_pm.max)))
        {
            hidd_pm_set_now(&hd_cb.next_pm);
        }
        else
        {
            hd_cb.next_pm.mode = 0xFF;
        }
    }
    else
    {
        if (mode == 0)
        {
            memcpy(&hd_cb.next_pm, &hd_cb.active_pm, sizeof(hd_cb.next_pm));
            hidd_pm_set_now(&hd_cb.active_pm);
            hd_cb.is_idle = FALSE;
            hd_cb.idle_tle.param = (TIMER_PARAM_TYPE)&hidd_pm_inact_timeout;
            btu_start_timer(&hd_cb.idle_tle, BTU_TTYPE_USER_FUNC, 60);
        }
    }

    if (hd_cb.app_cback != NULL)
        hd_cb.app_cback(3, mode, (UINT32)&interval);
}

void hidd_pm_inact_timeout(TIMER_LIST_ENT *p_tle)
{
    memcpy(&hd_cb.next_pm, &hd_cb.idle_pm, sizeof(hd_cb.next_pm));
    hidd_pm_set_now(&hd_cb.idle_pm);
    hd_cb.is_idle = TRUE;
}
