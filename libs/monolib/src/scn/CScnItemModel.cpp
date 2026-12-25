#include <harness_catalog.h>
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScnEnvLgtData.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/util/MemManager.hpp"
#include <monolib/scn/CScnItemCameraNw4r.hpp>
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "monolib/scn/CScnItemPool.hpp"

float getFrameStep();

CScnItemModel::CScnItemModel(CScn* pParent, nw4r::g3d::ResFileData* resData)
    : CScnItem(pParent, 1), mBoundCenter(0.0f, 0.0f, 0.0f), mBoundRadius(0.0f), mScale(1.0f, 1.0f, 1.0f),
      mPos(0.0f, 0.0f, 0.0f), mBaseRadius(0.0f), mAnimSpeed(1.0f), mCoupled(0), mOwner(0),
      mDeltaTrans(0.0f, 0.0f, 0.0f), mDeltaRot(0.0f, 0.0f, 0.0f), mResFileData(resData), mDynamicsSteps(1),
      mPolyShadow(0), mCallbackCount(0), mNodeOwner(0), mTransparency(-1.0f), mPoolFlags(0), mPoolUsed(0) {
    mTransform.clear();
    for (int i = 0; i < 4; i++) {
        mAttached[i] = 0;
    }
    for (int i = 0; i < 4; i++) {
        mNodeLinked[i] = 0;
        mNodeLinkMtx[i] = 0;
    }
}

CScnItemModel::~CScnItemModel() {}

void CScnItemModel::setWholeFrames(u32 enable) {
    mFlags.set(SCN_MODEL_WHOLE_FRAMES, enable);
    if (mCoupled != 0) {
        mCoupled->setWholeFrames(enable);
    }
}

void CScnItemModel::setOwnLight(u32 enable) {
    mFlags.set(SCN_MODEL_OWN_LIGHT, enable);
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != 0) {
            item->setOwnLight(enable);
        }
    }
    if (mCoupled != 0) {
        mCoupled->setOwnLight(enable);
    }
    for (int j = 0; j < 4; j++) {
        CScnItemModel* item = mNodeLinked[j];
        if (item != 0) {
            item->setOwnLight(enable);
        }
    }
}

void CScnItemModel::setLightUpdate(u32 enable) {
    mFlags.set(SCN_MODEL_LIGHT_UPDATE, enable);
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != 0) {
            item->setLightUpdate(enable);
        }
    }
    if (mCoupled != 0) {
        mCoupled->setLightUpdate(enable);
    }
    for (int j = 0; j < 4; j++) {
        CScnItemModel* item = mNodeLinked[j];
        if (item != 0) {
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
        if (mAttached[i] != 0) {
            mAttached[i]->setDynamicsOff(enable);
        }
    }
    if (mCoupled != 0) {
        mCoupled->setDynamicsOff(enable);
    }
}

void CScnItemModel::setDynamicsRestart(u32 enable) {
    mFlags.set(SCN_MODEL_DYNAMICS_RESTART, enable);
    for (u32 i = 0; i < 4; i++) {
        if (mAttached[i] != 0) {
            mAttached[i]->setDynamicsRestart(enable);
        }
    }
    if (mCoupled != 0) {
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
    if (mCoupled != 0) {
        return mCoupled->getTransform();
    }
    return &mTransform;
}

u32 CScnItemModel::attachModel(nw4r::g3d::ResFileData* data) {
    CScnItemModel* model = mParent->loadModel(data);
    if (model == 0) {
        return 0;
    }
    attach(model);
    model->setDynamicsOff(1);
    model->mFlags.set(SCN_MODEL_NO_OCCLUSION, mFlags.mFlags & SCN_MODEL_NO_OCCLUSION);
    model->setEyeState(4);
    return 1;
}

// The new model takes over the state of this one.
u32 CScnItemModel::coupleModel(nw4r::g3d::ResFileData* data) {
    if (mCoupled != 0) {
        return 1;
    }
    CScnItemModel* model = mParent->loadModel(data);
    if (model == 0) {
        return 0;
    }
    model->setAnimSpeed(getAnimSpeed());
    couple(model);
    model->setLeafFlag4000(mFlags.bit(14));
    model->mFlags2.set(SCN_MODEL2_PARTS_FULL_SPEED, mFlags2.mFlags & SCN_MODEL2_PARTS_FULL_SPEED);
    model->setDynamicsOff(1);
    model->mFlags.set(SCN_MODEL_NO_OCCLUSION, mFlags.mFlags & SCN_MODEL_NO_OCCLUSION);
    model->setEyeState(4);
    return 1;
}

void CScnItemModel::setVisible(u32 enable) {
    if (enable ^ isVisible()) {
        mFlags.set(SCN_MODEL_VISIBLE, enable);
        updateNodeVisibility(1);
        for (u32 i = 0; i < 4; i++) {
            CScnItemModel* item = mAttached[i];
            if (item != 0) {
                item->setVisible(enable);
            }
        }
        if (mCoupled != 0) {
            mCoupled->setVisible(enable);
        }
        for (u32 i = 0; i < 4; i++) {
            CScnItemModel* item = mNodeLinked[i];
            if (item != 0) {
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
    if (mCoupled != 0) {
        result = mCoupled->playChrAnim(anim, index, blendFrames, movesModel, withSub, startFrame);
    } else {
        bool hadAnim = isAnimPlaying();
        result = mChrAnim.playAnim(anim, index, blendFrames, movesModel, withSub, startFrame);
        mFlags.set(SCN_MODEL_FIRST_ANIM, hadAnim == 0 && isAnimPlaying());
    }
    mFlags.set(SCN_MODEL_ANIM_STARTED);
    return result;
}

u32 CScnItemModel::crossfadeChrAnim(CScnItemAnim* anim, int index, u16 frames, s32 startFrame) {
    if ((int)anim->mResFile.GetResAnmChrNumEntries() <= index) {
        return 0;
    }
    if (mCoupled != 0) {
        return mCoupled->crossfadeChrAnim(anim, index, frames, startFrame);
    }
    return mChrAnim.crossfadeAnim(anim, index, frames, startFrame);
}

// Asks the model that drives this one: the coupled one, else the owner.
bool CScnItemModel::isAnimPlaying() const {
    if (mCoupled != 0) {
        return mCoupled->isAnimPlaying();
    }
    if (mOwner != 0) {
        return mOwner->isAnimPlaying();
    }
    return mChrAnim.isMainPlaying();
}

u32 CScnItemModel::isFirstAnimSet() {
    if (mCoupled != 0) {
        return mCoupled->isFirstAnimSet();
    }
    if (mOwner != 0) {
        return mOwner->isFirstAnimSet();
    }
    return mFlags.bit(9);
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
        updateNodeVisibility(mFlags.bit(2));
        return mFlags.bit(2);
    }
}

void CScnItemModel::setTransparency(float transparency) {
    mTransparency = transparency;
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != 0) {
            item->setTransparency(transparency);
        }
    }
    if (mCoupled != 0) {
        mCoupled->setTransparency(transparency);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mNodeLinked[i];
        if (item != 0) {
            item->setTransparency(transparency);
        }
    }
}

float CScnItemModel::getTransparency() { return mTransparency; }

void CScnItemModel::setMonochrome(u32 enable) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != 0) {
            item->setMonochrome(enable);
        }
    }
    if (mCoupled != 0) {
        mCoupled->setMonochrome(enable);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mNodeLinked[i];
        if (item != 0) {
            item->setMonochrome(enable);
        }
    }
}

void CScnItemModel::setAmbient(const f32* rgb) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != 0) {
            item->setAmbient(rgb);
        }
    }
    if (mCoupled != 0) {
        mCoupled->setAmbient(rgb);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mNodeLinked[i];
        if (item != 0) {
            item->setAmbient(rgb);
        }
    }
}

int CScnItemModel::setLightSetAmbient(const f32* rgb, s32 lightSet) {
    int result = 0;
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != 0) {
            result = (result | item->setLightSetAmbient(rgb, lightSet)) != 0;
        }
    }
    if (mCoupled != 0) {
        result = (result | mCoupled->setLightSetAmbient(rgb, lightSet)) != 0;
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mNodeLinked[i];
        if (item != 0) {
            result = (result | item->setLightSetAmbient(rgb, lightSet)) != 0;
        }
    }
    return result;
}

void CScnItemModel::setEnvAmbient(const ml::CVec3* color) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != 0) {
            item->setEnvAmbient(color);
        }
    }
    if (mCoupled != 0) {
        mCoupled->setEnvAmbient(color);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mNodeLinked[i];
        if (item != 0) {
            item->setEnvAmbient(color);
        }
    }
}

void CScnItemModel::restoreAmbient() {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != 0) {
            item->restoreAmbient();
        }
    }
    if (mCoupled != 0) {
        mCoupled->restoreAmbient();
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mNodeLinked[i];
        if (item != 0) {
            item->restoreAmbient();
        }
    }
}

void CScnItemModel::setFixedLight(u32 defaultMode, u32 keepState) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != 0) {
            item->setFixedLight(defaultMode, keepState);
        }
    }
    if (mCoupled != 0) {
        mCoupled->setFixedLight(defaultMode, keepState);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mNodeLinked[i];
        if (item != 0) {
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
    if (mCoupled != 0) {
        mCoupled->setAnimSpeed(speed);
    } else {
        mAnimSpeed = speed;
    }
}

float CScnItemModel::getAnimSpeed() {
    if (mCoupled != 0) {
        return mCoupled->getAnimSpeed();
    }
    return mAnimSpeed;
}

float CScnItemModel::getAnimFrame() {
    if (mCoupled != 0) {
        return mCoupled->getAnimFrame();
    }
    return mChrAnim.getMainFrame();
}

void CScnItemModel::setAnimFrame(float frame) {
    if (mChrAnim.getMainFrame() != frame) {
        mFlags2.set(SCN_MODEL2_FRAME_SET);
    }
    if (mCoupled != 0) {
        mCoupled->setAnimFrame(frame);
    } else {
        mChrAnim.setMainFrame(frame);
    }
}

float CScnItemModel::getAnimFrameNum() {
    if (mCoupled != 0) {
        return mCoupled->getAnimFrameNum();
    }
    return mChrAnim.getMainFrameNum();
}

float CScnItemModel::getSubAnimFrameNum() {
    if (mCoupled != 0) {
        return mCoupled->getSubAnimFrameNum();
    }
    return mChrAnim.getSubFrameNum();
}

f32 CScnItemModel::getSubAnimFrame() {
    if (mCoupled != 0) {
        return mCoupled->getSubAnimFrame();
    }
    return mChrAnim.getSubFrame();
}

u32 CScnItemModel::isAnimLooping() {
    if (mCoupled != 0) {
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
    mCoupled != 0 ? mCoupled->setLeafFlag4000(enable) : mFlags.set(0x4000, enable);
}

void CScnItemModel::releaseChrAnim(CScnItemAnim* anim) {
    mCoupled != 0 ? mCoupled->releaseChrAnim(anim) : mChrAnim.releaseItemAnim(anim);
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
    if (light != 0) {
        mEnvLight = *light;
    } else {
        light = &mEnvLight;
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != 0) {
            item->setEnvLight(light);
        }
    }
    if (mCoupled != 0) {
        mCoupled->setEnvLight(light);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mNodeLinked[i];
        if (item != 0) {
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
        if (mAttached[i] == 0) {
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
        if (mAttached[i] == model) mAttached[i] = 0;
    }
    if (mOwner != model) return;
    mOwner = 0;
}

void CScnItemModel::setNodeVisible(const char* name, u32 visible) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != 0) {
            item->setNodeVisible(name, visible);
        }
    }
    if (mCoupled != 0) {
        mCoupled->setNodeVisible(name, visible);
    }
}

int CScnItemModel::isNodeVisible(const char* name) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != 0) {
            if (item->isNodeVisible(name)) {
                return 1;
            }
        }
    }
    if (mCoupled != 0) {
        if (mCoupled->isNodeVisible(name)) {
            return 1;
        }
    }
    return 0;
}

void CScnItemModel::setNodeVisibleAt(u32 index, u32 visible) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != 0) {
            item->setNodeVisibleAt(index, visible);
        }
    }
    if (mCoupled != 0) {
        mCoupled->setNodeVisibleAt(index, visible);
    }
}

int CScnItemModel::isNodeVisibleAt(u32 index) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = mAttached[i];
        if (item != 0) {
            if (item->isNodeVisibleAt(index)) {
                return 1;
            }
        }
    }
    if (mCoupled != 0) {
        if (mCoupled->isNodeVisibleAt(index)) {
            return 1;
        }
    }
    return 0;
}

void CScnItemModel::update() {
    if (mFlags.test(SCN_MODEL_STOP_ONE_FRAME)) {
        mChrAnim.setAnimSpeed(0.0f);
        mFlags.reset(SCN_MODEL_STOP_ONE_FRAME);
    } else {
        mChrAnim.setAnimSpeed(mAnimSpeed);
    }
    mBoundRadius = mBaseRadius * mScale.x;
    mChrAnim.updateAnims();
    mTransform.update();
}

// An animation that does not loop stays on its last frame.
void CScnItemModel::lateUpdate() {
    if (isAnimLooping() != 0) {
        return;
    }
    f32 length = getAnimFrameNum();
    if (length >= 1.0f && getAnimFrame() >= length - 1.0f) {
        setAnimFrame(length - 1.0f);
    }
}

CScnItemModel* CScnItemModel::create(CScn* scene, nw4r::g3d::ResFileData* data, s32 param, u32 enable, int index) {
    return createScnItemModelNw4r(scene, data, param, enable, index, 102);
}

IEffectAct* CScnItemModel::createEffectAct(CScn* scene, nw4r::g3d::ResFileData* data, u32 param) {
    return createEffectActNw4r(scene, data, param);
}

// Animation frames per video frame. (name-guess)
float getFrameStep() {
    return CDeviceVI::isTvFormatPal() ? 1.5f : 1.0f;
}
