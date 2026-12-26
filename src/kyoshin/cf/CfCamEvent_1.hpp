#pragma once

namespace cf { class CfObjectMove; }

#include "monolib/scn/ScnColi.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/cf/CfCamUtil.hpp"
#include <types.h>
#include <monolib/math/CVec3.hpp>
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/cf/CfCamEventManager.hpp"
#include "kyoshin/CamShake.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/math/FloatUtils.hpp"


// name-guess: what an offset of a battle camera is measured from, columns "s_ofspostype" and the like.
enum CamOrigin {
    CAM_ORIGIN_SOURCE = 1, // the actor the event is about
    CAM_ORIGIN_OTHER = 2, // its target
    CAM_ORIGIN_MIDDLE = 3, // the middle of both
    CAM_ORIGIN_WORLD = 4 // it is a world point already
};

// One row of the camera table, with the columns named at the members.
struct CfCamDataRow {
    u16 mCamMove; // 0x00 cammove
    u16 mCamAttr; // 0x02 camATR
    u16 mColType; // 0x04 coltype
    u16 mTime; // 0x06 time
    u16 mPath; // 0x08 path: CamKeyWave from the start to the end pose
    u16 mStartPosType; // 0x0A s_ofspostype: CamOrigin
    u16 mStartLookType; // 0x0C s_ofslooktype
    u16 mEndPosType; // 0x0E e_ofspostype
    u16 mEndLookType; // 0x10 e_ofslooktype
    f32 mStartFov; // 0x14 - s_fov
    f32 mEndFov;   // 0x18 - e_fov
    ml::CVec3 mStartPos;    // 0x1C - s_posx/y/z columns (x0.01)
    ml::CVec3 mStartLook;   // 0x28 - s_lookx/y/z
    ml::CVec3 mEndPos;    // 0x34 - e_posx/y/z
    ml::CVec3 mEndLook;   // 0x40 - e_lookx/y/z
};
// The camera shakes of the events.
extern CamShakeParams cfCamEventShakes[12];

#include <nw4r/math/math_triangular.h>
using nw4r::math::CosFIdx;
extern CfCamDataRow cfCamEventRow; // row of the battle camera that runs
#include "kyoshin/cf/CfGameManager.hpp"
extern char  cfCamRateColumn[6];   // "rate1" to "rate4"
extern char  cfCamNameColumn[0xA]; // "cam_name1" to "cam_name4"
using nw4r::math::Atan2FIdx;
class CScn;
ml::CVec3 CamEvtCalcAimPoint(cf::CfObject* src);
#include <nw4r/db/db_assert.h>
using nw4r::db::Warning;

ml::CVec3 CamEvtToActorSpace(cf::CfObject* src, cf::CfObject* other, u16 originPair, u16 origin,
                             const ml::CVec3& point);
int CamEvtGetOriginPair(int posType, int lookType);

void CamEvtSolveAimPair(ml::CVec3& eye, ml::CVec3& lookat, cf::CfObjectActor* src, cf::CfObjectActor* other,
                        const ml::CVec3& eyeOffset, const ml::CVec3& lookOffset, u16 eyeOrigin, u16 lookOrigin,
                        u8 sameHeight, u8 mirror);
using nw4r::math::SinFIdx;


#include "kyoshin/cf/CfMapEffectManager.hpp"
