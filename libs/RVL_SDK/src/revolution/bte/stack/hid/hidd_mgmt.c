/* hidd_mgmt.c - HID device: connection management */

#include <types.h>

#include "revolution/BTE/stack/hid/hidd_int.h"

tHIDD_CB hd_cb;

/******************************************************************************
 *
 * Function:     hidd_proc_repage_timeout
 *
 * Description:  Timeout handler for HID device re-paging. Increments the
 *               retry count and attempts to re-initiate the HID connection.
 *               If the attempt fails and the retry budget (15) is exhausted,
 *               notifies the application via callback (event=1). Otherwise
 *               arms a short timer for another retry. On success notifies
 *               the application (event=2) with the current retry count.
 *
 * Returns:      void
 *
 ******************************************************************************/
void hidd_proc_repage_timeout(TIMER_LIST_ENT *p_tle)
{
    HIDD_TRACE_DEBUG0("hidd_proc_repage_timeout");

    hd_cb.conn_tries++;

    if (hidd_conn_initiate() != HID_SUCCESS)
    {
        /* Connection re-initiation failed. */
        if (hd_cb.conn_tries > 15)
        {
            hd_cb.state = HID_DEV_NO_CONN;
            hd_cb.app_cback(1, 0, 0);
        }
        else
        {
            btu_start_timer(&hd_cb.conn.timer_entry, BTU_TTYPE_USER_FUNC, 1);
        }
    }
    else
    {
        /* Connection re-initiation succeeded (or was already in progress). */
        hd_cb.app_cback(2, hd_cb.conn_tries, 0);
    }
}
