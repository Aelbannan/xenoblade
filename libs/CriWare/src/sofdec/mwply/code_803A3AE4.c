#include <harness_catalog.h>

__attribute__((aligned(8))) const char lbl_eu_8051BF28[] = {
    0x45, 0x32, 0x30, 0x35, 0x33, 0x30, 0x30, 0x31, 0x20, 0x4D, 0x57, 0x53, 0x46, 0x44, 0x5F, 0x4D, 0x61, 0x6C, 0x6C, 0x6F, 0x63, 0x3A, 0x20, 0x63, 0x6E, 0x74, 0x20, 0x6F, 0x76, 0x65, 0x72, 0x2E, 0x00
};

struct SfdTrIf;
extern const struct SfdTrIf SFD_tr_in_mem;
extern const struct SfdTrIf SFD_tr_sd_mps;
extern const struct SfdTrIf SFD_tr_vd_mpv;
extern char lbl_eu_8051C4E0[];
extern char lbl_eu_8051CCD8[];
extern char lbl_eu_8051C550[];
extern const void* const SFD_tr_uo[16];

const void * const sSfdTrTblMode1[9] __attribute__((aligned(8))) = {
    &SFD_tr_in_mem,
    &SFD_tr_sd_mps,
    &SFD_tr_vd_mpv,
    lbl_eu_8051C4E0,
    0,0,
    lbl_eu_8051CCD8,
    lbl_eu_8051C550,
    SFD_tr_uo
};

__attribute__((aligned(4))) const void * const sSfdTrTblMode2[9] = {
    &SFD_tr_in_mem,
    0,
    &SFD_tr_vd_mpv,
    0,0,0,
    lbl_eu_8051CCD8,
    0,0
};

__attribute__((aligned(4))) const void * const sSfdTrTblMode3[10] = {
    &SFD_tr_in_mem,
    &SFD_tr_sd_mps,
    &SFD_tr_vd_mpv,
    0,0,0,
    lbl_eu_8051CCD8,
    0,
    SFD_tr_uo,
    0
};

typedef struct SfdCondTbl {
    const void* const* tr_tbl;
    u32 words[19];
} SfdCondTbl;

SfdCondTbl sSfdCondTblMode1 = {
    sSfdTrTblMode1,
    { 0, 0x00010000, 0x00050800, 0x00012000, 0, 0, 0, 0, 0, 0, 0x00000800, 3, 0, 0, 0, 3, 0, 0, 0 }
};

SfdCondTbl sSfdCondTblMode2 = {
    sSfdTrTblMode2,
    { 0, 0x00010000, 0x00050800, 0x00012000, 0, 0, 0, 0, 0, 0, 0x00000800, 3, 0, 0, 0, 3, 0, 0, 0 }
};

SfdCondTbl sSfdCondTblMode3 = {
    sSfdTrTblMode3,
    { 0, 0x00010000, 0x00050800, 0x00012000, 0, 0, 0, 0, 0, 0, 0x00000800, 3, 0, 0, 0, 3, 0, 0, 0 }
};

u32 sMpvInfo[9] = {
    0x000000c0, 0x000000f0, 0x00000160, 0x000001e0, 0, 0x00000160, 0x000001e0, 4, 0
};

u32 sAdxtConfig[7] = {
    0x00005dcc, 0x00000120, 0, 2, 0x0000bb80, 0x0000c1c0, 0
};

extern void MWSFSVM_Error(const char* fmt, ...);
extern u32 criware_803A0BA8(void* self, u32 x);
extern s32 criware_803A0BDC(void* self);
extern void criware_803A0C1C(void* self, u32 x);
extern void criware_803A0C20(void* self);

void criware_803A3A48(void* self) {
    s32* entry;
    s32 i;
    for (i = 0; i < 32; i++) {
        entry = (s32*)((u8*)self + (31 - i) * 4 + 0x558);
        if (*entry != 0) {
            if (*(s32*)((u8*)self + 0x540) != 0)
                criware_803A0C1C(self, (u32)*entry);
            else
                criware_803A0C20((void*)*entry);
            (*(s32*)((u8*)self + 0x554))--;
            *entry = 0;
        }
    }
}

void criware_803A3A48(void* self);

s32 criware_803A3AE4(void* self, s32 x) {
    if (x < 0) return 0;
    if (*(s32*)((u8*)self + 0x554) >= 32) {
        MWSFSVM_Error(lbl_eu_8051BF28);
        return 0;
    }
    {
        s32 r;
        if (*(s32*)((u8*)self + 0x540) != 0) {
            r = (s32)criware_803A0BA8(self, (u32)x);
        } else {
            r = (s32)criware_803A0BDC((void*)x);
        }
        if (r == 0) {
            MWSFSVM_Error(lbl_eu_8051BF28);
            return 0;
        }
        *(s32*)((u8*)self + *(s32*)((u8*)self + 0x554) * 4 + 0x558) = r;
        (*(s32*)((u8*)self + 0x554))++;
        return r;
    }
}

void criware_803A3B98(void* self) { *(u32*)((u8*)self + 0x554) = 0; }

u32 fn_803A7320(void* self) { return *(u32*)((u8*)self + 0x554); }

int fn_803A7328(void) { return 0x0; }
