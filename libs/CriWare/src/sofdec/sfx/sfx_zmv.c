// sfx_zmv.c - Z movies: tables turning the luma of a frame into Z values

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfx/sfx_types.h"

void* memset(void* s, int c, size_t n);
int sscanf(const char* str, const char* fmt, ...);
extern void MWSFSVM_Error(const char* message, ...);

void sfxzmv_SetTagGrp(SFXZmvSlot* self);
void sfxzmv_MakeOrgZ32TblByDirect(SFXZmvSlot* self, u32 zmin, u32 zmax, u32* org);
void sfxzmv_MakeOrgZ32TblByCCIR(SFXZmvSlot* self, u32 zmin, u32 zmax, u32* tbl);
void sfxzmv_MakeZ16TblFromOrgZ32(SFXZmvSlot* self, u32* org, u16* tbl);
void sfxzmv_MakeZ32TblFromOrgZ32(SFXZmvSlot* self, u32* org, u32* tbl);

SFXZmvGlobal sfxz_work_area; // name-guess

void SFXZ_Init(void) {
    memset(&sfxz_work_area, 0, 0x26c);
    sfxz_work_area.maxCount = 8;
    sfxz_work_area.projMode = 0;
}

static SFXZmvSlot* sfxz_SearchFreeSlot(void) {
    SFXZmvSlot* slot = sfxz_work_area.slots;
    s32 num = sfxz_work_area.maxCount;
    s32 i;

    for (i = 0; i < num; i++) {
        if (slot->used == 0) {
            return slot;
        }
        slot++;
    }
    return NULL;
}

SFXZmvSlot* SFXZ_Create(void) {
    SFXZmvSlot* self = sfxz_SearchFreeSlot();

    if (self == NULL) {
        return self;
    }
    self->znear = 0.0f;
    self->zfar = 0.0f;
    self->makeTbl = NULL;
    self->field_0x48 = 0;
    self->zbit = 0;
    sfxz_work_area.count++;
    self->used = 1;
    return self;
}

void SFXZ_Destroy(SFXZmvSlot* self) {
    if (self == NULL) {
        return;
    }
    self->used = 0;
    sfxz_work_area.count--;
}

void SFXZ_SetTagInf(SFXZmvSlot* self, u8* data, s32 size) {
    self->tag.valid = 1;
    self->tag.ck.data = data;
    self->tag.ck.len = size;
    sfxzmv_SetTagGrp(self);
}

void sfxzmv_SetTagGrp(SFXZmvSlot* self) {
    SJCK ck;
    SJCK out;

    if (self->tag.ck.data == NULL) {
        self->hdr.valid = 1;
        self->hdr.ck.data = NULL;
        self->hdr.ck.len = 0;
        self->frm.valid = 1;
        self->frm.ck.data = NULL;
        self->frm.ck.len = 0;
        return;
    }
    ck.data = self->tag.ck.data;
    ck.len = self->tag.ck.len;
    SJ_SearchTag(&ck, "ZMHDR", "SFXINFE", &out);
    self->hdr.valid = 1;
    self->hdr.ck.data = out.data;
    self->hdr.ck.len = out.len;
    SJ_SearchTag(&ck, "ZMVFRM", "SFXINFE", &out);
    self->frm.valid = 1;
    self->frm.ck.data = out.data;
    self->frm.ck.len = out.len;
}

/* Z range of one frame: ZMFSIZE holds the size of a line of ZMFDATA, each
 * line the frame number, the nearest and the farthest Z */
void SFXZ_GetZfrmRange(SFXZmvSlot* self, s32 frmNo, s32* zmin, s32* zmax) {
    const char* endTag;
    const char* tag;
    char* text;
    int lineSiz;
    int no;
    int lo;
    int hi;

    endTag = "SFXINFE";
    tag = "ZMFSIZE";
    if (self->frm.valid != 1 || self->frm.ck.data == NULL) {
        text = NULL;
    } else {
        SJCK out;
        SJCK ck;

        ck.data = self->frm.ck.data;
        ck.len = self->frm.ck.len;
        SJ_SearchTag(&ck, tag, endTag, &out);
        text = (char*)out.data;
    }
    if (text == NULL) {
        *zmin = 0;
        *zmax = 0x7FFFFFFF;
        return;
    }
    sscanf(text, "%lx", &lineSiz);
    endTag = "SFXINFE";
    tag = "ZMFDATA";
    if (self->frm.valid != 1 || self->frm.ck.data == NULL) {
        text = NULL;
    } else {
        SJCK out;
        SJCK ck;

        ck.data = self->frm.ck.data;
        ck.len = self->frm.ck.len;
        SJ_SearchTag(&ck, tag, endTag, &out);
        text = (char*)out.data;
    }
    if (text == NULL) {
        *zmin = 0x7FFFFFFF;
        return;
    }
    sscanf(text + lineSiz * frmNo, "%lx %lx %lx", &no, &lo, &hi);
    *zmin = lo;
    *zmax = hi;
}

/* Luma levels 0-8 are nearest, 9-16 zmin, 224-239 zmax, 240-255 farthest */
/* The ramp both table makers fill org with; retail holds it twice */
#define SFXZMV_MAKE_ORG_Z32_TBL(org, zmin, zmax, i) \
    do { \
        if (zmax == 0x80000000) { \
            zmax = 0x7FFFFFFF; \
        } \
        if (zmin == 0x80000000) { \
            zmin = 0x7FFFFFFF; \
        } \
        for (i = 0; i < 9; i++) { \
            org[i] = 0; \
        } \
        for (i = 9; i < 17; i++) { \
            org[i] = zmin; \
        } \
        if (zmin == zmax) { \
            for (i = 17; i < 224; i++) { \
                org[i] = zmin; \
            } \
        } else { \
            for (i = 17; i < 224; i++) { \
                org[i] = zmin + (u32)(i - 17) * ((zmax - zmin) / 207U); \
            } \
        } \
        for (i = 224; i < 240; i++) { \
            org[i] = zmax; \
        } \
        for (i = 240; i < 256; i++) { \
            org[i] = 0x7FFFFFFF; \
        } \
    } while (0)

void sfxzmv_MakeOrgZ32TblByDirect(SFXZmvSlot* self, u32 zmin, u32 zmax, u32* org) {
    s32 i;

    SFXZMV_MAKE_ORG_Z32_TBL(org, zmin, zmax, i);
}

/* The luma levels were stretched to 0-255 before: undo it.  tbl also holds
 * the unstretched table and the level of each luma value behind the result. */
void sfxzmv_MakeOrgZ32TblByCCIR(SFXZmvSlot* self, u32 zmin, u32 zmax, u32* tbl) {
    u8* level;
    u32* org;
    s32 i;

    org = tbl + 256;
    level = (u8*)(org + 256);

    for (i = 0; i < 16; i++) {
        level[i] = 0;
    }
    for (i = 16; i < 236; i++) {
        level[i] = 1.164f * (i - 16);
    }
    for (i = 236; i < 256; i++) {
        level[i] = 255;
    }
    SFXZMV_MAKE_ORG_Z32_TBL(org, zmin, zmax, i);
    for (i = 0; i < 256; i++) {
        tbl[i] = org[level[i]];
    }
}

void SFXZ_MakeCnvZTbl(SFXZmvSlot* self, s32 frmNo, u8* tbl) {
    s32 lo;
    s32 hi;
    s32 zmin;
    s32 zmax;
    u32* org;

    SFXZ_GetZfrmRange(self, frmNo, &lo, &hi);
    zmax = hi;
    zmin = lo;
    org = (u32*)(tbl + 0x400);
    memset(tbl, 0, 0x400);
    if (SFX_SetCcirFx() == 1) {
        sfxzmv_MakeOrgZ32TblByCCIR(self, zmin, zmax, org);
    } else {
        sfxzmv_MakeOrgZ32TblByDirect(self, zmin, zmax, org);
    }
    if (self->makeTbl == NULL) {
        if (self->zbit == 16) {
            sfxzmv_MakeZ16TblFromOrgZ32(self, org, (u16*)tbl);
        } else {
            sfxzmv_MakeZ32TblFromOrgZ32(self, org, (u32*)tbl);
        }
    } else {
        self->makeTbl(org, tbl, self->znear, self->zfar);
    }
}

/* org holds linear Z values of 31 bits; a perspective projection needs their
 * reciprocals between the two clip planes */
void sfxzmv_MakeZ16TblFromOrgZ32(SFXZmvSlot* self, u32* org, u16* tbl) {
    f64 znear = self->znear;
    f64 zfar = self->zfar;
    s32 i;

    if (sfxz_work_area.projMode == 1) {
        for (i = 0; i < 256; i++) {
            tbl[i] = org[i] >> 15;
        }
    } else {
        f64 scale = 1.0 / (zfar - znear);
        f64 a = 65535.0 * zfar * scale;
        f64 b = zfar * (65535.0 * scale * znear);

        for (i = 0; i < 256; i++) {
            if (org[i] == 0) {
                org[i] = 1;
            }
            tbl[i] = a - b / (zfar * org[i] / 2147483647.0);
        }
    }
}

void sfxzmv_MakeZ32TblFromOrgZ32(SFXZmvSlot* self, u32* org, u32* tbl) {
    f64 znear = self->znear;
    f64 zfar = self->zfar;
    s32 i;

    if (sfxz_work_area.projMode == 1) {
        for (i = 0; i < 256; i++) {
            tbl[i] = org[i] >> 7 << 8;
        }
    } else {
        f64 scale = 1.0 / (zfar - znear);
        f64 a = 16777215.0 * zfar * scale;
        f64 b = zfar * (16777215.0 * scale * znear);

        for (i = 0; i < 256; i++) {
            if (org[i] == 0) {
                org[i] = 1;
            }
            tbl[i] = a - b / (zfar * org[i] / 2147483647.0);
        }
    }
}

// name-guess: these non-retail-named functions are kept out of the linked
// game; their error strings are the orphan tail of this TU's retail string
// pool (RECIPE D / dead-stripped functions).
// name-guess: SFXZ_SetZclip is named by the retail E201314 error string; the
// -14.0f zclip bound is the orphan float at retail .rodata+0x38.
void SFXZ_SetZclip(f32 zclip) {
    if (zclip < -14.0f) {
        MWSFSVM_Error("E201314: SFXZ_SetZclip : zclip is invalid.");
    }
}

const char* sfxz_GetCompoTagName(void) {
    return "COMPO";
}

void sfxz_ReportZclipNotSet(void) {
    MWSFSVM_Error("E201315: sfxcnv_CnvFrmZcmn : zclip is not set.");
}

void sfxz_ReportFrmfmtUnsupported(void) {
    MWSFSVM_Error("E201191: SFX_CnvFrmZcmn : frmfmt is not support.");
}

void sfxz_ReportPitchHeight10(void) {
    MWSFSVM_Error("E05070810: please set pitch by mwPlyFxSetOutBufPitchHeight().");
    MWSFSVM_Error("E05070811: please set pitch by mwPlyFxSetOutBufPitchHeight().");
}

void sfxz_ReportInvalidZbit(void) {
    MWSFSVM_Error("E201313: sfxcnv_CnvZbitToCft : zbit is invalid.");
}

void sfxz_ReportPitchHeight12(void) {
    MWSFSVM_Error("E05070812: please set pitch by mwPlyFxSetOutBufPitchHeight().");
    MWSFSVM_Error("E05070813: please set pitch by mwPlyFxSetOutBufPitchHeight().");
}
