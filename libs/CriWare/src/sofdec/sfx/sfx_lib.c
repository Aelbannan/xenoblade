// sfx_lib.c - library state and handles of SFX

#include <harness_catalog.h>
#include <string.h>
#include "libs/CriWare/src/sofdec/sfx/sfx_types.h"

#define SFX_WORK_SIZ 0x301f  /* smallest work area of a handle */

// name-guess: retail .rodata 0x8051D178 is the SFX/WII version string that
// SFX_Init stores in sfx_dummy.
const char sCriSfxVersion[] = "\nCRI SFX/WII Ver.2.48 Build:Oct 28 2009 11:38:06\n";

typedef struct SFXLibWork {
    s32 numHndl;           /* 0x00 handles in use */
    s32 maxHndl;           /* 0x04 */
    void (*errFn)(void* obj, const char* msg); /* 0x08 */
    void* errObj;          /* 0x0c */
    s32 errCnt;            /* 0x10 */
    s32 ccirFx;            /* 0x14 */
    SFXHandle hndl[8];     /* 0x18 */
    u8 field_0x518[0x10];  /* 0x518 */
} SFXLibWork;              /* 0x528 */

/* JP map names.  The explicit zero initialisers keep sfx_init_cnt and
 * sfxcnv_forcesplit ahead of the tentative definitions in .bss. */
s32 sfx_init_cnt = 0;
s32 sfxcnv_forcesplit = 0;
const char* sfx_dummy;
SFXLibWork sfx_libwork;

void sfx_InitHn(SFXHandle* self, u8* work, s32 workSiz);

void SFX_Init(void) {
    if (sfx_init_cnt < 1) {
        sfx_dummy = sCriSfxVersion;
        memset(&sfx_libwork, 0, sizeof(sfx_libwork));
        sfx_libwork.maxHndl = 8;
        sfx_libwork.ccirFx = 1;
        CFT_Init();
        SFXSUD_Init();
        SFXZ_Init();
        SFXA_Init();
        sfxcnv_forcesplit = 0;
        sfx_init_cnt++;
    }
}

void SFX_SetErrFn(void (*fn)(void* obj, const char* msg), void* obj) {
    sfx_libwork.errFn = fn;
    sfx_libwork.errObj = obj;
}

static SFXHandle* sfx_SearchFreeHn(void) {
    SFXHandle* hn = sfx_libwork.hndl;
    s32 num = sfx_libwork.maxHndl;
    s32 i;

    for (i = 0; i < num; i++) {
        if (hn->used == 0) {
            return hn;
        }
        hn++;
    }
    return NULL;
}

static void sfx_CallErrFn(const char* msg) {
    void (*fn)(void* obj, const char* msg) = sfx_libwork.errFn;
    void* obj = sfx_libwork.errObj;

    sfx_libwork.errCnt++;
    if (fn != NULL) {
        fn(obj, msg);
    }
}

static void sfx_DestroyHn(SFXHandle* self) {
    SFXZmvSlot* zmv;
    SFXAlphaState* alpha;

    if (self == NULL) {
        return;
    }
    zmv = self->zmv;
    alpha = self->alpha;
    self->used = 0;
    SFXZ_Destroy(zmv);
    SFXA_Destroy(alpha);
    sfx_libwork.numHndl--;
}

SFXHandle* SFX_Create(u8* work, s32 workSiz) {
    SFXHandle* self = sfx_SearchFreeHn();
    SFXZmvSlot* zmv;
    SFXAlphaState* alpha;
    s32 ok;

    if (self == NULL) {
        return self;
    }
    ok = (workSiz >= SFX_WORK_SIZ);
    if (ok != 1) {
        sfx_CallErrFn("E201194: sfx_InitHn: work size is short.");
        return NULL;
    }
    sfx_InitHn(self, work, workSiz);
    zmv = SFXZ_Create();
    if (zmv == NULL) {
        sfx_CallErrFn("E201281: SfxZHn: can't create.");
        sfx_DestroyHn(self);
        return NULL;
    }
    self->zmv = zmv;
    alpha = SFXA_Create();
    if (alpha == NULL) {
        sfx_CallErrFn("E202011: SfxAHn: can't create.");
        sfx_DestroyHn(self);
        return NULL;
    }
    self->alpha = alpha;
    sfx_libwork.numHndl++;
    return self;
}

void sfx_InitHn(SFXHandle* self, u8* work, s32 workSiz) {
    memset(self, 0, sizeof(*self));
    self->compoMode = 0;
    self->outPitch = 0;
    self->outHeight = 0;
    self->field_0x28 = 1;
    self->field_0x2c = 0;
    self->tblType = 0;
    self->tbl[0] = (u8*)(((u32)work + 0x1f) & ~0x1f);
    self->tbl[1] = self->tbl[0] + 0x400;
    self->tbl[2] = self->tbl[1] + 0x400;
    self->tbl[3] = self->tbl[2] + 0x400;
    self->work = work;
    self->workSiz = workSiz;
    self->splitField = -1;
    self->cnvBottomUp = 0;
    self->used = 1;
}

void SFX_Destroy(SFXHandle* self) {
    sfx_DestroyHn(self);
}

void SFXLIB_Error(SFXHandle* self, SFXStmInf* inf, const char* msg) {
    sfx_CallErrFn(msg);
}

s32 SFX_SetCcirFx(void) {
    return sfx_libwork.ccirFx;
}

s32 SFX_GetForceSplitField(void) {
    return sfxcnv_forcesplit;
}
