// sfx_set.c - settings of an SFX conversion handle

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfx/sfx_types.h"

void SFX_SetCompoMode(SFXHandle* self, s32 compoMode) {
    self->compoMode = compoMode;
}

void SFX_SetOutBufSize(SFXHandle* self, s32 pitch, s32 height) {
    self->outPitch = pitch;
    self->outHeight = height;
}

void SFX_SetUnitWidth(SFXHandle* self, s32 unitWidth) {
    self->unitWidth = unitWidth;
}

static void sfx_SetZmvTag(SFXZmvSlot* zmv, u8* data, s32 size) {
    SJCK tag;
    SJCK ck;

    ck.data = data;
    ck.len = size;
    if (SJ_SearchTag(&ck, "SFXZ", "SFXINFE", &tag) == NULL) {
        SFXZ_SetTagInf(zmv, NULL, 0);
    } else {
        SFXZ_SetTagInf(zmv, tag.data, tag.len);
    }
}

void SFX_SetTagInf(SFXHandle* self, u8* data, s32 size) {
    self->tag.data = data;
    self->tag.len = size;
    sfx_SetZmvTag(self->zmv, data, size);
    self->tagValid = 1;
}

void SFX_GetTagInf(SFXHandle* self, u8** data, s32* size) {
    if (self->tagValid != 1) {
        *data = NULL;
        *size = 0;
    } else {
        *data = self->tag.data;
        *size = self->tag.len;
    }
}

void SFX_GetZfrmRange(SFXHandle* self, SFXStmInf* inf, s32* zmin, s32* zmax) {
    SFXZ_GetZfrmRange(self->zmv, inf->frmNo, zmin, zmax);
}

s32 SFX_GetSplitField(SFXHandle* self) {
    return self->splitField;
}

s32 SFX_GetProgOut(SFXHandle* self) {
    return self->progOut;
}

s32 SFX_GetCnvBottomUp(SFXHandle* self) {
    return self->cnvBottomUp;
}

/* Moves the start of one plane by x bytes and y lines (guessed name) */
static void sfx_ShiftPlane(SFXStmPlane* plane, s32 x, s32 y) {
    s32 height = plane->height;

    plane->ptr = plane->ptr + y * plane->pitch + x;
    plane->height = height - y;
}

/* Moves the start of the frame by whole 2x2 pixel blocks */
void SFX_ShiftYccPtrByPix(SFXStmInf* inf, s32 pixX, s32 pixY) {
    s32 y = pixY / 2 * 2;
    s32 x = pixX / 2 * 2;

    sfx_ShiftPlane(&inf->y, x, y);
    sfx_ShiftPlane(&inf->cb, x / 2, y / 2);
    sfx_ShiftPlane(&inf->cr, x / 2, y / 2);
}
