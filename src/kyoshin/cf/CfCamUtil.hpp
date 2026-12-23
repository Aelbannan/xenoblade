#pragma once

// Flat-named CfCam helpers (bodies in CfCam.cpp) called from other cf TUs.
// Kept apart from CfCam.hpp so callers need not pull in the full camera
// class header.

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
ml::CVec3* cfCam_getColiAabbMax(CTaskColiManager* coli);
int cfCam_getE24Bit6();
f32 cfCam_getScnFovY(CScnItemCamera* cam);
ml::CMat34* cfCam_getScnLocalMat(CScnItemCamera* cam);
CScn* cfCam_getScnParent(CScnItem* item);
void cfCam_initCamConsts(int arg1, int arg2);
ml::CVec3 cfCam_pickFollowAim(cf::CfObject* src, const ml::CVec3& pos, int sel);
ml::CVec3 cfCam_posFromLookat(const ml::CVec3& lookat, const ml::CVec3& dir, f32 speed);
ml::CVec3 cfCam_posMinusOff(const ml::CVec3& pos, const ml::CVec3& dir, f32 speed);
int cfCam_probeKeepClosest(ml::CVec3* out, u32 probeArg, f32 lift, f32 rayArg);
void cfCam_pullFollowD(ml::CVec3* pos, f32* out);
void cfCam_refreshBA8();
void cfCam_reloadDefaults(int arg1, int arg2);
void cfCam_seedFollowD();
void cfCam_storeFollowD(const ml::CVec3* v, f32 f);
void cfCam_storeZeroU16(u16* p);
void cfCam_syncFollowD();
bool cfCam_testGlobalE24();
float cfCam_yawFromVec(const ml::CVec3* v);
