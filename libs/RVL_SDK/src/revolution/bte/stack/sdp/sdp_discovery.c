/* sdp_discovery.c - SDP client (BTE stack)
 *
 * Searches the services of a peer device and keeps the answer in the discovery
 * database of the caller.
 */

#include <types.h>
#include <string.h>

#include "revolution/BTE/stack/sdp/sdp_int.h"

void sdp_snd_service_search_req(tCONN_CB *p_ccb, UINT8 cont_len, UINT8 *p_cont);
void process_service_search_rsp(tCONN_CB *p_ccb, UINT8 *p_reply, UINT16 len);
void process_service_attr_rsp(tCONN_CB *p_ccb, UINT8 *p_reply, UINT16 len);
void process_service_search_attr_rsp(tCONN_CB *p_ccb, UINT8 *p_reply, UINT16 len);
UINT8 *save_attr_seq(tCONN_CB *p_ccb, UINT8 *p, UINT8 *p_msg_end);
UINT8 *sdpu_build_uuid_seq(UINT8 *p_out, UINT16 num_uuids, tSDP_UUID *p_uuid_list);
tSDP_DISC_REC *add_record(tSDP_DISCOVERY_DB *p_db, BD_ADDR p_bda);
UINT8 *add_attr(UINT8 *p, tSDP_DISCOVERY_DB *p_db, tSDP_DISC_REC *p_rec,
                UINT16 attr_id, tSDP_DISC_ATTR *p_parent_attr, UINT8 nest_level);

UINT8 *sdpu_build_uuid_seq(UINT8 *p_out, UINT16 num_uuids, tSDP_UUID *p_uuid_list)
{
    UINT16 xx;
    UINT8 *p_len;

    /* First thing is the data element header */
    UINT8_TO_BE_STREAM(p_out, (DATA_ELE_SEQ_DESC_TYPE << 3) | SIZE_IN_NEXT_BYTE);

    /* Remember where the length goes. Leave space for it. */
    p_len = p_out;
    p_out += 1;

    /* Now, loop through and put in all the UUID(s) */
    for (xx = 0; xx < num_uuids; xx++, p_uuid_list++) {
        if (p_uuid_list->len == LEN_UUID_16) {
            /* 16-bit UUID */
            UINT8_TO_BE_STREAM(p_out, (UUID_DESC_TYPE << 3) | SIZE_TWO_BYTES);
            UINT16_TO_BE_STREAM(p_out, p_uuid_list->uu.uuid16);
        } else if (p_uuid_list->len == LEN_UUID_32) {
            /* 32-bit UUID */
            UINT8_TO_BE_STREAM(p_out, (UUID_DESC_TYPE << 3) | SIZE_FOUR_BYTES);
            UINT32_TO_BE_STREAM(p_out, p_uuid_list->uu.uuid32);
        } else {
            /* 128-bit UUID */
            UINT8_TO_BE_STREAM(p_out, (UUID_DESC_TYPE << 3) | SIZE_SIXTEEN_BYTES);
            ARRAY_TO_BE_STREAM(p_out, p_uuid_list->uu.uuid128, p_uuid_list->len);
        }
    }

    /* Now, put in the length */
    xx = (UINT16)(p_out - p_len - 1);
    UINT8_TO_BE_STREAM(p_len, xx);

    return p_out;
}

void sdp_snd_service_search_req(tCONN_CB *p_ccb, UINT8 cont_len, UINT8 *p_cont)
{
    UINT8 *p;
    UINT8 *p_start;
    UINT8 *p_rsp_start;
    BT_HDR *p_buf;

    /* Service search PDU */
    p_buf = (BT_HDR *)GKI_getpoolbuf(SDP_POOL_ID);
    if (p_buf == NULL) {
        sdp_disconnect(p_ccb, SDP_NO_RESOURCES);
        return;
    }

    p_buf->offset = L2CAP_MIN_OFFSET;
    p_rsp_start = (UINT8 *)(p_buf + 1) + p_buf->offset;
    p = p_rsp_start;

    /* First, build the header */
    *p++ = SDP_PDU_SERVICE_SEARCH_REQ;
    *p++ = (UINT8)(p_ccb->transaction_id >> 8);
    *p++ = (UINT8)p_ccb->transaction_id;
    p_ccb->transaction_id++;

    /* Remember where the parameter length goes */
    p_start = p;
    p += 2;

    /* Build the UUID sequence */
    p = sdpu_build_uuid_seq(p, p_ccb->p_db->num_uuid_filters,
                            p_ccb->p_db->uuid_filters);

    /* Add max service record count */
    *p++ = (UINT8)(sdp_cb.max_recs_per_search >> 8);
    *p++ = (UINT8)sdp_cb.max_recs_per_search;

    /* Add continuation state */
    *p++ = cont_len;
    if (cont_len && p_cont) {
        memcpy(p, p_cont, cont_len);
        p += cont_len;
    }

    /* Set the parameter length */
    p_start[0] = (UINT8)(((UINT32)(p - p_start - 2)) >> 8);
    p_start[1] = (UINT8)(p - p_start - 2);

    /* Set the SDP state */
    p_ccb->disc_state = SDP_DISC_WAIT_HANDLES;

    /* Set the length of the SDP data */
    p_buf->len = (UINT16)(p - p_rsp_start);

    /* Send the buffer */
    L2CA_DataWrite(p_ccb->connection_id, p_buf);

    /* Start the M2 timeout */
    btu_start_timer(&p_ccb->timer_entry, BTU_TTYPE_SDP, SDP_INACT_TIMEOUT);
}

void sdp_disc_connected(tCONN_CB *p_ccb)
{
    if (p_ccb->is_attr_search) {
        p_ccb->disc_state = SDP_DISC_WAIT_SEARCH_ATTR;
        process_service_search_attr_rsp(p_ccb, NULL, 0);
    } else {
        p_ccb->num_handles = 0;
        sdp_snd_service_search_req(p_ccb, 0, NULL);
    }
}

void sdp_disc_server_rsp(tCONN_CB *p_ccb, BT_HDR *p_msg)
{
    UINT32 len;
    UINT8 pdu_id;
    UINT8 err = TRUE;
    UINT8 *p;

    /* Stop the M2 timer */
    btu_stop_timer(&p_ccb->timer_entry);

    p = (UINT8 *)p_msg + p_msg->offset;
    pdu_id = p[8];

    len = p_msg->len - 1;
    p_msg->len = len;

    switch (pdu_id) {
    case SDP_PDU_SERVICE_SEARCH_RSP:
        if (p_ccb->disc_state == SDP_DISC_WAIT_HANDLES) {
            process_service_search_rsp(p_ccb, p + 9, len);
            err = FALSE;
        }
        break;

    case SDP_PDU_SERVICE_ATTR_RSP:
        if (p_ccb->disc_state == SDP_DISC_WAIT_ATTR) {
            process_service_attr_rsp(p_ccb, p + 9, len);
            err = FALSE;
        }
        break;

    case SDP_PDU_SERVICE_SEARCH_ATTR_RSP:
        if (p_ccb->disc_state == SDP_DISC_WAIT_SEARCH_ATTR) {
            process_service_search_attr_rsp(p_ccb, p + 9, len);
            err = FALSE;
        }
        break;
    }

    if (err) {
        SDP_TRACE_WARNING2("SDP - Unexp. PDU: %d in state: %d", pdu_id,
                     p_ccb->disc_state);
        sdp_disconnect(p_ccb, SDP_GENERIC_ERROR);
    }
}

void process_service_search_rsp(tCONN_CB *p_ccb, UINT8 *p_reply, UINT16 len)
{
    UINT16 num_handles;
    UINT16 xx;
    UINT8 *p = p_reply + 8;

    /* Number of records in this response */
    num_handles = (UINT16)((p_reply[6] << 8) + p_reply[7]);
    xx = p_ccb->num_handles;
    num_handles = (UINT16)(xx + num_handles);
    p_ccb->num_handles = num_handles;

    if (num_handles == 0) {
        SDP_TRACE_WARNING0("SDP - Rcvd ServiceSearchRsp, no matches");
        sdp_disconnect(p_ccb, SDP_NO_RECS_MATCH);
        return;
    }

    if (num_handles > sdp_cb.max_recs_per_search) {
        p_ccb->num_handles = sdp_cb.max_recs_per_search;
    }

    /* Copy the new handles into the connection block */
    for (; xx < p_ccb->num_handles; xx++) {
        BE_STREAM_TO_UINT32(p_ccb->handles[xx], p);
    }

    if (*p) {
        if (*p > SDP_MAX_CONTINUATION_LEN) {
            sdp_disconnect(p_ccb, SDP_INVALID_CONT_STATE);
            return;
        }
        sdp_snd_service_search_req(p_ccb, *p, p + 1);
    } else {
        p_ccb->disc_state = SDP_DISC_WAIT_ATTR;
        process_service_attr_rsp(p_ccb, NULL, 0);
    }
}

void process_service_attr_rsp(tCONN_CB *p_ccb, UINT8 *p_reply, UINT16 len)
{
    UINT8 *p_start;
    UINT8 *p_param_len;
    UINT16 param_len;
    UINT16 list_byte_count;
    BOOLEAN cont_request_needed = FALSE;

    if (p_reply) {
        p_reply += 4;

        BE_STREAM_TO_UINT16(list_byte_count, p_reply);

        if (p_ccb->list_len + list_byte_count > SDP_MAX_LIST_BYTE_COUNT) {
            sdp_disconnect(p_ccb, SDP_INVALID_PDU_SIZE);
            return;
        }

        memcpy(&p_ccb->rsp_list[p_ccb->list_len], p_reply, list_byte_count);
        p_ccb->list_len += list_byte_count;
        p_reply += list_byte_count;

        if (*p_reply) {
            if (*p_reply > SDP_MAX_CONTINUATION_LEN) {
                sdp_disconnect(p_ccb, SDP_INVALID_CONT_STATE);
                return;
            }
            cont_request_needed = TRUE;
        } else {
            if (!save_attr_seq(p_ccb, p_ccb->rsp_list, p_ccb->rsp_list + p_ccb->list_len)) {
                sdp_disconnect(p_ccb, SDP_DB_FULL);
                return;
            }
            p_ccb->list_len = 0;
            p_ccb->cur_handle++;
        }
    }

    if (p_ccb->cur_handle < p_ccb->num_handles) {
        BT_HDR *p_msg = (BT_HDR *)GKI_getpoolbuf(SDP_POOL_ID);
        UINT8 *p;

        if (!p_msg) {
            sdp_disconnect(p_ccb, SDP_NO_RESOURCES);
            return;
        }

        p_msg->offset = L2CAP_MIN_OFFSET;
        p = p_start = (UINT8 *)(p_msg + 1) + L2CAP_MIN_OFFSET;

        UINT8_TO_BE_STREAM(p, SDP_PDU_SERVICE_ATTR_REQ);
        UINT16_TO_BE_STREAM(p, p_ccb->transaction_id);
        p_ccb->transaction_id++;

        p_param_len = p;
        p += 2;

        UINT32_TO_BE_STREAM(p, p_ccb->handles[p_ccb->cur_handle]);
        UINT16_TO_BE_STREAM(p, sdp_cb.max_attr_list_size);

        if (p_ccb->p_db->num_attr_filters)
            p = sdpu_build_attrib_seq(p, p_ccb->p_db->attr_filters,
                                      p_ccb->p_db->num_attr_filters);
        else
            p = sdpu_build_attrib_seq(p, NULL, 0);

        if (cont_request_needed) {
            memcpy(p, p_reply, *p_reply + 1);
            p += *p_reply + 1;
        } else {
            UINT8_TO_BE_STREAM(p, 0);
        }

        param_len = (UINT16)(p - p_param_len - 2);
        UINT16_TO_BE_STREAM(p_param_len, param_len);

        p_msg->len = (UINT16)(p - p_start);

        L2CA_DataWrite(p_ccb->connection_id, p_msg);

        btu_start_timer(&p_ccb->timer_entry, BTU_TTYPE_SDP, SDP_INACT_TIMEOUT);
    } else {
        sdp_disconnect(p_ccb, SDP_SUCCESS);
    }
}

void process_service_search_attr_rsp(tCONN_CB *p_ccb, UINT8 *p_reply, UINT16 len)
{
    UINT8 *p_param_len;
    UINT8 *p_frame;
    BT_HDR *p_msg;
    UINT8 *p;
    UINT8 *p_end;
    UINT16 param_len;
    BOOLEAN cont_request_needed = FALSE;
    UINT8 type_byte;
    UINT32 attr_len;

    if (p_reply) {
        param_len = (UINT16)((p_reply[4] << 8) + p_reply[5]);
        p_reply += 6;

        if (p_ccb->list_len + param_len > SDP_MAX_LIST_BYTE_COUNT) {
            sdp_disconnect(p_ccb, SDP_INVALID_PDU_SIZE);
            return;
        }

        memcpy(&p_ccb->rsp_list[p_ccb->list_len], p_reply, param_len);
        p_ccb->list_len += param_len;
        p_reply += param_len;

        if (*p_reply) {
            if (*p_reply > SDP_MAX_CONTINUATION_LEN) {
                sdp_disconnect(p_ccb, SDP_INVALID_CONT_STATE);
                return;
            }
            cont_request_needed = TRUE;
        }
    }

    if (cont_request_needed || !p_reply) {
        p_msg = (BT_HDR *)GKI_getpoolbuf(SDP_POOL_ID);

        if (p_msg == NULL) {
            sdp_disconnect(p_ccb, SDP_NO_RESOURCES);
            return;
        }

        p_msg->offset = L2CAP_MIN_OFFSET;
        p = p_frame = (UINT8 *)(p_msg + 1) + L2CAP_MIN_OFFSET;

        UINT8_TO_BE_STREAM(p, SDP_PDU_SERVICE_SEARCH_ATTR_REQ);
        UINT16_TO_BE_STREAM(p, p_ccb->transaction_id);
        p_ccb->transaction_id++;

        p_param_len = p;
        p += 2;

        p = sdpu_build_uuid_seq(p, p_ccb->p_db->num_uuid_filters,
                                p_ccb->p_db->uuid_filters);
        UINT16_TO_BE_STREAM(p, sdp_cb.max_attr_list_size);

        if (p_ccb->p_db->num_attr_filters) {
            p = sdpu_build_attrib_seq(p, p_ccb->p_db->attr_filters,
                                      p_ccb->p_db->num_attr_filters);
        } else {
            p = sdpu_build_attrib_seq(p, NULL, 0);
        }

        if (p_reply) {
            memcpy(p, p_reply, *p_reply + 1);
            p += *p_reply + 1;
        } else {
            UINT8_TO_BE_STREAM(p, 0);
        }

        param_len = (UINT16)(p - p_param_len - 2);
        UINT16_TO_BE_STREAM(p_param_len, param_len);

        p_msg->len = (UINT16)(p - p_frame);

        L2CA_DataWrite(p_ccb->connection_id, p_msg);

        btu_start_timer(&p_ccb->timer_entry, BTU_TTYPE_SDP, SDP_INACT_TIMEOUT);
    } else {
        p = p_ccb->rsp_list;
        type_byte = *p++;
        if ((type_byte >> 3) != DATA_ELE_SEQ_DESC_TYPE) {
            SDP_TRACE_WARNING1("SDP - Wrong type: 0x%02x in attr_rsp", type_byte);
            return;
        }
        p = sdpu_get_len_from_type(p, type_byte, &attr_len);
        p_end = p_ccb->rsp_list + p_ccb->list_len;
        if (p + attr_len != p_end) {
            sdp_disconnect(p_ccb, SDP_INVALID_CONT_STATE);
            return;
        }
        while (p < p_end) {
            p = save_attr_seq(p_ccb, p, p_ccb->rsp_list + p_ccb->list_len);
            if (p == NULL) {
                sdp_disconnect(p_ccb, SDP_DB_FULL);
                return;
            }
        }
        sdp_disconnect(p_ccb, SDP_SUCCESS);
    }
}

UINT8 *save_attr_seq(tCONN_CB *p_ccb, UINT8 *p, UINT8 *p_msg_end)
{
    UINT32 seq_len;
    UINT32 attr_len;
    UINT16 attr_id;
    UINT8 type;
    UINT8 *p_seq_end;
    tSDP_DISC_REC *p_rec;

    type = *p++;

    if (type >> 3 != DATA_ELE_SEQ_DESC_TYPE)
    {
        SDP_TRACE_WARNING1("SDP - Wrong type: 0x%02x in attr_rsp", type);
        return NULL;
    }

    p = sdpu_get_len_from_type(p, type, &seq_len);
    if (p + seq_len > p_msg_end)
    {
        SDP_TRACE_WARNING1("SDP - Bad len in attr_rsp %d", seq_len);
        return NULL;
    }

    p_rec = add_record(p_ccb->p_db, p_ccb->device_address);
    if (p_rec == NULL)
    {
        SDP_TRACE_WARNING0("SDP - DB full");
        return NULL;
    }

    p_seq_end = p + seq_len;

    while (p < p_seq_end)
    {
        type = *p++;
        p = sdpu_get_len_from_type(p, type, &attr_len);

        if (type >> 3 != UINT_DESC_TYPE || attr_len != 2)
        {
            SDP_TRACE_WARNING2("SDP - Bad type: 0x%02x or len: %d in attr_rsp", type,
                         attr_len);
            return NULL;
        }

        attr_id = (UINT16)((p[0] << 8) + p[1]);
        p += 2;

        p = add_attr(p, p_ccb->p_db, p_rec, attr_id,
                              NULL, 0);
        if (p == NULL)
        {
            SDP_TRACE_WARNING0("SDP - DB full");
            return NULL;
        }
    }

    return p;
}

tSDP_DISC_REC *add_record(tSDP_DISCOVERY_DB *p_db, BD_ADDR p_bda)
{
    tSDP_DISC_REC *p_rec;

    if (p_db->mem_free < sizeof(tSDP_DISC_REC))
        return NULL;

    p_rec = (tSDP_DISC_REC *) p_db->p_free_mem;
    p_db->p_free_mem += sizeof(tSDP_DISC_REC);
    p_db->mem_free   -= sizeof(tSDP_DISC_REC);

    p_rec->p_first_attr = NULL;
    p_rec->p_next_rec   = NULL;
    memcpy(p_rec->remote_bd_addr, p_bda, BD_ADDR_LEN);

    if (p_db->p_first_rec == NULL) {
        p_db->p_first_rec = p_rec;
    } else {
        tSDP_DISC_REC *p_rec1 = p_db->p_first_rec;
        while (p_rec1->p_next_rec != NULL)
            p_rec1 = p_rec1->p_next_rec;
        p_rec1->p_next_rec = p_rec;
    }

    return p_rec;
}

UINT8 *add_attr(UINT8 *p, tSDP_DISCOVERY_DB *p_db, tSDP_DISC_REC *p_rec,
                UINT16 attr_id, tSDP_DISC_ATTR *p_parent_attr, UINT8 nest_level)
{
    UINT32 size;
    tSDP_DISC_ATTR *p_attr;
    tSDP_DISC_ATTR *p_tail;
    UINT8 *p_end;
    UINT32 len;
    UINT16 type;
    UINT8 type_byte;
    UINT8 flag;
    UINT8 nest;
    UINT32 value;

    type_byte = *p;
    flag = nest_level & 0x80;
    nest = nest_level & 0x7F;
    p = sdpu_get_len_from_type(p + 1, type_byte, &len);
    len &= 0xFFF;
    type = (UINT8)((type_byte >> 3) & 0xF);

    size = (len > 4) ? len + 8 : 12;
    size = (size + 3) & ~3;
    if (p_db->mem_free < size) {
        return NULL;
    }

    p_attr = (tSDP_DISC_ATTR *)p_db->p_free_mem;
    p_attr->attr_id = attr_id;
    p_attr->attr_len_type = (UINT16)((UINT16)len | (type << 12));
    p_attr->p_next_attr = NULL;

    switch (type) {
    case NULL_DESC_TYPE:
        break;

    case UINT_DESC_TYPE:
        /* Embedded descriptor list: a 2-byte 0x0004 element announces a
           nested sequence; allocate the header here and recurse once. */
        if (flag != 0 && len == 2 &&
            (UINT16)((p[0] << 8) + p[1]) == 4) {
            p_db->p_free_mem += 12;
            p_db->mem_free -= 12;
            size = 0;
            p_end = p + 2 + len;
            if (nest >= MAX_NEST_LEVELS) {
                SDP_TRACE_ERROR0("SDP - attr nesting too deep");
                return p_end;
            }
            p = add_attr(p + 2, p_db, p_rec, 4, p_attr,
                             (UINT8)(nest + 1));
            break;
        }
        /* fall through to the UINT/2's-complement length switch */
    case TWO_COMP_INT_DESC_TYPE:
        switch (len) {
        case 1:
            p_attr->attr_value.v.u8 = p[0];
            p += 1;
            break;
        case 2:
            p_attr->attr_value.v.u16 =
                (UINT16)((p[0] << 8) + p[1]);
            p += 2;
            break;
        case 4:
            p_attr->attr_value.v.u32 =
                (UINT32)(((UINT32)p[0] << 24) + ((UINT32)p[1] << 16)) +
                (p[3] + (UINT32)((UINT32)p[2] << 8));
            p += 4;
            break;
        default:
            {
                UINT8 *p_dst = p_attr->attr_value.v.array;
                INT32 j;
                for (j = 0; j < (INT32)len; j++) {
                    *p_dst++ = *p++;
                }
            }
            break;
        }
        break;

    case UUID_DESC_TYPE:
        switch (len) {
        case 2:
            p_attr->attr_value.v.u16 =
                (UINT16)((p[0] << 8) + p[1]);
            p += 2;
            break;
        case 4:
            value = (UINT32)(((UINT32)p[0] << 24) +
                             ((UINT32)p[1] << 16)) +
                    (p[3] + (UINT32)((UINT32)p[2] << 8));
            p_attr->attr_value.v.u32 = value;
            p += 4;
            if (value < 0x10000) {
                len = 2;
                p_attr->attr_len_type = (UINT16)((type << 12) | len);
                p_attr->attr_value.v.u16 =
                    (UINT16)p_attr->attr_value.v.u32;
            }
            break;
        case 16:
            if (sdpu_is_base_uuid(p)) {
                if (p[0] == 0 && p[1] == 0) {
                    p_attr->attr_len_type =
                        (UINT16)((p_attr->attr_len_type & ~0x0FFF) | 2);
                    p_attr->attr_value.v.u16 =
                        (UINT16)((p[2] << 8) + p[3]);
                    p += 16;
                } else {
                    p_attr->attr_len_type =
                        (UINT16)((p_attr->attr_len_type & ~0x0FFF) | 4);
                    p_attr->attr_value.v.u32 =
                        (UINT32)(((UINT32)p[0] << 24) +
                                 ((UINT32)p[1] << 16)) +
                        (p[3] + (UINT32)((UINT32)p[2] << 8));
                    p += 16;
                }
            } else {
                UINT8 *p_dst = p_attr->attr_value.v.array;
                INT32 j;
                for (j = 0; j < (INT32)len; j++) {
                    *p_dst++ = *p++;
                }
            }
            break;
        default:
            SDP_TRACE_WARNING1("SDP - bad len in UUID attr: %d", len);
            return p + len;
        }
        break;

    case DATA_ELE_SEQ_DESC_TYPE:
    case DATA_ELE_ALT_DESC_TYPE:
        /* Data element sequence: allocate the header now, then parse the
           children into it recursively. */
        p_db->p_free_mem += 12;
        p_db->mem_free -= 12;
        size = 0;
        p_end = p + len;
        if (nest >= MAX_NEST_LEVELS) {
            SDP_TRACE_ERROR0("SDP - attr nesting too deep");
            return p_end;
        }
        if (flag != 0 || attr_id == ATTR_ID_ADDITION_PROTO_DESC_LISTS) {
            nest |= 0x80;
        }
        while (p < p_end) {
            p = add_attr(p, p_db, p_rec, 0, p_attr,
                             (UINT8)(nest + 1));
            if (p == NULL) {
                return NULL;
            }
        }
        break;

    case TEXT_STR_DESC_TYPE:
    case URL_DESC_TYPE:
        {
            UINT8 *p_dst = p_attr->attr_value.v.array;
            INT32 j;
            for (j = 0; j < (INT32)len; j++) {
                *p_dst++ = *p++;
            }
        }
        break;

    case BOOLEAN_DESC_TYPE:
        switch (len) {
        case 1:
            p_attr->attr_value.v.u8 = p[0];
            p += 1;
            break;
        default:
            SDP_TRACE_WARNING1("SDP - bad len in boolean attr: %d", len);
            return p + len;
        }
        break;
    }

    /* Account for the allocated size and link the new attribute into the
       parent record's attribute list (or the record's head when there is no
       parent). */
    p_db->p_free_mem += size;
    p_db->mem_free -= size;
    if (p_parent_attr == NULL) {
        if (p_rec->p_first_attr == NULL) {
            p_rec->p_first_attr = p_attr;
        } else {
            p_tail = p_rec->p_first_attr;
            while (p_tail->p_next_attr != NULL) {
                p_tail = p_tail->p_next_attr;
            }
            p_tail->p_next_attr = p_attr;
        }
    } else {
        if (p_parent_attr->attr_value.v.p_sub_attr == NULL) {
            p_parent_attr->attr_value.v.p_sub_attr = p_attr;
        } else {
            p_tail = p_parent_attr->attr_value.v.p_sub_attr;
            while (p_tail->p_next_attr != NULL) {
                p_tail = p_tail->p_next_attr;
            }
            p_tail->p_next_attr = p_attr;
        }
    }

    return p;
}
