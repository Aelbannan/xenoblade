// Bluetooth device address helpers.

#include <revolution/BTE/stack/include/bt_types.h>
#include <revolution/BTE/bta/include/bd.h>

const BD_ADDR bd_addr_null = {0, 0, 0, 0, 0, 0};

void bdcpy(BD_ADDR a, const BD_ADDR b) {
    int i;

    for (i = BD_ADDR_LEN; i != 0; i--) {
        *a++ = *b++;
    }
}

/* Compare two BD_ADDRs byte by byte; -1 on first mismatch, 0 when equal. */
int bdcmp(const BD_ADDR a, const BD_ADDR b) {
    int i;

    for (i = 0; i < BD_ADDR_LEN; i++) {
        if (*a++ != *b++) {
            return -1;
        }
    }
    return 0;
}
