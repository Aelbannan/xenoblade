// Model dynamics (hair, cloth, chains). Runs of "DJ"-tagged nodes become
// chains of CMdlDynElem; the user data on each node holds its parameters.
// "WCBal"/"WCPla"/"WCCyl" nodes become the collision shapes the elements are
// pushed out of.

#include "nw4r_g3d.mch"
#include "monolib/scn/CMdlDynamics.hpp"

#include <new>
#include <nw4r/g3d/res/g3d_resuser.h>

#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/util/flagword.hpp"

// Collision shape kinds (CMdlDynShape::mKind).
enum {
    SHAPE_NONE,
    SHAPE_BALL,     // "WCBal"
    SHAPE_PLANE,    // "WCPla"
    SHAPE_CYLINDER  // "WCCyl"
};

// CMdlDynElem::mFlags
enum {
    DYN_LIMIT_MIN_X = 0x1,
    DYN_LIMIT_MAX_X = 0x2,
    DYN_LIMIT_MIN_Y = 0x4,
    DYN_LIMIT_MAX_Y = 0x8,
    DYN_LIMIT_MIN_Z = 0x10,
    DYN_LIMIT_MAX_Z = 0x20,
    DYN_RESET = 0x40 // restart from the animated pose
};

struct CMdlDynElem;

// Collision shape, one per "WC" node.
struct CMdlDynShape {
    u32 mNodeId;               // 0x0
    ml::CMat34 mInvParentMtx;  // 0x4 inverse world matrix of the parent node
    ml::CMat34 mNodeMtx;       // 0x34 the node's animated local matrix
    ml::CMat34 mInvNodeMtx;    // 0x64 inverse of mNodeMtx
    u8 mKind;                  // 0x94
};

// Angle limits; each one is enabled by its own flag bit.
struct CMdlDynRotLimit {
    f32 minX; // 0x0
    f32 maxX; // 0x4
    f32 minY; // 0x8
    f32 maxY; // 0xC
    f32 minZ; // 0x10
    f32 maxZ; // 0x14
};

// Distance link to another node ("Dlink"/"Dllen").
struct CMdlDynLink {
    u32 mNodeId;           // 0x0
    f32 mLength;           // 0x4
    CMdlDynElem* mTarget;  // 0x8 NULL when the node is not a dynamics element
};

// One simulated node.
struct CMdlDynElem {
    CMdlDynElem() : mFlags(0), mShapeIds(mtl::INVALID_HANDLE), mLinks(mtl::INVALID_HANDLE) {}

    u32 mNodeId;                    // 0x0
    f32 mWeight;                    // 0x4 "Dwet": subtracted from the vertical velocity
    f32 mDamping;                   // 0x8 "Ddmp": share of the last step kept as velocity
    f32 mStiffness;                 // 0xC "Dsta": pull towards the animated position
    f32 mBlend;                     // 0x10 "Dbld": share of the animated matrix in the result
    CMdlDynRotLimit mLimit;         // 0x14 "Dlrx"/"Dlry"/"Dlrz"
    ml::CMat34 mNodeMtx;            // 0x2C the node's animated local matrix
    ml::CVec3 mPrevPos;             // 0x5C
    ml::CVec3 mPos;                 // 0x68
    ml::CVec3 mVelocity;            // 0x74
    ml::CVec3 mTargetPos;           // 0x80
    u32 mFlags;                     // 0x8C
    resvector<u32> mShapeIds;       // 0x90 indices into CMdlDynamics::mShapes
    resvector<CMdlDynLink> mLinks;  // 0xA0
};

// One chain: the elements of a run of "DJ" nodes.
class CMdlDynList : public resvector<CMdlDynElem> {
public:
    CMdlDynList(mtl::ALLOC_HANDLE handle) : resvector<CMdlDynElem>(handle) {}
};

void* scnImN4PoolAlloc(void* heap, u32 size);
void ScnFilterMan_setFlags(u32* flags, u32 mask);

const char* sMdlAnchorTagNames[3] = { "DCbal", "DCpla", "DCcyl" };

static inline bool isDynamicsNode(const nw4r::g3d::ResNode& node) {
    nw4r::g3d::ResName name = node.GetResName();
    if (name.GetLength() >= 2 && name.GetName()[0] == 'D' && name.GetName()[1] == 'J') {
        return true;
    }
    return false;
}

static inline u32 getShapeKind(const nw4r::g3d::ResNode& node) {
    nw4r::g3d::ResName name = node.GetResName();
    if (name.GetLength() >= 5) {
        if (name.GetName()[2] == 'B' && name.GetName()[3] == 'a' && name.GetName()[4] == 'l') {
            return SHAPE_BALL;
        }
        if (name.GetName()[2] == 'P' && name.GetName()[3] == 'l' && name.GetName()[4] == 'a') {
            return SHAPE_PLANE;
        }
        if (name.GetName()[2] == 'C' && name.GetName()[3] == 'y' && name.GetName()[4] == 'l') {
            return SHAPE_CYLINDER;
        }
    }
    return SHAPE_NONE;
}

static inline bool isShapeNode(const nw4r::g3d::ResNode& node) {
    nw4r::g3d::ResName name = node.GetResName();
    if (name.GetLength() >= 5 && name.GetName()[0] == 'W' && name.GetName()[1] == 'C') {
        if (getShapeKind(node) != SHAPE_NONE) {
            return true;
        }
    }
    return false;
}

// Looks the node's element up in every chain. The test assigns the id instead
// of comparing it (retail does the same), so any non-zero id picks the first
// element.
inline CMdlDynElem* CMdlDynamics::findElem(u32 nodeId) {
    for (CMdlDynList** it = mChains.begin(); it != mChains.end(); it++) {
        for (CMdlDynElem* elem = (*it)->begin(); elem != (*it)->end(); elem++) {
            if (elem->mNodeId = nodeId) {
                return elem;
            }
        }
    }
    return NULL;
}

CMdlDynamics::CMdlDynamics() : mModel(NULL), mChains(mtl::INVALID_HANDLE), mShapes(mtl::INVALID_HANDLE) {}

CMdlDynamics::~CMdlDynamics() {}

// Builds one chain per run of dynamics nodes, then resolves the links.
void CMdlDynamics::buildLists(CScnItemModelNw4r* model) {
    mModel = model;
    scanShapes();

    CMdlDynList* chains[16];
    u32 ids[16];
    u32 chainCount = 0;

    for (u32 i = 0; i < nw4r::g3d::ResMdl(model->field_0x146C).GetResNodeNumEntries(); i++) {
        nw4r::g3d::ResNode node = nw4r::g3d::ResMdl(model->field_0x146C).GetResNode(i);
        if (!isDynamicsNode(node)) {
            continue;
        }

        void* buffer = scnImN4PoolAlloc(mModel, sizeof(CMdlDynList));
        CMdlDynList* chain = new (buffer) CMdlDynList(mtl::INVALID_HANDLE);
        u32 count = 0;
        ids[count++] = node.GetID();
        for (u32 j = i + 1; j < nw4r::g3d::ResMdl(model->field_0x146C).GetResNodeNumEntries(); j++) {
            nw4r::g3d::ResNode next = nw4r::g3d::ResMdl(model->field_0x146C).GetResNode(j);
            if (!(isDynamicsNode(next) && isDynamicsNode(next.GetParentNode()))) {
                break;
            }
            ids[count++] = next.GetID();
        }

        u32 size = count * sizeof(CMdlDynElem);
        if (mModel->hasPoolSpace(size)) {
            chain->attach(scnImN4PoolAlloc(mModel, size), count);
        } else {
            chain->reserve(mModel->mParent->getGroupHandle(), count);
        }
        for (u32 j = 0; j < count; j++) {
            buildElem(chain, ids[j]);
        }
        if (chain->size() != 0) {
            chains[chainCount++] = chain;
        } else {
            chain->clear();
        }
        i += count - 1;
    }

    if (chainCount != 0) {
        mChains.reserve(mModel->mParent->getGroupHandle(), chainCount);
        for (u32 i = 0; i < chainCount; i++) {
            mChains.push_back(chains[i]);
        }
    }

    if (mChains.size() != 0) {
        mModel->flags7A4 |= 0x8;
        for (CMdlDynList** it = mChains.begin(); it != mChains.end(); it++) {
            for (CMdlDynElem* elem = (*it)->begin(); elem != (*it)->end(); elem++) {
                for (CMdlDynLink* link = elem->mLinks.begin(); link != elem->mLinks.end(); link++) {
                    link->mTarget = findElem(link->mNodeId);
                }
            }
        }
    }

    mModel->markTree100000(0);
    markAllDynamic();
}

// Collects the collision shape nodes.
void CMdlDynamics::scanShapes() {
    u32 ids[16];
    u32 count = 0;

    for (u32 i = 0; i < mModel->getResMdl().GetResNodeNumEntries(); i++) {
        nw4r::g3d::ResNode node = mModel->getResMdl().GetResNode(i);
        nw4r::g3d::ResName name = node.GetResName();
        if (isShapeNode(node)) {
            ids[count++] = node.GetID();
        }
    }

    if (count != 0) {
        mShapes.attach(scnImN4PoolAlloc(mModel, count * sizeof(CMdlDynShape)), count);
        for (u32 i = 0; i < count; i++) {
            nw4r::g3d::ResNode node = mModel->getResMdl().GetResNode(ids[i]);
            CMdlDynShape shape;
            shape.mNodeId = ids[i];
            shape.mKind = getShapeKind(node);
            if (shape.mKind != SHAPE_BALL) {
                nw4r::g3d::ChrAnmResult result;
                node.CalcChrAnmResult(&result);
                result.GetMtx((nw4r::math::MTX34*)&shape.mNodeMtx);
                shape.mNodeMtx.invert(&shape.mInvNodeMtx);
            }
            mShapes.push_back(shape);
        }
    }
}

// Appends the element for one node to a chain, from the node's user data. The
// angle limits are on the parent node.
void CMdlDynamics::buildElem(CMdlDynList* chain, u32 nodeId) {
    nw4r::g3d::ResNode node = mModel->getResMdl().GetResNode(nodeId);
    nw4r::g3d::ResNode parent = node.GetParentNode();
    nw4r::g3d::ResUserData data = node.GetResUserData();
    nw4r::g3d::ResUserData parentData = parent.GetResUserData();
    if (!data.IsValid()) {
        return;
    }

    CMdlDynElem elem;
    nw4r::g3d::ResUserDataItem item(NULL);
    u32 shapeCount = 0;
    zeroFirstWord(&elem.mFlags);
    elem.mNodeId = node.GetID();

    item = data.GetResUserDataItem("Dwet");
    if (item.IsValid()) {
        elem.mWeight = *item.GetValueF32Array();
    } else {
        elem.mWeight = 0.0f;
    }
    item = data.GetResUserDataItem("Ddmp");
    if (item.IsValid()) {
        elem.mDamping = *item.GetValueF32Array();
    } else {
        elem.mDamping = 0.0f;
    }
    item = data.GetResUserDataItem("Dsta");
    if (item.IsValid()) {
        elem.mStiffness = *item.GetValueF32Array();
    } else {
        elem.mStiffness = 0.0f;
    }
    item = data.GetResUserDataItem("Dbld");
    if (item.IsValid()) {
        elem.mBlend = *item.GetValueF32Array();
    } else {
        elem.mBlend = 0.0f;
    }
    if (elem.mBlend > 1.0f) {
        elem.mBlend = 1.0f;
    }

    // Each limit holds two enable switches, then the bounds in degrees.
    if (parentData.IsValid()) {
        item = parentData.GetResUserDataItem("Dlrx");
        if (item.IsValid()) {
            if (item.GetValueF32Array()[0]) {
                ScnFilterMan_setFlags(&elem.mFlags, DYN_LIMIT_MIN_X);
            }
            if (item.GetValueF32Array()[1]) {
                ScnFilterMan_setFlags(&elem.mFlags, DYN_LIMIT_MAX_X);
            }
            elem.mLimit.minX = ml::math::degToRad(item.GetValueF32Array()[2]);
            elem.mLimit.maxX = ml::math::degToRad(item.GetValueF32Array()[3]);
            if (testFlagMask(&elem.mFlags, DYN_LIMIT_MIN_X) && testFlagMask(&elem.mFlags, DYN_LIMIT_MAX_X) &&
                elem.mLimit.minX > elem.mLimit.maxX) {
                f32 bound = elem.mLimit.maxX;
                elem.mLimit.maxX = elem.mLimit.minX;
                elem.mLimit.minX = bound;
            }
        }
        item = parentData.GetResUserDataItem("Dlry");
        if (item.IsValid()) {
            if (item.GetValueF32Array()[0]) {
                ScnFilterMan_setFlags(&elem.mFlags, DYN_LIMIT_MIN_Y);
            }
            if (item.GetValueF32Array()[1]) {
                ScnFilterMan_setFlags(&elem.mFlags, DYN_LIMIT_MAX_Y);
            }
            elem.mLimit.minY = ml::math::degToRad(item.GetValueF32Array()[2]);
            elem.mLimit.maxY = ml::math::degToRad(item.GetValueF32Array()[3]);
            if (testFlagMask(&elem.mFlags, DYN_LIMIT_MIN_Y) && testFlagMask(&elem.mFlags, DYN_LIMIT_MAX_Y) &&
                elem.mLimit.minY > elem.mLimit.maxY) {
                f32 bound = elem.mLimit.maxY;
                elem.mLimit.maxY = elem.mLimit.minY;
                elem.mLimit.minY = bound;
            }
        }
        item = parentData.GetResUserDataItem("Dlrz");
        if (item.IsValid()) {
            if (item.GetValueF32Array()[0]) {
                ScnFilterMan_setFlags(&elem.mFlags, DYN_LIMIT_MIN_Z);
            }
            if (item.GetValueF32Array()[1]) {
                ScnFilterMan_setFlags(&elem.mFlags, DYN_LIMIT_MAX_Z);
            }
            elem.mLimit.minZ = ml::math::degToRad(item.GetValueF32Array()[2]);
            elem.mLimit.maxZ = ml::math::degToRad(item.GetValueF32Array()[3]);
            if (testFlagMask(&elem.mFlags, DYN_LIMIT_MIN_Z) && testFlagMask(&elem.mFlags, DYN_LIMIT_MAX_Z) &&
                elem.mLimit.minZ > elem.mLimit.maxZ) {
                f32 bound = elem.mLimit.maxZ;
                elem.mLimit.maxZ = elem.mLimit.minZ;
                elem.mLimit.minZ = bound;
            }
        }
    }

    u32 shapeIds[16];
    nw4r::g3d::ChrAnmResult result;
    node.CalcChrAnmResult(&result);
    result.GetMtx((nw4r::math::MTX34*)&elem.mNodeMtx);
    elem.mPrevPos.setZero();
    elem.mPos.setZero();
    elem.mTargetPos.setZero();
    elem.mVelocity.setZero();
    chain->push_back(elem);

    // Collision shapes, listed by node id.
    for (u32 i = 0; i < 3; i++) {
        item = data.GetResUserDataItem(sMdlAnchorTagNames[i]);
        if (!item.IsValid()) {
            continue;
        }
        for (u32 j = 0; j < item.GetNumData(); j++) {
            for (u32 k = 0; k < mShapes.size(); k++) {
                if (item.GetValueS32Array()[j] == mShapes[k].mNodeId) {
                    shapeIds[shapeCount++] = k;
                }
            }
        }
    }
    if (shapeCount != 0) {
        CMdlDynElem* last = &(*chain)[chain->size() - 1];
        last->mShapeIds.attach(scnImN4PoolAlloc(mModel, shapeCount * sizeof(u32)), shapeCount);
        for (u32 i = 0; i < shapeCount; i++) {
            nw4r::g3d::ResNode shapeNode = mModel->getResMdl().GetResNode(mShapes[shapeIds[i]].mNodeId);
            last->mShapeIds.push_back(shapeIds[i]);
        }
    }

    item = data.GetResUserDataItem("Dlink");
    if (item.IsValid() && item.GetNumData() != 0) {
        CMdlDynElem* last = &(*chain)[chain->size() - 1];
        last->mLinks.attach(scnImN4PoolAlloc(mModel, item.GetNumData() * sizeof(CMdlDynLink)), item.GetNumData());
        nw4r::g3d::ResUserDataItem lengths = data.GetResUserDataItem("Dllen");
        for (u32 i = 0; i < item.GetNumData(); i++) {
            CMdlDynLink link;
            link.mNodeId = item.GetValueS32Array()[i];
            link.mLength = lengths.GetValueF32Array()[i];
            link.mTarget = NULL;
            last->mLinks.push_back(link);
        }
    }
}

// Makes every element restart from the animated pose.
void CMdlDynamics::markAllDynamic() {
    for (CMdlDynList** it = mChains.begin(); it != mChains.end(); it++) {
        for (u32 i = 0; i != (*it)->size(); i++) {
            (**it)[i].mFlags |= DYN_RESET;
        }
    }
}

// Moves every element along with a teleported model.
void CMdlDynamics::addVecAll(const ml::CVec3& offset) {
    for (CMdlDynList** it = mChains.begin(); it != mChains.end(); it++) {
        for (u32 i = 0; i != (*it)->size(); i++) {
            CMdlDynElem* elem = &(**it)[i];
            elem->mPrevPos += offset;
            elem->mPos += offset;
            elem->mTargetPos += offset;
        }
    }
}

void CMdlDynamics::freeAll() {
    if (mChains.size() != 0) {
        for (CMdlDynList** it = mChains.begin(); it != mChains.end(); it++) {
            for (CMdlDynElem* elem = (*it)->begin(); elem != (*it)->end(); elem++) {
                elem->mShapeIds.destroy();
                elem->mLinks.destroy();
            }
            (*it)->clear();
        }
        mChains.destroy();
    }
    mShapes.destroy();
}

// Freezes the simulation on frames where the animation does not advance.
void CMdlDynamics::updateAnimSpeed() {
    if (mModel == NULL) {
        return;
    }
    f32 rate = mModel->getLeafDist7B0();
    if ((mModel->flags7A8 & 0x4) != 0 || (mModel->flags7A8 & 0x8) != 0) {
        rate = 1.0f;
    }
    s32 frozen = 0;
    f32 delta = rate * mModel->mParent->getFrameDelta();
    if (!delta && (s32)mModel->getValue7E8() == 1) {
        frozen = 1;
    }
    u32* flags = &mModel->flags7A4;
    if (frozen != 0) {
        *flags |= 0x20000;
    } else {
        *flags &= ~0x20000;
    }
    mModel->flags7A8 &= ~0x8;
}

// Advances every element and writes the resulting node matrices.
void CMdlDynamics::update(ml::CMat34* matrices) {
    if (mModel == NULL) {
        return;
    }
    if (!mModel->getFlag8() || mModel->getFlag80000()) {
        return;
    }

    s32 reset;
    s32 restart;
    for (CMdlDynShape* shape = mShapes.begin(); shape != mShapes.end(); shape++) {
        if (shape->mKind != SHAPE_BALL) {
            nw4r::g3d::ResNode node = mModel->getResMdl().GetResNode(shape->mNodeId);
            matrices[node.GetParentNode().GetMtxID()].invert(&shape->mInvParentMtx);
        }
    }

    reset = 0;
    if (mModel->getFlag100000() && mModel->getFlag80() && mModel->QueryLeafAnim()) {
        reset = 1;
    }

    for (u32 frame = 0; frame < mModel->getValue7E8(); frame++) {
        for (CMdlDynList** it = mChains.begin(); it != mChains.end(); it++) {
            for (u32 i = 0; i != (*it)->size(); i++) {
                CMdlDynElem* elem = &(**it)[i];
                nw4r::g3d::ResNode node = mModel->getResMdl().GetResNode(elem->mNodeId);
                nw4r::g3d::ResNode parent = node.GetParentNode();
                ml::CMat34* parentMtx = &matrices[parent.GetMtxID()];
                ml::CMat34* nodeMtx = &matrices[node.GetMtxID()];

                restart = 1;
                if (reset == 0 && !testFlagMask(&elem->mFlags, DYN_RESET)) {
                    restart = 0;
                }

                if (!mModel->getFlag20000()) {
                    if (restart != 0 && frame == 0) {
                        parentMtx->getTranslation(elem->mPos);
                        elem->mTargetPos = elem->mPrevPos = elem->mPos;
                        elem->mVelocity.setZero();
                    }
                    if (elem->mStiffness) {
                        ml::CVec3 target;
                        target = *parentMtx * ml::CVec3(node.GetTranslate());
                        elem->mVelocity += (target - elem->mTargetPos) * elem->mStiffness;
                        ml::CVec3 diff = elem->mTargetPos - target;
                        // Retail reads the x translation twice.
                        f32 reach = (target - ml::CVec3(parentMtx->m[0][3], parentMtx->m[1][3], parentMtx->m[0][3])).length();
                        f32 lenSq = diff.lenSq();
                        if (reach * reach < lenSq) {
                            if (lenSq) {
                                diff *= 1.0f / ml::math::sqrt(lenSq);
                            } else {
                                diff.set(0.0f, 0.0f, 1.0f);
                            }
                            elem->mTargetPos = diff * reach + target;
                        }
                    }
                    if (elem->mWeight) {
                        elem->mVelocity.y -= elem->mWeight;
                    }
                    elem->mVelocity += (elem->mPos - elem->mPrevPos) * elem->mDamping;
                    elem->mPrevPos = elem->mPos;
                    ml::CVec3 step(elem->mVelocity);
                    f32 stepSq = step.lenSq();
                    if (stepSq >= 0.36f) {
                        step *= 1.0f / sqrtf(stepSq);
                        step *= 0.6f;
                    }
                    elem->mPos += step;
                    elem->mTargetPos += step;
                    elem->mVelocity *= 0.4f;
                }

                // Turn the parent so that the node points at the new position.
                ml::CMat34 inv;
                ml::CVec3 rest;
                ml::CVec3 dir;
                parentMtx->invert(&inv);
                dir = inv * elem->mPos;
                if (dir.isZero()) {
                    dir.set(0.0f, 0.0f, 1.0f);
                }
                dir.normalizeSub();
                rest = ml::CVec3(node.GetTranslate());
                rest.normalizeSub();
                ml::CQuat quat;
                ml::CMat34 rot;
                ml::CVec3 angles;
                if (!mModel->getFlag20000()) {
                    quat.setFromTo(rest, dir);
                    rot.setRotQuat(quat);
                    rot = *parentMtx * rot * elem->mNodeMtx;
                    elem->mPos = rot.getTranslation();
                    solveElem(elem, matrices);
                }
                dir = inv * elem->mPos;
                if (dir.isZero()) {
                    dir.set(0.0f, 0.0f, 1.0f);
                }
                dir.normalizeSub();
                quat.setFromTo(rest, dir);
                quat.getRotXYZ(&angles);
                clampToBounds(angles, elem);
                rot.setRotXYZ(angles);
                if (!elem->mBlend) {
                    *parentMtx = *parentMtx * rot;
                } else {
                    rot = *parentMtx * rot;
                    *parentMtx = rot * (1.0f - elem->mBlend) + *parentMtx * elem->mBlend;
                    parentMtx->normalizeAxes();
                }
                *nodeMtx = *parentMtx * elem->mNodeMtx;

                if (!mModel->getFlag20000()) {
                    elem->mTargetPos = elem->mPos = nodeMtx->getTranslation();
                    clearFlagMask(&elem->mFlags, DYN_RESET);
                }
                if (restart != 0) {
                    if (frame - 1 == mModel->getValue7E8()) {
                        elem->mVelocity.setZero();
                        elem->mPrevPos = elem->mPos;
                    }
                }
            }
        }
        if (!mModel->getFlag20000()) {
            Dyn_SolveContacts(matrices);
        }
    }
    mModel->setValue7E8(1);
}

void CMdlDynamics::clampToBounds(ml::CVec3& angles, CMdlDynElem* elem) {
    if (elem->mFlags & DYN_LIMIT_MIN_X) {
        if (angles.x < elem->mLimit.minX) angles.x = elem->mLimit.minX;
    }
    if (elem->mFlags & DYN_LIMIT_MAX_X) {
        if (angles.x > elem->mLimit.maxX) angles.x = elem->mLimit.maxX;
    }
    if (elem->mFlags & DYN_LIMIT_MIN_Y) {
        if (angles.y < elem->mLimit.minY) angles.y = elem->mLimit.minY;
    }
    if (elem->mFlags & DYN_LIMIT_MAX_Y) {
        if (angles.y > elem->mLimit.maxY) angles.y = elem->mLimit.maxY;
    }
    if (elem->mFlags & DYN_LIMIT_MIN_Z) {
        if (angles.z < elem->mLimit.minZ) angles.z = elem->mLimit.minZ;
    }
    if (elem->mFlags & DYN_LIMIT_MAX_Z) {
        if (angles.z > elem->mLimit.maxZ) angles.z = elem->mLimit.maxZ;
    }
}

// Pushes an element out of its collision shapes. The per-shape steps and the
// pair variant below are inline functions of their own: retail's stack frames
// place each step's locals at the depth such an inlined call gives them.
inline void CMdlDynamics::solveBall(CMdlDynElem* elem, CMdlDynShape* shape, ml::CMat34* matrices) {
    ml::CVec3 push;
    if (pushSphere(elem->mPos, push, shape, matrices)) {
        elem->mVelocity += push;
    }
}

inline void CMdlDynamics::solvePlane(CMdlDynElem* elem, CMdlDynShape* shape, ml::CMat34* matrices) {
    ml::CVec3 push;
    if (pushPlane(elem->mPos, push, shape, matrices)) {
        elem->mVelocity += push;
    }
}

inline void CMdlDynamics::solveCylinder(CMdlDynElem* elem, CMdlDynShape* shape, ml::CMat34* matrices) {
    ml::CVec3 push;
    if (pushPole(elem->mPos, push, shape, matrices)) {
        elem->mVelocity += push;
    }
}

void CMdlDynamics::solveElem(CMdlDynElem* elem, ml::CMat34* matrices) {
    for (u32* it = elem->mShapeIds.begin(); it != elem->mShapeIds.end(); it++) {
        CMdlDynShape* shape = &mShapes[*it];
        switch (shape->mKind) {
        case SHAPE_BALL:
            solveBall(elem, shape, matrices);
            break;
        case SHAPE_PLANE:
            solvePlane(elem, shape, matrices);
            break;
        case SHAPE_CYLINDER:
            solveCylinder(elem, shape, matrices);
            break;
        }
    }
}

// The push helpers move pos to the surface when it is inside the shape and
// return 0.7 times the movement in push.
bool CMdlDynamics::pushSphere(ml::CVec3& pos, ml::CVec3& push, CMdlDynShape* shape, ml::CMat34* matrices) {
    u32 nodeId = shape->mNodeId;
    nw4r::g3d::ResNode node = mModel->getResMdl().GetResNode(nodeId);
    ml::CMat34* mtx = &matrices[node.GetMtxID()];
    ml::CVec3 center = mtx->getTranslation();
    ml::CVec3 diff = pos - center;
    f32 radius = node.GetScale().x;
    f32 lenSq = diff.lenSq();
    if (lenSq < radius * radius) {
        f32 len = sqrt(lenSq);
        if (len) {
            diff *= 1.0f / len;
            ml::CVec3 old;
            old = pos;
            pos = diff * radius + center;
            push = (pos - old) * 0.7f;
            return true;
        }
    }
    return false;
}

// The solid side of the plane is up, in the node's local space.
inline bool CMdlDynamics::pushPlane(ml::CVec3& pos, ml::CVec3& push, CMdlDynShape* shape, ml::CMat34* matrices) {
    ml::CVec3 local;
    local = shape->mInvParentMtx * pos;
    local = shape->mInvNodeMtx * local;
    if (local.y > 0.0f) {
        nw4r::g3d::ResNode node = mModel->getResMdl().GetResNode(shape->mNodeId);
        ml::CMat34* parentMtx = &matrices[node.GetParentNode().GetMtxID()];
        local.y = 0.0f;
        local = shape->mNodeMtx * local;
        local = *parentMtx * local;
        push = (pos - local) * 0.7f;
        pos = local;
        return true;
    }
    return false;
}

// Unit cylinder with rounded ends, in the node's local space.
bool CMdlDynamics::pushPole(ml::CVec3& pos, ml::CVec3& push, CMdlDynShape* shape, ml::CMat34* matrices) {
    ml::CVec3 center(0.0f, 0.0f, 0.0f);
    ml::CVec3 local;
    f32 radius = 1.0f;
    local = shape->mInvParentMtx * pos;
    local = shape->mInvNodeMtx * local;

    for (int i = 0; i < 2; i++) {
        center.y = i != 0 ? -radius : radius;
        ml::CVec3 diff;
        diff = local - center;
        if (diff.x < radius && diff.y < radius && diff.z < radius) {
            f32 lenSq = diff.lenSq();
            if (lenSq < radius * radius) {
                f32 len = sqrt(lenSq);
                if (len) {
                    nw4r::math::VEC3Scale(diff, diff, 1.0f / len);
                    local = diff * radius + center;
                }
            }
        }
    }

    if (ml::math::abs(local.y) < radius) {
        f32 lenSq = local.x * local.x + local.z * local.z;
        if (lenSq < radius * radius) {
            if (lenSq) {
                nw4r::g3d::ResNode node = mModel->getResMdl().GetResNode(shape->mNodeId);
                ml::CMat34* parentMtx = &matrices[node.GetParentNode().GetMtxID()];
                f32 len = sqrt(lenSq);
                f32 inv = 1.0f / len;
                local.x *= inv;
                local.z *= inv;
                local.x *= radius;
                local.z *= radius;
                ml::CVec3 old = pos;
                local = shape->mNodeMtx * local;
                pos = *parentMtx * local;
                push = (pos - old) * 0.7f;
                return true;
            }
        }
    }
    return false;
}

// Pushes the middle of a link out of the shapes of its first element.
inline void CMdlDynamics::solveBall(CMdlDynElem* elem, CMdlDynElem* other, CMdlDynShape* shape, ml::CMat34* matrices) {
    ml::CVec3 middle = (other->mPos + elem->mPos) * 0.5f;
    ml::CVec3 push;
    if (pushSphere(middle, push, shape, matrices)) {
        elem->mPos += push;
        elem->mVelocity += push;
        other->mPos += push;
        other->mVelocity += push;
    }
}

inline void CMdlDynamics::solvePlane(CMdlDynElem* elem, CMdlDynElem* other, CMdlDynShape* shape, ml::CMat34* matrices) {
    ml::CVec3 middle = (other->mPos + elem->mPos) * 0.5f;
    ml::CVec3 push;
    if (pushPlane(middle, push, shape, matrices)) {
        elem->mPos += push;
        elem->mVelocity += push;
        other->mPos += push;
        other->mVelocity += push;
    }
}

inline void CMdlDynamics::solveCylinder(CMdlDynElem* elem, CMdlDynElem* other, CMdlDynShape* shape, ml::CMat34* matrices) {
    ml::CVec3 middle = (other->mPos + elem->mPos) * 0.5f;
    ml::CVec3 push;
    if (pushPole(middle, push, shape, matrices)) {
        elem->mPos += push;
        elem->mVelocity += push;
        other->mPos += push;
        other->mVelocity += push;
    }
}

inline void CMdlDynamics::solvePair(CMdlDynElem* elem, CMdlDynElem* other, ml::CMat34* matrices) {
    for (u32* it = elem->mShapeIds.begin(); it != elem->mShapeIds.end(); it++) {
        CMdlDynShape* shape = &mShapes[*it];
        switch (shape->mKind) {
        case SHAPE_BALL:
            solveBall(elem, other, shape, matrices);
            break;
        case SHAPE_PLANE:
            solvePlane(elem, other, shape, matrices);
            break;
        case SHAPE_CYLINDER:
            solveCylinder(elem, other, shape, matrices);
            break;
        }
    }
}

// Pulls linked elements to their distance, then pushes the middle of each link
// out of the collision shapes.
void CMdlDynamics::Dyn_SolveContacts(ml::CMat34* matrices) {
    for (CMdlDynList** it = mChains.begin(); it != mChains.end(); it++) {
        for (u32 i = 0; i != (*it)->size(); i++) {
            CMdlDynElem* elem = &(**it)[i];
            CMdlDynElem anchor;
            for (CMdlDynLink* link = elem->mLinks.begin(); link != elem->mLinks.end(); link++) {
                nw4r::g3d::ResNode node = mModel->getResMdl().GetResNode(link->mNodeId);
                ml::CMat34* mtx = &matrices[node.GetMtxID()];
                ml::CVec3 diff = mtx->getTranslation() - elem->mPos;
                f32 stretch = 0.9f * (link->mLength - diff.length());
                elem->mVelocity -= diff * stretch;
                elem->mPos -= diff * stretch * 0.1f;

                CMdlDynElem* other;
                if (link->mTarget != NULL) {
                    other = link->mTarget;
                } else {
                    anchor.mPos = mtx->getTranslation();
                    anchor.mVelocity.setZero();
                    other = &anchor;
                }

                solvePair(elem, other, matrices);
            }
        }
    }
}
