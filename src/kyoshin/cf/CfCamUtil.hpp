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

float cfCam_absFloat(const f32* value);
float cfCam_acosF32(float x);
void cfCam_applyBasis(ml::CVec3* a, const ml::CVec3* b, ml::CVec3* c, float f);
int cfCam_artsGateClr(cf::CfObject* obj);
void cfCam_copyBlock16(ml::CCol4* dst, const ml::CCol4* src); // CCol4 copy
void cfCam_buildDirFrame(ml::CMat33* out, const ml::CVec3* dir);
f32* cfCam_getColiAabbMax(CTaskColiManager* coli);
int cfCam_getE24Bit6();
f32 cfCam_getScnFovY(CScnItemCamera* cam);
ml::CMat34* cfCam_getScnLocalMat(CScnItemCamera* cam);
CScn* cfCam_getScnParent(CScnItem* item);
void cfCam_initCamConsts(int arg1, int arg2);
void cfCam_invertRigid(nw4r::math::MTX34* m);
void cfCam_mtxGetTrans(float* dst, const float* src);
void cfCam_nopBef8(Vec* hist);
ml::CQuat* cfCam_normQuat(ml::CQuat* q);
void cfCam_offsetFromDir(ml::CVec3* a, cf::CfCamFollow* b, ml::CVec3* c, const ml::CVec3* d, float f);
void cfCam_pickFollowAim(ml::CVec3* out, cf::CfObject* src, ml::CVec3* pos, int sel);
void cfCam_posFromLookat(ml::CVec3* out, ml::CVec3* lookat, const ml::CVec3* dir, f32 speed);
void cfCam_posMinusOff(ml::CVec3* out, ml::CVec3* pos, const ml::CVec3* dir, f32 speed);
int cfCam_probeKeepClosest(ml::CVec3* out, u32 probeArg, f32 lift, f32 rayArg);
void cfCam_pullFollowD(ml::CVec3* pos, f32* out);
void cfCam_quatSlerp(Quaternion* out, const Quaternion* a, const Quaternion* b, float t);
void cfCam_quatToMat33(ml::CMat33* out, const ml::CQuat* q);
void cfCam_refreshBA8();
void cfCam_reloadDefaults(int arg1, int arg2);
void cfCam_seedFollowD();
void cfCam_setTransCol(float* mtx, const float* v);
void cfCam_storeFollowD(const ml::CVec3* v, f32 f);
void cfCam_storeZeroU16(u16* p);
void cfCam_syncFollowD();
bool cfCam_testGlobalE24();
Vec* cfCam_vec3AtIndex(Vec* hist, int index);
float cfCam_xzLength(const ml::CVec3* v);
float cfCam_yawFromVec(const ml::CVec3* v);
