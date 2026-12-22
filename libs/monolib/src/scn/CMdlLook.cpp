// Auto-scaffolded catalog TU for monolib/src/scn/CMdlLook
// Replace stubs with high-level C/C++ during decomp.

#include "nw4r_g3d.mch"
#include "monolib/scn/CScn.hpp"
#include <harness_catalog.h>
#include <monolib/core/code_804E36DC.hpp> // CScn::getFrameDelta frame-delta query (C ABI)
#include "libs/monolib/src/scn/CMdlAnmEye.hpp" // getLeafDist7B0 fade query
#include <nw4r/math/math_types.h>
#include <nw4r/math/math_triangular.h>
#include <nw4r/db/db_assert.h>
#include <revolution/MTX.h>
#include <math.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "libs/monolib/src/scn/CMdlLook.hpp"


// sdata2 float pool constants used by the look controller
extern const float lbl_eu_8066B37C; // 0.1f

// Warning message strings (retail .rodata)

// Stripped retail placeholder symbol: C linkage keeps the reloc name.


// Model-look controller ctor: vtable + zeroed vectors, cleared slots.
CMdlLook::CMdlLook() {
    targetAngles.set(0.0f, 0.0f, 0.0f);
    markFrameSlotId = (u32)-1;
    aimSlotId = (u32)-1;
    targetVec = ml::CVec3::zero;
    eulerAngles = ml::CVec3::zero;
    field_0x4c = ml::CVec3::zero;
}

CMdlLook::~CMdlLook() {}

void CMdlLook::buildMatrices(CScnItemModelNw4r* model) {}

// If any component of the tracked vector differs from the input vector,
// reset the z scale, then adopt the new vector.
void CMdlLook::setTarget(const ml::CVec3* vec) {
    if (this->targetVec != *vec) {
        this->targetAngles.z = lbl_eu_8066B37C;
    }
    this->targetVec = *vec;
}

void CMdlLook::setAngles(float a, float b) { this->targetAngles.x = a; this->targetAngles.y = b; }

// Re-syncs the model-look slots: when either slot index matches the given
// index, refresh that slot's transform/vector state.
void CMdlLook::syncSlots(CScnItemModel* model, u32 nodeId, nw4r::g3d::WorldMtxManip* manip) {
    if (this->markFrameSlotId == nodeId) {
        this->markFrame(model, nodeId, manip);
    }
    if (this->aimSlotId == nodeId) {
        this->aim(model, nodeId, manip);
    }
}

void CMdlLook::markFrame(CScnItemModel* model, u32 nodeId, nw4r::g3d::WorldMtxManip* manip) {
    scnImN4AddFrameId(static_cast<CScnItemModelNw4r*>(model), nodeId);
}

// Aims the model's facing axes toward a target direction: builds the
// local-space aim vector, blends per-axis angles toward it while accumulating
// quaternion deltas, converts back to euler angles, then writes
// (rotation * base) into the output matrix.
void CMdlLook::aim(CScnItemModel* model, u32 nodeId, nw4r::g3d::WorldMtxManip* manip) {
    Mtx* outMtx = *reinterpret_cast<Mtx**>(manip);
    const f32 eps = ml::epsilon;

    nw4r::math::MTX34 workMtx;    // composed base matrix
    nw4r::math::MTX34 invMtx;
    nw4r::math::MTX34 rotMtx;
    nw4r::math::MTX34 tmpMtx;
    ml::CVec3 dir;                // normalized local-space aim direction
    Quaternion quat;              // accumulated axis rotation
    ml::CVec3 diff;               // remaining aim error
    Quaternion dq;                // per-axis delta quaternion
    ml::CVec3 crossV;             // rotation axis
    f32 rollAng;
    f32 pitchAng;
    f32 yawAng;
    f32 angles[2];                // per-axis current angles

    // Retail keeps an (always-true) address check around both matrix copies.
    if (&workMtx != NULL) {
        PSMTXCopy(*outMtx, workMtx.m);
    }

    f32 delta = model->mParent->getFrameDelta();
    f32 fade = model->getLeafDist7B0() * delta;
    if (fade == 0.0f) {
        // Faded out: only guard against a fully-degenerate facing vector.
        if (!(model->flags7A8 & 1)) {
            if (__fabs(this->eulerAngles.x) > eps && __fabs(this->eulerAngles.y) > eps
                && __fabs(this->eulerAngles.z) > eps) {
                return;
            }
        }
    } else {
        f32 s24 = model->mParent->getFrameDelta();
        if (s24 > 1.0f) {
            s24 = 1.0f;
        }
        if (!(model->flags7A8 & 1)) {
            // World-space path: collapse the facing vector toward its z.
            if (!(__fabs(this->eulerAngles.x) > eps && __fabs(this->eulerAngles.y) > eps
                  && __fabs(this->eulerAngles.z) > eps)) {
                f32 k1 = 0.9f * s24;
                f32 k2 = 0.8f * s24;
                this->eulerAngles.x *= k1;
                this->eulerAngles.y *= k1;
                this->eulerAngles.z *= k1;
                this->axisAngles[0] -= this->axisAngles[0] * k2;
                this->axisAngles[1] -= this->axisAngles[1] * k2;
                if (this->targetAngles.z < 0.1f) {
                    this->targetAngles.z -= 0.1f;
                }
            }
        } else {
            // Local-space path: transform the target into model space and
            // swing the axes toward it via accumulated quaternions.
            PSMTXInverse(workMtx.m, invMtx.m);
            PSMTXMultVec(invMtx.m, this->targetVec, dir);
            if (!(__fabs(dir.x) > eps && __fabs(dir.y) > eps && __fabs(dir.z) > eps)) {
                f32 len2 = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
                if (len2 == 0.0f) {
                    dir = ml::CVec3::zero;
                } else {
                    PSVECNormalize(dir, dir);
                }

                angles[0] = this->targetAngles.y;
                angles[1] = this->targetAngles.x;

                int first = 0;
                for (int k = 0; k < 2; k++) {
                    ml::CVec3 axis = this->axes[k];
                    f32 s = axis.x * dir.x + axis.y * dir.y + axis.z * dir.z;
                    ml::CVec3 sv;
                    sv.x = axis.x * s;
                    sv.y = axis.y * s;
                    ml::CVec3 ap;
                    ap.x = sv.x;
                    ap.y = sv.y;
                    ml::CVec3 d2;
                    d2.x = dir.x - ap.x;
                    d2.y = dir.y - ap.y;
                    sv.z = axis.z * s;
                    ap.z = sv.z;
                    d2.z = dir.z - ap.z;
                    diff = d2;
                    // Skip axes whose aim error is fully degenerate.
                    if (!(__fabs(d2.x) > eps && __fabs(d2.y) > eps && __fabs(d2.z) > eps)) {
                        f32 len2b = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
                        if (len2b == 0.0f) {
                            diff = ml::CVec3::zero;
                        } else {
                            PSVECNormalize(diff, diff);
                        }
                        f32 dotAD = this->currentFacingVec.x * diff.x + this->currentFacingVec.y * diff.y
                                  + this->currentFacingVec.z * diff.z;
                        if (dotAD >= 0.99999f || dotAD < -0.999f) {
                            // Nearly parallel/antiparallel: pull the angle home directly.
                            this->axisAngles[k] -= this->axisAngles[k] * diff.x;
                        } else {
                            f32 cs = nw4r::math::CosFIdx(40.743664f * angles[k]);
                            PSVECCrossProduct(this->currentFacingVec, diff, crossV);
                            f32 ang;
                            if (cs >= dotAD) {
                                ang = angles[k];
                            } else {
                                if (dotAD < -1.0f) {
                                    dotAD = -1.0f;
                                }
                                if (dotAD > 1.0f) {
                                    dotAD = 1.0f;
                                }
                                ang = nw4r::math::AcosRad(dotAD);
                            }
                            // Flip the rotation sense when the axis opposes the error.
                            f32 sd = crossV.x * axis.x + crossV.y * axis.y + crossV.z * axis.z;
                            if (sd < 0.0f) {
                                ang = -ang;
                            }
                            this->axisAngles[k] +=
                                (ang - this->axisAngles[k]) * (diff.x * s24);
                        }
                        // Build the per-axis delta quaternion and accumulate it.
                        f32 fidx = 0.5f * this->axisAngles[k];
                        f32 svIdx = 40.743664f * fidx;
                        f32 sn = nw4r::math::SinFIdx(svIdx);
                        dq.x = axis.x * sn;
                        dq.y = axis.y * sn;
                        dq.z = axis.z * sn;
                        dq.w = nw4r::math::CosFIdx(svIdx);
                        if (first == 0) {
                            quat = dq;
                            first = 1;
                        } else {
                            PSQUATMultiply(&quat, &dq, &quat);
                        }
                    }
                }

                // Quaternion -> euler angles.
                f32 yy = quat.y + quat.y;
                f32 zz = quat.z + quat.z;
                f32 xx = quat.x + quat.x;
                f32 t = quat.w * yy - quat.x * zz;
                if (t >= 1.0f) {
                    if (t > -1.0f) {
                        t = -1.0f;
                    }
                } else {
                    t = 1.0f;
                }
                if (t < -1.0f) {
                    t = -1.0f;
                } else if (t > 1.0f) {
                    t = 1.0f;
                }
                pitchAng = nw4r::math::AsinRad(t);
                f32 cxx = quat.x * xx;
                f32 cxy = quat.x * yy;
                f32 cyy = quat.y * yy;
                f32 czz = quat.z * zz;
                f32 cwz = quat.w * zz;
                if (pitchAng >= ml::halfpi) {
                    yawAng = 0.024543693f
                             * nw4r::math::Atan2FIdx(cxy - cwz,
                                                     1.0f - (cxx + czz));
                    rollAng = 0.0f;
                } else if (pitchAng <= -ml::halfpi) {
                    rollAng = -(0.024543693f
                                * nw4r::math::Atan2FIdx(cxy - cwz,
                                                        1.0f - (cxx + czz)));
                    yawAng = 0.0f;
                } else {
                    f32 numY = quat.y * zz + quat.w * xx;
                    nw4r::math::Atan2FIdx(numY, 1.0f - (cxx + cyy));
                    yawAng = 0.024543693f * numY;
                    rollAng = 0.024543693f
                              * nw4r::math::Atan2FIdx(cxy + cwz,
                                                      1.0f - (cyy + czz));
                }

                this->eulerAngles.x = rollAng;
                this->eulerAngles.y = pitchAng;
                this->eulerAngles.z = yawAng;
                f32 nv = 0.01f * s24 + this->targetAngles.z;
                this->targetAngles.z = nv;
                if (nv > 0.9f) {
                    this->targetAngles.z = 0.9f;
                }
            }
        }
    }

    // Compose rotation * base and hand it back to the caller.
    nw4r::math::MTX34RotXYZFIdx(&rotMtx, 40.743664f * this->eulerAngles.x,
                                40.743664f * this->eulerAngles.y,
                                40.743664f * this->eulerAngles.z);
    PSMTXConcat(workMtx.m, rotMtx.m, tmpMtx.m);
    workMtx = tmpMtx;
    if (&workMtx != NULL) {
        PSMTXCopy(workMtx.m, *outMtx);
    } else {
        PSMTXIdentity(*outMtx);
    }
}

// ===== Dissolved monolibdata2 (blob surgery) data owned by this TU =====
// The vtable, its RTTI record and the "CMdlLook" type string are emitted by
// the compiler for the virtual dtor above.

// [.rodata] 0x8052481C-0x80524830 (after the type string)
extern "C" __declspec(align(4)) const char lbl_eu_8052481C[0x14] = "JUspA\0JUhead\0move";

// [.sdata] 0x80663CA8-0x80663CB0 (after the RTTI record)
u32 sMdlLookRefWord[0x1] = { 0x72656600 };
u32 sMdlLookRefStrB[0x1] = { 0x72656600 };


