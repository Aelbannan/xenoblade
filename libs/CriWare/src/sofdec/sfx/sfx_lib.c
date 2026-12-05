// Auto-scaffolded catalog TU for CriWare/src/sofdec/sfx/sfx_lib
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include <string.h>
#include "libs/CriWare/src/sofdec/sfx/sfx_types.h"

extern void* SFXZ_Create(void);
extern void* SFXA_Create(void);
extern void* SFXSUD_Create(void);
extern void SFXZ_Destroy(void* self);
extern void SFXA_Destroy(void* self);
// name-guess: retail .rodata 0x8051D178 is the SFX/WII version string that
// SFX_Init stores in sfx_dummy.
const char sCriSfxVersion[] = "\nCRI SFX/WII Ver.2.48 Build:Oct 28 2009 11:38:06\n";
void sfx_InitHn(SFXHandleState* hn, u32 width, u32 height);

/* ---- SFX library global state ----
 * sfx_libwork is a 0x528-byte structure:
 *   +0x00: init_count (number of times SFX_Init called)
 *   +0x04: max_handles
 *   +0x08: error_fn (function pointer)
 *   +0x0C: error_arg
 *   +0x10: error_count
 *   +0x14: ccirFx
 *   +0x18: handle pool (max_handles entries, each 0xA0 bytes)
 */
/* Retail SFXHandleState entries are 0xA0 bytes; the shared header's
 * SFXHandleState is an unfinished 0x68-byte view, so walk the pool with this
 * local 0xA0-strided entry struct and cast at the API boundaries. */
typedef struct SFXHandlePoolEntry {
    u32 active;        /* 0x00 */
    u8 _04[0x20];      /* 0x04 */
    void* zmv;         /* 0x24 */
    u8 _28[0x08];      /* 0x28 */
    u32 field_0x30;    /* 0x30 */
    u8 _34[0x6C];      /* 0x34 - pad to 0xA0 stride */
} SFXHandlePoolEntry;

typedef struct SFXLibState {
    u32 init_count;       /* 0x00 */
    u32 max_handles;      /* 0x04 */
    void (*error_fn)(u32, const char*);  /* 0x08 */
    u32 error_arg;        /* 0x0C */
    u32 error_count;      /* 0x10 */
    u32 ccirFx;           /* 0x14 */
    SFXHandlePoolEntry handle[8];  /* 0x18, each 0xA0 bytes */
    u8 _518[0x10];        /* 0x518 - pad to 0x528 */
} SFXLibState;

/* JP map names: sfx_init_cnt, sfxcnv_forcesplit, sfx_dummy, sfx_libwork.
 * The explicit zero initialisers keep sfx_init_cnt/sfxcnv_forcesplit ahead of
 * the tentative sfx_dummy/sfx_libwork in .bss, as retail lays them out. */
s32 sfx_init_cnt = 0;
s32 sfxcnv_forcesplit = 0;
s32 sfx_dummy;
SFXLibState sfx_libwork;
void SFX_Init(void) {
    if (sfx_init_cnt < 1) {
        sfx_dummy = (s32)sCriSfxVersion;
        memset(&sfx_libwork, 0, sizeof(SFXLibState));
        sfx_libwork.max_handles = 8;
        sfx_libwork.ccirFx = 1;
        CFT_Init();
        SFXSUD_Init();
        SFXZ_Init();
        SFXA_Init();
        sfxcnv_forcesplit = 0;
        sfx_init_cnt++;
    }
}

void SFX_SetErrFn(void (*fn)(u32, const char*), u32 arg) {
    sfx_libwork.error_fn = fn;
    sfx_libwork.error_arg = arg;
}

/* Walk the handle pool for a free slot; returns the slot pointer or NULL.
 * Inlined by MWCC into SFX_Create (retail shows the loop inlined with a
 * `bne next; b found` exit shape, which the `return p` form reproduces). */
static inline SFXHandlePoolEntry* SFX_FindFreeHandle(void) {
    SFXHandlePoolEntry* p;
    s32 count;

    p = sfx_libwork.handle;
    count = sfx_libwork.max_handles;
    while (count > 0) {
        if (p->active == 0) {
            return p;
        }
        count--;
        p++;
    }
    return NULL;
}

SFXHandleState* SFX_Create(u32 width, s32 height) {
    SFXHandlePoolEntry* hn;
    void* zmv;
    void* alp;

    hn = SFX_FindFreeHandle();
    if (hn == NULL) {
        return (SFXHandleState*)hn;
    }

    /* The work buffer size must be at least 0x301F bytes. */
    if ((unsigned long long)(long long)height < 12319ULL) {
        sfx_libwork.error_count++;
        if (sfx_libwork.error_fn) {
            sfx_libwork.error_fn(sfx_libwork.error_arg,
                                  "E201194: sfx_InitHn: work size is short.");
        }
        return NULL;
    }

    sfx_InitHn((SFXHandleState*)hn, width, height);

    zmv = SFXZ_Create();
    if (zmv == NULL) {
        sfx_libwork.error_count++;
        if (sfx_libwork.error_fn) {
            sfx_libwork.error_fn(sfx_libwork.error_arg,
                                  "E201281: SfxZHn: can't create.");
        }
        if (hn != NULL) {
            void* z = hn->zmv;
            u32 a = hn->field_0x30;
            hn->active = 0;
            SFXZ_Destroy(z);
            SFXA_Destroy((void*)a);
            sfx_libwork.init_count--;
        }
        return NULL;
    }

    hn->zmv = zmv;

    alp = SFXA_Create();
    if (alp != NULL) {
        hn->field_0x30 = (u32)alp;
        sfx_libwork.init_count++;
        return (SFXHandleState*)hn;
    }

    sfx_libwork.error_count++;
    if (sfx_libwork.error_fn) {
        sfx_libwork.error_fn(sfx_libwork.error_arg,
                              "E202011: SfxAHn: can't create.");
    }
    if (hn != NULL) {
        void* z = hn->zmv;
        u32 a = hn->field_0x30;
        hn->active = 0;
        SFXZ_Destroy(z);
        SFXA_Destroy((void*)a);
        sfx_libwork.init_count--;
    }
    return NULL;
}

void sfx_InitHn(SFXHandleState* hn, u32 width, u32 height) {
    memset(hn, 0, 0xA0);
    hn->field_0x04 = 0;
    hn->field_0x08 = 0;
    hn->field_0x0C = 0;
    hn->field_0x28 = 1;
    hn->field_0x2C = 0;
    hn->field_0x34 = 0;
    hn->alignW = (width + 0x1F) & ~0x1F;
    hn->bufASize = hn->alignW + 0x400;
    hn->bufBSize = hn->bufASize + 0x400;
    hn->bufCSize = hn->bufBSize + 0x400;
    hn->width = width;
    hn->height = height;
    hn->field_0x58 = (u32)-1;
    hn->field_0x64 = 0;
    hn->active = 1;
}

void SFX_Destroy(SFXHandleState* hn) {
    if (hn == NULL)
        return;

    void* zmv = hn->zmv;
    u32 f30 = hn->field_0x30;
    hn->active = 0;
    SFXZ_Destroy(zmv);
    SFXA_Destroy((void*)f30);
    sfx_libwork.init_count--;
}

void SFXLIB_Error(void* self, void* stmInf, const char* msg) {
    void (*fn)(u32, const char*) = sfx_libwork.error_fn;
    u32 arg = sfx_libwork.error_arg;
    sfx_libwork.error_count++;
    if (fn) {
        fn(arg, msg);
    }
}

u32 SFX_SetCcirFx(void) {
    return sfx_libwork.ccirFx;
}

u32 SFX_GetForceSplitField(void) {
    return sfxcnv_forcesplit;
}
