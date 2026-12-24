// Decompiled: btm_discovery_db_init and btm_discovery_db_reset.
//
// These functions manage the BTM service-discovery database
// (btm_cb.discovery_cb).

#include <harness_catalog.h>
#include <string.h>

#include "revolution/BTE/include/bt_target.h"
#include "revolution/BTE/stack/include/bt_types.h"
#include "revolution/BTE/stack/include/sdp_api.h"
#include "revolution/BTE/stack/btm/btm_int.h"
#include "revolution/BTE/stack/include/btu.h"

/* Initializes the discovery database: clears the discovery block, sets up a
   single UUID filter (the public browse group), and calls SDP_InitDiscoveryDb. */
void btm_discovery_db_init(void)
{
    btm_cb.p_discovery_db = (tSDP_DISCOVERY_DB *)btm_cb.discovery_cb.discovery_db;
    memset(&btm_cb.discovery_cb, 0, sizeof(tBTM_DISCOVERY_CB));
    btm_cb.discovery_cb.field_0x18 = 1;
    btm_cb.discovery_cb.uuid_filter.len = LEN_UUID_16;
    btm_cb.discovery_cb.uuid_filter.uu.uuid16 = UUID_SERVCLASS_PUBLIC_BROWSE_GROUP;
    SDP_InitDiscoveryDb(btm_cb.p_discovery_db, BTM_DISCOVERY_DB_SIZE, 1,
                       &btm_cb.discovery_cb.uuid_filter, 0, NULL);
}

/* Resets the discovery database: stops the discovery timer, notifies the
   completion callback if a discovery was active, then re-initializes the DB. */
void btm_discovery_db_reset(void)
{
    btu_stop_timer(&btm_cb.discovery_cb.discovery_timer);
    if (btm_cb.discovery_cb.discovery_active) {
        void (*callback)(UINT16) = btm_cb.discovery_cb.p_discovery_cb;
        btm_cb.discovery_cb.discovery_active = FALSE;
        btm_cb.discovery_cb.p_discovery_cb = NULL;
        if (callback) {
            callback(0);
        }
    }
    btm_cb.p_discovery_db = (tSDP_DISCOVERY_DB *)btm_cb.discovery_cb.discovery_db;
    memset(&btm_cb.discovery_cb, 0, sizeof(tBTM_DISCOVERY_CB));
    btm_cb.discovery_cb.field_0x18 = 1;
    btm_cb.discovery_cb.uuid_filter.len = LEN_UUID_16;
    btm_cb.discovery_cb.uuid_filter.uu.uuid16 = UUID_SERVCLASS_PUBLIC_BROWSE_GROUP;
    SDP_InitDiscoveryDb(btm_cb.p_discovery_db, BTM_DISCOVERY_DB_SIZE, 1,
                       &btm_cb.discovery_cb.uuid_filter, 0, NULL);
}

void btm_discovery_timeout(void) {}
