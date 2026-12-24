/* sdp_server.c - SDP server (BTE stack)
 *
 * Answers the service search, service attribute and combined requests of a peer
 * device from the local records.
 */

#include <types.h>
#include <string.h>

#include "revolution/BTE/stack/sdp/sdp_int.h"

#define SDP_LIST_SIZE_LEFT(p_ccb, p) (UINT16)(SDP_MAX_LIST_BYTE_COUNT - (UINT16)((p) - (p_ccb)->rsp_list))

char SDP_str_unknown_pdu[] = "SDP - server got unknown PDU: 0x%x";
char SDP_str_no_buf[] = "SDP - no buf for search rsp";

static void process_service_search(tCONN_CB *p_ccb, UINT16 trans_num,
                                   UINT16 param_len, UINT8 *p_req, UINT8 *p_req_end);
static void process_service_attr_req(tCONN_CB *p_ccb, UINT16 trans_num,
                                     UINT16 param_len, UINT8 *p_req, UINT8 *p_req_end);
static void process_service_search_attr_req(tCONN_CB *p_ccb, UINT16 trans_num,
                                            UINT16 param_len, UINT8 *p_req,
                                            UINT8 *p_req_end);

/*******************************************************************************
**
** Function         sdp_server_handle_client_req
**
** Description      This function is called when a client request is received.
**
*******************************************************************************/
void sdp_server_handle_client_req(tCONN_CB *p_ccb, BT_HDR *p_msg)
{
    UINT8 *p_req;
    UINT8 *p_req_end;
    UINT8 pdu_id;
    UINT16 trans_num;
    UINT16 param_len;

    p_req = (UINT8 *)(p_msg + 1) + p_msg->offset;
    p_req_end = p_req + p_msg->len;

    /* Start the inactivity timer */
    btu_start_timer(&p_ccb->timer_entry, BTU_TTYPE_SDP, SDP_INACT_TIMEOUT);

    pdu_id = *p_req++;
    trans_num = (UINT16)(((UINT16)(*p_req) << 8) + *(p_req + 1));
    p_req += 2;
    param_len = (UINT16)(((UINT16)(*p_req) << 8) + *(p_req + 1));
    p_req += 2;

    /* Check that the packet length is valid */
    if ((p_req + param_len) > p_req_end) {
        sdpu_build_n_send_error(p_ccb, trans_num, SDP_INVALID_PDU_SIZE, NULL);
        return;
    }

    switch (pdu_id) {
    case SDP_PDU_SERVICE_SEARCH_REQ:
        process_service_search(p_ccb, trans_num, param_len, p_req, p_req_end);
        break;

    case SDP_PDU_SERVICE_ATTR_REQ:
        process_service_attr_req(p_ccb, trans_num, param_len, p_req, p_req_end);
        break;

    case SDP_PDU_SERVICE_SEARCH_ATTR_REQ:
        process_service_search_attr_req(p_ccb, trans_num, param_len, p_req, p_req_end);
        break;

    default:
        sdpu_build_n_send_error(p_ccb, trans_num, SDP_INVALID_REQ_SYNTAX, NULL);
        SDP_TRACE_WARNING1(SDP_str_unknown_pdu, pdu_id);
        break;
    }
}

/*******************************************************************************
**
** Function         process_service_search
**
** Description      This function handles a service search request.
**
*******************************************************************************/
static void process_service_search(tCONN_CB *p_ccb, UINT16 trans_num,
                                   UINT16 param_len, UINT8 *p_req, UINT8 *p_req_end)
{
    UINT16 max_handles;
    UINT16 max_recs;
    UINT16 rem_handles;
    UINT16 start_rec;
    UINT16 num_handles;
    UINT16 xx;
    tSDP_RECORD *p_rec = NULL;
    UINT32 handles[SDP_MAX_RECORDS];
    tSDP_UUID_SEQ uid_seq;
    BT_HDR *p_buf;
    UINT8 *p_rsp;
    UINT8 *p_rsp_start;
    UINT8 *p_param_len;
    UINT8 cont = 0;

    /* Extract the UUID sequence to search for */
    p_req = sdpu_extract_uid_seq(p_req, param_len, &uid_seq);
    if (p_req == NULL || uid_seq.num_uids == 0) {
        sdpu_build_n_send_error(p_ccb, trans_num, SDP_INVALID_REQ_SYNTAX, NULL);
        return;
    }

    /* Get the maximum handles to return */
    max_handles = (UINT16)(((UINT16)(*p_req) << 8) + *(p_req + 1));
    p_req += 2;
    if (max_handles > SDP_MAX_RECORDS)
        max_handles = SDP_MAX_RECORDS;

    /* Now, find all the matching records in the database */
    for (num_handles = 0; num_handles < max_handles; ) {
        p_rec = sdp_db_service_search(p_rec, &uid_seq);
        if (p_rec)
            handles[num_handles++] = p_rec->record_handle;
        else
            break;
    }

    /* Check for a continuation state */
    if (*p_req) {
        if (*p_req++ != SDP_CONTINUATION_LEN) {
            sdpu_build_n_send_error(p_ccb, trans_num, SDP_INVALID_CONT_STATE, NULL);
            return;
        }

        start_rec = (UINT16)(((UINT16)*p_req << 8) + *(p_req + 1));
        p_req += 2;
        if (start_rec != p_ccb->cont_offset) {
            sdpu_build_n_send_error(p_ccb, trans_num, SDP_INVALID_CONT_STATE, NULL);
            return;
        }

        rem_handles = (UINT16)(num_handles - start_rec);
    } else {
        rem_handles = num_handles;
        start_rec = 0;
    }

    /* Work out how many records fit in one response */
    max_recs = (UINT16)((p_ccb->rem_mtu_size - 12) / 4);
    if (rem_handles <= max_recs) {
        max_recs = rem_handles;
    } else {
        cont = 1;
        p_ccb->cont_offset += max_recs;
    }

    p_buf = (BT_HDR *)GKI_getpoolbuf(SDP_POOL_ID);
    if (p_buf == NULL) {
        SDP_TRACE_ERROR0(SDP_str_no_buf);
        return;
    }

    /* Build the response */
    p_buf->offset = L2CAP_MIN_OFFSET;
    p_rsp_start = (UINT8 *)(p_buf + 1) + p_buf->offset;
    p_rsp = p_rsp_start;

    *p_rsp++ = SDP_PDU_SERVICE_SEARCH_RSP;
    *p_rsp++ = (UINT8)(trans_num >> 8);
    *p_rsp++ = (UINT8)trans_num;

    p_param_len = p_rsp;
    p_rsp += 2;

    *p_rsp++ = (UINT8)(num_handles >> 8);
    *p_rsp++ = (UINT8)num_handles;
    *p_rsp++ = (UINT8)(max_recs >> 8);
    *p_rsp++ = (UINT8)max_recs;

    /* Copy the record handles into the response */
    for (xx = start_rec; xx < start_rec + max_recs; xx++) {
        *p_rsp++ = (UINT8)(handles[xx] >> 24);
        *p_rsp++ = (UINT8)(handles[xx] >> 16);
        *p_rsp++ = (UINT8)(handles[xx] >> 8);
        *p_rsp++ = (UINT8)handles[xx];
    }

    /* Append the continuation state */
    if (cont) {
        *p_rsp++ = SDP_CONTINUATION_LEN;
        *p_rsp++ = (UINT8)(p_ccb->cont_offset >> 8);
        *p_rsp++ = (UINT8)p_ccb->cont_offset;
    } else {
        *p_rsp++ = 0;
    }

    p_param_len[0] = (UINT8)(((UINT32)(p_rsp - p_param_len) - 2) >> 8);
    p_param_len[1] = (UINT8)((p_rsp - p_param_len) - 2);
    p_buf->len = (UINT16)(p_rsp - p_rsp_start);

    L2CA_DataWrite(p_ccb->connection_id, p_buf);
}

/*******************************************************************************
**
** Function         process_service_attr_req
**
** Description      This function handles a service attribute request.
**
*******************************************************************************/
static void process_service_attr_req(tCONN_CB *p_ccb, UINT16 trans_num,
                                     UINT16 param_len, UINT8 *p_req, UINT8 *p_req_end)
{
    UINT32 rec_handle;
    UINT16 max_list_len;
    tSDP_ATTR_SEQ attr_seq;
    UINT8 *p_rsp;
    UINT16 xx;
    UINT8 *p_param_len;
    tSDP_ATTRIBUTE *p_attr;
    UINT16 total_len;
    UINT8 *p_rsp_start;
    tSDP_RECORD *p_rec;
    BT_HDR *p_buf;

    UINT16 cont_check;
    int body_len;

    /* The record handle comes first */
    rec_handle = (((UINT32)(*p_req) << 24) + ((UINT32)*(p_req + 1) << 16)) +
                 ((UINT32)*(p_req + 3) + ((UINT32)*(p_req + 2) << 8));

    if ((p_req + 4) > p_req_end) {
        sdpu_build_n_send_error(p_ccb, trans_num, SDP_INVALID_SERV_REC_HDL, NULL);
        return;
    }

    /* Then the maximum attribute list length */
    max_list_len = (UINT16)(((UINT16)*(p_req + 4) << 8) + *(p_req + 5));
    if (max_list_len > (p_ccb->rem_mtu_size - 10))
        max_list_len = (UINT16)(p_ccb->rem_mtu_size - 10);

    /* Extract the attribute sequence */
    p_req = sdpu_extract_attr_seq(p_req + 6, param_len, &attr_seq);
    if (p_req == NULL || attr_seq.num_attr == 0 || p_req > p_req_end) {
        sdpu_build_n_send_error(p_ccb, trans_num, SDP_INVALID_REQ_SYNTAX, NULL);
        return;
    }

    /* Find the record in the database */
    p_rec = sdp_db_find_record(rec_handle);
    if (p_rec == NULL) {
        sdpu_build_n_send_error(p_ccb, trans_num, SDP_INVALID_SERV_REC_HDL, NULL);
        return;
    }

    /* Check for a continuation state */
    if (*p_req != 0) {
        if (*p_req != SDP_CONTINUATION_LEN) {
            sdpu_build_n_send_error(p_ccb, trans_num, SDP_INVALID_CONT_STATE, NULL);
            return;
        }

        cont_check = (UINT16)(((UINT16)p_req[1] << 8) + p_req[2]);
        if (cont_check != p_ccb->cont_offset) {
            sdpu_build_n_send_error(p_ccb, trans_num, SDP_INVALID_CONT_STATE, NULL);
            return;
        }
    } else {
        /* Build the attribute list into the connection buffer */
        p_ccb->cont_offset = 0;
        p_rsp = p_ccb->rsp_list + 3;

        for (xx = 0; xx < attr_seq.num_attr; xx++) {
            p_attr = sdp_db_find_attr_in_rec(p_rec, attr_seq.attr_entry[xx].start,
                                            attr_seq.attr_entry[xx].end);
            if (p_attr != NULL) {
                /* Make sure the attribute fits in the buffer */
                if (p_attr->len >
                    SDP_LIST_SIZE_LEFT(p_ccb, p_rsp) - 6)
                    break;

                p_rsp = sdpu_build_attrib_entry(p_rsp, p_attr);

                /* For a range, continue from the last attribute returned */
                if (attr_seq.attr_entry[xx].start != attr_seq.attr_entry[xx].end) {
                    attr_seq.attr_entry[xx].start = (UINT16)(p_attr->id + 1);
                    xx--;
                }
            }
        }

        /* Prepend the data element sequence header */
        total_len = (UINT16)(p_rsp - p_ccb->rsp_list);
        p_ccb->list_len = total_len;
        if (total_len > 0xFF) {
            p_ccb->rsp_list[0] = (DATA_ELE_SEQ_DESC_TYPE << 3) | SIZE_IN_NEXT_WORD;
            body_len = total_len;
            body_len -= 3;
            p_ccb->rsp_list[1] = (UINT8)(body_len >> 8);
            p_ccb->rsp_list[2] = (UINT8)body_len;
        } else {
            p_ccb->cont_offset = 1;
            p_ccb->rsp_list[1] = (DATA_ELE_SEQ_DESC_TYPE << 3) | SIZE_IN_NEXT_BYTE;
            p_ccb->rsp_list[2] = (UINT8)(total_len - 3);
            p_ccb->list_len = (UINT16)(total_len - 1);
        }
    }

    p_buf = (BT_HDR *)GKI_getpoolbuf(SDP_POOL_ID);
    if (p_buf == NULL) {
        SDP_TRACE_ERROR0(SDP_str_no_buf);
        return;
    }

    /* Build the response */
    p_buf->offset = L2CAP_MIN_OFFSET;
    p_rsp_start = (UINT8 *)(p_buf + 1) + p_buf->offset;
    p_rsp = p_rsp_start;

    *p_rsp++ = SDP_PDU_SERVICE_ATTR_RSP;
    *p_rsp++ = (UINT8)(trans_num >> 8);
    *p_rsp++ = (UINT8)trans_num;

    p_param_len = p_rsp;
    p_rsp += 2;

    if (p_ccb->list_len <= max_list_len)
        max_list_len = p_ccb->list_len;

    *p_rsp++ = (UINT8)(max_list_len >> 8);
    *p_rsp++ = (UINT8)max_list_len;

    memcpy(p_rsp, p_ccb->rsp_list + p_ccb->cont_offset, max_list_len);
    p_rsp += max_list_len;

    p_ccb->cont_offset = (UINT16)(p_ccb->cont_offset + max_list_len);
    p_ccb->list_len = (UINT16)(p_ccb->list_len - max_list_len);

    /* Append the continuation state */
    if (p_ccb->list_len != 0) {
        *p_rsp++ = SDP_CONTINUATION_LEN;
        *p_rsp++ = (UINT8)(p_ccb->cont_offset >> 8);
        *p_rsp++ = (UINT8)p_ccb->cont_offset;
    } else {
        *p_rsp++ = 0;
    }

    p_param_len[0] = (UINT8)(((UINT32)(p_rsp - p_param_len) - 2) >> 8);
    p_param_len[1] = (UINT8)((p_rsp - p_param_len) - 2);
    p_buf->len = (UINT16)(p_rsp - p_rsp_start);

    L2CA_DataWrite(p_ccb->connection_id, p_buf);
}

/*******************************************************************************
**
** Function         process_service_search_attr_req
**
** Description      This function handles a service search attribute request.
**
*******************************************************************************/
static void process_service_search_attr_req(tCONN_CB *p_ccb, UINT16 trans_num,
                                            UINT16 param_len, UINT8 *p_req,
                                            UINT8 *p_req_end)
{
    UINT8 *p_param_len;
    UINT16 max_list_len;
    UINT8 *p_rsp;
    UINT8 *p_rsp_start;
    UINT16 xx;
    tSDP_UUID_SEQ uid_seq;
    tSDP_ATTR_SEQ attr_seq;
    tSDP_ATTR_SEQ attr_seq_orig;
    tSDP_RECORD *p_rec;
    tSDP_ATTRIBUTE *p_attr;
    BT_HDR *p_buf;
    UINT8 truncated = 0;
    UINT8 *p_rec_start;
    UINT16 total_len;
    UINT16 cont_check;
    UINT16 rec_len;
    int body_len;
    /* Extract the UUID sequence to search for */
    p_req = sdpu_extract_uid_seq(p_req, param_len, &uid_seq);
    if (p_req == NULL || uid_seq.num_uids == 0) {
        sdpu_build_n_send_error(p_ccb, trans_num, SDP_INVALID_REQ_SYNTAX, NULL);
        return;
    }

    /* Get the maximum attribute list length */
    max_list_len = (UINT16)(((UINT16)(*p_req) << 8) + *(p_req + 1));
    if (max_list_len > (p_ccb->rem_mtu_size - 10))
        max_list_len = (UINT16)(p_ccb->rem_mtu_size - 10);

    /* Extract the attribute sequence */
    p_req = sdpu_extract_attr_seq(p_req + 2, param_len, &attr_seq);
    if (p_req == NULL || attr_seq.num_attr == 0) {
        sdpu_build_n_send_error(p_ccb, trans_num, SDP_INVALID_REQ_SYNTAX, NULL);
        return;
    }

    /* The attribute list is modified during the search; keep a copy */
    attr_seq_orig = attr_seq;

    /* Check for a continuation state */
    if (*p_req != 0) {
        if (*p_req != SDP_CONTINUATION_LEN) {
            sdpu_build_n_send_error(p_ccb, trans_num, SDP_INVALID_CONT_STATE, NULL);
            return;
        }

        cont_check = (UINT16)(((UINT16)p_req[1] << 8) + p_req[2]);
        if (cont_check != p_ccb->cont_offset) {
            sdpu_build_n_send_error(p_ccb, trans_num, SDP_INVALID_CONT_STATE, NULL);
            return;
        }
    } else {
        p_ccb->cont_offset = 0;
        p_rsp = p_ccb->rsp_list + 3;

        /* Build the attribute lists for every matching record */
        p_rec = sdp_db_service_search(NULL, &uid_seq);
        while (p_rec != NULL) {
            attr_seq = attr_seq_orig;
            p_rec_start = p_rsp;
            p_rsp += 3;

            for (xx = 0; xx < attr_seq.num_attr; xx++) {
                p_attr = sdp_db_find_attr_in_rec(p_rec, attr_seq.attr_entry[xx].start,
                                                 attr_seq.attr_entry[xx].end);
                if (p_attr != NULL) {
                    /* Make sure the attribute fits in the buffer */
                    if (p_attr->len >
                        SDP_LIST_SIZE_LEFT(p_ccb, p_rsp) - 6) {
                        truncated = 1;
                        break;
                    }

                    p_rsp = sdpu_build_attrib_entry(p_rsp, p_attr);

                    /* For a range, continue from the last attribute returned */
                    if (attr_seq.attr_entry[xx].start != attr_seq.attr_entry[xx].end) {
                        attr_seq.attr_entry[xx].start = (UINT16)(p_attr->id + 1);
                        xx--;
                    }
                }
            }

            if (truncated)
                break;

            /* Prepend the per-record data element sequence header */
            rec_len = (UINT16)(p_rsp - p_rec_start - 3);
            if (rec_len != 0) {
                p_rec_start[0] = (DATA_ELE_SEQ_DESC_TYPE << 3) | SIZE_IN_NEXT_WORD;
                p_rec_start[1] = (UINT8)(rec_len >> 8);
                p_rec_start[2] = (UINT8)rec_len;
            } else {
                p_rsp = p_rec_start;
            }

            p_rec = sdp_db_service_search(p_rec, &uid_seq);
        }

        /* Prepend the outer data element sequence header */
        total_len = (UINT16)(p_rsp - p_ccb->rsp_list);
        p_ccb->list_len = total_len;
        if (total_len > 0xFF) {
            p_ccb->rsp_list[0] = (DATA_ELE_SEQ_DESC_TYPE << 3) | SIZE_IN_NEXT_WORD;
            body_len = total_len;
            body_len -= 3;
            p_ccb->rsp_list[1] = (UINT8)(body_len >> 8);
            p_ccb->rsp_list[2] = (UINT8)body_len;
        } else {
            p_ccb->cont_offset = 1;
            p_ccb->rsp_list[1] = (DATA_ELE_SEQ_DESC_TYPE << 3) | SIZE_IN_NEXT_BYTE;
            p_ccb->rsp_list[2] = (UINT8)(total_len - 3);
            p_ccb->list_len = (UINT16)(total_len - 1);
        }
    }

    p_buf = (BT_HDR *)GKI_getpoolbuf(SDP_POOL_ID);
    if (p_buf == NULL) {
        SDP_TRACE_ERROR0(SDP_str_no_buf);
        return;
    }

    /* Build the response */
    p_buf->offset = L2CAP_MIN_OFFSET;
    p_rsp_start = (UINT8 *)(p_buf + 1) + p_buf->offset;
    p_rsp = p_rsp_start;

    *p_rsp++ = SDP_PDU_SERVICE_SEARCH_ATTR_RSP;
    *p_rsp++ = (UINT8)(trans_num >> 8);
    *p_rsp++ = (UINT8)trans_num;

    p_param_len = p_rsp;
    p_rsp += 2;

    if (p_ccb->list_len <= max_list_len)
        max_list_len = p_ccb->list_len;

    *p_rsp++ = (UINT8)(max_list_len >> 8);
    *p_rsp++ = (UINT8)max_list_len;

    memcpy(p_rsp, p_ccb->rsp_list + p_ccb->cont_offset, max_list_len);
    p_rsp += max_list_len;

    p_ccb->cont_offset = (UINT16)(p_ccb->cont_offset + max_list_len);
    p_ccb->list_len = (UINT16)(p_ccb->list_len - max_list_len);

    /* Append the continuation state */
    if (p_ccb->list_len != 0) {
        *p_rsp++ = SDP_CONTINUATION_LEN;
        *p_rsp++ = (UINT8)(p_ccb->cont_offset >> 8);
        *p_rsp++ = (UINT8)p_ccb->cont_offset;
    } else {
        *p_rsp++ = 0;
    }

    p_param_len[0] = (UINT8)(((UINT32)(p_rsp - p_param_len) - 2) >> 8);
    p_param_len[1] = (UINT8)((p_rsp - p_param_len) - 2);
    p_buf->len = (UINT16)(p_rsp - p_rsp_start);

    L2CA_DataWrite(p_ccb->connection_id, p_buf);
}
