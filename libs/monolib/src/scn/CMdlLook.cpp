// Auto-scaffolded catalog TU for monolib/src/scn/CMdlLook
// Replace stubs with high-level C/C++ during decomp.

#include "monolib/scn/CScn.hpp"
#include <harness_catalog.h>
#include <monolib/core/code_804E36DC.hpp> // CScn::getFrameDelta frame-delta query (C ABI)
#include "libs/monolib/src/scn/CMdlAnmEye.hpp" // simGetLeafDist7B0 fade query
#include <nw4r/math/math_types.h>
#include <nw4r/math/math_triangular.h>
#include <nw4r/db/db_assert.h>
#include <revolution/MTX.h>
#include <math.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CMdlLook.hpp"

// Model-side object queried by aimMdlLook.
struct MdlLookWork {
    u8 field_0x00[0x04];
    CScn* field_0x04;          // owning scene (frame-delta source)
    u8 field_0x08[0x7a0];
    u32 field_0x7a8;
};

// sdata2 float pool constants used by the look controller
extern const float lbl_eu_8066B370; // 0.0f
extern const float lbl_eu_8066B37C; // 0.1f

// Warning message strings (retail .rodata)

// Stripped retail placeholder symbols need C linkage to emit matching
// reloc names; noinline keeps MWCC from folding them into syncMdlLookSlots.
extern "C" void scnImN4AddFrameId(u8* model);
void markMdlLookFrame(CMdlLook* look, u8* unk, u32 a, u32 b);
void aimMdlLook(CMdlLook* look, u8* unk, u32 a, u32 b);

// Model-look controller ctor: vtable + zeroed vectors, cleared slots.
CMdlLook::CMdlLook() {
    targetAngles.set(lbl_eu_8066B370, lbl_eu_8066B370, lbl_eu_8066B370);
    markFrameSlotId = (u32)-1;
    aimSlotId = (u32)-1;
    targetVec = ml::CVec3::zero;
    eulerAngles = ml::CVec3::zero;
    field_0x4c = ml::CVec3::zero;
}

CMdlLook::~CMdlLook() {}

extern "C" void buildMdlLookMatrices(CMdlLook* look, CScnItemModelNw4r* model) {}

// If any component of the tracked vector differs from the input vector,
// reset the z scale, then adopt the new vector.
void setMdlLookTarget(CMdlLook* look, const ml::CVec3* vec) {
    if (look->targetVec != *vec) {
        look->targetAngles.z = lbl_eu_8066B37C;
    }
    look->targetVec = *vec;
}

extern "C" void setMdlLookAngles(CMdlLook* look, float a, float b) { look->targetAngles.x = a; look->targetAngles.y = b; }

// Re-syncs the model-look slots: when either slot index matches the given
// index, refresh that slot's transform/vector state.
void syncMdlLookSlots(CMdlLook* look, u8* unk, u32 idx1, u32 idx2) {
    if (look->markFrameSlotId == idx1) {
        markMdlLookFrame(look, unk, idx1, idx2);
    }
    if (look->aimSlotId == idx1) {
        aimMdlLook(look, unk, idx1, idx2);
    }
}

// Stripped retail placeholder symbols need C linkage to emit matching
// reloc names; noinline keeps MWCC from folding them into syncMdlLookSlots.
extern "C" void scnImN4AddFrameId(u8* model);

void markMdlLookFrame(CMdlLook* look, u8* unk, u32 a, u32 b) {
    scnImN4AddFrameId(unk);
}

// Aims the model's facing axes toward a target direction: builds the
// local-space aim vector, blends per-axis angles toward it while accumulating
// quaternion deltas, converts back to euler angles, then writes
// (rotation * base) into the output matrix.
void aimMdlLook(CMdlLook* look, u8* unkBytes,
                                                  u32 arg2, u32 arg3) {
    MdlLookWork* unk = reinterpret_cast<MdlLookWork*>(unkBytes);
    Mtx* outMtx = *reinterpret_cast<Mtx**>(arg3);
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

    f32 delta = unk->field_0x04->getFrameDelta();
    f32 fade = simGetLeafDist7B0((CScnItemModel*)unk) * delta;
    if (fade == 0.0f) {
        // Faded out: only guard against a fully-degenerate facing vector.
        if (!(unk->field_0x7a8 & 1)) {
            if (__fabs(look->eulerAngles.x) > eps && __fabs(look->eulerAngles.y) > eps
                && __fabs(look->eulerAngles.z) > eps) {
                return;
            }
        }
    } else {
        f32 s24 = unk->field_0x04->getFrameDelta();
        if (s24 > 1.0f) {
            s24 = 1.0f;
        }
        if (!(unk->field_0x7a8 & 1)) {
            // World-space path: collapse the facing vector toward its z.
            if (!(__fabs(look->eulerAngles.x) > eps && __fabs(look->eulerAngles.y) > eps
                  && __fabs(look->eulerAngles.z) > eps)) {
                f32 k1 = 0.9f * s24;
                f32 k2 = 0.8f * s24;
                look->eulerAngles.x *= k1;
                look->eulerAngles.y *= k1;
                look->eulerAngles.z *= k1;
                look->axisAngles[0] -= look->axisAngles[0] * k2;
                look->axisAngles[1] -= look->axisAngles[1] * k2;
                if (look->targetAngles.z < 0.1f) {
                    look->targetAngles.z -= 0.1f;
                }
            }
        } else {
            // Local-space path: transform the target into model space and
            // swing the axes toward it via accumulated quaternions.
            PSMTXInverse(workMtx.m, invMtx.m);
            PSMTXMultVec(invMtx.m, look->targetVec, dir);
            if (!(__fabs(dir.x) > eps && __fabs(dir.y) > eps && __fabs(dir.z) > eps)) {
                f32 len2 = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
                if (len2 == 0.0f) {
                    dir = ml::CVec3::zero;
                } else {
                    PSVECNormalize(dir, dir);
                }

                angles[0] = look->targetAngles.y;
                angles[1] = look->targetAngles.x;

                int first = 0;
                for (int k = 0; k < 2; k++) {
                    ml::CVec3 axis = look->axes[k];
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
                        f32 dotAD = look->currentFacingVec.x * diff.x + look->currentFacingVec.y * diff.y
                                  + look->currentFacingVec.z * diff.z;
                        if (dotAD >= 0.99999f || dotAD < -0.999f) {
                            // Nearly parallel/antiparallel: pull the angle home directly.
                            look->axisAngles[k] -= look->axisAngles[k] * diff.x;
                        } else {
                            f32 cs = nw4r::math::CosFIdx(40.743664f * angles[k]);
                            PSVECCrossProduct(look->currentFacingVec, diff, crossV);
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
                            look->axisAngles[k] +=
                                (ang - look->axisAngles[k]) * (diff.x * s24);
                        }
                        // Build the per-axis delta quaternion and accumulate it.
                        f32 fidx = 0.5f * look->axisAngles[k];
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

                look->eulerAngles.x = rollAng;
                look->eulerAngles.y = pitchAng;
                look->eulerAngles.z = yawAng;
                f32 nv = 0.01f * s24 + look->targetAngles.z;
                look->targetAngles.z = nv;
                if (nv > 0.9f) {
                    look->targetAngles.z = 0.9f;
                }
            }
        }
    }

    // Compose rotation * base and hand it back to the caller.
    nw4r::math::MTX34RotXYZFIdx(&rotMtx, 40.743664f * look->eulerAngles.x,
                                40.743664f * look->eulerAngles.y,
                                40.743664f * look->eulerAngles.z);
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
extern "C" u32 lbl_eu_80663CA8[0x1] = { 0x72656600 };
extern "C" u32 lbl_eu_80663CAC[0x1] = { 0x72656600 };


