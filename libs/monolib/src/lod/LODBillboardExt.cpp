#include <types.h>
#include <revolution/GX.h>
#include <nw4r/math/math_types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/lod/LODMemMan.hpp"
#include "libs/monolib/src/lod/CLODCacheManagerS.hpp"
#include "libs/monolib/src/lod/LODObjectDraw.hpp"

namespace LOD {


void LODBillboard::drawLodRecordExt(LODBillboard* rec, LODElemDesc* obj) {
    setAmbientScale(obj->mAmbientScale);

    if ((rec->mFlags & sLodMask) != 0) {
        if ((rec->mFlags & LOD_COMMAND_TIME_RANGE) != 0) {
            if (applyLodTimeFade(rec->mStartMinute * 60, rec->mEndMinute * 60,
                                  rec->mFadeInMinutes * 60, rec->mFadeOutMinutes * 60) != 0) {
                return;
            }
        } else {
            resetLodFlags();
        }

        if (updateLodFade(rec->mFlags) != 0) {
            return;
        }

        if ((rec->mFlags & LOD_COMMAND_GROUP) != 0) {
            if (getLodFadeRatio(rec->mGroup, rec->mGroupFadeFrames) != 0) {
                return;
            }
        }
    } else {
        resetLodFlags();
    }

    selectLodTexCoord(rec->mTexCoordSel);
    applyLodRecState(rec->mStateIndex);
    refreshLodView();

    ml::CVec3 v[5];
    nw4r::math::VEC3Scale(v[0], sLodCameraRight, obj->mScaleX * rec->mHalfWidth);
    nw4r::math::VEC3Scale(v[4], sLodCameraUp, obj->mScaleY * rec->mTop);
    nw4r::math::VEC3Scale(v[1], sLodCameraUp, obj->mScaleY * rec->mBottom);

    nw4r::math::VEC3Sub(v[2], v[1], v[0]);
    nw4r::math::VEC3Add(v[1], v[1], v[0]);
    nw4r::math::VEC3Sub(v[3], v[4], v[0]);
    nw4r::math::VEC3Add(v[0], v[0], v[4]);

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);

    if (rec->mViewOffset) {
        ml::CVec3 dir;
        ml::CVec3 drawPos;
        if ((obj->mFlags & LODElemDesc::FLAG_MOVING) != 0) {
            const LODAnimElem* mat = LodMatrixDataTable;
            mat += LodMatrixIndexTable[LodMatrixSlotBias];
            ml::CVec3 matPos = mat->mMtx.getTranslation();
            nw4r::math::VEC3Sub(dir, sLodCameraEyePos, matPos);
            dir.normalizeSub();
            nw4r::math::VEC3Scale(drawPos, dir, rec->mViewOffset);
            nw4r::math::VEC3Add(drawPos, drawPos, matPos);
        } else {
            nw4r::math::VEC3Sub(dir, sLodCameraEyePos, obj->mPos);
            dir.normalizeSub();
            nw4r::math::VEC3Scale(drawPos, dir, rec->mViewOffset);
            nw4r::math::VEC3Add(drawPos, drawPos, obj->mPos);
        }

        for (int i = 0; i < 4; i++) {
            GXPosition3f32(drawPos.x + v[i].x, drawPos.y + v[i].y, drawPos.z + v[i].z);
            GXColor1x16(rec->mColorIndex);
            GXTexCoord1x8(rec->mTexCoords[i]);
        }
    } else if ((obj->mFlags & LODElemDesc::FLAG_MOVING) != 0) {
        u16 idx = LodMatrixIndexTable[LodMatrixSlotBias];
        const LODAnimElem* mat = &LodMatrixDataTable[idx];
        for (int i = 0; i < 4; i++) {
            GXPosition3f32(mat->mMtx.m[0][3] + v[i].x, mat->mMtx.m[1][3] + v[i].y, mat->mMtx.m[2][3] + v[i].z);
            GXColor1x16(rec->mColorIndex);
            GXTexCoord1x8(rec->mTexCoords[i]);
        }
    } else {
        for (int i = 0; i < 4; i++) {
            GXPosition3f32(obj->mPos.x + v[i].x, obj->mPos.y + v[i].y, obj->mPos.z + v[i].z);
            GXColor1x16(rec->mColorIndex);
            GXTexCoord1x8(rec->mTexCoords[i]);
        }
    }
}

} // namespace LOD
