// State of the map part file system: the attached map, the chains that its plants sway with, and the set-up of the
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

const s32 MpfVariantCount = 32;
const u32 MpfVariantIndexMask = 0x1F;
const f32 MpfVariantInvCount = 0.03125f;

mpfsys::MpfDrawState* sMpfsysDrawState;

// Attaches a map: checks the descriptor, binds the ResFile embedded in it and keeps the
// scene and view, then resets the chains.
bool mpfsys::MpfDrawState::tryAttach(
    MpfFileHeader* desc, nw4r::g3d::ResFile* outFile, CScn* scene, CView* view) {
    if (desc->magic == 'MPFF' && desc->revision == 0x3EA) {
        if (desc->hasResFile != 0) {
            nw4r::g3d::ResFile resFile(desc->getData<u8>(desc->ofsResFile));
            if (!resFile.CheckRevision()) {
                return false;
            }
            if (!resFile.HasResTex()) {
                return false;
            }
            resFile.Init();
            *outFile = resFile;
            mScene = scene;
            mView = view;
        }
        initChains();
        return true;
    }
    return false;
}

void mpfsys::MpfDrawState::update(void) { updateChains(); }

// Places the scatter billboards of a map around the camera and writes their display lists, if it has any.
void mpfsys::MpfDrawState::updateBillboards(
    MpfFileHeader* desc, MPFDrawSlot* slotChain, u8* drawCfg, u32 place) {
    sMpfsysDrawState = this;
    if (desc->ofsBillboards != 0) {
        CScnItemCamera* camera = mScene->findViewCamera(mView);
        f32 fovY = camera->mFovY;
        setupPlacement(desc, camera->mTransform.mLocalMat, slotChain, drawCfg, fovY);
        MPFDrawDisplayList::getInstance()->updateItems(
            desc->getData<MPFDrawHeader>(desc->ofsBillboards), mDirty, place);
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
void mpfsys::MpfDrawState::initDisplayLists(
    const MpfFileHeader* desc, MPFDrawCfg* cfg, u32 total) {
    u32 nodeOffset = desc->ofsBillboards;
    cfg->flags = 0;
    cfg->capacity = 0;
    if (nodeOffset == 0) {
        return;
    }
    const MPFDrawHeader* node = desc->getData<MPFDrawHeader>(nodeOffset);
    const MPFDrawItem* item = desc->getData<MPFDrawItem>(node->itemOffset);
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

void mpfsys::MpfDrawState::setNearFade(f32 end) {
    f32 limit = 8.0f;
    mNearFadeEnd = end;
    if (end < limit) {
        mNearFadeStart = end - 0.25f * end;
    } else {
        mNearFadeStart = end - 2.0f;
    }
}

void mpfsys::MpfDrawState::showPart(int index) {
    if (index > 0xFF) {
        index = 0xFF;
    }
    mHiddenParts[index >> 5] &= ~(1 << (index & 31));
}

void mpfsys::MpfDrawState::hidePart(int index) {
    if (index > 0xFF) {
        index = 0xFF;
    }
    mHiddenParts[index >> 5] |= 1 << (index & 31);
}

// Reads two slot colours of the scene's light as opaque GX colours.
void mpfsys::MpfDrawState::getAmbientColors(GXColor* out0, GXColor* out1) {
    CScnItemLight* light = mScene->mLightMan->mLight;
    *out0 = light->mEnv.mSlotColors[1];
    *out1 = light->mEnv.mSlotColors[3];
    out0->a = 0xFF;
    out1->a = 0xFF;
}

void mpfsys::MpfDrawState::initChains() {
    MpfSwayChain* chain = mChains[0];
    for (int i = 0; i < 0x40; i++) {
        for (int j = 0; j < 3; j++) {
            chain->mPos[j].set(0.0f, j, 0.0f);
            chain->mVel[j] = ml::CVec3::zero;
        }
        chain->mTipMtx.setUnit();
        chain->mMiddleMtx.setUnit();
        chain->mDir.set(0.01f * (rand() % 100) - 0.5f, 0.0f, 0.01f * (rand() % 100) - 0.5f);
        if (chain->mDir.x || chain->mDir.y || chain->mDir.z) {
            chain->mDir.normalizeSub();
        } else {
            chain->mDir.set(0.0f, 0.0f, 1.0f);
        }
        chain++;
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
    mItemIndex = 0;
    mWind = 0xA;
    mDirty = 0;
    memset(mHiddenParts, 0, sizeof(mHiddenParts));
}

void mpfsys::MpfDrawState::markDirty() { mDirty = 1; }

void mpfsys::MpfDrawState::setWind(s32 wind) {
    mWind = wind;
    if (wind == 0) {
        f32 f = 0.0f;
        mPushScaleRange = f;
        mPushScaleMin = f;
        mPushScale = f;
    } else if (wind == 1) {
        f32 f = 0.3f;
        mPushScaleRange = f;
        mPushScaleMin = 0.1f;
        mPushScale = f;
    } else if (wind == 2) {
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

// Moves one chain: springs between its points and to their rest positions, and the push of the wind in a direction
// that drifts at random. `rate` is 1 or less for a slower chain.
void mpfsys::MpfDrawState::simulateChain(MpfSwayChain* chain, f32 rate) {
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
    // Half the force on a full-rate chain that is nearly at rest.
    if (mPushScale <= 0.3f && rate == 1.0f && ml::CVec3::dot(chain->mVel[2], chain->mVel[2]) <= 0.0001f) {
        strength = step / 2.0f;
    }
    f32 push = mPushScale * (wobbleScale * (rand() % 500));
    rnd.set(mTimeStep * (0.4f * (wobbleScale * (rand() % 500) - 0.5f)),
            0.0f,
            mTimeStep * (0.4f * (wobbleScale * (rand() % 500) - 0.5f)));
    nw4r::math::VEC3Add(chain->mDir, chain->mDir, rnd);
    chain->mDir.normalizeSub();
    dir.y = chain->mDir.y * push;
    dir.x = chain->mDir.x * push;
    dir.z = chain->mDir.z * push;

    // Springs of rest length 1 between neighbouring points, damped along the spring.
    for (int i = 0; i < 2; i++) {
        // The operands are cast here like in CVec3's own members.
        nw4r::math::VEC3Sub(diff, (const nw4r::math::VEC3*)&chain->mPos[i], (const nw4r::math::VEC3*)&chain->mPos[i + 1]);
        f32 len = PSVECMag(diff);
        f32 stretch = 0.4f * (len - 1.0f);
        nw4r::math::VEC3Sub(velDiff, (const nw4r::math::VEC3*)&chain->mVel[i], (const nw4r::math::VEC3*)&chain->mVel[i + 1]);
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
        nw4r::math::VEC3Add((nw4r::math::VEC3*)&chain->mVel[i], (const nw4r::math::VEC3*)&chain->mVel[i], force);
        nw4r::math::VEC3Sub((nw4r::math::VEC3*)&chain->mVel[i + 1], (const nw4r::math::VEC3*)&chain->mVel[i + 1], force);
    }

    // Pull the two moving points back to their rest positions.
    for (int i = 1; i < 3; i++) {
        diff.set(-chain->mPos[i].x, i - chain->mPos[i].y, -chain->mPos[i].z);
        f32 len = PSVECMag(diff);
        if (len >= 0.0001f) {
            f32 pull = 0.13f * len;
            nw4r::math::VEC3Scale(force, diff, 1.0f / len);
            nw4r::math::VEC3Scale(force, force, pull * strength);
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&chain->mVel[i], (const nw4r::math::VEC3*)&chain->mVel[i], force);
        }
    }

    // Push the end point along the random direction, and the middle one by a random part of it.
    nw4r::math::VEC3Scale(force, dir, 0.033333335f * strength);
    nw4r::math::VEC3Add(chain->mVel[2], chain->mVel[2], force);
    force.x *= jitterScale * (rand() % 100 + 100);
    force.y *= jitterScale * (rand() % 100 + 100);
    force.z *= jitterScale * (rand() % 100 + 100);
    nw4r::math::VEC3Add(chain->mVel[1], chain->mVel[1], force);

    f32 damp = 1.0f - 0.02f * step;
    for (int i = 1; i < 3; i++) {
        nw4r::math::VEC3Scale((nw4r::math::VEC3*)&chain->mVel[i], (const nw4r::math::VEC3*)&chain->mVel[i], damp);
        chain->mVel[i].clamp(0.3f);
    }

    for (int i = 1; i < 3; i++) {
        nw4r::math::VEC3Scale(dir, (const nw4r::math::VEC3*)&chain->mVel[i], step);
        nw4r::math::VEC3Add((nw4r::math::VEC3*)&chain->mPos[i], (const nw4r::math::VEC3*)&chain->mPos[i], dir);
    }

    // Orient both matrices along the lines from the fixed point.
    nw4r::math::VEC3Sub(axis, chain->mPos[2], chain->mPos[0]);
    axis.normalizeSub();
    quat.setFromTo(ml::CVec3::unitY, axis);
    chain->mTipMtx.setRotQuat(quat);

    nw4r::math::VEC3Sub(axis, chain->mPos[1], chain->mPos[0]);
    axis.normalizeSub();
    quat.setFromTo(ml::CVec3::unitY, axis);
    chain->mMiddleMtx.setRotQuat(quat);

    chain->mPos[0].setZero();
    chain->mVel[0].setZero();
}

void mpfsys::MpfDrawState::updateChains() {
    // After a random time the wind changes its strength.
    f32 step = mTimeScale * mScene->getFrameDelta();
    mTimeStep = step;
    f32 next = mPushTimeLeft - step;
    mPushTimeLeft = next;
    if (next <= 0.0f) {
        f32 t = (f32)(rand() % 1000) / 1000.0f;
        mPushTimeLeft = mPushInterval * t;
        f32 u = (f32)(rand() % 20) / 20.0f;
        mPushScale = mPushScaleRange * u + mPushScaleMin;
    }

    // The second set swings slower.
    MpfSwayChain* chain = mChains[0];
    for (int i = 0; i < 0x20; i++) {
        simulateChain(
            chain, 1.0f);
        chain++;
    }
    chain = mChains[1];
    for (int i = 0x20; i < 0x40; i++) {
        simulateChain(
            chain, 0.4f);
        chain++;
    }
}

MpfSwayChain* mpfsys::MpfDrawState::getChains(u8 chainSet) {
    return mChains[chainSet];
}
