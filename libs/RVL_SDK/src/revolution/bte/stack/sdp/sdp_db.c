/* sdp_db.c - database of the local SDP records (BTE stack) */

#include <types.h>
#include <string.h>

#include "revolution/BTE/stack/sdp/sdp_int.h"

BOOLEAN find_uuid_in_seq(UINT8 *p, UINT32 seq_len, UINT8 *p_uuid, UINT16 uuid_len, int nest_level);

/*******************************************************************************
 **
 ** Function         sdp_db_service_search
 **
 ** Description      Searches the record database for a record whose attribute
 **                  list contains every UUID in the given sequence.  When
 **                  p_rec is NULL the search starts at the first record,
 **                  otherwise it continues from the record after p_rec.
 **
 ** Returns          Pointer to the matching record, or NULL.
 **
 *******************************************************************************/
tSDP_RECORD *sdp_db_service_search(tSDP_RECORD *p_rec, tSDP_UUID_SEQ *p_seq)
{
    UINT16 xx, yy;
    tSDP_RECORD *p_end = &sdp_cb.server_db.record[sdp_cb.server_db.num_records];

    /* If p_rec is NULL, start at the beginning */
    if (p_rec == NULL) {
        p_rec = &sdp_cb.server_db.record[0];
    } else {
        p_rec++;
    }

    for (; p_rec < p_end; p_rec++) {
        for (xx = 0; xx < p_seq->num_uids; xx++) {
            tSDP_ATTRIBUTE *p_attr = &p_rec->attribute[0];

            for (yy = 0; yy < p_rec->num_attributes; yy++, p_attr++) {
                UINT8 *p_value = p_seq->uuid_entry[xx].value;

                if (p_attr->type == UUID_DESC_TYPE) {
                    if (sdpu_compare_uuid_arrays(p_attr->value_ptr, p_attr->len,
                                                 p_value, p_seq->uuid_entry[xx].len))
                        break;
                } else if (p_attr->type == DATA_ELE_SEQ_DESC_TYPE) {
                    if (find_uuid_in_seq(p_attr->value_ptr, p_attr->len,
                                         p_value, p_seq->uuid_entry[xx].len, 0))
                        break;
                }
            }

            /* This record does not contain uuid[xx]; skip to the next record */
            if (yy == p_rec->num_attributes)
                break;
        }

        /* Every uuid in the sequence matched this record */
        if (xx == p_seq->num_uids)
            return p_rec;
    }

    return NULL;
}

BOOLEAN find_uuid_in_seq(UINT8 *p, UINT32 seq_len, UINT8 *p_uuid, UINT16 uuid_len, int nest_level) {
    UINT8 *p_end = p + seq_len;
    UINT8 type;
    UINT32 len;

    if (nest_level > 3)
        return FALSE;

    while (p < p_end) {
        type = *p++;
        p = sdpu_get_len_from_type(p, type, &len);
        type = type >> 3;

        if (type == UUID_DESC_TYPE) {
            if (sdpu_compare_uuid_arrays(p, len, p_uuid, uuid_len))
                return TRUE;
        } else if (type == DATA_ELE_SEQ_DESC_TYPE) {
            if (find_uuid_in_seq(p, len, p_uuid, uuid_len, nest_level + 1))
                return TRUE;
        }

        p = p + len;
    }

    return FALSE;
}

tSDP_RECORD *sdp_db_find_record(UINT32 handle) {
    tSDP_RECORD *p_rec;
    tSDP_RECORD *p_end = sdp_cb.server_db.record + sdp_cb.server_db.num_records;

    for (p_rec = sdp_cb.server_db.record; p_rec < p_end; p_rec++) {
        if (p_rec->record_handle == handle)
            return p_rec;
    }

    return NULL;
}

tSDP_ATTRIBUTE *sdp_db_find_attr_in_rec(tSDP_RECORD *p_rec, UINT16 start_attr, UINT16 end_attr) {
    UINT16 num_attributes = p_rec->num_attributes;
    tSDP_ATTRIBUTE *p_at = &p_rec->attribute[0];
    UINT16 xx = 0;

    while (xx < num_attributes) {
        UINT16 id = p_at->id;

        if (id >= start_attr && id <= end_attr) {
            return p_at;
        }
        xx++;
        p_at++;
    }
    return NULL;
}

UINT32 SDP_CreateRecord(void) {
    tSDP_DB *db = &sdp_cb.server_db;
    UINT32 handle;
    UINT8 buf[4];

    if (db->num_records < SDP_MAX_RECORDS) {
        memset(&db->record[db->num_records], 0, sizeof(tSDP_RECORD));

        if (db->num_records > 0)
            handle = db->record[db->num_records - 1].record_handle + 1;
        else
            handle = 0x10000;

        db->record[db->num_records].record_handle = handle;

        buf[0] = (UINT8)(handle >> 24);
        buf[1] = (UINT8)(handle >> 16);
        db->num_records = db->num_records + 1;
        buf[2] = (UINT8)(handle >> 8);
        buf[3] = (UINT8)handle;

        SDP_AddAttribute(handle, ATTR_ID_SERVICE_RECORD_HDL, UINT_DESC_TYPE, 4, buf);

        handle = db->record[db->num_records - 1].record_handle;
    } else {
        handle = 0;
    }

    return handle;
}

BOOLEAN SDP_DeleteRecord(UINT32 handle) {
    UINT16 xx, yy;
    tSDP_RECORD *p_rec = &sdp_cb.server_db.record[0];

    if (handle == 0 || sdp_cb.server_db.num_records == 0) {
        sdp_cb.server_db.num_records = 0;
        sdp_cb.server_db.di_primary_handle = 0;
        sdp_cb.server_db.brcm_di_registered = FALSE;
        return TRUE;
    }

    for (xx = 0; xx < sdp_cb.server_db.num_records; xx++, p_rec++) {
        if (p_rec->record_handle == handle) {
            /* Found the record; shift every subsequent record down by one */
            for (; xx < sdp_cb.server_db.num_records; xx++, p_rec++) {
                *p_rec = *(p_rec + 1);

                for (yy = 0; yy < p_rec->num_attributes; yy++)
                    p_rec->attribute[yy].value_ptr -= sizeof(tSDP_RECORD);
            }

            sdp_cb.server_db.num_records--;

            if (sdp_cb.server_db.di_primary_handle == handle) {
                sdp_cb.server_db.di_primary_handle = 0;
                sdp_cb.server_db.brcm_di_registered = FALSE;
            }

            return TRUE;
        }
    }

    return FALSE;
}

static char s_sdpAddAttrLog[] = "SDP_AddAttribute: attr_len:%d too long. truncate to (%d)";
static char s_sdpAddUuidLog[] = "SDP_AddUuidSequence - too long, add %d uuids of %d";
static char s_sdpDeletingLog[] = "Deleting attr_id 0x%04x for handle 0x%x";

BOOLEAN SDP_AddAttribute(UINT32 handle, UINT16 attr_id, UINT8 attr_type,
                         UINT32 attr_len, UINT8 *p_val) {
    UINT16 xx, yy, zz;
    tSDP_RECORD *p_rec;
    tSDP_ATTRIBUTE *p_attr;

    p_rec = &sdp_cb.server_db.record[0];
    for (xx = 0; xx < sdp_cb.server_db.num_records; xx++, p_rec++) {
        if (p_rec->record_handle == handle) {
            /* found the record - check the attribute */
            p_attr = &p_rec->attribute[0];
            for (zz = 0; zz < p_rec->num_attributes; zz++, p_attr++) {
                if (p_attr->id == attr_id) {
                    /* delete the attribute */
                    SDP_DeleteAttribute(handle, attr_id);
                    break;
                }
                if (p_attr->id > attr_id) {
                    break;
                }
            }

            if (p_rec->num_attributes == SDP_MAX_REC_ATTR) {
                return FALSE;
            }

            if (zz == p_rec->num_attributes) {
                /* add the attribute at the end */
                p_attr = &p_rec->attribute[p_rec->num_attributes];
            } else {
                /* shift the attributes up by one to make room */
                for (yy = p_rec->num_attributes; yy > zz; yy--) {
                    p_rec->attribute[yy] = p_rec->attribute[yy - 1];
                }
            }

            p_rec->num_attributes++;
            p_attr->id = attr_id;
            p_attr->len = attr_len;
            p_attr->type = attr_type;

            if (p_rec->free_pad_ptr + attr_len >= SDP_MAX_PAD_LEN) {
                SDP_TRACE_WARNING2(s_sdpAddAttrLog,
                             attr_len, SDP_MAX_PAD_LEN - p_rec->free_pad_ptr);
                attr_len = SDP_MAX_PAD_LEN - p_rec->free_pad_ptr;
                p_val[SDP_MAX_PAD_LEN - p_rec->free_pad_ptr] = 0;
                p_val[SDP_MAX_PAD_LEN + 1 - p_rec->free_pad_ptr] = 0;
            }

            if (attr_len != 0 && p_val != NULL) {
                memcpy(&p_rec->attr_pad[p_rec->free_pad_ptr], p_val, attr_len);
                p_attr->value_ptr = &p_rec->attr_pad[p_rec->free_pad_ptr];
                p_rec->free_pad_ptr += attr_len;
            }

            if (handle == sdp_cb.server_db.di_primary_handle &&
                attr_id == ATTR_ID_EXT_BRCM_VERSION) {
                sdp_cb.server_db.brcm_di_registered = TRUE;
            }
            return TRUE;
        }
    }

    return FALSE;
}

BOOLEAN SDP_AddUuidSequence(UINT32 handle, UINT16 attr_id, UINT16 num_uuids, UINT16 *p_uuids) {
    UINT16 xx;
    UINT8 buff[SDP_MAX_ATTR_LEN * 2];
    UINT8 *p = buff;
    int max_len = SDP_MAX_ATTR_LEN - 3;

    /* First, build the sequence */
    for (xx = 0; xx < num_uuids; xx++, p_uuids++) {
        *p++ = (UINT8)((UUID_DESC_TYPE << 3) | SIZE_TWO_BYTES);
        *p++ = (UINT8)(*p_uuids >> 8);
        *p++ = (UINT8)*p_uuids;

        if ((p - buff) > max_len) {
            SDP_TRACE_WARNING2(s_sdpAddUuidLog, xx, num_uuids);
            break;
        }
    }

    return SDP_AddAttribute(handle, attr_id, DATA_ELE_SEQ_DESC_TYPE, (UINT32)(p - buff), buff);
}

 

BOOLEAN SDP_AddServiceClassIdList(UINT32 handle, UINT16 num_services, UINT16 *p_service_ids) {
    UINT8 buff[SDP_MAX_ATTR_LEN * 2 + 8];
    UINT16 num = 0;
    UINT8 *p = buff;

    for (num = 0; num < num_services; num++) {
        *p++ = (UINT8)((UUID_DESC_TYPE << 3) | SIZE_TWO_BYTES);
        *p++ = (UINT8)(*p_service_ids >> 8);
        *p++ = (UINT8)*p_service_ids;
        p_service_ids++;
    }

    return SDP_AddAttribute(handle, ATTR_ID_SERVICE_CLASS_ID_LIST, DATA_ELE_SEQ_DESC_TYPE, (UINT32)(p - buff), buff);
}

BOOLEAN SDP_DeleteAttribute(UINT32 handle, UINT16 attr_id)
{
    UINT16 xx, yy;
    tSDP_RECORD *p_rec = &sdp_cb.server_db.record[0];
    UINT8 *pad_ptr;
    UINT32 len;

    for (xx = 0; xx < sdp_cb.server_db.num_records; xx++, p_rec++)
    {
        if (p_rec->record_handle == handle)
        {
            tSDP_ATTRIBUTE *p_attr = &p_rec->attribute[0];

            SDP_TRACE_API2(s_sdpDeletingLog, attr_id, handle);

            for (xx = 0; xx < p_rec->num_attributes; xx++, p_attr++)
            {
                if (p_attr->id == attr_id)
                {
                    pad_ptr = p_attr->value_ptr;
                    len = p_attr->len;

                    if (len)
                    {
                        for (yy = 0; yy < p_rec->num_attributes; yy++)
                        {
                            if (p_rec->attribute[yy].value_ptr > pad_ptr)
                            {
                                p_rec->attribute[yy].value_ptr -= len;
                            }
                        }
                    }

                    p_rec->num_attributes--;

                    for (; xx < p_rec->num_attributes; xx++, p_attr++)
                    {
                        *p_attr = *(p_attr + 1);
                    }

                    if (len)
                    {
                        xx = (UINT16)(p_rec->free_pad_ptr -
                                      (UINT32)((pad_ptr + len) - p_rec->attr_pad));

                        for (yy = 0; yy < xx; yy++, pad_ptr++)
                        {
                            *pad_ptr = *(pad_ptr + len);
                        }
                        p_rec->free_pad_ptr -= len;
                    }

                    return TRUE;
                }
            }
        }
    }

    return FALSE;
}
