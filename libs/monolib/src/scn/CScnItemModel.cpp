#include <types.h>
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScnEnvLgtData.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/util/MemManager.hpp"
#include <monolib/scn/CScnItemCameraNw4r.hpp>
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "monolib/scn/CScnItemPool.hpp"

CScnItemModel::CScnItemModel(CScn* pParent, nw4r::g3d::ResFileData* resData)
    : CScnItem(pParent, CScnItem::ITEM_MODEL), mBound(0.0f, 0.0f, 0.0f, 0.0f), mScale(1.0f, 1.0f, 1.0f),
      mPos(0.0f, 0.0f, 0.0f), mBaseRadius(0.0f), mAnimSpeed(1.0f), mCoupled(nullptr), mOwner(nullptr),
      mDeltaTrans(0.0f, 0.0f, 0.0f), mDeltaRot(0.0f, 0.0f, 0.0f), mResFileData(resData), mDynamicsSteps(1),
      mPolyShadow(nullptr), mCallbackCount(0), mNodeOwner(nullptr), mTransparency(-1.0f), mPoolFlags(0), mPoolUsed(0) {
    mTransform.clear();
    for (int i = 0; i < 4; i++) {
        mAttached[i] = nullptr;
    }
    for (int i = 0; i < 4; i++) {
        mNodeLinked[i] = nullptr;
        mNodeLinkMtx[i] = nullptr;
    }
}

CScnItemModel::~CScnItemModel() {}

void CScnItemModel::setWholeFrames(u32 enable) {
    mFlags.set(SCN_MODEL_WHOLE_FRAMES, enable);
    if (mCoupled != nullptr) {
        mCoupled->setWholeFrames(enable);
    }
}

void CScnItemModel::setOwnLight(u32 enable) {
    mFlags.set(SCN_MODEL_OWN_LIGHT, enable);
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != nullptr) {
            item->setOwnLight(enable);
        }
    }
    if (mCoupled != nullptr) {
        mCoupled->setOwnLight(enable);
    }
    for (int j = 0; j < 4; j++) {
        CScnItemModel* item = mNodeLinked[j];
        if (item != nullptr) {
            item->setOwnLight(enable);
        }
    }
}

void CScnItemModel::setLightUpdate(u32 enable) {
    mFlags.set(SCN_MODEL_LIGHT_UPDATE, enable);
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != nullptr) {
            item->setLightUpdate(enable);
        }
    }
    if (mCoupled != nullptr) {
        mCoupled->setLightUpdate(enable);
    }
    for (int j = 0; j < 4; j++) {
        CScnItemModel* item = mNodeLinked[j];
        if (item != nullptr) {
            item->setLightUpdate(enable);
        }
    }
}

void CScnItemModel::addCallback(IScnItemModelCallback* callback) {
    mCallbacks[mCallbackCount++] = callback;
}

void CScnItemModel::removeCallback(IScnItemModelCallback* callback) {
    int count = mCallbackCount;
    for (int i = 0; i < count; i++) {
        IScnItemModelCallback* item = mCallbacks[i];
        if (item == callback) {
            for (int j = i; j < mCallbackCount - 1; j++) {
                mCallbacks[j] = mCallbacks[j + 1];
            }
            mCallbackCount = mCallbackCount - 1;
            return;
        }
    }
}

void CScnItemModel::setDynamicsOff(u32 enable) {
    mFlags.set(SCN_MODEL_DYNAMICS_OFF, enable);
    for (u32 i = 0; i < 4; i++) {
        if (mAttached[i] != nullptr) {
            mAttached[i]->setDynamicsOff(enable);
        }
    }
    if (mCoupled != nullptr) {
        mCoupled->setDynamicsOff(enable);
    }
}

void CScnItemModel::setDynamicsRestart(u32 enable) {
    mFlags.set(SCN_MODEL_DYNAMICS_RESTART, enable);
    for (u32 i = 0; i < 4; i++) {
        if (mAttached[i] != nullptr) {
            mAttached[i]->setDynamicsRestart(enable);
        }
    }
    if (mCoupled != nullptr) {
        mCoupled->setDynamicsRestart(enable);
    }
}

void CScnItemModel::releaseParts() {
    mParent->mItemPool->clearModelRefs(this);
}

void CScnItemModel::setHidden(u32 enable) {
    mFlags.set(SCN_MODEL_HIDDEN, enable);
}

void CScnItemModel::setSuppressed(u32 enable) {
    mFlags2.set(SCN_MODEL2_SUPPRESSED, enable);
}

void CScnItemModel::setHideWhenCulled(int enable) {
    mFlags.set(SCN_MODEL_HIDE_WHEN_CULLED, enable);
}

void CScnItemModel::setHiddenByCulling(u32 enable) {
    mFlags.set(SCN_MODEL_HIDDEN_BY_CULLING, enable);
}

ml::CAttrTransform* CScnItemModel::getTransform() {
    if (mCoupled != nullptr) {
        return mCoupled->getTransform();
    }
    return &mTransform;
}

u32 CScnItemModel::attachModel(nw4r::g3d::ResFileData* data) {
    CScnItemModel* model = mParent->loadModel(data);
    if (model == nullptr) {
        return 0;
    }
    attach(model);
    model->setDynamicsOff(1);
    model->mFlags.set(SCN_MODEL_NO_OCCLUSION, mFlags.mFlags & SCN_MODEL_NO_OCCLUSION);
    model->setEyeState(CMdlAnmEye::EYE_OFF);
    return 1;
}

// The new model takes over the state of this one.
u32 CScnItemModel::coupleModel(nw4r::g3d::ResFileData* data) {
    if (mCoupled != nullptr) {
        return 1;
    }
    CScnItemModel* model = mParent->loadModel(data);
    if (model == nullptr) {
        return 0;
    }
    model->setAnimSpeed(getAnimSpeed());
    couple(model);
    model->setLeafFlag4000(mFlags.test(SCN_MODEL_BIT_4000));
    model->mFlags2.set(SCN_MODEL2_PARTS_FULL_SPEED, mFlags2.mFlags & SCN_MODEL2_PARTS_FULL_SPEED);
    model->setDynamicsOff(1);
    model->mFlags.set(SCN_MODEL_NO_OCCLUSION, mFlags.mFlags & SCN_MODEL_NO_OCCLUSION);
    model->setEyeState(CMdlAnmEye::EYE_OFF);
    return 1;
}

void CScnItemModel::setVisible(u32 enable) {
    if (enable ^ isVisible()) {
        mFlags.set(SCN_MODEL_VISIBLE, enable);
        updateNodeVisibility(1);
        for (u32 i = 0; i < 4; i++) {
            CScnItemModel* item = mAttached[i];
            if (item != nullptr) {
                item->setVisible(enable);
            }
        }
        if (mCoupled != nullptr) {
            mCoupled->setVisible(enable);
        }
        for (u32 i = 0; i < 4; i++) {
            CScnItemModel* item = mNodeLinked[i];
            if (item != nullptr) {
                item->setVisible(enable);
            }
        }
    }
}

u32 CScnItemModel::playChrAnim(CScnItemAnim* anim, int index, u16 blendFrames, s32 movesModel, bool withSub,
                               u32 startFrame) {
    if ((int)anim->mResFile.GetResAnmChrNumEntries() <= index || index < 0) {
        return 0;
    }
    u32 result;
    if (mCoupled != nullptr) {
        result = mCoupled->playChrAnim(anim, index, blendFrames, movesModel, withSub, startFrame);
    } else {
        bool hadAnim = isAnimPlaying();
        result = mChrAnim.playAnim(anim, index, blendFrames, movesModel, withSub, startFrame);
        mFlags.set(SCN_MODEL_FIRST_ANIM, !hadAnim && isAnimPlaying());
    }
    mFlags.set(SCN_MODEL_ANIM_STARTED);
    return result;
}

u32 CScnItemModel::crossfadeChrAnim(CScnItemAnim* anim, int index, u16 frames, s32 startFrame) {
    if ((int)anim->mResFile.GetResAnmChrNumEntries() <= index) {
        return 0;
    }
    if (mCoupled != nullptr) {
        return mCoupled->crossfadeChrAnim(anim, index, frames, startFrame);
    }
    return mChrAnim.crossfadeAnim(anim, index, frames, startFrame);
}

// Asks the model that drives this one: the coupled one, else the owner.
bool CScnItemModel::isAnimPlaying() const {
    if (mCoupled != nullptr) {
        return mCoupled->isAnimPlaying();
    }
    if (mOwner != nullptr) {
        return mOwner->isAnimPlaying();
    }
    return mChrAnim.isMainPlaying();
}

bool CScnItemModel::isFirstAnimSet() {
    if (mCoupled != nullptr) {
        return mCoupled->isFirstAnimSet();
    }
    if (mOwner != nullptr) {
        return mOwner->isFirstAnimSet();
    }
    return mFlags.test(SCN_MODEL_FIRST_ANIM);
}

void CScnItemModel::setSubAnimNode(const char* name) { mChrAnim.setSubNode(name); }

int CScnItemModel::setBloomNodesOnly(u32 enable) {
    if (!mFlags.test(SCN_MODEL_VISIBLE)) {
        return 0;
    }
    if (enable == 0) {
        CScnItemModelNode* p = mNodes.begin();
        while (p != mNodes.end()) {
            p->flags.set(CScnItemModelNode::NODE_BLOOM_PASS);
            p++;
        }
        updateNodeVisibility(1);
        return 1;
    }
    {
        CScnItemModelNode* p = mNodes.begin();
        while (p != mNodes.end()) {
            if (p->flags.test(CScnItemModelNode::NODE_BLOOM)) {
                p->flags.set(CScnItemModelNode::NODE_BLOOM_PASS);
            } else {
                p->flags.reset(CScnItemModelNode::NODE_BLOOM_PASS);
            }
            p++;
        }
        updateNodeVisibility(mFlags.test(SCN_MODEL_HAS_BLOOM_NODES));
        return mFlags.test(SCN_MODEL_HAS_BLOOM_NODES);
    }
}

void CScnItemModel::setTransparency(float transparency) {
    mTransparency = transparency;
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != nullptr) {
            item->setTransparency(transparency);
        }
    }
    if (mCoupled != nullptr) {
        mCoupled->setTransparency(transparency);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mNodeLinked[i];
        if (item != nullptr) {
            item->setTransparency(transparency);
        }
    }
}

float CScnItemModel::getTransparency() { return mTransparency; }

void CScnItemModel::setMonochrome(u32 enable) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != nullptr) {
            item->setMonochrome(enable);
        }
    }
    if (mCoupled != nullptr) {
        mCoupled->setMonochrome(enable);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mNodeLinked[i];
        if (item != nullptr) {
            item->setMonochrome(enable);
        }
    }
}

void CScnItemModel::setAmbient(const f32* rgb) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != nullptr) {
            item->setAmbient(rgb);
        }
    }
    if (mCoupled != nullptr) {
        mCoupled->setAmbient(rgb);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mNodeLinked[i];
        if (item != nullptr) {
            item->setAmbient(rgb);
        }
    }
}

int CScnItemModel::setLightSetAmbient(const f32* rgb, s32 lightSet) {
    int result = 0;
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != nullptr) {
            result = (result | item->setLightSetAmbient(rgb, lightSet)) != 0;
        }
    }
    if (mCoupled != nullptr) {
        result = (result | mCoupled->setLightSetAmbient(rgb, lightSet)) != 0;
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mNodeLinked[i];
        if (item != nullptr) {
            result = (result | item->setLightSetAmbient(rgb, lightSet)) != 0;
        }
    }
    return result;
}

void CScnItemModel::setEnvAmbient(const ml::CVec3* color) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != nullptr) {
            item->setEnvAmbient(color);
        }
    }
    if (mCoupled != nullptr) {
        mCoupled->setEnvAmbient(color);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mNodeLinked[i];
        if (item != nullptr) {
            item->setEnvAmbient(color);
        }
    }
}

void CScnItemModel::restoreAmbient() {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != nullptr) {
            item->restoreAmbient();
        }
    }
    if (mCoupled != nullptr) {
        mCoupled->restoreAmbient();
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mNodeLinked[i];
        if (item != nullptr) {
            item->restoreAmbient();
        }
    }
}

void CScnItemModel::setFixedLight(u32 defaultMode, u32 keepState) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != nullptr) {
            item->setFixedLight(defaultMode, keepState);
        }
    }
    if (mCoupled != nullptr) {
        mCoupled->setFixedLight(defaultMode, keepState);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mNodeLinked[i];
        if (item != nullptr) {
            item->setFixedLight(defaultMode, keepState);
        }
    }
}

void CScnItemModel::setDynamicsSteps(u32 steps) { mDynamicsSteps = steps; }

void CScnItemModel::setShadowType(u32 type) {}

void CScnItemModel::setLookParts(u32 head, u32 spine) {
    mFlags2.set(SCN_MODEL2_LOOK_HEAD, head);
    mFlags2.set(SCN_MODEL2_LOOK_SPINE, spine);
}

void CScnItemModel::setAnimSpeed(float speed) {
    if (mCoupled != nullptr) {
        mCoupled->setAnimSpeed(speed);
    } else {
        mAnimSpeed = speed;
    }
}

float CScnItemModel::getAnimSpeed() {
    if (mCoupled != nullptr) {
        return mCoupled->getAnimSpeed();
    }
    return mAnimSpeed;
}

float CScnItemModel::getAnimFrame() {
    if (mCoupled != nullptr) {
        return mCoupled->getAnimFrame();
    }
    return mChrAnim.getMainFrame();
}

void CScnItemModel::setAnimFrame(float frame) {
    if (mChrAnim.getMainFrame() != frame) {
        mFlags2.set(SCN_MODEL2_FRAME_SET);
    }
    if (mCoupled != nullptr) {
        mCoupled->setAnimFrame(frame);
    } else {
        mChrAnim.setMainFrame(frame);
    }
}

float CScnItemModel::getAnimFrameNum() {
    if (mCoupled != nullptr) {
        return mCoupled->getAnimFrameNum();
    }
    return mChrAnim.getMainFrameNum();
}

float CScnItemModel::getSubAnimFrameNum() {
    if (mCoupled != nullptr) {
        return mCoupled->getSubAnimFrameNum();
    }
    return mChrAnim.getSubFrameNum();
}

f32 CScnItemModel::getSubAnimFrame() {
    if (mCoupled != nullptr) {
        return mCoupled->getSubAnimFrame();
    }
    return mChrAnim.getSubFrame();
}

bool CScnItemModel::isAnimLooping() {
    if (mCoupled != nullptr) {
        return mCoupled->isAnimLooping();
    }
    return mChrAnim.isMainLooping();
}

// Whether the main layer reaches the end of its animation this frame, forwards or backwards.
bool CScnItemModel::isAnimAtEnd() {
    return (mAnimSpeed >= 0.0f && getAnimFrameNum() - getFrameStep() <= getAnimFrame()) ||
           (mAnimSpeed < 0.0f && 0.0f >= getAnimFrame());
}

bool CScnItemModel::isSubAnimAtEnd() {
    return (mAnimSpeed >= 0.0f && getSubAnimFrameNum() - getFrameStep() <= getSubAnimFrame()) ||
           (mAnimSpeed < 0.0f && 0.0f >= getSubAnimFrame());
}

void CScnItemModel::setLeafFlag4000(u32 enable) {
    mCoupled != nullptr ? mCoupled->setLeafFlag4000(enable) : mFlags.set(SCN_MODEL_BIT_4000, enable);
}

void CScnItemModel::releaseChrAnim(CScnItemAnim* anim) {
    mCoupled != nullptr ? mCoupled->releaseChrAnim(anim) : mChrAnim.releaseItemAnim(anim);
}

void CScnItemModel::onAttached(CScnItemModel* owner) {
    mFlags.set(SCN_MODEL_ATTACHED);
    mOwner = owner;
}

void CScnItemModel::onCoupled(CScnItemModel* model) {
    mFlags.set(SCN_MODEL_COUPLED);
    mOwner = model;
}

// With a null light, the light of this model goes to the models it carries.
void CScnItemModel::setEnvLight(CScnEnvLgtData* light) {
    if (light != nullptr) {
        mEnvLight = *light;
    } else {
        light = &mEnvLight;
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != nullptr) {
            item->setEnvLight(light);
        }
    }
    if (mCoupled != nullptr) {
        mCoupled->setEnvLight(light);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mNodeLinked[i];
        if (item != nullptr) {
            item->setEnvLight(light);
        }
    }
}

// Returns 0 when the model is attached already.
int CScnItemModel::attach(CScnItemModel* model) {
    for (u32 i = 0; i < 4; i++) {
        if (mAttached[i] == model) return 0;
    }
    for (u32 i = 0; i < 4; i++) {
        if (mAttached[i] == nullptr) {
            mAttached[i] = model;
            model->onAttached(this);
            return 1;
        }
    }
    return 1;
}

int CScnItemModel::couple(CScnItemModel* model) {
    if (mCoupled == model) {
        return 0;
    }
    mCoupled = model;
    model->mFlags2.set(SCN_MODEL2_COUPLED_TO_OWNER);
    onCoupled(model);
    return 1;
}

void CScnItemModel::clearModelRefs(CScnItemModel* model) {
    for (int i = 0; i < 4; i++) {
        if (mAttached[i] == model) mAttached[i] = nullptr;
    }
    if (mOwner != model) return;
    mOwner = nullptr;
}

void CScnItemModel::setNodeVisible(const char* name, u32 visible) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != nullptr) {
            item->setNodeVisible(name, visible);
        }
    }
    if (mCoupled != nullptr) {
        mCoupled->setNodeVisible(name, visible);
    }
}

bool CScnItemModel::isNodeVisible(const char* name) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != nullptr) {
            if (item->isNodeVisible(name)) {
                return true;
            }
        }
    }
    if (mCoupled != nullptr) {
        if (mCoupled->isNodeVisible(name)) {
            return true;
        }
    }
    return false;
}

void CScnItemModel::setNodeVisibleAt(u32 index, u32 visible) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != nullptr) {
            item->setNodeVisibleAt(index, visible);
        }
    }
    if (mCoupled != nullptr) {
        mCoupled->setNodeVisibleAt(index, visible);
    }
}

bool CScnItemModel::isNodeVisibleAt(u32 index) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != nullptr) {
            if (item->isNodeVisibleAt(index)) {
                return true;
            }
        }
    }
    if (mCoupled != nullptr) {
        if (mCoupled->isNodeVisibleAt(index)) {
            return true;
        }
    }
    return false;
}

void CScnItemModel::update() {
    if (mFlags.test(SCN_MODEL_STOP_ONE_FRAME)) {
        mChrAnim.setAnimSpeed(0.0f);
        mFlags.reset(SCN_MODEL_STOP_ONE_FRAME);
    } else {
        mChrAnim.setAnimSpeed(mAnimSpeed);
    }
    mBound.mRadius = mBaseRadius * mScale.x;
    mChrAnim.updateAnims();
    mTransform.update();
}

// An animation that does not loop stays on its last frame.
void CScnItemModel::lateUpdate() {
    if (isAnimLooping()) {
        return;
    }
    f32 length = getAnimFrameNum();
    if (length >= 1.0f && getAnimFrame() >= length - 1.0f) {
        setAnimFrame(length - 1.0f);
    }
}

CScnItemModel* CScnItemModel::create(CScn* scene, nw4r::g3d::ResFileData* data, s32 drawGroup, u32 enable, int index) {
    return createScnItemModelNw4r(scene, data, drawGroup, enable, index,
                                  CScnItemModelNw4r::BUILD_DYNAMICS | CScnItemModelNw4r::BUILD_LOOK |
                                      CScnItemModelNw4r::BUILD_MATERIAL | CScnItemModelNw4r::BUILD_CHR_ANIM);
}

IEffectAct* CScnItemModel::createEffectAct(CScn* scene, nw4r::g3d::ResFileData* data, u32 drawGroup) {
    return createEffectActNw4r(scene, data, drawGroup);
}

// Animation frames per video frame. (name-guess)
float getFrameStep() {
    return CDeviceVI::isTvFormatPal() ? 1.5f : 1.0f;
}
