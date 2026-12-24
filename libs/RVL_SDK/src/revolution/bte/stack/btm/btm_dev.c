// Decompiled btm_dev.c - high-level C reconstruction

#include <string.h>
#include "revolution/BTE/stack/include/bt_types.h"
#include "revolution/BTE/stack/btm/btm_int.h"

/* ------------------------------------------------------------------ */
/*  Forward declarations for internal linkage */
static __inline tBTM_SEC_DEV_REC *btm_sec_find_dev_bda(BD_ADDR bd_addr);
tBTM_SEC_DEV_REC *btm_sec_alloc_dev(BD_ADDR bd_addr);
tBTM_SEC_DEV_REC *btm_find_oldest_dev(void);

/* ------------------------------------------------------------------ */
/*  BTM_SecAddDevice - Add/modify a device in the security database.  */
/* ------------------------------------------------------------------ */
BOOLEAN BTM_SecAddDevice(BD_ADDR bd_addr, DEV_CLASS dev_class,
                         BD_NAME bd_name, BD_FEATURES features,
                         UINT32 trusted_mask[], LINK_KEY link_key,
                         UINT8 key_type, tBTM_IO_CAP io_cap)
{
    tBTM_SEC_DEV_REC *p_rec;

    /* Search for an existing record with this BD address */
    p_rec = btm_sec_find_dev_bda(bd_addr);

    if (p_rec == NULL)
    {
        /* Not found - allocate a new device record */
        p_rec = btm_sec_alloc_dev(bd_addr);
        if (p_rec == NULL)
            return FALSE;
    }
    else
    {
        /* Found existing - assign a fresh timestamp */
        p_rec->timestamp = btm_cb.dev_rec_count++;
    }

    /* Copy device class if provided */
    if (dev_class != NULL)
        memcpy(p_rec->dev_class, dev_class, DEV_CLASS_LEN);

    /* Clear the name field, then optionally set it */
    memset(p_rec->sec_bd_name, 0, sizeof(tBTM_BD_NAME));
    if (bd_name != NULL && bd_name[0] != 0)
    {
        p_rec->sec_flags |= BTM_SEC_NAME_KNOWN;
        strncpy((char *)p_rec->sec_bd_name, (char *)bd_name, BTM_MAX_REM_BD_NAME_LEN);
    }

    /* Copy features if provided */
    if (features != NULL)
        memcpy(p_rec->features, features, BD_FEATURES_LEN);
    else
        memset(p_rec->features, 0, BD_FEATURES_LEN);

    /* Copy trusted service mask (2 words) */
    p_rec->trusted_mask[0] = trusted_mask[0];
    p_rec->trusted_mask[1] = trusted_mask[1];

    /* Copy link key if provided */
    if (link_key != NULL)
    {
        p_rec->sec_flags |= BTM_SEC_LINK_KEY_KNOWN;
        memcpy(p_rec->link_key, link_key, LINK_KEY_LEN);
    }

    return TRUE;
}

/* ------------------------------------------------------------------ */
/*  BTM_SecDeleteDevice - Remove a device from the security database. */
/* ------------------------------------------------------------------ */
static __inline tBTM_SEC_DEV_REC *btm_sec_find_dev_bda(BD_ADDR bd_addr)
{
    tBTM_SEC_DEV_REC *p_rec;
    int i;

    p_rec = btm_cb.sec_dev_rec;
    for (i = 0; i < BTM_SEC_MAX_DEVICE_RECORDS; i++)
    {
        if ((p_rec->sec_flags & BTM_SEC_IN_USE) &&
            memcmp(p_rec->bd_addr, bd_addr, BD_ADDR_LEN) == 0)
        {
            return p_rec;
        }
        p_rec++;
    }

    return NULL;
}

BOOLEAN BTM_SecDeleteDevice(BD_ADDR bd_addr)
{
    tBTM_SEC_DEV_REC *p_rec;

    p_rec = btm_sec_find_dev_bda(bd_addr);

    if (p_rec == NULL)
        return FALSE;

    p_rec->sec_flags = 0;
    BTM_DeleteStoredLinkKey(bd_addr, NULL);
    return TRUE;
}

/* ------------------------------------------------------------------ */
/*  BTM_SecReadDevName - Look up the device name for a BD address.    */
/*  Returns pointer to the name string or NULL if not found.          */
/* ------------------------------------------------------------------ */
tBTM_SEC_DEV_REC *btm_find_dev(BD_ADDR bd_addr);

char *BTM_SecReadDevName(BD_ADDR bd_addr)
{
    char *p_name = NULL;
    tBTM_SEC_DEV_REC *p_srec;

    if ((p_srec = btm_find_dev(bd_addr)) != NULL)
        p_name = (char *)p_srec->sec_bd_name;

    return p_name;
}

/* ------------------------------------------------------------------ */
/*  btm_sec_alloc_dev - Allocate a new device record, zero it out,    */
/*  initialise fields, and look up inquiry data for the BD address.   */
/* ------------------------------------------------------------------ */
tBTM_SEC_DEV_REC *btm_sec_alloc_dev(BD_ADDR bd_addr)
{
    tBTM_SEC_DEV_REC *p_rec;
    int i;
    tBTM_INQ_INFO *p_inq;

    p_rec = NULL;

    /* Linear search for a free slot (sec_flags top bit clear) */
    for (i = 0; i < BTM_SEC_MAX_DEVICE_RECORDS; i++)
    {
        if (!(btm_cb.sec_dev_rec[i].sec_flags & BTM_SEC_IN_USE))
        {
            p_rec = &btm_cb.sec_dev_rec[i];
            break;
        }
    }

    /* If no free slot, evict the oldest in-use device */
    if (p_rec == NULL)
        p_rec = btm_find_oldest_dev();

    /* Zero the entire record */
    memset(p_rec, 0, sizeof(tBTM_SEC_DEV_REC));

    /* Mark as in-use and clear the connected flag */
    p_rec->sec_flags = BTM_SEC_IN_USE;
    p_rec->sec_acl_connected = FALSE;

    /* Read inquiry results; use the class of the connecting device as fallback */
    p_inq = BTM_InqDbRead(bd_addr);
    if (p_inq != NULL)
        memcpy(p_rec->dev_class, p_inq->results.dev_class, DEV_CLASS_LEN);
    else
        memcpy(p_rec->dev_class, btm_cb.connecting_dc, DEV_CLASS_LEN);

    /* Copy BD address */
    memcpy(p_rec->bd_addr, bd_addr, BD_ADDR_LEN);

    /* Set connection handle and timestamp */
    p_rec->hci_handle = BTM_GetHCIConnHandle(bd_addr);
    p_rec->timestamp = btm_cb.dev_rec_count++;

    return p_rec;
}

/* ------------------------------------------------------------------ */
/*  btm_find_dev_by_handle - Locate a device record by HCI handle.    */
/* ------------------------------------------------------------------ */
tBTM_SEC_DEV_REC *btm_find_dev_by_handle(UINT16 handle)
{
    tBTM_SEC_DEV_REC *p_rec;
    int i;

    p_rec = btm_cb.sec_dev_rec;
    for (i = 0; i < BTM_SEC_MAX_DEVICE_RECORDS; i++, p_rec++)
    {
        if ((p_rec->sec_flags & BTM_SEC_IN_USE) &&
            p_rec->hci_handle == handle)
        {
            return p_rec;
        }
    }

    return NULL;
}

/* ------------------------------------------------------------------ */
/*  btm_find_dev - Locate a device record by BD address.              */
/* ------------------------------------------------------------------ */
tBTM_SEC_DEV_REC *btm_find_dev(BD_ADDR bd_addr)
{
    tBTM_SEC_DEV_REC *p_rec;
    int i;

    p_rec = btm_cb.sec_dev_rec;
    for (i = 0; i < BTM_SEC_MAX_DEVICE_RECORDS; i++)
    {
        if ((p_rec->sec_flags & BTM_SEC_IN_USE) &&
            memcmp(p_rec->bd_addr, bd_addr, BD_ADDR_LEN) == 0)
        {
            return p_rec;
        }
        p_rec++;
    }

    return NULL;
}

/* ------------------------------------------------------------------ */
/*  btm_find_oldest_dev - Return the device record with the oldest    */
/*  timestamp that is still in use and not marked as keep.            */
/*  Fallback: if all candidates are marked keep, pick the oldest      */
/*  in-use record regardless of the keep flag.                        */
/* ------------------------------------------------------------------ */
tBTM_SEC_DEV_REC *btm_find_oldest_dev(void)
{
    tBTM_SEC_DEV_REC *p_rec;
    tBTM_SEC_DEV_REC *p_oldest;
    u32 oldest_ts;
    int i;

    p_rec    = btm_cb.sec_dev_rec;
    p_oldest = btm_cb.sec_dev_rec;
    oldest_ts = 0xFFFFFFFF;

    for (i = 0; i < BTM_SEC_MAX_DEVICE_RECORDS; i++, p_rec++)
    {
        if ((p_rec->sec_flags & BTM_SEC_IN_USE) &&
            !(p_rec->sec_flags & BTM_SEC_LINK_KEY_KNOWN) &&
            p_rec->timestamp < oldest_ts)
        {
            p_oldest  = p_rec;
            oldest_ts = p_rec->timestamp;
        }
    }

    if ((oldest_ts + 0x10000) != 0xFFFF)
        return p_oldest;

    /* Second pass: include keep-flagged devices */
    p_rec = btm_cb.sec_dev_rec;
    for (i = 0; i < BTM_SEC_MAX_DEVICE_RECORDS; i++, p_rec++)
    {
        if ((p_rec->sec_flags & BTM_SEC_IN_USE) &&
            p_rec->timestamp < oldest_ts)
        {
            p_oldest  = p_rec;
            oldest_ts = p_rec->timestamp;
        }
    }

    return p_oldest;
}
