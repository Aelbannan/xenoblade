#include <harness_catalog.h>
#include <string.h>

// Retail build banner of the library.
const char lsc_version_string[] = "\nLSC/WII Ver.2.30 Build:Oct 28 2009 21:11:24\n";

__attribute__((aligned(8))) const char *const volatile lsc_build[2] = { // volatile-ok: CRI *_build banner pointer (see ahx_sjd.c)
    lsc_version_string, 0
};

u32 lsc_init_cnt[2];
u8 lsc_obj[0x4700];

struct LSC_CriticalSection {
    volatile u32 field_0x0;
    u32 field_0x4;
};

struct LSC_StmEntry {
    s8 field_0x0;
    u8 field_0x1[0x237];
};

void LSC_LockCrs(struct LSC_CriticalSection* cs);
void LSC_UnlockCrs(struct LSC_CriticalSection* cs);
void LSC_Destroy(struct LSC_StmEntry* stm);
void LSC_EntryErrFunc(u32 param1, u32 param2);

void LSC_Init(void) {
    struct LSC_CriticalSection cs;
    (void)lsc_build[0];
    LSC_LockCrs(&cs);
    if (lsc_init_cnt[0] == 0) {
        memset(lsc_obj, 0, 0x4700);
        LSC_EntryErrFunc(0, 0);
    }
    lsc_init_cnt[0]++;
    LSC_UnlockCrs(&cs);
}

void LSC_Finish(void) {
    struct LSC_CriticalSection cs;
    struct LSC_StmEntry* entry;
    s32 i;
    LSC_LockCrs(&cs);
    if (--lsc_init_cnt[0] == 0) {
        entry = (struct LSC_StmEntry*)lsc_obj;
        for (i = 0; i < 0x20; i++) {
            if (entry->field_0x0 == 1) {
                LSC_Destroy(entry);
            }
            entry++;
        }
        memset(lsc_obj, 0, 0x4700);
        LSC_EntryErrFunc(0, 0);
    }
    LSC_UnlockCrs(&cs);
}
