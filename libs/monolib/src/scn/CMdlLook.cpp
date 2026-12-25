#include "nw4r_g3d.mch"
#include "monolib/scn/CScn.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CQuat.hpp"
#include "monolib/math/CVec3.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "libs/monolib/src/scn/CMdlLook.hpp"

CMdlLook::CMdlLook() {
    mPitchLimit = 0.0f;
    mYawLimit = 0.0f;
    mBlendRate = 0.0f;
    mSpineNodeId = -1;
    mHeadNodeId = -1;
    mTarget = ml::CVec3::zero;
    mHeadAngles = ml::CVec3::zero;
    mSpineAngles = ml::CVec3::zero;
}

CMdlLook::~CMdlLook() {}

// Looks up the spine and head nodes and derives their facing and rotation axes from the
// bind pose.
void CMdlLook::bindModel(CScnItemModelNw4r* model) {
    mTarget.set(0.0f, 0.0f, 0.0f);
    mHeadAngles.set(0.0f, 0.0f, 0.0f);
    mSpineAngles.set(0.0f, 0.0f, 0.0f);
    mPitchLimit = 25.0f * ml::deg2rad;
    mYawLimit = 80.0f * ml::deg2rad;
    mBlendRate = 0.1f;

    nw4r::g3d::ResNode spine = nw4r::g3d::ResMdl(model->mResMdl).GetResNode("JUspA");
    if (spine.IsValid()) {
        mSpineNodeId = spine.GetID();
        addModelCallbackNode(model, mSpineNodeId);

        nw4r::g3d::ChrAnmResult result;
        spine.CalcChrAnmResult(&result);
        ml::CMat34 mtx;
        result.GetMtx(mtx);

        mSpineFacing.set(1.0f, 0.0f, 0.0f);
        nw4r::math::VEC3TransformNormal(mSpineFacing, mtx, mSpineFacing);
        mSpineFacing.normalizeSub();
    }

    nw4r::g3d::ResNode head = nw4r::g3d::ResMdl(model->mResMdl).GetResNode("JUhead");
    if (head.IsValid()) {
        mHeadNodeId = head.GetID();
        addModelCallbackNode(model, mHeadNodeId);

        // Collect the parents of the head up to the model's "move" node.
        u32 parents[12];
        int count = 0;
        bool found = false;
        nw4r::g3d::ResNode node = head.GetParentNode();
        while (node.IsValid()) {
            parents[count++] = node.GetID();
            if (strcmp(node.GetName(), "move") == 0) {
                found = true;
                break;
            }
            node = node.GetParentNode();
            if (count >= 12) {
                break;
            }
        }

        if (found) {
            ml::CMat34 world;
            ml::CMat34 local;
            world.setUnit();
            for (int i = count - 1; i >= 0; i--) {
                nw4r::g3d::ResNode parent = nw4r::g3d::ResMdl(model->mResMdl).GetResNode(parents[i]);
                ml::CVec3 rot(ml::math::degToRad(parent.GetRotate().x),
                              ml::math::degToRad(parent.GetRotate().y),
                              ml::math::degToRad(parent.GetRotate().z));
                local.setRotXYZ(rot);
                ml::CMat34::mul(world, local, world);
            }

            ml::CVec3 rot(ml::math::degToRad(head.GetRotate().x), ml::math::degToRad(head.GetRotate().y),
                          ml::math::degToRad(head.GetRotate().z));
            local.setRotXYZ(rot);
            ml::CMat34::mul(world, local, world);

            ml::CMat34 inv;
            world.invert(&inv);
            nw4r::math::VEC3TransformNormal(mHeadAxes[0], inv, ml::CVec3::unitY);
            nw4r::math::VEC3TransformNormal(mHeadAxes[1], inv, ml::CVec3::unitX);
            nw4r::math::VEC3TransformNormal(mHeadFacing, inv, ml::CVec3::unitZ);
            mHeadAxes[0].normalizeSub();
            mHeadAxes[1].normalizeSub();
            mHeadFacing.normalizeSub();
            mAxisAngles[0] = mAxisAngles[1] = 0.0f;
        }
    }
}

// A new target restarts the blend.
void CMdlLook::setTarget(const ml::CVec3* vec) {
    if (mTarget != *vec) {
        mBlendRate = 0.1f;
    }
    mTarget = *vec;
}

void CMdlLook::setLimits(f32 pitch, f32 yaw) {
    mPitchLimit = pitch;
    mYawLimit = yaw;
}

void CMdlLook::applyNode(CScnItemModel* model, u32 nodeId, nw4r::g3d::WorldMtxManip* manip) {
    if (mSpineNodeId == nodeId) {
        turnSpine(model, nodeId, manip);
    }
    if (mHeadNodeId == nodeId) {
        turnHead(model, nodeId, manip);
    }
}

// Turns the spine node halfway toward the target.
void CMdlLook::turnSpine(CScnItemModel* model, u32 nodeId, nw4r::g3d::WorldMtxManip* manip) {
    ml::CMat34 world;
    manip->GetMtx(world);

    if (model->getAnimSpeed() * model->mParent->getFrameDelta()) {
        f32 delta = model->mParent->getFrameDelta();
        if (delta > 1.0f) {
            delta = 1.0f;
        }

        if (!model->mFlags2.test(SCN_MODEL2_LOOK_HEAD) || !model->mFlags2.test(SCN_MODEL2_LOOK_SPINE)) {
            // Not looking: return to the animated pose.
            if (mSpineAngles.isZero()) {
                return;
            }
            mSpineAngles *= 0.95f * delta;
            if (mBlendRate >= 0.1f) {
                mBlendRate -= 0.1f;
            }
        } else {
            ml::CVec3 dir;
            ml::CVec3 offset(1.0f, 1.0f, 1.0f);
            nw4r::math::VEC3TransformNormal(offset, world, mSpineFacing);
            ml::CMat34 mtx;
            world.invert(&mtx);
            dir = mtx * ml::CVec3(mTarget.x + offset.x, world.m[1][3] + offset.y, mTarget.z + offset.z);
            if (dir.isZero()) {
                return;
            }
            dir.normalizeSub();

            ml::CVec3 angles;
            ml::CQuat quat;
            quat.setFromTo(mSpineFacing, dir);
            mtx.setRotQuat(quat);
            mtx.getRotZYX(angles);
            angles *= 0.5f;

            if (angles.x < -mYawLimit) {
                angles.x = -mYawLimit;
            } else if (angles.x > mYawLimit) {
                angles.x = mYawLimit;
            }
            static f32 limit = 10.0f * ml::deg2rad;
            if (angles.y < -limit) {
                angles.y = -limit;
            } else if (angles.y > limit) {
                angles.y = limit;
            }
            if (angles.z < -limit) {
                angles.z = -limit;
            } else if (angles.z > limit) {
                angles.z = limit;
            }

            mSpineAngles += (angles - mSpineAngles) * (mBlendRate * delta);
            mBlendRate += 0.01f * delta;
            if (mBlendRate > 0.9f) {
                mBlendRate = 0.9f;
            }
        }
    } else if (!model->mFlags2.test(SCN_MODEL2_LOOK_HEAD) || !model->mFlags2.test(SCN_MODEL2_LOOK_SPINE)) {
        if (mSpineAngles.isZero()) {
            return;
        }
    }

    ml::CMat34 rot;
    ml::CMat34 rotX;
    ml::CMat34 rotY;
    rot.setRotZ(mSpineAngles.z);
    rotY.setRotY(mSpineAngles.y);
    ml::CMat34::mul(rot, rot, rotY);
    rotX.setRotX(mSpineAngles.x);
    ml::CMat34::mul(rot, rot, rotX);
    world *= rot;
    manip->SetMtx(world);
}

// Turns the head node toward the target, one rotation axis at a time.
void CMdlLook::turnHead(CScnItemModel* model, u32 nodeId, nw4r::g3d::WorldMtxManip* manip) {
    ml::CMat34 world;
    manip->GetMtx(world);

    if (model->getAnimSpeed() * model->mParent->getFrameDelta()) {
        f32 delta = model->mParent->getFrameDelta();
        if (delta > 1.0f) {
            delta = 1.0f;
        }

        if (!model->mFlags2.test(SCN_MODEL2_LOOK_HEAD)) {
            // Not looking: return to the animated pose.
            if (mHeadAngles.isZero()) {
                return;
            }
            mAxisAngles[0] += 0.8f * delta * -mAxisAngles[0];
            mAxisAngles[1] += 0.8f * delta * -mAxisAngles[1];
            mHeadAngles *= 0.9f * delta;
            if (mBlendRate >= 0.1f) {
                mBlendRate -= 0.1f;
            }
        } else {
            ml::CMat34 inv;
            world.invert(&inv);
            ml::CVec3 dir;
            inv.mul(dir, mTarget);
            if (dir.isZero()) {
                return;
            }
            dir.normalizeSub();

            ml::CQuat quat(0.0f, 0.0f, 0.0f, 0.0f);
            f32 limits[2] = {mYawLimit, mPitchLimit};
            bool rotated = false;
            for (int i = 0; i < 2; i++) {
                // Project the direction onto the plane the axis turns in.
                ml::CVec3 flat = dir - mHeadAxes[i] * mHeadAxes[i].dot(dir);
                if (flat.isZero()) {
                    continue;
                }
                flat.normalizeSub();

                ml::CQuat step;
                f32 cosAngle = mHeadFacing.dot(flat);
                if (cosAngle >= 0.99999f || cosAngle <= -0.999f) {
                    f32& angle = mAxisAngles[i];
                    angle += mBlendRate * -angle;
                } else {
                    f32 cosLimit = ml::math::cos(limits[i]);
                    ml::CVec3 cross;
                    nw4r::math::VEC3Cross(cross, mHeadFacing, flat);
                    f32 angle;
                    if (cosLimit >= cosAngle) {
                        angle = limits[i];
                    } else {
                        angle = ml::math::acos(cosAngle);
                    }
                    if (cross.dot(mHeadAxes[i]) < 0.0f) {
                        angle = -angle;
                    }
                    f32& current = mAxisAngles[i];
                    current += (angle - current) * (mBlendRate * delta);
                }

                step.setAxisAngle(mHeadAxes[i], mAxisAngles[i]);
                if (rotated) {
                    quat *= step;
                } else {
                    quat = step;
                }
                rotated = true;
            }

            ml::CVec3 angles;
            quat.getRotXYZ(&angles);
            mHeadAngles = angles;
            mBlendRate += 0.01f * delta;
            if (mBlendRate > 0.9f) {
                mBlendRate = 0.9f;
            }
        }
    } else if (!model->mFlags2.test(SCN_MODEL2_LOOK_HEAD)) {
        if (mHeadAngles.isZero()) {
            return;
        }
    }

    ml::CMat34 rot;
    rot.setRotXYZ(mHeadAngles);
    world *= rot;
    manip->SetMtx(world);
}
