// Auto-scaffolded catalog TU for CriWare/src/sofdec/sfdcore/mpv/mpv_lib
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>

#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_types.h"

s32 mpvlib_ChkFatal(void);
void mpvlib_InitClip0255(void);

/* Cache-line primitives.  The original CRI MPV source issues dcbi / dcbz_l
 * inline: no MWCC C intrinsic, SDK wrapper or compiler version emits either
 * opcode (__dcbi/__dcbz_l compile to external calls on GC/3.0a5.x and every
 * Wii/1.x), so this is the PLAN 17.6 "original-asm SDK/middleware" minimal
 * inline cache-op macro.  The operands must live in GPRs, hence the register
 * qualifiers at the use sites.  Host/non-MWCC builds: cache ops are no-ops. */
#ifdef __MWERKS__
#define MPV_DCBI(adr, ofs)   asm { dcbi adr, ofs }
#define MPV_DCBZ_L(adr, ofs) asm { dcbz_l adr, ofs }
#else
#define MPV_DCBI(adr, ofs)   ((void)(adr), (void)(ofs))
#define MPV_DCBZ_L(adr, ofs) ((void)(adr), (void)(ofs))
#endif

/* Module .bss (names from the JP map; US 0x80602B80..0x80602FF8).  Retail keeps use_lc/oix/iix in definition order (MWCC appends never-referenced objects in reverse), so their referencing functions were dead-stripped; MPV_Init residual = that .bss order. */
s32 mpvlib_use_lc;
static u32 cri_verstr_ptr;
MpvCfg mpvlib_libwork;
u8 mpv_clip_0_255_tbl[0x400];
u32 mpv_clip_0_255_base;
u32 mpvlib_mpvobj;
s32 mpvlib_oix;
s32 mpvlib_iix;

extern void MPVERR_Init(void);
extern void MPVHDEC_Init(void);
extern void MPVFRM_Init(void);
extern void MPVSL_Init(void);
extern void MPVVLC_Init(void* a, void* b);
extern void MPVBDEC_Init(void* handle);
extern void MPVUMC_Init(void);
extern void MPVCDEC_Init(void* self);
extern void MPVM2V_Init(void);
extern void UTY_MemsetDword(u32* dst, u32 val, u32 n);
extern void UTY_MemcpyDword(u32* dst, const u32* src, u32 n);
void MEM_Copy(void* d, const void* s, u32 n);

extern void MPVM2V_Destroy(void* self);
extern void MPVSL_Destroy(void* self);
extern s32 MPVERR_SetCode(s32 val, u32 err_code);

// Real CriWare rodata objects (JP symbols MPVLIB_version_str / mpvlib_cond_dfl).
// MPVLIB_version_str is one string-table object: two NUL-terminated build stamps
// plus the retail trailing pad byte, exactly 0x58 bytes.
const char MPVLIB_version_str[] =
    "\nCRI MPV/WII Ver.2.067 Build:Oct 28 2009 11:37:59\n"
    "\0"
    "Append: MW4302 WII30Jul2008Patch04\n";

const u32 mpvlib_cond_dfl[0x11] = {
    0x00000000, 0x00000001, 0x00000001, 0x00000000,
    0x00000000, 0x00000000, 0x00000003, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x5A5A5A5A,
};

/* Dead-stripped CriWare API accessor keeping .bss in retail definition order. */
void MPV_SetUseLc(s32 flag) {
    mpvlib_use_lc = flag;
}

s32 MPV_Init(s32 a, s32 b) {
    s32 err;
    u32 aligned;
    register u8* vlc;
    u8* blk;
    register u32 off;

    cri_verstr_ptr = (u32)MPVLIB_version_str;
    err = mpvlib_ChkFatal();
    if (err != 0) {
        /* fatal: the version-mismatch code (0xff03ff05) returns the fatal
         * code unchanged either way */
        if ((u32)(err + 0xfd0000) == 0xff05) {
            return err;
        }
        return err;
    }

    aligned = (u32)(b + 0x1f) & ~0x1f;
    UTY_MemsetDword((u32*)aligned, 0, (u32)((a << 13) + 0x2000) >> 2);
    blk = (u8*)aligned + a * 0xdc0;
    vlc = blk + 0x420;
    if (mpvlib_libwork.flushSw & 0x10000000) {
        for (off = 0; off < 0x1BE0; off += 0x20) {
            MPV_DCBI(vlc, off);
            MPV_DCBZ_L(vlc, off);
        }
    }
    MEM_Copy(&mpvlib_libwork, mpvlib_cond_dfl, 0x40);
    mpvlib_libwork.hnBase = (u32)blk;
    mpvlib_libwork.vlcBase = (u32)vlc;
    mpvlib_libwork.hnNum = a;
    mpvlib_libwork.memBase = aligned;
    MPVERR_Init();
    MPVHDEC_Init();
    MPVFRM_Init();
    MPVSL_Init();
    MPVVLC_Init(vlc + 0x1230, vlc);
    MPVBDEC_Init(vlc);
    MPVUMC_Init();
    MPVCDEC_Init(vlc);
    mpvlib_InitClip0255();
    {
        u8* clip;
        if ((clip = vlc + 0x17e0) != NULL) {
            UTY_MemcpyDword((u32*)clip, (u32*)mpv_clip_0_255_tbl, 0x100);
            mpv_clip_0_255_base = (u32)(vlc + 0x1960);
        }
    }
    {
        s32 n = mpvlib_libwork.hnNum;
        MpvHn* hn = (MpvHn*)mpvlib_libwork.memBase;
        while (n-- > 0) {
            hn->state = MPV_HN_STATE_FREE;
            hn++;
        }
    }
    MPVM2V_Init();
    return 0;
}

extern s32 MPVVLC_IsVlcSizErr(void);
extern s32 criware_803A59B0(void);
extern u32 lbl_eu_8051C29C[];

extern s32 MPVERR_SetCode(s32 val, u32 err_code);
extern s32 MPVDEC_CheckVersion(const void* a, s32 b, s32 c);

s32 mpvlib_ChkFatal(void) {
    s32 endian;
    if (MPVVLC_IsVlcSizErr()) {
        return MPVERR_SetCode(0, 0xff03ff03);
    }
    if (MPVDEC_CheckVersion("2.067", 0xdac, 0x80)) {
        return MPVERR_SetCode(0, 0xff03ff07);
    }
    if (criware_803A59B0()) {
        return MPVERR_SetCode(0, 0xff03ff09);
    }
    /* endianness self-test: on big-endian (target) the first stored byte is 1 */
    endian = 0x01020304;
    if (((u8*)&endian)[0] != 1) {
        /* illegal endianness -- spin forever in an unusable ctr loop */
        for (;;) {
            ((void (*)(void))-1)();
        }
    }
    return 0;
}

/* mpv_clip_0_255_tbl / mpv_clip_0_255_base: module .bss above. */

void mpvlib_InitClip0255(void) {
    u8* q = mpv_clip_0_255_tbl;
    int i;
    for (i = 0; i < 0x180; i++) {
        *q++ = 0;
    }
    for (i = 0; i < 0x100; i++) {
        *q++ = (u8)i;
    }
    for (i = 0; i < 0x180; i++) {
        *q++ = 0xFF;
    }
    mpv_clip_0_255_base = (u32)(mpv_clip_0_255_tbl + 0x180);
}

void mpvlib_InitPicAtr(SfdMpvPicAtr* self) {
    memset(self, 0, 4);
    self->width = 0;
    self->height = 0;
    self->field_0x08 = 0;
    self->field_0x0c = 0;
    self->rateIndex = 0;
    self->time = 0;
    self->type = 0;
    self->field_0x1c = 0;
    self->field_0x20 = 0;
    self->field_0x24 = 0;
    self->field_0x28 = 0;
    self->field_0x2c = 0;
    self->field_0x30 = 0;
    self->field_0x34 = 0;
    self->field_0x38 = 3;
    self->field_0x3c = 1;
    self->field_0x40 = 1;
    self->field_0x44 = 1;
    self->field_0x48 = 0;
    self->field_0x4c = 0;
    self->field_0x50 = -1;
    self->field_0x52 = -1;
    self->field_0x54 = 0;
    self->field_0x55 = -1;
    self->field_0x56 = -1;
    self->field_0x57 = -1;
    self->field_0x58 = 0;
    self->field_0x59 = 1;
    self->field_0x5a = 0;
    self->field_0x5b = 0;
    self->field_0x5c = 0;
    self->field_0x5d = 0xFF;
    self->field_0x5e = -1;
    self->field_0x5f = -1;
    self->field_0x60 = -1;
    self->field_0x61 = 0;
    self->field_0x62 = 0xFF;
    self->field_0x63 = 0xFF;
    self->field_0x64 = 0xFF;
    self->field_0x68 = 0;
}

void MPVUMC_Finish(void);
void MPVSL_Finish(void);
void MPVM2V_Finish(void);


void MPV_Finish(void) {
    MPVUMC_Finish();
    MPVSL_Finish();
    MPVM2V_Finish();
    {
        u32 flag = mpvlib_libwork.flushSw;
        register u8* base = (u8*)mpvlib_libwork.vlcBase;
        register u32 off;
        if (flag & 0x10000000) {
            for (off = 0; off < 0x1BE0; off += 0x20) {
                MPV_DCBI(base, off);
            }
        }
    }
}

void* mpvlib_InitHn(void* self);

/* name-guess: inlined free-handle search.  Retail's found path branches past
 * the not-found `li r3,0` straight to the caller's NULL test (inlined
 * `return h`); the count is only ever the CTR, never decremented in a GPR. */
static MpvHn* mpvlib_SearchFreeHn(void) {
    MpvHn* h = (MpvHn*)mpvlib_libwork.memBase;
    s32 i;
    for (i = 0; i < mpvlib_libwork.hnNum; i++, h++) {
        if (h->state == MPV_HN_STATE_FREE) {
            return h;
        }
    }
    return NULL;
}

void* MPV_Create(void* pool) {
    register MpvHn* h = mpvlib_SearchFreeHn();
    register u32 off;

    if (h == NULL) {
        return NULL;
    }
    /* Invalidate + locked-cache-zero the found block: 0xDC0 bytes. */
    if (mpvlib_libwork.flushSw & 0x10000000) {
        for (off = 0; off < 0xDC0; off += 0x20) {
            MPV_DCBI(h, off);
            MPV_DCBZ_L(h, off);
        }
    }
    return mpvlib_InitHn(h);
}

extern u32 mpvvlc_run_level_0c;
extern u32 mpvvlc_run_level_0b;
extern u32 mpvvlc_run_level_0a;
extern u32 mpvvlc_run_level_1;
extern u32 mpvvlc_run_level_2;
extern u32 mpvvlc_run_level_4;
extern u32 mpvvlc_run_level_8;

void MEM_Copy(void* d, const void* s, u32 n);
void MPVERR_InitErrInf(void* self);
void MPVCMC_InitObj(void* self);
void MPVSL_Create(void* self);
int MPVM2V_Create(void* self);
void MPV_SetUsrSj(void* self, u32 idx, u32 a, u32 b, u32 c);
void MPV_SetPicUsrBuf(void* self, void* a, void* b);

void* mpvlib_InitHn(void* self) {
    MpvHn* hn = (MpvHn*)self;
    u8* b = (u8*)self;
    u32 base = mpvlib_libwork.vlcBase;
    /* VLC block bases derived from the config's vlc-block pointer */
    u32 blk11e0 = base + 0x11E0;
    u32 blk1200 = base + 0x1200;
    u32 blk1100 = base + 0x1100;
    s32 j;

    *(u32*)(b + 0x990) = mpvvlc_run_level_8;
    *(u32*)(b + 0x994) = mpvvlc_run_level_4 - 16;
    *(u32*)(b + 0x998) = mpvvlc_run_level_2 - 32;
    *(u32*)(b + 0x99C) = mpvvlc_run_level_1 - 32;
    /* j doubles as the 4654-load temp and later the SetUsrSj loop counter,
     * keeping it to a single live range/register (matches retail). */
    j = mpvvlc_run_level_0a;
    *(u32*)(b + 0x9A0) = j;
    *(u32*)(b + 0x9A4) = mpvvlc_run_level_0b;
    *(u32*)(b + 0x9A8) = mpvvlc_run_level_0c;
    *(u32*)(b + 0x9B8) = blk11e0;
    *(u32*)(b + 0x9BC) = blk1200;
    *(u32*)(b + 0x9B0) = blk1100;
    {
        u32 clip = mpv_clip_0_255_base;
        *(u32*)(b + 0x9C0) = clip;
        *(u32*)(b + 0xA90) = clip;
    }
    *(u32*)(b + 0xA94) = (u32)self;
    *(u32*)(b + 0xA98) = (u32)(b + 0x380);
    *(u32*)(b + 0xA9C) = *(u32*)(b + 0xA98) + 0x180;
    *(u32*)(b + 0xD0C) = (u32)self + 0x100;
    *(u32*)(b + 0xD10) = (u32)self + 0x180;
    *(u32*)(b + 0xD14) = (u32)self + 0x200;
    *(u32*)(b + 0xD18) = (u32)self + 0x280;
    *(u32*)(b + 0xD1C) = (u32)self;
    *(u32*)(b + 0xD20) = (u32)self + 0x80;
    *(u32*)(b + 0xB0C) = 0;
    MEM_Copy(hn->cfgImg, (u8*)&mpvlib_libwork, 64);
    *(u32*)(b + 0xB54) = 0;
    *(u32*)(b + 0xB58) = 0;
    *(u32*)(b + 0xB50) = 0x7FFFFFFF;
    MPVERR_InitErrInf(b + 0xBDC);
    MPVCMC_InitObj(self);
    mpvlib_InitPicAtr(&hn->picAtr);
    *(u32*)(b + 0xD24) = 0;
    *(u32*)(b + 0xD28) = 0;
    *(u32*)(b + 0xCFC) = 0;
    *(u32*)(b + 0xD00) = 0;
    *(u32*)(b + 0xD04) = 0;
    *(u32*)(b + 0xD08) = 0;
    *(u32*)(b + 0xD38) = 0;
    for (j = 0; j < 4; j++) {
        MPV_SetUsrSj(self, j, 0, 0, 0);
    }
    MPV_SetPicUsrBuf(self, 0, 0);
    *(u32*)(b + 0xDA8) = 0;
    MPVSL_Create(self);
    *(u32*)(b + 0xD54) = (u32)MPVM2V_Create(self);
    *(u32*)(b + 0xB08) = 2;
    return self;
}

void MPV_GetDctCnt(MpvHn* self, u32* out1, u32* out2) {
    *out1 = self->dctCntFwd;
    *out2 = self->dctCntBwd;
}

extern void MPVM2V_Destroy(void* self);
extern void MPVSL_Destroy(void* self);
/* mpvlib_mpvobj: module .bss above. */

s32 MPV_Destroy(register void* self) {
    s32 err;
    /* validate handle: NULL or state != 2(active) is an error; on success
       (state == 2) publish the handle to the globals before tearing down. */
    if (self == NULL) {
        err = -1;
    } else if (((MpvHn*)self)->state != MPV_HN_STATE_USED) {
        err = -1;
    } else {
        mpvlib_mpvobj = (u32)self;
        err = 0;
    }
    if (err != 0) {
        return MPVERR_SetCode(0, 0xff030201);
    }
    MPVM2V_Destroy(self);
    MPVSL_Destroy(self);
    if (mpvlib_libwork.flushSw & 0x10000000) {
        register u32 off;
        for (off = 0; off < 0xDC0; off += 0x20) {
            MPV_DCBI(self, off);
        }
    }
    ((MpvHn*)self)->state = MPV_HN_STATE_FREE;
    return 0;
}

void MPVM2V_SetCond(void* mpv);
s32 MPVERR_SetCode(s32 val, u32 err_code);

s32 MPV_SetCond(void* mpv, s32 cond, s32 val) {
    u8* tbl;
    if (mpv == NULL) {
        /* p walks the handle array; t mirrors it at the cond dword offset */
        s32 n = mpvlib_libwork.hnNum;
        u8* p = (u8*)mpvlib_libwork.memBase;
        u32 off = cond * 4;
        u32 t = off + (u32)p;
        while (n-- > 0) {
            if (*(s32*)(p + 0xb08) == MPV_HN_STATE_USED) {
                *(u32*)(t + 0xb10) = val;
            }
            t += 0xdc0;
            p += 0xdc0;
        }
        tbl = (u8*)&mpvlib_libwork;
    } else {
        s32 err;
        if (mpv == NULL) {
            err = -1;
        } else if (((MpvHn*)mpv)->state != MPV_HN_STATE_USED) {
            err = -1;
        } else {
            mpvlib_mpvobj = (u32)mpv;
            err = 0;
        }
        if (err != 0) {
            return MPVERR_SetCode(0, 0xff030202);
        }
        tbl = (u8*)((MpvHn*)mpv)->cfgImg;
    }
    *(u32*)(tbl + 4 * cond) = val;
    MPVM2V_SetCond(mpv);
    return 0;
}

s32 MPV_GetCond(void* mpv, s32 cond, s32* out) {
    u32* tbl;
    if (mpv == NULL) {
        tbl = (u32*)&mpvlib_libwork;
    } else {
        s32 err;
        if (mpv == NULL) {
            err = -1;
        } else if (((MpvHn*)mpv)->state != MPV_HN_STATE_USED) {
            err = -1;
        } else {
            mpvlib_mpvobj = (u32)mpv;
            err = 0;
        }
        if (err != 0) {
            return MPVERR_SetCode(0, 0xff030210);
        }
        tbl = ((MpvHn*)mpv)->cfgImg;
    }
    *out = tbl[cond];
    return 0;
}

void MPVM2V_SetMbCb(void* self, void* a, void* b, void* c);
void MPV_SetMbCb(MpvHn* self, void* a, void* b, void* c) {
    self->mbVal = (u32)a;
    self->mbCtx = c;
    self->mbCb = (void (*)(void*))b;
    MPVM2V_SetMbCb(self, a, b, c);
}


int MPVLIB_CheckHn(MpvHn* handle) {
    if (handle == NULL) return -1;
    if (handle->state != MPV_HN_STATE_USED) return -1;
    mpvlib_mpvobj = (u32)handle;
    return 0;
}
