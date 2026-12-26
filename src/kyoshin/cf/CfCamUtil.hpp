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

ml::CVec3 camAddRotated(const ml::CVec3& base, const ml::CVec3& offset, float yaw);
bool camIsFighting(cf::CfObject* obj);
void camDirToAngles(const ml::CVec3* from, const ml::CVec3* to, ml::CVec3* angles, int setPitch, int isUnscaled,
                    f32 distance);
ml::CVec3 camGetObjectPoint(cf::CfObject* object, const ml::CVec3& offset, int sel);
ml::CVec3 camPosFromLookat(const ml::CVec3& lookat, const ml::CVec3& dir, f32 distance);
ml::CVec3 camPosMinusOffset(const ml::CVec3& pos, const ml::CVec3& dir, f32 distance);
int camQueryVertical(ml::CVec3* pos, u32 exclude, f32 height, f32 minNormalY);
void camGetHit(ml::CVec3* outPos, ml::CVec3* outNormal);
// Pitch (x) and yaw (y) of the direction from `from` to `to`; returns the distance.
float camVecToAngles(const ml::CVec3* from, const ml::CVec3* to, ml::CVec3* angles);
