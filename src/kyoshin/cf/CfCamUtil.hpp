#pragma once

// Free camera helpers (bodies in CfCam.cpp), some called from other cf files. Kept apart from
// CfCam.hpp so callers need not pull in the full camera class header.

#include <types.h>
#include <monolib/math/CVec3.hpp>
#include <monolib/math/CMat33.hpp>
#include <monolib/math/CMat34.hpp>
#include <monolib/math/CQuat.hpp>
#include <monolib/math/CCol4.hpp>
#include <revolution/MTX.h>

namespace nw4r { namespace math { struct MTX34; } }
namespace cf { class CfObject; class CfCamFollow; }
class CTaskColiManager;
class CScnItemCamera;
class CScnItem;
class CScn;

ml::CVec3 camApplyBasis(const ml::CVec3& base, const ml::CVec3& offset, float yaw);
bool isCamArtsGateClear(cf::CfObject* obj);
void camDirToAngles(const ml::CVec3* from, const ml::CVec3* to, ml::CVec3* angles, int flag2, int flag3,
                       f32 heading);
ml::CVec3 camPickFollowAim(cf::CfObject* src, const ml::CVec3& pos, int sel);
ml::CVec3 camPosFromLookat(const ml::CVec3& lookat, const ml::CVec3& dir, f32 speed);
ml::CVec3 camPosMinusOffset(const ml::CVec3& pos, const ml::CVec3& dir, f32 speed);
int camProbeClosest(ml::CVec3* out, u32 probeArg, f32 lift, f32 rayArg);
void camSeedProbeVec(ml::CVec3* pos, ml::CVec3* normal);
// Pitch (x) and yaw (y) of the direction from `from` to `to`; returns the distance.
float camVecToAngles(const ml::CVec3* from, const ml::CVec3* to, ml::CVec3* angles);
