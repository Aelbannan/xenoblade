#include <types.h>
#include <revolution/GX.h>
#include <nw4r/math/math_types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/lod/LODMemMan.hpp"
#include "libs/monolib/src/lod/CLODCacheManagerS.hpp"
#include "libs/monolib/src/lod/code_80468434.hpp"

extern "C" {
extern ml::CVec3 sLodGlobalVecA;
extern ml::CVec3 sLodVec3Scratch;
extern ml::CVec3 sLodCameraEyePos;
}

namespace LOD {

struct LodMatEntry {
    ml::CMat34 mtx;
    u8 pad_30[0x48 - 0x30];
};

void UnkClass_804645CC::drawLodRecordExt(UnkClass_804645CC* rec, LODElem48* obj) {
    setLodDepthScale(obj->field_0x3C);

    if ((rec->field_0x24 & lbl_eu_8066A5F0) != 0) {
        if ((rec->field_0x24 & 2) != 0) {
            if (applyLodRangeFade(rec->field_0x1E * 60, rec->field_0x20 * 60,
                                  rec->field_0x22 * 60, rec->field_0x23 * 60) != 0) {
                return;
            }
        } else {
            resetLodFlags();
        }

        if (updateLodFade(rec->field_0x24) != 0) {
            return;
        }

        if ((rec->field_0x24 & 0x80) != 0) {
            if (getLodFadeRatio(rec->field_0x28, rec->field_0x2A) != 0) {
                return;
            }
        }
    } else {
        resetLodFlags();
    }

    selectLodTexCoord(rec->field_0x02);
    applyLodRecState(rec->field_0x00);
    refreshLodView();

    ml::CVec3 v[5];
    nw4r::math::VEC3Scale(v[0], sLodGlobalVecA, obj->field_0x30 * rec->field_0x0C);
    nw4r::math::VEC3Scale(v[4], sLodVec3Scratch, obj->field_0x34 * rec->field_0x10);
    nw4r::math::VEC3Scale(v[1], sLodVec3Scratch, obj->field_0x34 * rec->field_0x18);

    nw4r::math::VEC3Sub(v[2], v[1], v[0]);
    nw4r::math::VEC3Add(v[1], v[1], v[0]);
    nw4r::math::VEC3Sub(v[3], v[4], v[0]);
    nw4r::math::VEC3Add(v[0], v[0], v[4]);

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);

    if (rec->field_0x14) {
        ml::CVec3 dir;
        ml::CVec3 drawPos;
        if ((obj->field_0x44 & 0x20) != 0) {
            const LodMatEntry* mat = (const LodMatEntry*)LodMatrixDataTable;
            mat += ((u16*)LodMatrixIndexTable)[LodMatrixSlotBias];
            ml::CVec3 matPos = mat->mtx.getTranslation();
            nw4r::math::VEC3Sub(dir, sLodCameraEyePos, matPos);
            dir.normalizeSub();
            nw4r::math::VEC3Scale(drawPos, dir, rec->field_0x14);
            nw4r::math::VEC3Add(drawPos, drawPos, matPos);
        } else {
            nw4r::math::VEC3Sub(dir, sLodCameraEyePos, obj->mPos);
            dir.normalizeSub();
            nw4r::math::VEC3Scale(drawPos, dir, rec->field_0x14);
            nw4r::math::VEC3Add(drawPos, drawPos, obj->mPos);
        }

        for (int i = 0; i < 4; i++) {
            GXPosition3f32(drawPos.x + v[i].x, drawPos.y + v[i].y, drawPos.z + v[i].z);
            GXColor1x16(rec->field_0x1C);
            GXTexCoord1x8(rec->field_0x04[i]);
        }
    } else if ((obj->field_0x44 & 0x20) != 0) {
        u16 idx = ((u16*)LodMatrixIndexTable)[LodMatrixSlotBias];
        const LodMatEntry* mat = &((const LodMatEntry*)LodMatrixDataTable)[idx];
        for (int i = 0; i < 4; i++) {
            GXPosition3f32(mat->mtx.m[0][3] + v[i].x, mat->mtx.m[1][3] + v[i].y, mat->mtx.m[2][3] + v[i].z);
            GXColor1x16(rec->field_0x1C);
            GXTexCoord1x8(rec->field_0x04[i]);
        }
    } else {
        for (int i = 0; i < 4; i++) {
            GXPosition3f32(obj->mPos.x + v[i].x, obj->mPos.y + v[i].y, obj->mPos.z + v[i].z);
            GXColor1x16(rec->field_0x1C);
            GXTexCoord1x8(rec->field_0x04[i]);
        }
    }
}

} // namespace LOD
