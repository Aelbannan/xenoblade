// State of the map part file system: the bound map, the swaying layer records and the
// display-list buffer.
#include "monolib/mpfsys/MpfDrawState.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "libs/monolib/src/scn/CScnItemLight.hpp"
#include "libs/monolib/src/scn/CScnLightMan.hpp"
#include "monolib/mpfsys/MPFDrawDisplayList.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CQuat.hpp"
#include "monolib/math/CVec3.hpp"
#include <revolution/GX.h>
#include <revolution/mtx/vec.h>
#include <revolution/os/OSCache.h>
#include <stdlib.h>
#include <string.h>
#include <nw4r/g3d/res/g3d_resfile.h>

// Shared billboard corner count, its index mask and its inverse.
extern const s32 MpfBillboardCount = 32;
extern const u32 MpfBillboardIndexMask = 0x1F;
extern const f32 MpfBillboardInvCount = 0.03125f;

mpfsys::MpfDrawState* sMpfsysDrawState;

// Attaches a map: checks the descriptor, binds the ResFile embedded in it and keeps the
// scene and view, then resets the layer records.
bool mpfsys::MpfDrawState::tryAttach(
    MpfFileHeader* desc, nw4r::g3d::ResFile* outFile, CScn* scene, CView* view) {
    if (desc->magic == 'MPFF' && desc->revision == 0x3EA) {
        if (desc->hasResFile != 0) {
            nw4r::g3d::ResFile resFile((u8*)desc + desc->ofsResFile);
            if (!resFile.CheckRevision()) {
                return false;
            }
            if (!resFile.HasResTex()) {
                return false;
            }
            resFile.Init();
            *outFile = resFile;
            mCamera = scene;
            mView = view;
        }
        initLayerRecords();
        return true;
    }
    return false;
}

void mpfsys::MpfDrawState::update(void) { updateLayers(); }

// Draws the display-list part of a map, if it has one.
void mpfsys::MpfDrawState::submitDraw(
    MpfFileHeader* desc, MPFDrawSlot* slotChain, u8* drawCfg, u32 paintMode) {
    sMpfsysDrawState = this;
    if (desc->ofsDrawNode != 0) {
        CScnItemCamera* camera = mCamera->findViewCamera(mView);
        f32 fovY = camera->mFovY;
        pushLayerDraw(desc, camera->mTransform.mLocalMat, slotChain, drawCfg, fovY);
        MPFDrawDisplayList::getInstance()->paintDrawNode(
            (MPFDrawNode*)((u8*)desc + desc->ofsDrawNode), mDirty, paintMode);
    }
    mDirty = 0;
}

// name-guess: gives the display-list entries everything behind the first `used` bytes of the buffer.
static inline void setEntryArea(MPFDrawCfg* cfg, u32 total, u32 used) {
    cfg->entries = (MPFDispEntry*)((u8*)cfg + used);
    cfg->capacity = (total - used) / (sizeof(MPFDispEntry) * 2);
}

// Prepares the display-list buffer: the header, then for every item a template list of
// 63 quads (position, colour and texture coordinate indices) padded to 0x300 bytes.
void mpfsys::MpfDrawState::buildDisplayList(
    const MpfFileHeader* desc, MPFDrawCfg* cfg, u32 total) {
    u32 nodeOffset = desc->ofsDrawNode;
    cfg->flags = 0;
    cfg->capacity = 0;
    if (nodeOffset == 0) {
        return;
    }
    const MPFDrawNode* node = (const MPFDrawNode*)((const u8*)desc + nodeOffset);
    const MPFDrawItem* item = (const MPFDrawItem*)((const u8*)desc + node->itemOffset);
    // The entries start behind the header; the lists then take the front of that area:
    // the template and two double-buffered cut lists of each item.
    setEntryArea(cfg, total, offsetof(MPFDrawCfg, displayLists));
    u8* lists = (u8*)cfg->entries;
    setEntryArea(cfg, total, node->itemCount * 0xF00 + offsetof(MPFDrawCfg, displayLists));

    for (u32 i = 0; i < node->itemCount; i++, item++) {
        u32 offset = i * 0x300;
        lists[offset] = 0x81; // GX_QUADS, vertex format 1
        u8* list = lists + offset;
        int vertex = 0;
        list[1] = 0;
        list[2] = MPFDispEntry::VERTEX_MAX;
        int pos = 3;
        for (int quad = 0; quad < MPFDispEntry::VERTEX_MAX / 4; quad++) {
            u8* quadList = &list[pos];
            quadList[0] = vertex++;
            quadList[1] = quad;
            quadList[2] = item->texCoord[0];
            quadList[3] = vertex++;
            quadList[4] = quad;
            quadList[5] = item->texCoord[1];
            quadList[6] = vertex++;
            quadList[7] = quad;
            quadList[8] = item->texCoord[2];
            quadList[9] = vertex++;
            quadList[10] = quad;
            quadList[11] = item->texCoord[3];
            pos += 12;
        }
        // Clear the rest of the list.
        for (int j = pos; j < 0x300; j++) {
            list[j] = 0;
        }
    }
    DCStoreRange(lists, node->itemCount * 0x300);
}

void mpfsys::MpfDrawState::setLayerScale(f32 scale) {
    f32 limit = 8.0f;
    mLayerScale = scale;
    if (scale < limit) {
        mFoldedLayerScale = scale - 0.25f * scale;
    } else {
        mFoldedLayerScale = scale - 2.0f;
    }
}

void mpfsys::MpfDrawState::clearFlag(int index) {
    if (index > 0xFF) {
        index = 0xFF;
    }
    mFlags[index >> 5] &= ~(1 << (index & 31));
}

void mpfsys::MpfDrawState::setFlag(int index) {
    if (index > 0xFF) {
        index = 0xFF;
    }
    mFlags[index >> 5] |= 1 << (index & 31);
}

// Reads two slot colours of the scene's light as opaque GX colours.
void mpfsys::MpfDrawState::getLayerColors(GXColor* outMat, GXColor* outFog) {
    CScnItemLight* light = mCamera->mLightMan->mLight;
    *outMat = light->mEnv.mSlotColors[1];
    *outFog = light->mEnv.mSlotColors[3];
    outMat->a = 0xFF;
    outFog->a = 0xFF;
}

void mpfsys::MpfDrawState::initLayerRecords() {
    MpfsysLayerRec* rec = mLayers[0];
    for (int i = 0; i < 0x40; i++) {
        for (int j = 0; j < 3; j++) {
            rec->mPos[j].set(0.0f, j, 0.0f);
            rec->mVel[j] = ml::CVec3::zero;
        }
        rec->mMtxA.setUnit();
        rec->mMtxB.setUnit();
        rec->mDir.set(0.01f * (rand() % 100) - 0.5f, 0.0f, 0.01f * (rand() % 100) - 0.5f);
        if (rec->mDir.x || rec->mDir.y || rec->mDir.z) {
            rec->mDir.normalizeSub();
        } else {
            rec->mDir.set(0.0f, 0.0f, 1.0f);
        }
        rec++;
    }

    // No viewpoint is close to these, so every item is placed anew.
    for (int i = 0; i < 16; i++) {
        mItemViewPos[i].x = -100000.0f;
        mItemViewPos[i].y = -100000.0f;
        mItemViewPos[i].z = -100000.0f;
    }
    mPushScaleRange = 0.3f;
    mPushScaleMin = 0.1f;
    mPushScale = 0.6f;
    mTimeStep = 1.0f;
    mTimeScale = 1.0f;
    mPushInterval = 10.0f;
    mPushTimeLeft = 10.0f;
    mCellIndex = 0;
    mLayerColorMode = 0xA;
    mDirty = 0;
    memset(mFlags, 0, sizeof(mFlags));
}

void mpfsys::MpfDrawState::markDirty() { mDirty = 1; }

void mpfsys::MpfDrawState::setColorMode(s32 mode) {
    mLayerColorMode = mode;
    if (mode == 0) {
        f32 f = 0.0f;
        mPushScaleRange = f;
        mPushScaleMin = f;
        mPushScale = f;
    } else if (mode == 1) {
        // Reused component held in a named local, single-use component read
        // directly (matches the retail f1/f0 split).
        f32 f = 0.3f;
        mPushScaleRange = f;
        mPushScaleMin = 0.1f;
        mPushScale = f;
    } else if (mode == 2) {
        f32 f = 0.5f;
        mPushScaleRange = f;
        mPushScaleMin = 0.1f;
        mPushScale = f;
    } else {
        f32 f = 1.5f;
        mPushScaleRange = f;
        mPushScaleMin = 0.5f;
        mPushScale = f;
    }
}

// Layer spring simulation step. Retail symbol is Fv-annotated but receives
// (self, rec, dt): rec points at one 0xB4 layer record (points P[3] at +0,
// targets Q[3] at +0x24, dir at +0x48, matrices at +0x54/+0x84). Applies
// distance constraints along the P-chain, randomised jitter, clamps the
// targets, integrates positions, and re-derives both orientation quaternions
// from the point chain.
void mpfsys::MpfDrawState::simulateLayer(MpfsysLayerRec* rec, f32 rate) {
    static f32 wobbleScale = 0.002f;
    static f32 jitterScale = 0.005f;
    ml::CVec3 dir;
    ml::CVec3 rnd;
    ml::CVec3 diff;
    ml::CVec3 velDiff;
    ml::CVec3 force;
    ml::CQuat quat;
    ml::CVec3 axis;

    f32 step = mTimeStep * rate;
    f32 strength = step;
    // Half the force on a full-rate layer that is nearly at rest.
    if (mPushScale <= 0.3f && rate == 1.0f && ml::CVec3::dot(rec->mVel[2], rec->mVel[2]) <= 0.0001f) {
        strength = step / 2.0f;
    }
    f32 push = mPushScale * (wobbleScale * (rand() % 500));
    rnd.set(mTimeStep * (0.4f * (wobbleScale * (rand() % 500) - 0.5f)),
            0.0f,
            mTimeStep * (0.4f * (wobbleScale * (rand() % 500) - 0.5f)));
    nw4r::math::VEC3Add(rec->mDir, rec->mDir, rnd);
    rec->mDir.normalizeSub();
    dir.y = rec->mDir.y * push;
    dir.x = rec->mDir.x * push;
    dir.z = rec->mDir.z * push;

    // Springs of rest length 1 between neighbouring points, damped along the spring.
    for (int i = 0; i < 2; i++) {
        // The operands are cast here like in CVec3's own members: retail passes them without
        // the call that the conversion operator would add.
        nw4r::math::VEC3Sub(diff, (const nw4r::math::VEC3*)&rec->mPos[i], (const nw4r::math::VEC3*)&rec->mPos[i + 1]);
        f32 len = PSVECMag(diff);
        f32 stretch = 0.4f * (len - 1.0f);
        nw4r::math::VEC3Sub(velDiff, (const nw4r::math::VEC3*)&rec->mVel[i], (const nw4r::math::VEC3*)&rec->mVel[i + 1]);
        f32 dot = ml::CVec3::dot(velDiff, diff);
        f32 inv;
        if (len >= 0.0001f) {
            inv = 1.0f / len;
        } else {
            inv = 10000.0f;
        }
        f32 drag = inv * (0.5f * dot);
        nw4r::math::VEC3Scale(force, diff, inv);
        nw4r::math::VEC3Scale(force, force, -(stretch + drag) * strength);
        nw4r::math::VEC3Add((nw4r::math::VEC3*)&rec->mVel[i], (const nw4r::math::VEC3*)&rec->mVel[i], force);
        nw4r::math::VEC3Sub((nw4r::math::VEC3*)&rec->mVel[i + 1], (const nw4r::math::VEC3*)&rec->mVel[i + 1], force);
    }

    // Pull the two moving points back to their rest positions.
    for (int i = 1; i < 3; i++) {
        diff.set(-rec->mPos[i].x, i - rec->mPos[i].y, -rec->mPos[i].z);
        f32 len = PSVECMag(diff);
        if (len >= 0.0001f) {
            f32 pull = 0.13f * len;
            nw4r::math::VEC3Scale(force, diff, 1.0f / len);
            nw4r::math::VEC3Scale(force, force, pull * strength);
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&rec->mVel[i], (const nw4r::math::VEC3*)&rec->mVel[i], force);
        }
    }

    // Push the end point along the random direction, and the middle one by a random part of it.
    nw4r::math::VEC3Scale(force, dir, 0.033333335f * strength);
    nw4r::math::VEC3Add(rec->mVel[2], rec->mVel[2], force);
    force.x *= jitterScale * (rand() % 100 + 100);
    force.y *= jitterScale * (rand() % 100 + 100);
    force.z *= jitterScale * (rand() % 100 + 100);
    nw4r::math::VEC3Add(rec->mVel[1], rec->mVel[1], force);

    f32 damp = 1.0f - 0.02f * step;
    for (int i = 1; i < 3; i++) {
        nw4r::math::VEC3Scale((nw4r::math::VEC3*)&rec->mVel[i], (const nw4r::math::VEC3*)&rec->mVel[i], damp);
        rec->mVel[i].clamp(0.3f);
    }

    for (int i = 1; i < 3; i++) {
        nw4r::math::VEC3Scale(dir, (const nw4r::math::VEC3*)&rec->mVel[i], step);
        nw4r::math::VEC3Add((nw4r::math::VEC3*)&rec->mPos[i], (const nw4r::math::VEC3*)&rec->mPos[i], dir);
    }

    // Orient both matrices along the lines from the fixed point.
    nw4r::math::VEC3Sub(axis, rec->mPos[2], rec->mPos[0]);
    axis.normalizeSub();
    quat.setFromTo(ml::CVec3::unitY, axis);
    rec->mMtxA.setRotQuat(quat);

    nw4r::math::VEC3Sub(axis, rec->mPos[1], rec->mPos[0]);
    axis.normalizeSub();
    quat.setFromTo(ml::CVec3::unitY, axis);
    rec->mMtxB.setRotQuat(quat);

    rec->mPos[0].setZero();
    rec->mVel[0].setZero();
}

void mpfsys::MpfDrawState::updateLayers() {
    // Decay the shared scale by the scene-provided step; when it bottoms out,
    // re-randomise both the scale and the wobble amplitude.
    f32 decay = mTimeScale * mCamera->getFrameDelta();
    mTimeStep = decay;
    f32 next = mPushTimeLeft - decay;
    mPushTimeLeft = next;
    if (next <= 0.0f) {
        f32 t = (f32)(rand() % 1000) / 1000.0f;
        mPushTimeLeft = mPushInterval * t;
        f32 u = (f32)(rand() % 20) / 20.0f;
        mPushScale = mPushScaleRange * u + mPushScaleMin;
    }

    // Step all 64 layer records: the first half at unit rate, the second half
    // (base + 0x1680) at the scaled rate.
    MpfsysLayerRec* rec = mLayers[0];
    for (int i = 0; i < 0x20; i++) {
        simulateLayer(
            rec, 1.0f);
        rec++;
    }
    rec = mLayers[1];
    for (int i = 0x20; i < 0x40; i++) {
        simulateLayer(
            rec, 0.4f);
        rec++;
    }
}

MpfsysLayerRec* mpfsys::MpfDrawState::getLayerRecord(u8 layerIndex) {
    return mLayers[layerIndex];
}
