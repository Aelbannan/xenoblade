// Link stream controller: initialisation.
// libs/CriWare/src/adx/lsc/lsc_ini.c

#include <harness_catalog.h>
#include <string.h>
#include "libs/CriWare/src/adx/lsc/lsc.h"

// Retail build banner of the library.
const char lsc_version_string[] = "\nLSC/WII Ver.2.30 Build:Oct 28 2009 21:11:24\n";

__attribute__((aligned(8))) const char *const volatile lsc_build[2] = { // volatile-ok: CRI *_build banner pointer (see ahx_sjd.c)
    lsc_version_string, 0
};

s32 lsc_init_cnt;
__declspec(align(8)) LSC_OBJ lsc_obj[LSC_MAX_OBJ];

void LSC_Init(void) {
    s32 crs;

    (void)lsc_build[0];
    LSC_LockCrs(&crs);
    if (lsc_init_cnt == 0) {
        memset(lsc_obj, 0, sizeof(lsc_obj));
        LSC_EntryErrFunc(NULL, NULL);
    }
    lsc_init_cnt++;
    LSC_UnlockCrs(&crs);
}

void LSC_Finish(void) {
    s32 crs;
    LSC* lsc;
    s32 i;

    LSC_LockCrs(&crs);
    if (--lsc_init_cnt == 0) {
        lsc = lsc_obj;
        for (i = 0; i < LSC_MAX_OBJ; i++) {
            if (lsc->used == 1) {
                LSC_Destroy(lsc);
            }
            lsc++;
        }
        memset(lsc_obj, 0, sizeof(lsc_obj));
        LSC_EntryErrFunc(NULL, NULL);
    }
    LSC_UnlockCrs(&crs);
}
