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

ml::CVec3 cfCam_applyBasis(const ml::CVec3& b, const ml::CVec3& c, float f);
int cfCam_artsGateClr(cf::CfObject* obj);
void cfCam_dirToAngles(const ml::CVec3* from, const ml::CVec3* to, ml::CVec3* angles, int flag2, int flag3,
                       f32 heading);
void cfCam_initCamConsts(int arg1, int arg2);
void cfCam_loadTuneTbl();
ml::CVec3 cfCam_pickFollowAim(cf::CfObject* src, const ml::CVec3& pos, int sel);
ml::CVec3 cfCam_posFromLookat(const ml::CVec3& lookat, const ml::CVec3& dir, f32 speed);
ml::CVec3 cfCam_posMinusOff(const ml::CVec3& pos, const ml::CVec3& dir, f32 speed);
int cfCam_probeKeepClosest(ml::CVec3* out, u32 probeArg, f32 lift, f32 rayArg);
void cfCam_pullFollowD(ml::CVec3* pos, f32* out);
void cfCam_loadZoomSpeed();
void cfCam_reloadDefaults(int arg1, int arg2);
void cfCam_seedFollowD();
void cfCam_seedProbeVec(ml::CVec3* pos, ml::CVec3* normal);
void cfCam_storeFollowD(const ml::CVec3* v, f32 f);
void cfCam_syncFollowD();
// Pitch (x) and yaw (y) of the direction from `from` to `to`; returns the distance.
float cfCam_vecToAngles(const ml::CVec3* from, const ml::CVec3* to, ml::CVec3* angles);
