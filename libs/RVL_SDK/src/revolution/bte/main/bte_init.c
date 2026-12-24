// bte_init.c - starts the profiles

#include <types.h>
#include "revolution/bte/include/bte_common.h"
#include "revolution/bte/stack/gap/gap_int.h"
#include "revolution/bte/stack/hid/hidd_int.h"
#include "revolution/bte/stack/rfcomm/rfc_int.h"

void BTE_InitStack(void) {
    RFCOMM_Init();
    GAP_Init();
    HID_DevInit();
    HID_HostInit();
}
