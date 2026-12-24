/* sdp_api.c - public functions of the SDP client and the device id record */

#include <types.h>
#include <string.h>

#include "revolution/BTE/stack/sdp/sdp_int.h"

BOOLEAN SDP_InitDiscoveryDb(tSDP_DISCOVERY_DB *p_db, UINT32 len, UINT16 num_uuid,
                            tSDP_UUID *p_uuid_list, UINT16 num_attr,
                            UINT16 *p_attr_list) {
    UINT16 xx;

    if ((p_db == NULL) || (len < sizeof(tSDP_DISCOVERY_DB)) ||
        (num_attr > SDP_MAX_ATTR_FILTERS) || (num_uuid > SDP_MAX_UUID_FILTERS)) {
        SDP_TRACE_ERROR4("SDP_InitDiscoveryDb Illegal param: p_db 0x%x, len %d, num_uuid %d, num_attr %d",
                     (UINT32)p_db, len, (UINT32)num_uuid, (UINT32)num_attr);
        return FALSE;
    }

    memset(p_db, 0, len);

    p_db->mem_size = len - sizeof(tSDP_DISCOVERY_DB);
    p_db->mem_free = len - sizeof(tSDP_DISCOVERY_DB);
    p_db->p_first_rec = NULL;
    p_db->p_free_mem = (UINT8 *)(p_db + 1);

    for (xx = 0; xx < num_uuid; xx++) {
        p_db->uuid_filters[xx] = *p_uuid_list++;
    }

    p_db->num_uuid_filters = num_uuid;

    for (xx = 0; xx < num_attr; xx++) {
        p_db->attr_filters[xx] = *p_attr_list++;
    }

    sdpu_sort_attr_list(num_attr, p_db);
    p_db->num_attr_filters = num_attr;
    return TRUE;
}

BOOLEAN SDP_ServiceSearchRequest(UINT8 *p_bd_addr, tSDP_DISCOVERY_DB *p_db,
                                 tSDP_DISC_CMPL_CB *p_cb) {
    tCONN_CB *p_ccb;

    /* find the SDP connection control block */
    if ((p_ccb = sdp_conn_originate(p_bd_addr)) == NULL) {
        return FALSE;
    }

    p_ccb->disc_state = SDP_DISC_WAIT_CONN;
    p_ccb->p_db = p_db;
    p_ccb->p_cb = p_cb;

    return TRUE;
}

BOOLEAN SDP_ServiceSearchAttributeRequest(UINT8 *p_bd_addr, tSDP_DISCOVERY_DB *p_db,
                                          tSDP_DISC_CMPL_CB *p_cb) {
    tCONN_CB *p_ccb;

    /* find the SDP connection control block */
    if ((p_ccb = sdp_conn_originate(p_bd_addr)) == NULL) {
        return FALSE;
    }

    p_ccb->disc_state = SDP_DISC_WAIT_CONN;
    p_ccb->p_db = p_db;
    p_ccb->p_cb = p_cb;
    p_ccb->is_attr_search = TRUE;

    return TRUE;
}

tSDP_DISC_ATTR *SDP_FindAttributeInRec(tSDP_DISC_REC *p_rec, UINT16 attr_id) {
    tSDP_DISC_ATTR *p_attr = p_rec->p_first_attr;

    while (p_attr) {
        if (p_attr->attr_id == attr_id) {
            return p_attr;
        }

        p_attr = p_attr->p_next_attr;
    }

    return NULL;
}

tSDP_DISC_REC *SDP_FindServiceInDb(tSDP_DISCOVERY_DB *p_db, UINT16 attr_id,
                                 tSDP_DISC_REC *p_start_rec) {
    tSDP_DISC_REC *p_rec;
    register tSDP_DISC_ATTR *p_attr;

    /* Look through the records in the database */
    if (p_start_rec == NULL) {
        p_rec = p_db->p_first_rec;
    } else {
        p_rec = p_start_rec->p_next_rec;
    }

    /* Loop through the records */
    while (p_rec) {
        /* Look through the attributes */
        p_attr = p_rec->p_first_attr;
        while (p_attr) {
            /* If the attribute ID matches, return the record */
            if (p_attr->attr_id == ATTR_ID_SERVICE_CLASS_ID_LIST &&
                SDP_DISC_ATTR_TYPE(p_attr->attr_len_type) ==
                    DATA_ELE_SEQ_DESC_TYPE) {
                for (p_attr = p_attr->attr_value.v.p_sub_attr; p_attr;
                     p_attr = p_attr->p_next_attr) {
                    if (SDP_DISC_ATTR_TYPE(p_attr->attr_len_type) ==
                            UUID_DESC_TYPE &&
                        SDP_DISC_ATTR_LEN(p_attr->attr_len_type) ==
                            LEN_UUID_16 &&
                        p_attr->attr_value.v.u16 == attr_id) {
                        return p_rec;
                    }
                }
                break;
            } else if (p_attr->attr_id == ATTR_ID_SERVICE_ID &&
                       SDP_DISC_ATTR_TYPE(p_attr->attr_len_type) ==
                           UUID_DESC_TYPE &&
                       SDP_DISC_ATTR_LEN(p_attr->attr_len_type) ==
                           LEN_UUID_16 &&
                       p_attr->attr_value.v.u16 == attr_id) {
                return p_rec;
            }
            p_attr = p_attr->p_next_attr;
        }
        p_rec = p_rec->p_next_rec;
    }

    return NULL;
}

tSDP_DISC_REC *SDP_FindServiceUUIDInDb(tSDP_DISCOVERY_DB *p_db, tBT_UUID *p_uuid,
                                     tSDP_DISC_REC *p_start_rec) {
    tSDP_DISC_REC *p_rec;
    tSDP_DISC_ATTR *p_attr, *p_sattr;

    /* Look through the records in the database */
    if (p_start_rec == NULL) {
        p_rec = p_db->p_first_rec;
    } else {
        p_rec = p_start_rec->p_next_rec;
    }

    /* Loop through records, looking for UUID match */
    while (p_rec) {
        /* Loop through attributes of the record */
        p_attr = p_rec->p_first_attr;
        while (p_attr) {
            /* Check the attribute ID and that the value is a data element
               sequence */
            if (p_attr->attr_id == ATTR_ID_SERVICE_CLASS_ID_LIST &&
                SDP_DISC_ATTR_TYPE(p_attr->attr_len_type) ==
                    DATA_ELE_SEQ_DESC_TYPE) {
                /* Loop through the attribute values */
                for (p_sattr = p_attr->attr_value.v.p_sub_attr; p_sattr;
                     p_sattr = p_sattr->p_next_attr) {
                    /* Check if the attribute value is a UUID */
                    if (SDP_DISC_ATTR_TYPE(p_sattr->attr_len_type) ==
                            UUID_DESC_TYPE &&
                        sdpu_compare_uuid_with_attr(p_uuid, p_sattr)) {
                        return (p_rec);
                    }
                }
                break;
            } else if (p_attr->attr_id == ATTR_ID_SERVICE_ID &&
                       SDP_DISC_ATTR_TYPE(p_attr->attr_len_type) ==
                           UUID_DESC_TYPE &&
                       sdpu_compare_uuid_with_attr(p_uuid, p_attr)) {
                return (p_rec);
            }
            p_attr = p_attr->p_next_attr;
        }
        p_rec = p_rec->p_next_rec;
    }

    return (NULL);
}

UINT16 SDP_SetLocalDiRecord(tSDP_DI_RECORD *device_info, UINT32 *p_handle) {
    UINT16 result = SDP_SUCCESS;
    UINT32 handle;
    UINT16 spec_id = 0x1200;
    UINT8 p_val[2];
    UINT8 *p_temp;
    tSDP_DI_RECORD *p_info = device_info;

    *p_handle = 0;

    if (p_info == NULL) {
        return SDP_ILLEGAL_PARAMETER;
    }

    if ((p_info->primary_record == TRUE) && (sdp_cb.server_db.di_primary_handle != 0)) {
        handle = sdp_cb.server_db.di_primary_handle;
    } else {
        handle = SDP_CreateRecord();
        if (handle == 0) {
            return SDP_NO_RESOURCES;
        }
    }

    *p_handle = handle;

    if (!SDP_AddServiceClassIdList(handle, 1, &spec_id)) {
        result = SDP_DI_REG_FAILED;
    }

    if (result == SDP_SUCCESS) {
        p_temp = p_val;
        *p_temp++ = 0;
        *p_temp++ = 9;
        if (!SDP_AddAttribute(handle, ATTR_ID_SPECIFICATION_ID, UINT_DESC_TYPE, 2, p_val)) {
            result = SDP_DI_REG_FAILED;
        }
    }

    if (result == SDP_SUCCESS) {
        if (p_info->client_executable_url[0] != '\0') {
            if (((strlen(p_info->client_executable_url) + 1) > SDP_MAX_ATTR_LEN) || !SDP_AddAttribute(handle, ATTR_ID_CLIENT_EXE_URL, URL_DESC_TYPE,
                                      (UINT32)(strlen(p_info->client_executable_url) + 1),
                                      (UINT8 *)p_info->client_executable_url)) {
                    result = SDP_DI_REG_FAILED;
            }
        }
    }

    if (result == SDP_SUCCESS) {
        if (p_info->service_description[0] != '\0') {
            if (((strlen(p_info->service_description) + 1) > SDP_MAX_ATTR_LEN) || !SDP_AddAttribute(handle, ATTR_ID_SERVICE_DESCRIPTION, TEXT_STR_DESC_TYPE,
                                      (UINT32)(strlen(p_info->service_description) + 1),
                                      (UINT8 *)p_info->service_description)) {
                    result = SDP_DI_REG_FAILED;
            }
        }
    }

    if (result == SDP_SUCCESS) {
        if (p_info->documentation_url[0] != '\0') {
            if (((strlen(p_info->documentation_url) + 1) > SDP_MAX_ATTR_LEN) || !SDP_AddAttribute(handle, ATTR_ID_DOCUMENTATION_URL, URL_DESC_TYPE,
                                      (UINT32)(strlen(p_info->documentation_url) + 1),
                                      (UINT8 *)p_info->documentation_url)) {
                    result = SDP_DI_REG_FAILED;
            }
        }
    }

    if (result == SDP_SUCCESS) {
        p_temp = p_val;
        *p_temp++ = (UINT8)(p_info->vendor >> 8);
        *p_temp++ = (UINT8)p_info->vendor;
        if (!SDP_AddAttribute(handle, ATTR_ID_VENDOR_ID, UINT_DESC_TYPE, 2, p_val)) {
            result = SDP_DI_REG_FAILED;
        }
    }

    if (result == SDP_SUCCESS) {
        p_temp = p_val;
        *p_temp++ = (UINT8)(p_info->product >> 8);
        *p_temp++ = (UINT8)p_info->product;
        if (!SDP_AddAttribute(handle, ATTR_ID_PRODUCT_ID, UINT_DESC_TYPE, 2, p_val)) {
            result = SDP_DI_REG_FAILED;
        }
    }

    if (result == SDP_SUCCESS) {
        p_temp = p_val;
        *p_temp++ = (UINT8)(p_info->version >> 8);
        *p_temp++ = (UINT8)p_info->version;
        if (!SDP_AddAttribute(handle, ATTR_ID_PRODUCT_VERSION, UINT_DESC_TYPE, 2, p_val)) {
            result = SDP_DI_REG_FAILED;
        }
    }

    if (result == SDP_SUCCESS) {
        if (!SDP_AddAttribute(handle, ATTR_ID_PRIMARY_RECORD, BOOLEAN_DESC_TYPE, 1,
                              &p_info->primary_record)) {
            result = SDP_DI_REG_FAILED;
        }
    }

    if (result == SDP_SUCCESS) {
        p_temp = p_val;
        *p_temp++ = (UINT8)(p_info->vendor_id_source >> 8);
        *p_temp++ = (UINT8)p_info->vendor_id_source;
        if (!SDP_AddAttribute(handle, ATTR_ID_VENDOR_ID_SOURCE, UINT_DESC_TYPE, 2, p_val)) {
            result = SDP_DI_REG_FAILED;
        }
    }

    if (result != SDP_SUCCESS) {
        SDP_DeleteRecord(handle);
    } else if (p_info->primary_record == TRUE) {
        sdp_cb.server_db.di_primary_handle = handle;
    }

    return result;
}

UINT16 SDP_GetLocalDiRecord(tSDP_DI_GET_RECORD *p_device_info, UINT32 *p_handle) {
    UINT16 result = SDP_NO_DI_RECORD_FOUND;
    tSDP_RECORD *p_rec;
    tSDP_ATTRIBUTE *p_attr;
    UINT8 *p_temp;
    INT32 templen;
    int jk;

    if (*p_handle == 0) {
        *p_handle = sdp_cb.server_db.di_primary_handle;
    }

    if ((p_rec = sdp_db_find_record(*p_handle)) != NULL) {
        memset(p_device_info, 0, sizeof(tSDP_DI_RECORD));
        result = SDP_SUCCESS;

        /* Retrieve the Specification ID */
        if ((p_attr = sdp_db_find_attr_in_rec(p_rec, ATTR_ID_SPECIFICATION_ID,
                 ATTR_ID_SPECIFICATION_ID)) != NULL) {
            p_temp = p_attr->value_ptr;
            p_device_info->spec_id = (UINT16)((p_temp[0] << 8) + p_temp[1]);
        }

        /* Retrieve the Vendor ID */
        if ((p_attr = sdp_db_find_attr_in_rec(p_rec, ATTR_ID_VENDOR_ID, ATTR_ID_VENDOR_ID)) != NULL) {
            p_temp = p_attr->value_ptr;
            p_device_info->rec.vendor = (UINT16)((p_temp[0] << 8) + p_temp[1]);
        }

        /* Retrieve the Product ID */
        if ((p_attr = sdp_db_find_attr_in_rec(p_rec, ATTR_ID_PRODUCT_ID, ATTR_ID_PRODUCT_ID)) != NULL) {
            p_temp = p_attr->value_ptr;
            p_device_info->rec.product = (UINT16)((p_temp[0] << 8) + p_temp[1]);
        }

        /* Retrieve the Version ID */
        if ((p_attr = sdp_db_find_attr_in_rec(p_rec, ATTR_ID_PRODUCT_VERSION,
                 ATTR_ID_PRODUCT_VERSION)) != NULL) {
            p_temp = p_attr->value_ptr;
            p_device_info->rec.version = (UINT16)((p_temp[0] << 8) + p_temp[1]);
        }

        /* Retrieve the Vendor ID Source ID */
        if ((p_attr = sdp_db_find_attr_in_rec(p_rec, ATTR_ID_VENDOR_ID_SOURCE,
                 ATTR_ID_VENDOR_ID_SOURCE)) != NULL) {
            p_temp = p_attr->value_ptr;
            p_device_info->rec.vendor_id_source = (UINT16)((p_temp[0] << 8) + p_temp[1]);
        }

        /* Retrieve the Primary Record */
        if ((p_attr = sdp_db_find_attr_in_rec(p_rec, ATTR_ID_PRIMARY_RECORD,
                 ATTR_ID_PRIMARY_RECORD)) != NULL) {
            p_device_info->rec.primary_record = *p_attr->value_ptr;
        }

        /* Retrieve the Client Executable URL */
        if ((p_attr = sdp_db_find_attr_in_rec(p_rec, ATTR_ID_CLIENT_EXE_URL,
                 ATTR_ID_CLIENT_EXE_URL)) != NULL) {
            templen = (INT32)((p_attr->len < SDP_MAX_ATTR_LEN) ? p_attr->len : SDP_MAX_ATTR_LEN);
            p_temp = p_attr->value_ptr;
            for (jk = 0; jk < templen; jk++) {
                ((UINT8 *)p_device_info->rec.client_executable_url)[jk] = *p_temp++;
            }
        }

        /* Retrieve the Service Description */
        if ((p_attr = sdp_db_find_attr_in_rec(p_rec, ATTR_ID_SERVICE_DESCRIPTION,
                 ATTR_ID_SERVICE_DESCRIPTION)) != NULL) {
            templen = (INT32)((p_attr->len < SDP_MAX_ATTR_LEN) ? p_attr->len : SDP_MAX_ATTR_LEN);
            p_temp = p_attr->value_ptr;
            for (jk = 0; jk < templen; jk++) {
                ((UINT8 *)p_device_info->rec.service_description)[jk] = *p_temp++;
            }
        }

        /* Retrieve the Documentation URL */
        if ((p_attr = sdp_db_find_attr_in_rec(p_rec, ATTR_ID_DOCUMENTATION_URL,
                 ATTR_ID_DOCUMENTATION_URL)) != NULL) {
            templen = (INT32)((p_attr->len < SDP_MAX_ATTR_LEN) ? p_attr->len : SDP_MAX_ATTR_LEN);
            p_temp = p_attr->value_ptr;
            for (jk = 0; jk < templen; jk++) {
                ((UINT8 *)p_device_info->rec.documentation_url)[jk] = *p_temp++;
            }
        }
    } else {
        *p_handle = 0;
    }

    return result;
}

UINT8 SDP_SetTraceLevel(UINT8 new_level) {
    if (new_level != 0xff) {
        sdp_cb.trace_level = (unsigned char)new_level;
    }
    return sdp_cb.trace_level;
}
