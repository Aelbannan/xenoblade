// monolib/src/scn/CScnEnvLgtWork.cpp
#include <harness_catalog.h>
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnEnvLgtWork.hpp"
#include <nw4r/db/db_assert.h>
#include <nw4r/g3d/g3d_anmclr.h>
#include <nw4r/g3d/g3d_anmobj.h>
#include <nw4r/g3d/g3d_anmscn.h>
#include <nw4r/g3d/g3d_anmtexpat.h>
#include <nw4r/g3d/g3d_anmtexsrt.h>
#include <nw4r/g3d/g3d_fog.h>
#include <nw4r/g3d/g3d_scnmdl.h>
#include <nw4r/g3d/g3d_scnobj.h>
#include <nw4r/g3d/g3d_scnroot.h>
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resanmchr.h>
#include <nw4r/math/math_arithmetic.h>
#include <nw4r/math/math_triangular.h>
#include <revolution/MTX.h>
#include "monolib/math/CCol3.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrl.hpp"
#include <new>
#include "monolib/scn/code_804BD8E8.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "libs/monolib/src/scn/CScnFogMan.hpp"
#include "monolib/scn/CScnBloom.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/scn/code_804BF59C.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/util/reslist.hpp"

// Copies the description of a filter from the resource and finds its curves and flash rows.
void CScnEnvLgtFilter::init(const CScnEnvLgtFilterDesc* src, const u8* resource) {
    mSrcFlags = (u16)src->mFlags;
    mType = src->mType;
    mBlendMode = src->mBlendMode;
    mBlendFormat = src->mBlendFormat;
    mHalfSize = src->mHalfSize;
    mBloomFormat = src->mBloomFormat;
    mBlurFormat = src->mBlurFormat;
    mFourTap = src->mFourTap;
    mTileDivisor = src->mTileDivisor;
    mValueNum = src->mValueNum;
    mFlags = 0;
    mTrackList = src->mTrackList;
    for (int r = 0; r < ROW_NUM; r++) {
        for (int i = 0; i < mValueNum; i++) {
            mValues[r][i] = src->mValues[i];
        }
    }
    const f32* rows = reinterpret_cast<const f32*>(resource + src->mFlashRowOffset);
    for (int i = 0; i < 2; i++) {
        if (src->mFlags & (1u << i)) {
            mFlags |= (u16)(2u << i);
            mKeyNum[i] = src->mKeyNum[i];
            mCurves[i] = reinterpret_cast<const CScnEnvLgtFilterCurve*>(resource + src->mCurveOffset[i]);
            if (src->mFlags & 0x8) {
                mFlags |= FLAG_FLASH_ROWS;
                mFlashRows[i][0] = rows;
                rows += mValueNum * (mKeyNum[i] + 1);
            }
            if (src->mFlags & 0x10) {
                mFlags |= FLAG_FLASH_ROWS << 1;
                mFlashRows[i][1] = rows;
                rows += mValueNum * (mKeyNum[i] + 1);
            }
        }
    }
    if (src->mFlags & 0x4) {
        mFlags |= FLAG_ANIMATED;
    }
}

// Gives the values to the blend filter, easing towards the values of curve `row`. Returns 0 when the
// filter has nothing to draw.
int CScnEnvLgtFilter::applyBlend(CScnBlend* out, int row) {
    if (mFlags & FLAG_OFF) return 0;
    switch (mBlendMode) {
    case 0:
        out->mBlendType = GX_BM_BLEND;
        out->mBlendSrc = GX_BL_SRCALPHA;
        out->mBlendDst = GX_BL_INVSRCALPHA;
        out->mBlendOp = GX_LO_CLEAR;
        break;
    case 1:
        out->mBlendType = GX_BM_BLEND;
        out->mBlendSrc = GX_BL_SRCALPHA;
        out->mBlendDst = GX_BL_ONE;
        out->mBlendOp = GX_LO_CLEAR;
        break;
    case 2:
        out->mBlendType = GX_BM_SUBTRACT;
        out->mBlendSrc = GX_BL_SRCALPHA;
        out->mBlendDst = GX_BL_INVSRCALPHA;
        out->mBlendOp = GX_LO_CLEAR;
        break;
    case 3:
        out->mBlendType = GX_BM_BLEND;
        out->mBlendSrc = GX_BL_INVDSTCLR;
        out->mBlendDst = GX_BL_ZERO;
        out->mBlendOp = GX_LO_CLEAR;
        break;
    }
    out->mTexFormat = sLgtFilterFormats[mBlendFormat];
    out->setHalfSize(mHalfSize != 0);
    f32* dst = mValues[ROW_OUT];
    if (mFlags & FLAG_CURVES) {
        for (int i = 0; i < mValueNum; i++) {
            dst[i] += 0.1f * (mValues[row][i] - dst[i]);
        }
        if (dst[3] <= 0.0f) {
            return 0;
        }
    }
    out->mRect.color = ml::CCol4(dst[0], dst[1], dst[2], dst[3]);
    out->mRect.tint = ml::CCol3(dst[4], dst[5], dst[6]);
    return 1;
}

// Gives the values to a bloom filter, as applyBlend does.
int CScnEnvLgtFilter::applyBloom(CScnBloomBase* out, int row) {
    if (mFlags & FLAG_OFF) return 0;
    switch (mBlendMode) {
    case 0:
        out->mBlendType = GX_BM_BLEND;
        out->mBlendSrc = GX_BL_SRCALPHA;
        out->mBlendDst = GX_BL_INVSRCALPHA;
        out->mBlendOp = GX_LO_CLEAR;
        break;
    case 1:
        out->mBlendType = GX_BM_BLEND;
        out->mBlendSrc = GX_BL_SRCALPHA;
        out->mBlendDst = GX_BL_ONE;
        out->mBlendOp = GX_LO_CLEAR;
        break;
    case 2:
        out->mBlendType = GX_BM_SUBTRACT;
        out->mBlendSrc = GX_BL_SRCALPHA;
        out->mBlendDst = GX_BL_INVSRCALPHA;
        out->mBlendOp = GX_LO_CLEAR;
        break;
    case 3:
        out->mBlendType = GX_BM_BLEND;
        out->mBlendSrc = GX_BL_INVDSTCLR;
        out->mBlendDst = GX_BL_ZERO;
        out->mBlendOp = GX_LO_CLEAR;
        break;
    }
    f32* dst = mValues[ROW_OUT];
    out->mTexFormat = sLgtFilterFormats[mBloomFormat];
    out->mBlurTexFormat = sLgtFilterFormats[mBlurFormat];
    out->mTileDivisor = sLgtFilterTileDivisors[mTileDivisor];
    out->mFourTap = (u8)mFourTap;
    if (mFlags & FLAG_CURVES) {
        for (int i = 0; i < mValueNum; i++) {
            dst[i] += 0.1f * (mValues[row][i] - dst[i]);
        }
        if (dst[3] <= 0.0f) {
            return 0;
        }
    }
    out->mColor = ml::CCol4(dst[0], dst[1], dst[2], dst[3]);
    out->mBlurStep = dst[4];
    out->mPassNum = (u8)(int)dst[5];
    if (mType == TYPE_BLOOM) {
        out->mMaxLevel = (u8)(int)dst[6];
        out->mMinLevel = (u8)(int)dst[7];
    }
    return 1;
}

// Values of both curves at `time`. `idx` is the flash slot + 1, or 0 without a flash; `val` is the
// weight of the flash blend.
void CScnEnvLgtFilter::updateValues(u32 time, int idx, float val) {
    int changed = 0;
    if (idx != 0) {
        if (mFlags & (FLAG_FLASH_ROWS << (idx - 1))) {
            mFlags |= FLAG_FLASH;
            changed = 1;
        }
    } else if ((mFlags & FLAG_FLASH) && 1.0f == val) {
        mFlags &= ~FLAG_FLASH;
    }

    for (int layer = 0; layer < 2; layer++) {
        if (!(mFlags & (2 << layer))) {
            continue;
        }
        const CScnEnvLgtFilterCurve* list = mCurves[layer];
        // The last curve entry whose start time has passed.
        const CScnEnvLgtFilterKey* cur = nullptr;
        const CScnEnvLgtFilterKey* prev = nullptr;
        int pos = 0;
        const CScnEnvLgtFilterKey* entry = list->mKeys;
        for (int i = 0; i < mKeyNum[layer]; i++) {
            if (entry->mTime * 60 > (int)time) {
                break;
            }
            prev = cur;
            cur = entry;
            pos++;
            entry++;
        }
        if (cur != nullptr) {
            if ((cur->mTime + cur->mFade) * 60 > (int)time) {
                // Inside the entry: blend from the previous row toward it.
                f32 rest = (f32)((cur->mTime + cur->mFade) * 60 - (int)time) / (f32)(cur->mFade * 60);
                f32 done = 1.0f - rest;
                for (int i = 0; i < mValueNum; i++) {
                    mValues[layer][i] = done * cur->mValues[i];
                }
                if (prev != nullptr) {
                    for (int i = 0; i < mValueNum; i++) {
                        mValues[layer][i] += rest * prev->mValues[i];
                    }
                } else {
                    for (int i = 0; i < mValueNum; i++) {
                        mValues[layer][i] += rest * list->mDefaults[i];
                    }
                }
                if (changed) {
                    const f32* curRow;
                    const f32* prevRow = *(mFlashRows[layer] + idx - 1);
                    curRow = prevRow + pos * mValueNum;
                    if (prev != nullptr) {
                        prevRow += (pos - 1) * mValueNum;
                    }
                    for (int i = 0; i < mValueNum; i++) {
                        mValues[layer][i] = rest * prevRow[i] + done * curRow[i];
                    }
                }
            } else {
                for (int i = 0; i < mValueNum; i++) {
                    mValues[layer][i] = cur->mValues[i];
                }
                if (changed) {
                    const f32* row = *(mFlashRows[layer] + idx - 1) + pos * mValueNum;
                    for (int i = 0; i < mValueNum; i++) {
                        mValues[layer][i] = row[i];
                    }
                }
            }
        } else {
            for (int i = 0; i < mValueNum; i++) {
                mValues[layer][i] = list->mDefaults[i];
            }
            if (changed) {
                const f32* row = *(mFlashRows[layer] + idx - 1);
                for (int i = 0; i < mValueNum; i++) {
                    mValues[layer][i] = row[i];
                }
            }
        }
        if (mFlags & FLAG_FLASH) {
            // Active fade: cross-blend the row with the saved one.
            for (int i = 0; i < mValueNum; i++) {
                mValues[layer][i] = val * mValues[layer][i] + (1.0f - val) * mValues[layer + 2][i];
            }
        }
    }
}

// Saves the current values as the start of a flash blend.
void CScnEnvLgtFilter::saveValues() {
    for (int i = 0; i < mValueNum; i++) {
        mValues[2][i] = mValues[0][i];
        mValues[3][i] = mValues[1][i];
    }
}

void CScnEnvLgtAnim::setColorR(CScnEnvLgtAnimLight* dst, float v) {
    dst->mColor.r = v;
    mStatus |= STATUS_COLOR;
}

void CScnEnvLgtAnim::setColorG(CScnEnvLgtAnimLight* dst, float v) {
    dst->mColor.g = v;
    mStatus |= STATUS_COLOR;
}

void CScnEnvLgtAnim::setColorB(CScnEnvLgtAnimLight* dst, float v) {
    dst->mColor.b = v;
    mStatus |= STATUS_COLOR;
}

void CScnEnvLgtAnim::setIntensity(CScnEnvLgtAnimLight* dst, float v) {
    dst->mIntensity = v;
    mStatus |= STATUS_COLOR;
}

void CScnEnvLgtAnim::setPosX(CScnEnvLgtAnimLight* dst, float v) { dst->mPos.x = v; }

void CScnEnvLgtAnim::setPosY(CScnEnvLgtAnimLight* dst, float v) { dst->mPos.y = v; }

void CScnEnvLgtAnim::setPosZ(CScnEnvLgtAnimLight* dst, float v) { dst->mPos.z = v; }

void CScnEnvLgtAnim::setRotX(CScnEnvLgtAnimLight* dst, float v) {
    mRot.x = v;
    mStatus |= STATUS_ROT_X;
}

void CScnEnvLgtAnim::setRotY(CScnEnvLgtAnimLight* dst, float v) {
    mRot.y = v;
    mStatus |= STATUS_ROT_Y;
}

void CScnEnvLgtAnim::setRotZ(CScnEnvLgtAnimLight* dst, float v) {
    mRot.z = v;
    mStatus |= STATUS_ROT_Z;
}

void CScnEnvLgtAnim::setAttnRef(CScnEnvLgtAnimLight* dst, float v) { dst->mAttnRef = v; }

void CScnEnvLgtAnim::setAttnRefBright(CScnEnvLgtAnimLight* dst, float v) { dst->mAttnRefBright = v; }

void CScnEnvLgtAnim::setCutoff(CScnEnvLgtAnimLight* dst, float v) { dst->mCutoff = v; }

void CScnEnvLgtAnim::setAttnFn(CScnEnvLgtAnimLight* dst, float v) {
    int val = (int)v;
    dst->mAttnFn = (GXDistAttnFn)val;
}

void CScnEnvLgtAnim::setSpotFn(CScnEnvLgtAnimLight* dst, float v) {
    int val = (int)v;
    dst->mSpotFn = (GXSpotFn)val;
}

void CScnEnvLgtAnim::setBlendMode(CScnEnvLgtFilter* entry, float v) {
    int val = (int)v;
    entry->mBlendMode = (short)val;
}

void CScnEnvLgtAnim::setFilterColorR(CScnEnvLgtFilter* entry, float v) { entry->mValues[CScnEnvLgtFilter::ROW_OUT][0] = v; }

void CScnEnvLgtAnim::setFilterColorG(CScnEnvLgtFilter* entry, float v) { entry->mValues[CScnEnvLgtFilter::ROW_OUT][1] = v; }

void CScnEnvLgtAnim::setFilterColorB(CScnEnvLgtFilter* entry, float v) { entry->mValues[CScnEnvLgtFilter::ROW_OUT][2] = v; }

void CScnEnvLgtAnim::setFilterColorA(CScnEnvLgtFilter* entry, float v) { entry->mValues[CScnEnvLgtFilter::ROW_OUT][3] = v; }

void CScnEnvLgtAnim::setTintR(CScnEnvLgtFilter* entry, float v) { entry->mValues[CScnEnvLgtFilter::ROW_OUT][4] = v; }

void CScnEnvLgtAnim::setTintG(CScnEnvLgtFilter* entry, float v) { entry->mValues[CScnEnvLgtFilter::ROW_OUT][5] = v; }

void CScnEnvLgtAnim::setTintB(CScnEnvLgtFilter* entry, float v) { entry->mValues[CScnEnvLgtFilter::ROW_OUT][6] = v; }

void CScnEnvLgtAnim::setBlendFormat(CScnEnvLgtFilter* entry, float v) {
    int val = (int)v;
    entry->mBlendFormat = (short)val;
}

void CScnEnvLgtAnim::setHalfSize(CScnEnvLgtFilter* entry, float v) {
    int val = (int)v;
    entry->mHalfSize = (short)val;
}

void CScnEnvLgtAnim::setBloomFormat(CScnEnvLgtFilter* entry, float v) {
    int val = (int)v;
    entry->mBloomFormat = (short)val;
}

void CScnEnvLgtAnim::setBlurFormat(CScnEnvLgtFilter* entry, float v) {
    int val = (int)v;
    entry->mBlurFormat = (short)val;
}

void CScnEnvLgtAnim::setFourTap(CScnEnvLgtFilter* entry, float v) {
    int i = (int)v;
    entry->mFourTap = (short)i;
}

void CScnEnvLgtAnim::setTileDivisor(CScnEnvLgtFilter* entry, float v) {
    int val = (int)v;
    entry->mTileDivisor = (short)val;
}

void CScnEnvLgtAnim::setBlurStep(CScnEnvLgtFilter* entry, float v) { entry->mValues[CScnEnvLgtFilter::ROW_OUT][4] = v; }

void CScnEnvLgtAnim::setPassNum(CScnEnvLgtFilter* entry, float v) { entry->mValues[CScnEnvLgtFilter::ROW_OUT][5] = v; }

void CScnEnvLgtAnim::setMaxLevel(CScnEnvLgtFilter* entry, float v) { entry->mValues[CScnEnvLgtFilter::ROW_OUT][6] = v; }

void CScnEnvLgtAnim::setMinLevel(CScnEnvLgtFilter* entry, float v) { entry->mValues[CScnEnvLgtFilter::ROW_OUT][7] = v; }

void scnLgtInitAnim(CScnEnvLgtAnim* anim, const u8* resource, const CScnEnvLgtAnimCtl* animCtl,
                        float time, const CScnEnvLgtLightState* items) {
    anim->mResource = resource;
    anim->mAnimCtl = animCtl;
    anim->mTrackLists = animCtl->mTrackLists;
    anim->mTime = time;
    anim->mLightStates = items;
}

// Hermite interpolation of the keys at mTime; the first or last value outside the track.
float CScnEnvLgtAnim::sampleHermite(const CScnEnvLgtTrack* track) {
    const CScnEnvLgtHermiteKey* keys = getData<CScnEnvLgtHermiteKey>(track->mKeyOffset);
    if (mTime <= track->mStartTime) {
        return keys[0].value;
    }
    if (mTime >= track->mEndTime) {
        return keys[track->mKeyNum - 1].value;
    }
    const CScnEnvLgtHermiteKey* p = keys + 1;
    for (int i = 1, n = track->mKeyNum; i < n; i++) {
        if (mTime < p[0].time) {
            f32 denom = p[0].time - p[-1].time;
            f32 t = (mTime - p[-1].time) / denom;
            f32 t2 = t * t;
            f32 t3 = t * t2;
            f32 h00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
            f32 h10 = t3 - 2.0f * t2 + t;
            f32 h01 = -2.0f * t3 + 3.0f * t2;
            f32 h11 = t3 - t2;
            return p[-1].value * h00 + p[-1].outSlope * h10 + p[0].value * h01 + p[0].inSlope * h11;
        }
        p += 1;
    }
    return 0.0f;
}

// Value of the key at or before mTime.
float CScnEnvLgtAnim::sampleStep(const CScnEnvLgtTrack* track) {
    const CScnEnvLgtStepKey* keys = getData<CScnEnvLgtStepKey>(track->mKeyOffset);
    if (mTime <= track->mStartTime) {
        return keys[0].value;
    }
    if (mTime >= track->mEndTime) {
        return keys[track->mKeyNum - 1].value;
    }
    const CScnEnvLgtStepKey* p = &keys[1];
    int n = track->mKeyNum;
    for (int i = 1; i < n; i++, p++) {
        if (mTime < p->time) {
            return p[-1].value;
        }
    }
    return 0.0f;
}

// Rebuilds the animated lights from their defaults and the tracks.
void scnLgtAnimateLights(CScnEnvLgtAnim* anim, const CScnEnvLgtLightCtl* data,
                         CScnEnvLgtAnimLight* dst) {
    const CScnEnvLgtAmbient* ambient = anim->getData<CScnEnvLgtAmbient>(data->mAmbientOffset);
    for (u32 i = 0; i < data->mAmbientNum; i++, ambient++) {
        if (ambient->mLight.mFlags & CScnEnvLgtLight::FLAG_ANIM) {
            scnLgtAnimateLight(anim, &dst[ambient->mLight.mAnimIndex], &ambient->mLight, 1.0f);
        }
    }
    const CScnEnvLgtDirLight* dirLight = anim->getData<CScnEnvLgtDirLight>(data->mDirOffset);
    for (u32 i = 0; i < data->mDirNum; i++, dirLight++) {
        if (dirLight->mLight.mFlags & CScnEnvLgtLight::FLAG_ANIM) {
            CScnEnvLgtAnimLight* d = &dst[dirLight->mLight.mAnimIndex];
            anim->setRot(dirLight->mDir);
            d->mDir = anim->mRot;
            scnLgtAnimateLight(anim, d, &dirLight->mLight, 1.0f);
        }
    }
    const CScnEnvLgtPointLight* point = anim->getData<CScnEnvLgtPointLight>(data->mPointOffset);
    for (u32 i = 0; i < data->mPointNum; i++, point++) {
        if (point->mPoint.mLight.mFlags & CScnEnvLgtLight::FLAG_ANIM) {
            CScnEnvLgtAnimLight* d = &dst[point->mPoint.mLight.mAnimIndex];
            d->mPos = point->mPoint.mPos;
            d->mAttnRef = point->mAttnRef;
            d->mAttnRefBright = point->mAttnRefBright;
            d->mAttnFn = point->mAttnFn;
            scnLgtAnimateLight(anim, d, &point->mPoint.mLight, 1.0f);
        }
    }
    const CScnEnvLgtSpotLight* spot = anim->getData<CScnEnvLgtSpotLight>(data->mSpotOffset);
    for (u32 i = 0; i < data->mSpotNum; i++, spot++) {
        if (spot->mPoint.mLight.mFlags & CScnEnvLgtLight::FLAG_ANIM) {
            CScnEnvLgtAnimLight* d = &dst[spot->mPoint.mLight.mAnimIndex];
            anim->setRot(spot->mDir);
            d->mPos = spot->mPoint.mPos;
            d->mDir = anim->mRot;
            d->mAttnRef = spot->mAttnRef;
            d->mAttnRefBright = spot->mAttnRefBright;
            d->mCutoff = spot->mCutoff;
            d->mAttnFn = spot->mAttnFn;
            d->mSpotFn = spot->mSpotFn;
            scnLgtAnimateLight(anim, d, &spot->mPoint.mLight, -1.0f);
        }
    }
}

// Animates one light. `f` is the length of the unrotated Z axis: 1, or -1 for spot lights.
void scnLgtAnimateLight(CScnEnvLgtAnim* anim, CScnEnvLgtAnimLight* dst,
                             const CScnEnvLgtLight* item, float f) {
    dst->mColor = item->mColor;
    dst->mIntensity = item->mIntensity;

    const CScnEnvLgtTrackList* tbl = &anim->mTrackLists[item->mTrackList];
    const CScnEnvLgtTrack* cur = anim->getData<CScnEnvLgtTrack>(tbl->mTrackOffset);
    int count = tbl->mTrackNum;
    anim->mStatus = 0;
    for (int i = 0; i < count; i++, cur++) {
        (anim->*sLgtLightSetters[cur->mSetter])(dst, (anim->*sLgtTrackSamplers[cur->mSampler])(cur));
    }

    if (anim->mStatus & CScnEnvLgtAnim::STATUS_ROT) {
        ml::CMat34 mtx;
        int rotCount = 0;
        if (anim->mRot.x) {
            mtx.setRotX(anim->mRot.x);
            rotCount++;
        }
        if (anim->mRot.y) {
            if (rotCount) {
                mtx.addRotY(anim->mRot.y);
            } else {
                mtx.setRotY(anim->mRot.y);
                rotCount++;
            }
        }
        if (anim->mRot.z) {
            if (rotCount) {
                mtx.addRotZ(anim->mRot.z);
            } else {
                mtx.setRotZ(anim->mRot.z);
                rotCount++;
            }
        }
        if (rotCount == 0) {
            mtx.setUnit();
        }
        ml::CVec3 dir(0.0f, 0.0f, f);
        nw4r::math::VEC3TransformNormal(dir, mtx, dir);
        dir.normalizeSub();
        dst->mDir = dir;
    }

    dst->mFlags &= ~1;
    if (item->mFlags & CScnEnvLgtLight::FLAG_KEYS) {
        const CScnEnvLgtLightState* row = &anim->mLightStates[item->mStateIndex];
        if (row->mFlags.test(CScnEnvLgtLightState::FLAG_OFF)) {
            dst->mFlags |= 1;
            return;
        }
        dst->mIntensity = dst->getWeight() * row->getF();
    }

    f32 weight = dst->mIntensity;
    if (weight == 0.0f ||
        (dst->mColor.r == 0.0f && dst->mColor.g == 0.0f && dst->mColor.b == 0.0f)) {
        dst->mFlags |= 1;
    } else {
        ml::CCol3 col = dst->mColor * dst->mIntensity;
        if (anim->mStatus & CScnEnvLgtAnim::STATUS_COLOR) {
            if (col.r > 1.0f) col.r = 1.0f;
            if (col.g > 1.0f) col.g = 1.0f;
            if (col.b > 1.0f) col.b = 1.0f;
        }
        dst->mColor = col;
    }
}

// Animates the values of a filter; without colour or alpha the filter is off.
void scnLgtAnimateFilter(CScnEnvLgtAnim* anim, CScnEnvLgtFilter* e) {
    if (e->checkFlag(CScnEnvLgtFilter::FLAG_ANIMATED)) {
        e->mFlags &= ~CScnEnvLgtFilter::FLAG_OFF;
        const CScnEnvLgtTrackList* tbl = &anim->mTrackLists[e->mTrackList];
        const CScnEnvLgtTrack* item = anim->getData<CScnEnvLgtTrack>(tbl->mTrackOffset);
        int count = tbl->mTrackNum;
        for (int i = 0; i < count; i++, item++) {
            (anim->*sLgtFilterSetters[item->mSetter])(e, (anim->*sLgtTrackSamplers[item->mSampler])(item));
        }
        if ((e->mValues[CScnEnvLgtFilter::ROW_OUT][0] <= 0.0f && e->mValues[CScnEnvLgtFilter::ROW_OUT][1] <= 0.0f && e->mValues[CScnEnvLgtFilter::ROW_OUT][2] <= 0.0f) ||
            e->mValues[CScnEnvLgtFilter::ROW_OUT][3] <= 0.0f) {
            e->mFlags |= CScnEnvLgtFilter::FLAG_OFF;
        }
    }
}

// Setters of the light and filter tracks, and the samplers.
CScnEnvLgtSetter sLgtLightSetters[15] = {
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setColorR,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setColorG,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setColorB,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setIntensity,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setPosX,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setPosY,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setPosZ,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setRotX,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setRotY,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setRotZ,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setAttnRef,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setAttnRefBright,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setCutoff,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setAttnFn,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setSpotFn,
};

CScnEnvLgtSetter sLgtFilterSetters[18] = {
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setBlendMode,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setFilterColorR,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setFilterColorG,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setFilterColorB,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setFilterColorA,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setTintR,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setTintG,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setTintB,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setBlendFormat,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setHalfSize,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setBloomFormat,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setBlurFormat,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setFourTap,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setTileDivisor,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setBlurStep,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setPassNum,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setMaxLevel,
    (CScnEnvLgtSetter)&CScnEnvLgtAnim::setMinLevel,
};

CScnEnvLgtSampler sLgtTrackSamplers[2] = {
    (CScnEnvLgtSampler)&CScnEnvLgtAnim::sampleHermite,
    (CScnEnvLgtSampler)&CScnEnvLgtAnim::sampleStep,
};
const u32 sLgtFilterFormats[4] = { GX_TF_RGB565, GX_TF_RGB5A3, GX_TF_RGBA8, GX_TF_I4 };
const u32 sLgtFilterTileDivisors[4] = { 4, 8, 16, 32 };

bool gScnEnvLgtWorkFlag = true;
