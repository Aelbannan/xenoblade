/* sdp_utils.c - connection blocks, sequences and UUIDs of SDP (BTE stack) */

#include <types.h>
#include <string.h>

#include "revolution/BTE/stack/sdp/sdp_int.h"

/* The Bluetooth "base" UUID 00000000-0000-1000-8000-00805F9B34FB. */
const UINT8 sdp_base_uuid[LEN_UUID_128] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00,
                                           0x80, 0x00, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB};

/*******************************************************************************
**
** Function         sdpu_find_ccb_by_cid
**
** Description      Search the CCB table for an entry with the passed CID.
**
** Returns          CCB address if found, else NULL.
**
*******************************************************************************/
tCONN_CB *sdpu_find_ccb_by_cid (UINT16 cid)
{
    tCONN_CB *p_ccb;
    int xx;

    for (xx = 0, p_ccb = &sdp_cb.ccb[0]; xx < SDP_MAX_CONNECTIONS; xx++, p_ccb++)
    {
        if ((p_ccb->con_state != SDP_STATE_IDLE) && (p_ccb->connection_id == cid))
            return (p_ccb);
    }

    return (NULL);
}

/*******************************************************************************
**
** Function         sdpu_allocate_ccb
**
** Description      Allocate a new CCB.
**
** Returns          CCB address if OK, else NULL.
**
*******************************************************************************/
tCONN_CB *sdpu_allocate_ccb (void)
{
    tCONN_CB *p_ccb;
    UINT8 xx;

    for (xx = 0, p_ccb = &sdp_cb.ccb[0]; xx < SDP_MAX_CONNECTIONS; xx++, p_ccb++)
    {
        if (p_ccb->con_state == SDP_STATE_IDLE)
        {
            memset (p_ccb, 0, sizeof (tCONN_CB));
            p_ccb->timer_entry.param = (TIMER_PARAM_TYPE)p_ccb;
            return (p_ccb);
        }
    }

    return (NULL);
}

/*******************************************************************************
**
** Function         sdpu_release_ccb
**
** Description      Release a CCB.
**
** Returns          void
**
*******************************************************************************/
void sdpu_release_ccb (tCONN_CB *p_ccb)
{
    btu_stop_timer (&p_ccb->timer_entry);
    p_ccb->con_state = SDP_STATE_IDLE;
}

/*******************************************************************************
**
** Function         sdpu_build_attrib_seq
**
** Description      Build an attribute ID sequence from the passed list.
**                  If p_attr is NULL a single "all attributes" range is used.
**
** Returns          Pointer to the next free byte in the output buffer.
**
*******************************************************************************/
UINT8 *sdpu_build_attrib_seq (UINT8 *p_out, UINT16 *p_attr, UINT16 num_attrs)
{
    UINT16   xx;
    UINT16   seq_len;

    /* First thing is the data element sequence header. */
    if (p_attr != NULL)
        seq_len = num_attrs * 3;
    else
        seq_len = 5;

    if (seq_len > 255)
    {
        *p_out++ = (DATA_ELE_SEQ_DESC_TYPE << 3) | SIZE_IN_NEXT_WORD;
        *p_out++ = (UINT8)(seq_len >> 8);
        *p_out++ = (UINT8)seq_len;
    }
    else
    {
        *p_out++ = (DATA_ELE_SEQ_DESC_TYPE << 3) | SIZE_IN_NEXT_BYTE;
        *p_out++ = (UINT8)seq_len;
    }

    if (p_attr == NULL)
    {
        /* No attributes specified: return everything (0x0000 - 0xFFFF). */
        *p_out++ = (UINT_DESC_TYPE << 3) | SIZE_FOUR_BYTES;
        *p_out++ = 0;
        *p_out++ = 0;
        *p_out++ = 0xff;
        *p_out++ = 0xff;
    }
    else
    {
        for (xx = 0; xx < num_attrs; xx++)
        {
            *p_out++ = (UINT_DESC_TYPE << 3) | SIZE_TWO_BYTES;
            *p_out++ = (UINT8)(*p_attr >> 8);
            *p_out++ = (UINT8)*p_attr;
            p_attr++;
        }
    }

    return (p_out);
}

/*******************************************************************************
**
** Function         sdpu_build_attrib_entry
**
** Description      Build one attribute entry (attribute id + value).
**
** Returns          Pointer to the next free byte in the output buffer.
**
*******************************************************************************/
UINT8 *sdpu_build_attrib_entry (UINT8 *p_out, tSDP_ATTRIBUTE *p_attr)
{
    INT32    xx;
    UINT8   *p_data;

    /* First thing is the attribute ID (unsigned 16-bit integer). */
    *p_out++ = (UINT_DESC_TYPE << 3) | SIZE_TWO_BYTES;
    *p_out++ = (UINT8)(p_attr->id >> 8);
    *p_out++ = (UINT8)p_attr->id;

    switch (p_attr->type)
    {
    case TEXT_STR_DESC_TYPE:        /* These types carry an explicit length */
    case DATA_ELE_SEQ_DESC_TYPE:
    case DATA_ELE_ALT_DESC_TYPE:
    case URL_DESC_TYPE:
        *p_out++ = (UINT8)((p_attr->type << 3) | SIZE_IN_NEXT_BYTE);
        *p_out++ = (UINT8)p_attr->len;
        p_data = p_out;

        for (xx = 0; xx < (INT32)p_attr->len; xx++)
        {
            *p_data++ = p_attr->value_ptr[xx];
        }
        return (p_data);

    default:
        switch (p_attr->len)
        {
        case 1:
            *p_out++ = (UINT8)((p_attr->type << 3) | SIZE_ONE_BYTE);
            break;
        case 2:
            *p_out++ = (UINT8)((p_attr->type << 3) | SIZE_TWO_BYTES);
            break;
        case 4:
            *p_out++ = (UINT8)((p_attr->type << 3) | SIZE_FOUR_BYTES);
            break;
        case 8:
            *p_out++ = (UINT8)((p_attr->type << 3) | SIZE_EIGHT_BYTES);
            break;
        case 16:
            *p_out++ = (UINT8)((p_attr->type << 3) | SIZE_SIXTEEN_BYTES);
            break;
        default:
            *p_out++ = (UINT8)((p_attr->type << 3) | SIZE_IN_NEXT_BYTE);
            *p_out++ = (UINT8)p_attr->len;
            break;
        }
        p_data = p_out;

        for (xx = 0; xx < (INT32)p_attr->len; xx++)
        {
            *p_data++ = p_attr->value_ptr[xx];
        }
        return (p_data);
    }
}

/*******************************************************************************
**
** Function         sdpu_build_n_send_error
**
** Description      Build an SDP error response PDU and send it over L2CAP.
**
** Returns          void
**
*******************************************************************************/
void sdpu_build_n_send_error (tCONN_CB *p_ccb, UINT16 trans_num, UINT16 error_code,
                              char *p_error_text)
{
    UINT8   *p;
    UINT8   *p_start;
    UINT8   *p_len;
    BT_HDR  *p_buf;

    SDP_TRACE_WARNING2 ("SDP - sdpu_build_n_send_error  code: 0x%x  CID: 0x%x",
                  error_code, p_ccb->connection_id);

    /* Get a buffer to hold the response. */
    if ((p_buf = (BT_HDR *)GKI_getpoolbuf (L2CAP_CMD_POOL_ID)) == NULL)
    {
        SDP_TRACE_ERROR0 ("SDP - no buf for err msg");
        return;
    }

    p_buf->offset = L2CAP_MIN_OFFSET;
    p       = p_start = (UINT8 *)(p_buf + 1) + p_buf->offset;

    *p++ = SDP_PDU_ERROR_RESPONSE;
    *p++ = (UINT8)(trans_num >> 8);
    *p++ = (UINT8)trans_num;

    p_len   = p;                            /* error parameter length field */
    p   += 2;                               /* skip the parameter length */

    *p++ = (UINT8)(error_code >> 8);
    *p++ = (UINT8)error_code;

    /* Append the optional error text. */
    if (p_error_text != NULL)
    {
        int xx;

        for (xx = 0; xx < (int)strlen (p_error_text); xx++)
            *p++ = p_error_text[xx];
    }

    /* Fill in the lengths and send. */
    p_len[0]   = (UINT8)(((UINT32)(p - p_len - 2)) >> 8);
    p_len[1]   = (UINT8)(p - p_len - 2);
    p_buf->len = (UINT16)(p - p_start);

    L2CA_DataWrite (p_ccb->connection_id, p_buf);
}


/*******************************************************************************
**
** Function         sdpu_extract_uid_seq
**
** Description      Extract a UUID sequence (service search pattern) from a
**                  received PDU.
**
** Returns          Pointer to the byte after the sequence, or NULL on error.
**
*******************************************************************************/
UINT8 *sdpu_extract_uid_seq (UINT8 *p, UINT16 param_len, tSDP_UUID_SEQ *p_seq)
{
    UINT32   seq_len;
    INT32    uuid_len;
    UINT8    type;
    UINT8    size_code;
    int      xx;
    UINT8   *p_end;

    p_seq->num_uids = 0;

    /* The sequence header must be a data element sequence. */
    type      = *p++;
    size_code = type & 7;
    if ((UINT32)(type >> 3) != DATA_ELE_SEQ_DESC_TYPE)
        return (NULL);

    switch (size_code)
    {
    case SIZE_TWO_BYTES:
        seq_len = 2;
        break;
    case SIZE_FOUR_BYTES:
        seq_len = 4;
        break;
    case SIZE_SIXTEEN_BYTES:
        seq_len = 16;
        break;
    case SIZE_IN_NEXT_BYTE:
        seq_len = *p++;
        break;
    case SIZE_IN_NEXT_WORD:
        seq_len = (UINT16)((*p << 8) + *(p + 1));
        p += 2;
        break;
    case SIZE_IN_NEXT_LONG:
        seq_len = (UINT32)(*(p + 3)) + ((UINT32)(*(p + 2)) << 8) + ((UINT32)(*(p + 1)) << 16) + ((UINT32)(*p) << 24);
        p += 4;
        break;
    default:
        return (NULL);
    }

    if (seq_len >= param_len)
        return (NULL);

    p_end = p + seq_len;

    /* Now pull out each UUID element. */
    while (p < p_end)
    {
        type      = *p++;
        size_code = type & 7;
        if ((UINT32)(type >> 3) != UUID_DESC_TYPE)
            return (NULL);

        switch (size_code)
        {
        case SIZE_TWO_BYTES:
            uuid_len = 2;
            break;
        case SIZE_FOUR_BYTES:
            uuid_len = 4;
            break;
        case SIZE_SIXTEEN_BYTES:
            uuid_len = 16;
            break;
        case SIZE_IN_NEXT_BYTE:
            uuid_len = *p++;
            break;
        case SIZE_IN_NEXT_WORD:
            uuid_len = (UINT16)((*p << 8) + *(p + 1));
            p += 2;
            break;
        case SIZE_IN_NEXT_LONG:
            uuid_len = (UINT32)(*(p + 3)) + ((UINT32)(*(p + 2)) << 8) + ((UINT32)(*(p + 1)) << 16) + ((UINT32)(*p) << 24);
            p += 4;
            break;
        default:
            return (NULL);
        }

        if (((UINT32)uuid_len == LEN_UUID_16) || ((UINT32)uuid_len == LEN_UUID_32) ||
            ((UINT32)uuid_len == LEN_UUID_128))
        {
            p_seq->uuid_entry[p_seq->num_uids].len = (UINT16)uuid_len;

            STREAM_TO_ARRAY (p_seq->uuid_entry[p_seq->num_uids].value, p, uuid_len);

            p_seq->num_uids++;
        }
        else
            return (NULL);

        if (p_seq->num_uids >= MAX_UUIDS_PER_SEQ)
            return (NULL);
    }

    /* The sequence must have consumed exactly the advertised length. */
    if (p != p_end)
        return (NULL);

    return (p);
}

/*******************************************************************************
**
** Function         sdpu_extract_attr_seq
**
** Description      Extract an attribute ID sequence (attribute ID list) from
**                  a received PDU.
**
** Returns          Pointer to the byte after the sequence.
**
*******************************************************************************/
UINT8 *sdpu_extract_attr_seq (UINT8 *p, UINT16 param_len, tSDP_ATTR_SEQ *p_seq)
{
    UINT8   *p_end;
    UINT32   seq_len;
    UINT32   attr_len;
    UINT8    type;
    UINT8    size_code;

    p_seq->num_attr = 0;

    /* The sequence header must be a data element sequence. */
    type      = *p;
    size_code = type & 7;
    if ((UINT32)(type >> 3) != DATA_ELE_SEQ_DESC_TYPE)
        return (p + 1);

    switch (size_code)
    {
    case SIZE_IN_NEXT_BYTE:
        seq_len = *(p + 1);
        p += 2;
        break;
    case SIZE_IN_NEXT_WORD:
        seq_len = (UINT16)((*(p + 1) << 8) + *(p + 2));
        p += 3;
        break;
    case SIZE_IN_NEXT_LONG:
        seq_len = (UINT32)(*(p + 4)) + ((UINT32)(*(p + 3)) << 8) + ((UINT32)(*(p + 2)) << 16) + ((UINT32)(*(p + 1)) << 24);
        p += 5;
        break;
    default:
        return (p + 1);
    }

    if (seq_len > param_len)
        return (p);

    p_end = p + seq_len;

    /* Each element is either a single attribute ID or an ID range. */
    while (p < p_end)
    {
        type      = *p++;
        size_code = type & 7;
        if ((UINT32)(type >> 3) != UINT_DESC_TYPE)
            return (p);

        switch (size_code)
        {
        case SIZE_TWO_BYTES:
            attr_len = 2;
            break;
        case SIZE_FOUR_BYTES:
            attr_len = 4;
            break;
        case SIZE_IN_NEXT_BYTE:
            attr_len = *p++;
            break;
        case SIZE_IN_NEXT_WORD:
            attr_len = (UINT16)((*p << 8) + *(p + 1));
            p += 2;
            break;
        case SIZE_IN_NEXT_LONG:
            attr_len = (UINT32)(*(p + 3)) + ((UINT32)(*(p + 2)) << 8) + ((UINT32)(*(p + 1)) << 16) + ((UINT32)(*p) << 24);
            p += 4;
            break;
        default:
            return (NULL);
        }

        if (attr_len == 2)
        {
            p_seq->attr_entry[p_seq->num_attr].start = (UINT16)((*p << 8) + *(p + 1));
            p_seq->attr_entry[p_seq->num_attr].end   = p_seq->attr_entry[p_seq->num_attr].start;
            p += 2;
        }
        else if (attr_len == 4)
        {
            p_seq->attr_entry[p_seq->num_attr].start = (UINT16)((*p << 8) + *(p + 1));
            p_seq->attr_entry[p_seq->num_attr].end   = (UINT16)((*(p + 2) << 8) + *(p + 3));
            p += 4;
        }
        else
            return (NULL);

        p_seq->num_attr++;
        if (p_seq->num_attr >= MAX_ATTR_PER_SEQ)
            return (NULL);
    }

    return (p);
}


/*******************************************************************************
**
** Function         sdpu_get_len_from_type
**
** Description      Compute the byte length of a data element from its
**                  descriptor type byte.
**
** Returns          Pointer to the first byte of the element data.
**
*******************************************************************************/
UINT8 *sdpu_get_len_from_type (UINT8 *p, UINT8 type, UINT32 *p_len)
{
    switch (type & 7)
    {
    case SIZE_ONE_BYTE:
        *p_len = 1;
        break;
    case SIZE_TWO_BYTES:
        *p_len = 2;
        break;
    case SIZE_FOUR_BYTES:
        *p_len = 4;
        break;
    case SIZE_EIGHT_BYTES:
        *p_len = 8;
        break;
    case SIZE_SIXTEEN_BYTES:
        *p_len = 16;
        break;
    case SIZE_IN_NEXT_BYTE:
        *p_len = *p++;
        break;
    case SIZE_IN_NEXT_WORD:
        *p_len = (UINT16)((*p << 8) + *(p + 1));
        p += 2;
        break;
    case SIZE_IN_NEXT_LONG:
        *p_len = (UINT16)(((UINT32)(*((p) + 3)) + ((UINT32)(*((p) + 2)) << 8) +
                            ((UINT32)(*((p) + 1)) << 16) + ((UINT32)(*(p)) << 24)));
        p += 4;
        break;
    }

    return (p);
}

/*******************************************************************************
**
** Function         sdpu_is_base_uuid
**
** Description      Check whether the last 12 bytes of a 128-bit UUID match
**                  the Bluetooth base UUID.
**
** Returns          TRUE if the base UUID matches.
**
*******************************************************************************/
BOOLEAN sdpu_is_base_uuid (UINT8 *p_uuid)
{
    UINT16 xx;

    for (xx = 4; xx < LEN_UUID_128; xx++)
    {
        if (p_uuid[xx] != sdp_base_uuid[xx])
            return (FALSE);
    }

    return (TRUE);
}

/*******************************************************************************
**
** Function         sdpu_compare_uuid_arrays
**
** Description      Compare two raw UUIDs, expanding shorter UUIDs against
**                  the Bluetooth base UUID as needed.
**
** Returns          TRUE if the UUIDs are identical.
**
*******************************************************************************/
BOOLEAN sdpu_compare_uuid_arrays (UINT8 *p_uuid1, UINT32 len1, UINT8 *p_uuid2, UINT16 len2)
{
    UINT8   uuid1_128[LEN_UUID_128];
    UINT8   uuid2_128[LEN_UUID_128];

    if (len1 == len2)
    {
        if (len1 == LEN_UUID_16)
            return ((p_uuid1[0] == p_uuid2[0]) && (p_uuid1[1] == p_uuid2[1]));
        else if (len1 == LEN_UUID_32)
            return ((p_uuid1[0] == p_uuid2[0]) && (p_uuid1[1] == p_uuid2[1]) &&
                    (p_uuid1[2] == p_uuid2[2]) && (p_uuid1[3] == p_uuid2[3]));
        else
            return (memcmp (p_uuid1, p_uuid2, len1) == 0);
    }

    if (len1 > len2)
    {
        /* A 32-bit UUID whose top two bytes are zero equals a 16-bit UUID. */
        if (len1 == LEN_UUID_32)
            return ((p_uuid1[0] == 0) && (p_uuid1[1] == 0) &&
                    (p_uuid1[2] == p_uuid2[0]) && (p_uuid1[3] == p_uuid2[1]));

        memcpy (uuid1_128, p_uuid1, LEN_UUID_128);
        memcpy (uuid2_128, sdp_base_uuid, LEN_UUID_128);

        if (len2 == LEN_UUID_32)
            memcpy (uuid2_128, p_uuid2, len2);
        else
            memcpy (&uuid2_128[2], p_uuid2, len2);

        return (memcmp (uuid1_128, uuid2_128, LEN_UUID_128) == 0);
    }

    if (len2 == LEN_UUID_32)
        return ((p_uuid2[0] == 0) && (p_uuid2[1] == 0) &&
                (p_uuid2[2] == p_uuid1[0]) && (p_uuid2[3] == p_uuid1[1]));

    memcpy (uuid2_128, p_uuid2, LEN_UUID_128);
    memcpy (uuid1_128, sdp_base_uuid, LEN_UUID_128);

    if (len1 == LEN_UUID_32)
        memcpy (uuid1_128, p_uuid1, len1);
    else
        memcpy (&uuid1_128[2], p_uuid1, len1);

    return (memcmp (uuid1_128, uuid2_128, LEN_UUID_128) == 0);
}

/*******************************************************************************
**
** Function         sdpu_compare_uuid_with_attr
**
** Description      Compare a tBT_UUID with a discovered attribute holding a
**                  UUID value.
**
** Returns          TRUE if the UUIDs are identical.
**
*******************************************************************************/
BOOLEAN sdpu_compare_uuid_with_attr (tBT_UUID *puuid1, tSDP_DISC_ATTR *p_attr)
{
    UINT32 uuid_len;

    uuid_len = puuid1->len;

    if (uuid_len != SDP_DISC_ATTR_LEN (p_attr->attr_len_type))
        return (FALSE);

    if (uuid_len == LEN_UUID_16)
        return (puuid1->uu.uuid16 == p_attr->attr_value.v.u16);
    else if (uuid_len == LEN_UUID_32)
        return (puuid1->uu.uuid32 == p_attr->attr_value.v.u32);
    else
        return (memcmp (puuid1->uu.uuid128, p_attr->attr_value.v.array, LEN_UUID_128) == 0);
}

/*******************************************************************************
**
** Function         sdpu_sort_attr_list
**
** Description      Sort the attribute ID list in ascending order, restarting
**                  the scan whenever a swap is made.
**
** Returns          void
**
*******************************************************************************/
void sdpu_sort_attr_list (UINT16 num_attr, tSDP_DISCOVERY_DB *p_db)
{
    UINT16 xx;
    UINT16 temp;

    if (num_attr <= 1)
        return;

    for (xx = 0; xx < num_attr - 1; xx++)
    {
        if (p_db->attr_filters[xx] > p_db->attr_filters[xx + 1])
        {
            temp                    = p_db->attr_filters[xx];
            p_db->attr_filters[xx]     = p_db->attr_filters[xx + 1];
            p_db->attr_filters[xx + 1] = temp;
            xx = -1;
        }
    }
}
