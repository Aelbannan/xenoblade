/* gap_utils.c - GAP helpers and BTM callbacks
 *
 * The functions stand in reverse order: with -ipa off the compiler emits them
 * from the last one to the first.
 */

#include <string.h>

#include "revolution/BTE/stack/gap/gap_int.h"

tGAP_CB gap_cb;

void btm_cback(UINT16 index, void *p_msg);
void gap_find_addr_name_cb(tBTM_REMOTE_DEV_NAME *p);

UINT16 gap_convert_btm_status(tBTM_STATUS btm_status)
{
    switch (btm_status) {
    case BTM_SUCCESS:
        return BT_PASS;
    case BTM_CMD_STARTED:
        return GAP_CMD_INITIATED;
    case BTM_BUSY:
        return GAP_ERR_BUSY;
    case BTM_MODE_UNSUPPORTED:
    case BTM_ILLEGAL_VALUE:
        return GAP_ERR_ILL_PARM;
    case BTM_WRONG_MODE:
        return GAP_DEVICE_NOT_UP;
    case BTM_UNKNOWN_ADDR:
        return GAP_BAD_BD_ADDR;
    case BTM_DEVICE_TIMEOUT:
        return GAP_ERR_TIMEOUT;
    default:
        return GAP_ERR_PROCESSING;
    }
}

void gap_find_addr_inq_cb(tBTM_INQUIRY_CMPL *p)
{
    tGAP_FINDADDR_CB *p_cb = &gap_cb.findaddr_cb;
    tGAP_FINDADDR_RESULTS *p_result = &p_cb->results;
    UINT16 code;

    if (!p_cb->in_use)
        return;

    GAP_TRACE_EVENT2("   GAP: FindAddrByName Inq Cmpl Evt (Status 0x%04x, Result(s) %d)",
                 p->status, p->num_resp);

    if (p->status == BTM_SUCCESS)
    {
        p_result->status = GAP_DEVICE_DISCOVERY;
        if ((p_cb->p_cur_inq = BTM_InqDbFirst()) != NULL)
        {
            if (BTM_ReadRemoteDeviceName(p_cb->p_cur_inq->results.remote_bd_addr,
                                         (tBTM_CMPL_CB *)&gap_find_addr_name_cb) == BTM_CMD_STARTED)
            {
                return;
            }

            switch (p->status)
            {
            case BTM_SUCCESS:
                code = BT_PASS;
                break;
            case BTM_CMD_STARTED:
                code = GAP_CMD_INITIATED;
                break;
            case BTM_BUSY:
                code = GAP_ERR_BUSY;
                break;
            case BTM_MODE_UNSUPPORTED:
            case BTM_ILLEGAL_VALUE:
                code = GAP_ERR_ILL_PARM;
                break;
            case BTM_WRONG_MODE:
                code = GAP_DEVICE_NOT_UP;
                break;
            case BTM_UNKNOWN_ADDR:
                code = GAP_BAD_BD_ADDR;
                break;
            case BTM_DEVICE_TIMEOUT:
                code = GAP_ERR_TIMEOUT;
                break;
            default:
                code = GAP_ERR_PROCESSING;
                break;
            }
            p_result->status = code;
        }
        else
        {
            p_result->status = GAP_EOINQDB;
        }
    }
    else
    {
        switch (p->status)
        {
        case BTM_SUCCESS:
            code = BT_PASS;
            break;
        case BTM_CMD_STARTED:
            code = GAP_CMD_INITIATED;
            break;
        case BTM_BUSY:
            code = GAP_ERR_BUSY;
            break;
        case BTM_MODE_UNSUPPORTED:
        case BTM_ILLEGAL_VALUE:
            code = GAP_ERR_ILL_PARM;
            break;
        case BTM_WRONG_MODE:
            code = GAP_DEVICE_NOT_UP;
            break;
        case BTM_UNKNOWN_ADDR:
            code = GAP_BAD_BD_ADDR;
            break;
        case BTM_DEVICE_TIMEOUT:
            code = GAP_ERR_TIMEOUT;
            break;
        default:
            code = GAP_ERR_PROCESSING;
            break;
        }
        p_result->status = code;
    }

    if (p_cb->p_cback)
    {
        (*p_cb->p_cback)(GAP_EVT_FIND_ADDR_COMPLETE, p_result);
    }

    p_cb->in_use = FALSE;
    p_cb->p_cback = NULL;
}

void gap_find_addr_name_cb(tBTM_REMOTE_DEV_NAME *p)
{
    tGAP_FINDADDR_CB *p_cb = &gap_cb.findaddr_cb;
    tGAP_FINDADDR_RESULTS *p_result = &p_cb->results;

    if (!p_cb->in_use)
        return;

    if (p->status == BTM_SUCCESS)
    {
        GAP_TRACE_EVENT2("   GAP: FindAddrByName Rem Name Cmpl Evt (Status 0x%04x, Name [%s])",
                     p->status, p->remote_bd_name);

        if (!strncmp((char *)p_result->devname, (char *)p->remote_bd_name,
                     strlen((char *)p_result->devname)))
        {
            memcpy(p_result->bd_addr, p_cb->p_cur_inq->results.remote_bd_addr, BD_ADDR_LEN);
            p_result->status = BT_PASS;
        }
        else
        {
            if ((p_cb->p_cur_inq = BTM_InqDbNext(p_cb->p_cur_inq)) != NULL)
            {
                if (BTM_ReadRemoteDeviceName(p_cb->p_cur_inq->results.remote_bd_addr,
                                             (tBTM_CMPL_CB *)&gap_find_addr_name_cb) == BTM_CMD_STARTED)
                {
                    return;
                }
                else
                {
                    p_result->status = gap_convert_btm_status((tBTM_STATUS)p->status);
                }
            }
            else
            {
                p_result->status = GAP_EOINQDB;
            }
        }
    }
    else
    {
        GAP_TRACE_EVENT1("   GAP: FindAddrByName Rem Name Cmpl Evt (Status 0x%04x)",
                     p->status);
        p_result->status = gap_convert_btm_status((tBTM_STATUS)p->status);
    }

    if (p_cb->p_cback)
    {
        (*p_cb->p_cback)(GAP_EVT_FIND_ADDR_COMPLETE, p_result);
    }

    p_cb->in_use = FALSE;
    p_cb->p_cback = NULL;
}

void gap_btm_cback1(void *p_msg)
{
    btm_cback(1, p_msg);
}

void gap_btm_cback0(void *p_msg)
{

    btm_cback(0, p_msg);
}

void gap_inq_results_cb(tBTM_INQ_INFO *p_info)
{
    tBTM_INQ_RESULTS *p = &p_info->results;

    if (gap_cb.trace_level >= BT_TRACE_LEVEL_EVENT) {
        LogMsg_6(TRACE_CTRL_GENERAL | TRACE_LAYER_GAP | TRACE_ORG_STACK | TRACE_TYPE_EVENT,
                 "GAP Inquiry Results Callback (bdaddr [%02x%02x%02x%02x%02x%02x])",
                 (UINT32)p->remote_bd_addr[0], (UINT32)p->remote_bd_addr[1],
                 (UINT32)p->remote_bd_addr[2], (UINT32)p->remote_bd_addr[3],
                 (UINT32)p->remote_bd_addr[4], (UINT32)p->remote_bd_addr[5]);
        LogMsg_4(TRACE_CTRL_GENERAL | TRACE_LAYER_GAP | TRACE_ORG_STACK | TRACE_TYPE_EVENT,
                 "                             (COD [%02x%02x%02x], clkoff 0x%04x)",
                 (UINT32)p->dev_class[0], (UINT32)p->dev_class[1],
                 (UINT32)p->dev_class[2], (UINT32)p->clock_offset);
    }
}

void btm_cback(UINT16 index, void *p_msg)
{
    tGAP_CCB *p_ccb;

    if (index >= GAP_MAX_BLOCKS)
    {
        return;
    }

    p_ccb = &gap_cb.blk[index];
    if (!p_ccb->in_use)
    {
        return;
    }

    switch (p_ccb->event)
    {
    case 2: /* BTM_INQUIRY_COMPLETE_EVT */
    {
        tBTM_INQUIRY_CMPL *p = (tBTM_INQUIRY_CMPL *)p_msg;
        tGAP_INQ_CMPL inq;

        inq.num_resp = p->num_resp;
        inq.status = (p->status == BTM_SUCCESS) ? BT_PASS : GAP_ERR_PROCESSING;
        p_msg = &inq;

        GAP_TRACE_EVENT2("   GAP Inquiry Complete Event (Status 0x%04x, Result(s) %d)",
                     inq.status, inq.num_resp);
        break;
    }

    case 3: /* BTM_DISCOVERY_COMPLETE_EVT */
    {
        UINT16 result = *(UINT16 *)p_msg;

        if (result != 0)
        {
            GAP_TRACE_EVENT1("   GAP Discovery Complete Event(SDP Result: 0x%04x)", result);
        }
        else
        {
            GAP_TRACE_EVENT0("   GAP Discovery Successfully Completed");
        }
        break;
    }

    case 4: /* BTM_REMOTE_DEVICE_NAME_EVT */
    {
        tBTM_REMOTE_DEV_NAME *p = (tBTM_REMOTE_DEV_NAME *)p_msg;
        UINT16 code;

        switch ((UINT8)p->status)
        {
        case BTM_SUCCESS:
            code = BT_PASS;
            break;
        case BTM_CMD_STARTED:
            code = GAP_CMD_INITIATED;
            break;
        case BTM_BUSY:
            code = GAP_ERR_BUSY;
            break;
        case BTM_MODE_UNSUPPORTED:
        case BTM_ILLEGAL_VALUE:
            code = GAP_ERR_ILL_PARM;
            break;
        case BTM_WRONG_MODE:
            code = GAP_DEVICE_NOT_UP;
            break;
        case BTM_UNKNOWN_ADDR:
            code = GAP_BAD_BD_ADDR;
            break;
        case BTM_DEVICE_TIMEOUT:
            code = GAP_ERR_TIMEOUT;
            break;
        default:
            code = GAP_ERR_PROCESSING;
            break;
        }

        p->status = code;

        GAP_TRACE_EVENT1("   GAP Remote Name Complete Event (status 0x%04x)", code);
        break;
    }
    }

    if (p_ccb->p_cback)
    {
        p_ccb->p_cback(p_ccb->event, p_msg);
    }

    if (p_ccb)
    {
        p_ccb->p_cback = NULL;
        p_ccb->in_use = FALSE;
    }
}
