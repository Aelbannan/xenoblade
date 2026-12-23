// ADX TSW Wii-side DVD filesystem setup (srcwii).
#include <types.h>

const char adxwiisdk_verstr[] = "\nADXWIISDK Ver.30Jul2008Patch04 Build:Oct 28 2009 21:11:25\n";
const char* const volatile adxwiisdk_build = adxwiisdk_verstr; // volatile-ok: CRI *_build banner pointer (see ahx_sjd.c)

typedef void (*CvFsErrFn)(void* arg, const char* msg, int level);

extern void cvFsEntryErrFunc(CvFsErrFn fn, void* arg);
extern s32 cvFsAddDev(void* name, void* iface, s32 a);
extern void cvFsSetDefDev(void* dev);
extern void gcCiSetRdMode(void* a, void* b, void* c, u32 val);
extern void mfCiGetInterface(void);
extern void gcCiGetInterface(void);
extern void ADXERR_CallErrFunc1_(const char* msg);

// Opaque user-argument record passed through by cvFs (unused here).
typedef struct CvFsErrArg CvFsErrArg;

// cvFs error handler: forward every message to the ADX error func.
void adxwii_err_dvd(CvFsErrArg* arg, const char* msg);

void adxwii_err_dvd(CvFsErrArg* arg, const char* msg) {
    (void)arg;
    ADXERR_CallErrFunc1_(msg);
}

void ADXWII_SetupDvdFs(int media) {
    adxwiisdk_build;

    cvFsEntryErrFunc((CvFsErrFn)adxwii_err_dvd, 0);
    cvFsAddDev((void*)"MFS", mfCiGetInterface, 0);
    cvFsEntryErrFunc((CvFsErrFn)adxwii_err_dvd, 0);
    cvFsAddDev((void*)"GCD", gcCiGetInterface, 0);
    cvFsSetDefDev((void*)"GCD");

    if (media != 0) {
        gcCiSetRdMode(0, 0, 0, *(u32*)media);
    } else {
        gcCiSetRdMode(0, 0, 0, 0);
    }
}
