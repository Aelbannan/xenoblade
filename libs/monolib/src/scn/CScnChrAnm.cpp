// Bone animation blending of a scene model: two layers of animations that feed one nw4r
// AnmObjChrBlend.

#include "nw4r_g3d.mch"
#include <harness_catalog.h>
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnChrAnm.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include <string.h>

#include "nw4r/g3d/res/g3d_resmdl.h"
#include "nw4r/g3d/res/g3d_resnode.h"
#include "nw4r/g3d/g3d_anmchr.h"
#include "nw4r/db/db_assert.h"
#include "monolib/math/CVec3.hpp"
#include <math.h>

#include "libs/monolib/src/scn/CScnItemAnim.hpp"

// Told the number of a binding when a new animation replaces it. (name-guess)
struct CScnChrAnmListener {
    virtual void v0() = 0;
    virtual void OnBind(CScnItemModelNw4r* model, u32 stamp, u32 isSub) = 0;
};

// Takes the binding's animation object out of the chr blend and destroys it.
inline void CScnChrAnmLayer::releaseNode(CScnChrAnmBind* node) {
    if (node->mAnmObj != nullptr) {
        mBlend->Detach(mLayerIndex * 3 + node->mIndex);
        mActiveCount--;
        node->mAnmObj->Release();
        node->mAnmObj->Destroy();
        node->mAnmObj = nullptr;
    }
    node->mItemAnim = nullptr;
}

// Evaluates node `name` of the animation at `frame`.
inline void CScnChrAnmBind::getAnmResult(nw4r::g3d::ChrAnmResult* pResult, const char* name,
                                           f32 frame) const {
    nw4r::g3d::ResAnmChr anm = mAnmObj->GetResAnm();
    anm.GetAnmResult(pResult, anm.GetNodeAnmIndex(name), frame);
}

inline void CScnChrAnmLayer::releaseAll() {
    for (u32 i = 0; i < 3; i++) {
        if (mActive[i] != nullptr) {
            releaseNode(mActive[i]);
            mActive[i] = nullptr;
            mPrevPos = ml::CVec3::zero;
        }
    }
}

inline f32 CScnChrAnmLayer::getFrame() const {
    return mActive[0] != nullptr ? mActive[0]->mAnmObj->GetFrame() : 0.0f;
}

inline void CScnChrAnmLayer::setFrame(f32 frame) {
    if (mActive[0] != nullptr) {
        mActive[0]->mAnmObj->SetFrame(frame);
    }
}

// Takes the model node `nodeId` (and the nodes below it) out of the newest binding.
inline void CScnChrAnmLayer::unbindModelNode(u32 nodeId) {
    if (nodeId != 0xFFFFFFFF) {
        for (int i = 0; i < 3; i++) {
            if (mActive[i] != nullptr) {
                mActive[i]->mAnmObj->Release(mMdl, nodeId, nw4r::g3d::AnmObjChr::BIND_PARTIAL);
                break;
            }
        }
    }
}

// Gives the model node `nodeId` back to the newest binding.
inline void CScnChrAnmLayer::bindModelNode(u32 nodeId) {
    if (nodeId != 0xFFFFFFFF) {
        for (int i = 0; i < 3; i++) {
            if (mActive[i] != nullptr) {
                mActive[i]->mAnmObj->Bind(mMdl, nodeId, nw4r::g3d::AnmObjChr::BIND_PARTIAL);
                break;
            }
        }
    }
}

inline void CScnChrAnmLayer::setUpdateRate(f32 rate) {
    for (int i = 0; i < 3; i++) {
        if (mActive[i] == nullptr) break;
        mActive[i]->mAnmObj->SetUpdateRate(rate);
    }
}

inline void CScnChrAnmLayer::setUpdateRateInt(int rate) {
    for (int i = 0; i < 3; i++) {
        if (mActive[i] == nullptr) break;
        mActive[i]->mAnmObj->SetUpdateRate(rate);
    }
}

// Drops the bindings behind the head.
inline void CScnChrAnmLayer::releaseTail() {
    for (int i = 2; i >= 1; i--) {
        if (mActive[i] != nullptr) {
            releaseNode(mActive[i]);
            mActive[i] = nullptr;
        }
    }
}

// Tells the listeners that the binding stamped `stamp` was replaced.
inline void CScnChrAnm::notifyReplaced(u32 stamp, u32 isSub) {
    for (u32 i = 0; i < 4; i++) {
        if (mListeners[i] != nullptr) {
            mListeners[i]->OnBind(mModel, stamp, isSub);
        }
    }
}

CScnChrAnm::CScnChrAnm()
    : mScn(nullptr), mModel(nullptr), mMain(nullptr), mSub(nullptr), mFadeFrames(0.0f), mFadeTime(0.0f), mSpeed(1.0f), mLastStamp(0),
      mBlendAttached(0), mBlend(nullptr), mScnMdl(nullptr), mSubNodeId(-1) {
    for (int i = 0; i < 4; i++) {
        mListeners[i] = nullptr;
    }
    mMain = &mLayer0;
    mSub = &mLayer1;
}

CScnChrAnm::~CScnChrAnm() {}

// Releases the animations of both layers and the blend itself.
void CScnChrAnm::releaseAnims() {
    mLayer0.releaseAll();
    mLayer1.releaseAll();
    if (mBlend != nullptr) {
        mBlend->Destroy();
        mBlend = nullptr;
    }
}

void CScnChrAnm::attachModel(CScn* scn, CScnItemModelNw4r* model, u16 layerMax) {
    mScn = scn;
    mModel = model;
    nw4r::g3d::ResMdl resMdl(model->mResMdl);
    mMdl = resMdl;
    mScnMdl = model->mScnMdl;
    u32 size;
    nw4r::g3d::AnmObjChrBlend* blend =
        nw4r::g3d::AnmObjChrBlend::Construct(getScnAllocA(scn), &size, resMdl, 6);
    mBlend = blend;
    mMain->init(this, mMdl, blend, layerMax, 0);
    mSub->init(this, mMdl, mBlend, layerMax, 1);
}

// Transform of node `name` in the main layer's animation at `frame`. The result is kept in the
// object; while nothing plays it is the one of the last call.
nw4r::g3d::ChrAnmResult* CScnChrAnm::evalNodeAnim(const char* name, f32 frame) {
    if (mMain == nullptr) {
        return nullptr;
    }
    if (mMain->isPlaying()) {
        mMain->mActive[0]->getAnmResult(&mAnmResult, name, frame);
    }
    return &mAnmResult;
}

// The sub layer drives the part of the model below node `name`; null for none.
void CScnChrAnm::setSubNode(const char* name) {
    if (name != nullptr) {
        nw4r::g3d::ResNode node = mMdl.GetResNode(name);
        mSubNodeId = node.GetID();
    } else {
        mSubNodeId = -1;
    }
}

bool CScnChrAnm::isMainLooping() {
    CScnChrAnmLayer* layer = mMain;
    if (layer == nullptr) return false;
    CScnChrAnmBind* node = layer->mActive[0];
    if (node == nullptr) return false;
    return (node->mFlags >> 1) & 1;
}

// Plays bone animation `index` of `item` on the main layer and, while that one plays, on the sub
// layer as well. Returns the numbers of both bindings (the sub layer's in the high half).
u32 CScnChrAnm::playAnim(CScnItemAnim* item, int index, u32 blendFrames, u32 movesModel, u32 withSub,
                         u32 startFrame) {
    u32 result = 0;
    if (mSubNodeId != 0xFFFFFFFF && mSub->isPlaying() && withSub != 0) {
        result = startAnim(mSub, item, item->getChr(index), blendFrames, 0, startFrame) << 16;
    }
    result |= startAnim(mMain, item, item->getChr(index), blendFrames, movesModel, startFrame) & 0xFFFF;
    if (mSub->isPlaying()) {
        mMain->unbindModelNode(mSubNodeId);
    }
    return result;
}

// Starts the animation at the head of `src` on `dst` too, without blending in.
inline u32 CScnChrAnm::copyHead(CScnChrAnmLayer* dst, CScnChrAnmLayer* src) {
    return startAnim(dst, src->getHeadAnim(), src->getHeadResAnm(), 0, 0, -1);
}

// Cross-fades to bone animation `index` of `item` over `frames` frames. What plays on the main
// layer is moved over to the sub layer first.
u32 CScnChrAnm::crossfadeAnim(CScnItemAnim* item, int index, unsigned int frames, u32 startFrame) {
    u32 result = 0;
    mFadeFrames = (f32)frames;

    if (mSubNodeId != 0xFFFFFFFF && !mSub->isPlaying() &&
        mMain->isPlaying() && !mMain->isHeadFadeTarget()) {
        result = copyHead(mSub, mMain) << 16;
        mSub->setFrame(mMain->getFrame());
        mMain->unbindModelNode(mSubNodeId);
        mFadeFrames = 0.0f;
    }

    // An animation that no cross-fade started keeps the main layer, so the new one goes to
    // the sub layer.
    if (mMain->isPlaying() && !mMain->isHeadFadeTarget()) {
        result = startAnim(mSub, item, item->getChr(index), frames, 0, startFrame) << 16;
    } else {
        result |= startAnim(mMain, item, item->getChr(index), frames, 0, startFrame) & 0xFFFF;
        if (mMain->isPlaying()) {
            mMain->mActive[0]->mFlags |= CScnChrAnmBind::FLAG_FADE_TARGET;
        }
    }
    return result;
}

// Builds the animation object for `resAnm`, binds it to the model and hands it to `layer`.
// startFrame 0 is the last frame, a negative one leaves the animation where it starts by itself.
u32 CScnChrAnm::startAnim(CScnChrAnmLayer* layer, CScnItemAnim* item, nw4r::g3d::ResAnmChr resAnm,
                          u32 blendFrames, u32 movesModel, int startFrame) {
    u32 size;
    nw4r::g3d::AnmObjChrRes* anmObj =
        nw4r::g3d::AnmObjChrRes::Construct(getScnAllocA(mScn), &size, resAnm, mMdl, false);

    if (layer->mLayerIndex != 0) {
        if (mSubNodeId != 0xFFFFFFFF) {
            anmObj->Bind(mMdl, mSubNodeId, nw4r::g3d::AnmObjChr::BIND_PARTIAL);
        } else {
            anmObj->Bind(mMdl);
        }
    } else {
        anmObj->Bind(mMdl);
    }

    u32 result = layer->bindAnim(resAnm, anmObj, item, blendFrames, movesModel);

    if (mBlendAttached == 0) {
        mScnMdl->SetAnmObj(mBlend, nw4r::g3d::ScnMdlSimple::ANMOBJTYPE_NOT_SPECIFIED);
        mBlendAttached = 1;
    }

    if (startFrame == 0) {
        f32 frameNum = layer->getHeadFrameNum();
        if (layer->isPlaying()) {
            layer->mActive[0]->mAnmObj->SetFrame(frameNum - 1.0f);
        }
    } else if (startFrame > 0) {
        layer->setFrame(startFrame);
    }
    return result;
}

void CScnChrAnm::setAnimSpeed(float speed) { mSpeed = speed; }

f32 CScnChrAnm::getMainFrame() {
    CScnChrAnmLayer* layer = mMain;
    if (layer == nullptr) return 0.0f;
    CScnChrAnmBind* node = layer->mActive[0];
    if (node != nullptr) return node->mAnmObj->GetFrame();
    return 0.0f;
}

void CScnChrAnm::setMainFrame(f32 frame) {
    CScnChrAnmLayer* layer = mMain;
    if (layer == nullptr) return;
    CScnChrAnmBind* node = layer->mActive[0];
    if (node == nullptr) return;
    node->mAnmObj->SetFrame(frame);
}

float CScnChrAnm::getMainFrameNum() {
    CScnChrAnmLayer* layer = mMain;
    if (layer == nullptr) return 0.0f;
    CScnChrAnmBind* node = layer->mActive[0];
    if (node != nullptr) return node->mFrameNum;
    return 0.0f;
}

float CScnChrAnm::getSubFrameNum() {
    CScnChrAnmLayer* layer = mSub;
    if (layer == nullptr) return 0.0f;
    CScnChrAnmBind* node = layer->mActive[0];
    if (node != nullptr) return node->mFrameNum;
    return 0.0f;
}

f32 CScnChrAnm::getSubFrame() {
    CScnChrAnmLayer* layer = mSub;
    if (layer == nullptr) return 0.0f;
    CScnChrAnmBind* node = layer->mActive[0];
    if (node != nullptr) return node->mAnmObj->GetFrame();
    return 0.0f;
}

// Stops the animations of `item`, or all of them when it is null, and takes the blend off the model
// when the main layer has none left.
void CScnChrAnm::releaseItemAnim(CScnItemAnim* item) {
    if (mMain != nullptr) {
        mMain->releaseItemAnim(item);
        mSub->releaseItemAnim(item);
        if (mScnMdl != nullptr && mMain->mActive[0] == nullptr) {
            mBlendAttached = 0;
            mScnMdl->RemoveAnmObj(mBlend);
        }
    }
}

bool CScnChrAnm::isMainPlaying() const { return mMain->mActive[0] != nullptr; }

// 0 also when one of the layers plays nothing.
bool CScnChrAnm::isSubAnimDifferent() {
    CScnChrAnmLayer* a = mMain;
    CScnChrAnmLayer* b = mSub;
    CScnChrAnmBind* na;
    CScnChrAnmBind* nb;
    if ((na = a->mActive[0]) == nullptr || (nb = b->mActive[0]) == nullptr)
        return false;
    return nb->GetResAnm() != na->GetResAnm();
}

// Whether each layer plays just one animation, and both the same one.
bool CScnChrAnm::isSameAnimPlaying() { return mMain->isSameAnim(mSub); }

bool CScnChrAnm::isSubPlaying() { return mSub->mActive[0] != nullptr; }

// Translation of model node `nodeId` on the main layer (see sumNodeTrans), or its rest
// translation while nothing plays.
void CScnChrAnm::getNodeTrans(ml::CVec3* delta, ml::CVec3* rootPos, ml::CVec3* trans, u32 nodeId) {
    if (!isMainPlaying()) {
        nw4r::g3d::ResNode node = mMdl.GetResNode(nodeId);
        if (node.IsValid()) {
            nw4r::math::VEC3 t(node.GetTranslate());
            *trans = *(ml::CVec3*)&t;
        } else {
            trans->set(0.0f, 0.0f, 0.0f);
        }
        delta->set(0.0f, 0.0f, 0.0f);
        rootPos->set(0.0f, 0.0f, 0.0f);
        return;
    }
    mMain->sumNodeTrans(delta, rootPos, trans, nodeId);
}

// Per-frame update: sets the rate of every animation to the scene's frame step, moves the
// cross-fade forward and, once both layers play the same animation again, stops the sub layer.
void CScnChrAnm::updateAnims() {
    if (mScn == nullptr) {
        return;
    }
    if (!mMain->isPlaying()) {
        return;
    }
    if (mModel->mFlags.test(SCN_MODEL_WHOLE_FRAMES)) {
        // Whole frames only.
        int frames = mSpeed * mScn->getFrameDelta() + 0.5f;
        mMain->setUpdateRateInt(frames);
        mSub->setUpdateRateInt(frames);
    } else {
        mMain->setUpdateRate(mSpeed * mScn->getFrameDelta());
        mSub->setUpdateRate(mSpeed * mScn->getFrameDelta());
    }

    f32 weight = 1.0f;
    if (mSub->isPlaying()) {
        mFadeTime += mSpeed * mScn->getFrameDelta();
        if (mFadeFrames <= mFadeTime) {
            weight = 0.5f;
            // The fade ended during this step.
            if (mFadeFrames > mFadeTime - mSpeed * mScn->getFrameDelta()) {
                mMain->unbindModelNode(mSubNodeId);
            }
        } else {
            weight = 0.5f + 0.5f * ((mFadeFrames - mFadeTime) / mFadeFrames);
        }
    }
    mMain->updateWeights(weight);

    if (!mSub->isHeadKept() && mSub->isSameAnim(mMain)) {
        mSub->releaseAll();
        mMain->bindModelNode(mSubNodeId);
    }
    mSub->updateWeights(1.0f - weight);
}

CScnChrAnmLayer::CScnChrAnmLayer() {
    mLayerIndex = 0;
    mActiveCount = 0;
    mActiveMax = 0;
    mPosReset = 0;
    mBlend = nullptr;
    mPrevPos.x = 0.0f;
    mPrevPos.y = 0.0f;
    mPrevPos.z = 0.0f;
    mMdl = nw4r::g3d::ResMdl(nullptr);
    mOwner = nullptr;
    memset(mBinds, 0, sizeof(mBinds));
    memset(mActive, 0, sizeof(mActive));
    mBinds[0].mIndex = 0;
    mBinds[1].mIndex = 1;
    mBinds[2].mIndex = 2;
}

CScnChrAnmLayer::~CScnChrAnmLayer() { releaseAll(); }

// The bindings behind a released one move up.
void CScnChrAnmLayer::releaseItemAnim(CScnItemAnim* item) {
    u32 i = 0;
    while (i < 3) {
        if (mActive[i] == nullptr) {
            return;
        }
        if (mActive[i]->mItemAnim == item || item == nullptr) {
            releaseNode(mActive[i]);
            for (u32 k = i; k < 2; k++) {
                mActive[k] = mActive[k + 1];
                mActive[k + 1] = nullptr;
            }
        } else {
            i++;
        }
    }
}

// Makes `anmObj` the newest binding. It blends in over `blendFrames` frames; 0 drops the bindings
// made so far. Returns the number of the binding.
u32 CScnChrAnmLayer::bindAnim(nw4r::g3d::ResAnmChr anm, nw4r::g3d::AnmObjChrRes* anmObj, CScnItemAnim* item,
                              u32 blendFrames, u32 movesModel) {
    if (blendFrames == 0) {
        releaseAll();
    }

    int count;
    for (count = 0; count < 3; count++) {
        if (mActive[count] == nullptr) break;
    }
    if (count >= mActiveMax) {
        // Full: drop the oldest binding behind the head.
        for (int i = 2; i >= 1; i--) {
            if (mActive[i] != nullptr) {
                releaseNode(mActive[i]);
                mActive[i] = nullptr;
                break;
            }
        }
    }

    CScnChrAnmBind* bind = nullptr;
    for (int i = 0; i < 3; i++) {
        if (mBinds[i].mAnmObj == nullptr) {
            bind = &mBinds[i];
            break;
        }
    }

    bind->mResAnm = anm;
    bind->mAnmObj = anmObj;
    bind->mItemAnim = item;
    bind->mBlendFrames = blendFrames;
    bind->mBlendTime = 0.0f;
    bind->mBlendRatio = 1.0f;
    bind->mWeight = 0.0f;
    bind->mFrameNum = anmObj->GetResAnm().GetNumFrame();
    bind->mFlags = 0;
    if (movesModel != 0) {
        bind->mFlags |= CScnChrAnmBind::FLAG_MOVES_MODEL;
    } else {
        bind->mFlags &= ~CScnChrAnmBind::FLAG_MOVES_MODEL;
    }
    bind->mFrame = 0.0f;
    if (anmObj->GetResAnm().GetAnmPolicy() == nw4r::g3d::ANM_POLICY_LOOP) {
        bind->mFlags |= CScnChrAnmBind::FLAG_LOOP;
    } else {
        bind->mFlags &= ~CScnChrAnmBind::FLAG_LOOP;
    }

    bind->mStamp = mOwner->nextStamp();

    nw4r::g3d::AnmObjChrBlend* blend = mBlend;
    int idx = mLayerIndex * 3 + bind->mIndex;
    blend->SetWeight(idx, 0.0f);
    blend->Attach(idx, anmObj);
    mActiveCount++;
    mPosReset = movesModel;

    if (mActive[0] != nullptr && !(mActive[0]->mFlags & CScnChrAnmBind::FLAG_LOOP)) {
        mActive[0]->mAnmObj->SetUpdateRate(0.0f);
    }
    for (int i = 2; i > 0; i--) {
        mActive[i] = mActive[i - 1];
    }
    if (mActive[0] != nullptr) {
        mOwner->notifyReplaced(mActive[0]->mStamp, mLayerIndex != 0);
    }
    mActive[0] = bind;
    return bind->mStamp;
}

// Moves the blend-in of the newest binding forward and spreads the blend weights over the bindings;
// `share` is this layer's part of the cross-fade.
void CScnChrAnmLayer::updateWeights(f32 share) {
    if (mActive[0] == nullptr) {
        return;
    }
    mActive[0]->mFrame = getFrame();

    // Keep the bindings behind the head sorted by weight, heaviest first.
    bool swapped;
    do {
        swapped = false;
        for (int i = 1; i < 2; i++) {
            if (mActive[i + 1] != nullptr && mActive[i]->mBlendRatio < mActive[i + 1]->mBlendRatio) {
                CScnChrAnmBind* node = mActive[i + 1];
                mActive[i + 1] = mActive[i];
                mActive[i] = node;
                swapped = true;
            }
        }
    } while (swapped);

    CScnChrAnmBind* head = mActive[0];
    if (head->mBlendTime < head->mBlendFrames) {
        head->mBlendTime += ml::math::abs(head->mItemAnim->mParent->getFrameDelta());
        if (head->mBlendTime > head->mBlendFrames) {
            head->mBlendTime = head->mBlendFrames;
        }
        head->mBlendRatio = head->mBlendTime / head->mBlendFrames;
        if (head->mBlendTime >= head->mBlendFrames) {
            releaseTail();
        }
    } else if (head->mBlendFrames <= 0.0001f) {
        releaseTail();
    }

    f32 weight = head->mBlendRatio;
    if (mActiveCount == 1) {
        weight = 1.0f;
    }
    head->mWeight = weight;
    f32 total = head->mWeight;
    f32 rest = 1.0f - weight;
    for (int i = 1; i < 3; i++) {
        if (mActive[i] == nullptr) break;
        mActive[i]->mWeight = rest * mActive[i]->mBlendRatio;
        total += mActive[i]->mWeight;
    }
    if (total > 0.0f) {
        for (int i = 0; i < 3; i++) {
            if (mActive[i] == nullptr) break;
            mActive[i]->mWeight /= total;
        }
    }
    for (int i = 0; i < 3; i++) {
        CScnChrAnmBind* node = mActive[i];
        if (node == nullptr) break;
        mBlend->SetWeight(mLayerIndex * 3 + node->mIndex, share * node->mWeight);
    }
}

// Sums the weighted translations of model node `nodeId`: into `trans`, but x and z of a newest
// binding that moves the model into `rootPos`. `delta` receives how far that one moved since the
// last call.
void CScnChrAnmLayer::sumNodeTrans(ml::CVec3* delta, ml::CVec3* rootPos, ml::CVec3* trans, u32 nodeId) {
    delta->set(0.0f, 0.0f, 0.0f);
    rootPos->set(0.0f, 0.0f, 0.0f);
    trans->set(0.0f, 0.0f, 0.0f);

    for (int i = 0; i < 3; i++) {
        if (mActive[i] == nullptr) break;
        nw4r::g3d::ChrAnmResult result;
        ml::CVec3 nodeTrans;
        mActive[i]->mAnmObj->GetResult(&result, nodeId);
        result.GetTranslate(nodeTrans);
        nw4r::math::VEC3Scale(nodeTrans, nodeTrans, mActive[i]->mWeight);
        if (i == 0) {
            if (mActive[i]->mFlags & CScnChrAnmBind::FLAG_MOVES_MODEL) {
                rootPos->x += nodeTrans.x;
                trans->y += nodeTrans.y;
                rootPos->z += nodeTrans.z;
            } else {
                *trans += nodeTrans;
            }
        } else {
            if (mActive[i]->mFlags & CScnChrAnmBind::FLAG_MOVES_MODEL) {
                trans->y += nodeTrans.y;
            } else {
                *trans += nodeTrans;
            }
        }
    }

    if (mActive[0] != nullptr && (mActive[0]->mFlags & CScnChrAnmBind::FLAG_MOVES_MODEL)) {
        if (mPosReset != 0) {
            mPosReset = 0;
            mPrevPos = *rootPos;
        } else {
            delta->x = rootPos->x - mPrevPos.x;
            delta->z = rootPos->z - mPrevPos.z;
            mPrevPos = *rootPos;
        }
    }
}
