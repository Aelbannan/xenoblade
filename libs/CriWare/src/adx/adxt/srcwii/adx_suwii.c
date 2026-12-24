// Registers the memory and the disc device with cvFs.
// libs/CriWare/src/adx/adxt/srcwii/adx_suwii.c

#include <types.h>
#include "libs/CriWare/src/adx/adxt/adx_errs.h"
#include "libs/CriWare/src/adx/cvfs/cri_cvfs.h"
#include "libs/CriWare/src/adx/gcci/gcci.h"
#include "libs/CriWare/src/adx/mfci/mfci.h"

const char adxwiisdk_verstr[] = "\nADXWIISDK Ver.30Jul2008Patch04 Build:Oct 28 2009 21:11:25\n";
const char* const volatile adxwiisdk_build = adxwiisdk_verstr; // volatile-ok: CRI *_build banner pointer (see ahx_sjd.c)

/* name-guess */
typedef struct ADXWII_SPRM {
    u32 rdmode;            /* 0x00 gcCiSetRdMode() */
} ADXWII_SPRM;

void adxwii_err_dvd(void* obj, const char* msg, s32 level) {
    ADXERR_CallErrFunc1_(msg);
}

/* sprm NULL = defaults */
void ADXWII_SetupDvdFs(const ADXWII_SPRM* sprm) {
    adxwiisdk_build;

    cvFsEntryErrFunc(adxwii_err_dvd, NULL);
    cvFsAddDev("MFS", mfCiGetInterface, NULL);
    cvFsEntryErrFunc(adxwii_err_dvd, NULL);
    cvFsAddDev("GCD", gcCiGetInterface, NULL);
    cvFsSetDefDev("GCD");

    if (sprm != NULL) {
        gcCiSetRdMode(NULL, NULL, NULL, sprm->rdmode);
    } else {
        gcCiSetRdMode(NULL, NULL, NULL, 0);
    }
}
