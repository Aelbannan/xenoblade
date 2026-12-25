
#include "nw4r_g3d.mch"
#include "monolib/scn/CScn.hpp"
#include <harness_catalog.h>
#include <string.h>
#include <nw4r/db/db_assert.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include "libs/monolib/src/scn/CScnEffectActNw4r.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

const char* sEffectPointPrefix = "ep";

CScnEffectActNw4r::CScnEffectActNw4r() { mPointCount = 0; }

CScnEffectActNw4r::~CScnEffectActNw4r() {}

void collectEffectPoints(CScnEffectActNw4r* act, nw4r::g3d::ResNode* node);

void initEffectAct(CScnEffectActNw4r* act, CScnItemModelNw4r* model) {
    act->mModel = model;
    act->mPointCount = 0;
    nw4r::g3d::ResMdl resMdl(model->mResMdl);
    nw4r::g3d::ResNode node = resMdl.GetResNode(0);
    collectEffectPoints(act, &node);
}

const char* CScnEffectActNw4r::getName() { return mModel->getName(); }

// Adds the node if it is an effect point, then its siblings and children.
void collectEffectPoints(CScnEffectActNw4r* act, nw4r::g3d::ResNode* node) {
    if (node->ptr() == NULL) {
        return;
    }
    const char* n1 = node->GetName();
    if (strlen(n1) >= 5) {
        const char* n2 = node->GetName();
        if (memcmp(n2, sEffectPointPrefix, strlen(sEffectPointPrefix)) == 0) {
            u32 flag = 1;
            for (u32 i = 2; i < 5; i++) {
                if (node->GetName()[i] < '0' || node->GetName()[i] > '9') {
                    flag = 0;
                    break;
                }
            }
            if (flag != 0) {
                u32 mtxId = node->GetMtxID();
                act->mPointMtx[act->mPointCount] =
                    reinterpret_cast<ml::CMat34*>(act->mModel->mScnMdl->GetWldMtxArray() + mtxId);
                const char* p = node->GetName();
                const char* q = node->GetName();
                u16 v = (q[2] - '0') * 100 + (node->GetName()[3] - '0') * 10 + (p[4] - '0');
                act->mPointIds[act->mPointCount] = v;
                act->mPointCount++;
            }
        }
    }
    nw4r::g3d::ResNode sibling = node->GetNextSibling();
    collectEffectPoints(act, &sibling);
    nw4r::g3d::ResNode next = node->GetChildNode();
    collectEffectPoints(act, &next);
}

void CScnEffectActNw4r::release() { Scn_ReleaseItem(mModel); }

void CScnEffectActNw4r::setAnimSpeed(f32 speed) { mModel->setAnimSpeed(speed); }

void CScnEffectActNw4r::setVisible(u32 enable) { mModel->setVisible(enable); }

void CScnEffectActNw4r::setMonochrome(u32 enable) { mModel->setMonochrome(enable); }

void CScnEffectActNw4r::setTransparency(f32 value) { mModel->setTransparency(value); }

ml::CAttrTransform* CScnEffectActNw4r::getTransform() {
    return mModel->getTransform();
}

void CScnEffectActNw4r::setScale(const ml::CVec3* scale) {
    mModel->mScale = *scale;
}

const ml::CMat34* CScnEffectActNw4r::getMtx() const {
    return &mModel->getTransform()->mLocalMat;
}

const ml::CMat34* CScnEffectActNw4r::getMtxInv() const {
    return &mModel->getTransform()->mLocalMatInv;
}

const ml::CVec3* CScnEffectActNw4r::getPos() const {
    return &mModel->getTransform()->mPrevPos;
}

ml::CVec3* CScnEffectActNw4r::getRot() const {
    return &mModel->getTransform()->mPrevRot;
}

// The model's own node, or else the one of the model coupled to it.
nw4r::math::MTX34* CScnEffectActNw4r::getNodeMtx(const char* name) const {
    if (!mModel->mFlags.test(SCN_MODEL_MTX_READY)) {
        return 0;
    }
    if (findModelNode(mModel, name).IsValid()) {
        return mModel->getNodeMtx(name);
    }
    CScnItemModel* coupled = mModel->mCoupled;
    if (coupled != 0) {
        return coupled->getEffectAct()->getNodeMtx(name);
    }
    return 0;
}

// Zero when there is no such node.
ml::CVec3 CScnEffectActNw4r::getNodePos(const char* name) const {
    ml::CVec3 out;
    if (!mModel->mFlags.test(SCN_MODEL_MTX_READY)) {
        out.x = ml::CVec3::zero.x;
        out.y = ml::CVec3::zero.y;
        out.z = ml::CVec3::zero.z;
        return out;
    }
    if (findModelNode(mModel, name).IsValid()) {
        nw4r::math::MTX34* mtx = mModel->getNodeMtx(name);
        float z = mtx->_23;
        float y = mtx->_13;
        float x = mtx->_03;
        out.x = x;
        out.y = y;
        out.z = z;
        return out;
    }
    CScnItemModel* coupled = mModel->mCoupled;
    if (coupled != 0) {
        nw4r::math::MTX34* mtx = coupled->getEffectAct()->getNodeMtx(name);
        float z = mtx->_23;
        float y = mtx->_13;
        float x = mtx->_03;
        out.x = x;
        out.y = y;
        out.z = z;
        return out;
    }
    out.x = ml::CVec3::zero.x;
    out.y = ml::CVec3::zero.y;
    out.z = ml::CVec3::zero.z;
    return out;
}

ml::CMat34* CScnEffectActNw4r::getEffectPointMtx(u32 id) const {
    if (!mModel->mFlags.test(SCN_MODEL_MTX_READY)) {
        return 0;
    }
    for (u32 i = 0; i < mPointCount; i++) {
        if (mPointIds[i] == id) {
            return mPointMtx[i];
        }
    }
    CScnItemModel* coupled = mModel->mCoupled;
    if (coupled != 0) {
        return coupled->getEffectAct()->getEffectPointMtx(id);
    }
    return 0;
}

u32 CScnEffectActNw4r::getEffectPointPos(u32 id, ml::CVec3* out) const {
    u32 count = mPointCount;
    for (u32 i = 0; i < count; i++) {
        if (mPointIds[i] == id) {
            ml::CMat34* mtx = mPointMtx[i];
            float z = mtx->m[2][3];
            float y = mtx->m[1][3];
            float x = mtx->m[0][3];
            out->x = x;
            out->y = y;
            out->z = z;
            return 1;
        }
    }
    CScnItemModel* coupled = mModel->mCoupled;
    if (coupled != 0) {
        return coupled->getEffectAct()->getEffectPointPos(id, out);
    }
    return 0;
}

ml::CMat34* CScnEffectActNw4r::getEffectPointMtxAt(u32 idx) const {
    if (mPointCount > idx) {
        return mPointMtx[idx];
    }
    CScnItemModel* coupled = mModel->mCoupled;
    if (coupled != 0) {
        return coupled->getEffectAct()->getEffectPointMtxAt(idx);
    }
    return 0;
}

void CScnEffectActNw4r::addCallback(IScnItemModelCallback* callback) {
    mModel->addCallback(callback);
}

void CScnEffectActNw4r::removeCallback(IScnItemModelCallback* callback) {
    mModel->removeCallback(callback);
}

void CScnEffectActNw4r::applyTransform() {
    mModel->applyTransform();
}

u32 CScnEffectActNw4r::isScaled() {
    return mModel->mFlags.test(SCN_MODEL_ALWAYS_SCALED) || mModel->mScale.x >= 1.0f + ml::epsilon ||
           mModel->mScale.x <= 1.0f - ml::epsilon;
}

u32 CScnEffectActNw4r::isMtxReady() { return mModel->mFlags.bit(30); }

u32 CScnEffectActNw4r::getEffectPointCount() { return mPointCount; }
