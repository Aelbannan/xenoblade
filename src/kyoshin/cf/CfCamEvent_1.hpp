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


// One row of the camera table, with the columns named at the members.
struct CfCamDataTable {
    u16 mCamMove; // 0x00 cammove
    u16 mCamAttr; // 0x02 camATR
    u16 mColType; // 0x04 coltype
    u16 mTime; // 0x06 time
    u16 mPath; // 0x08 path
    u16 mStartPosType; // 0x0A s_ofspostype
    u16 mStartLookType; // 0x0C s_ofslooktype
    u16 mEndPosType; // 0x0E e_ofspostype
    u16 mEndLookType; // 0x10 e_ofslooktype
    f32 mStartFov; // 0x14 - s_fov
    f32 mEndFov;   // 0x18 - e_fov
    ml::CVec3 sPos;    // 0x1C - s_posx/y/z columns (x0.01)
    ml::CVec3 sLook;   // 0x28 - s_lookx/y/z
    ml::CVec3 ePos;    // 0x34 - e_posx/y/z
    ml::CVec3 eLook;   // 0x40 - e_lookx/y/z
};
// Per-event camera shake parameters (CfCamEvent_1.cpp).
extern CamShakeParams cfCamEventWeightTable[12];

#include <nw4r/math/math_triangular.h>
using nw4r::math::CosFIdx;
extern CfCamDataTable cfCamEventDataTable;
#include "kyoshin/cf/CfGameManager.hpp"
extern char  cfCamEventSdaFloat[6];   // sdata column-name buffer (digit at +4)
extern char  sCfCamEventCamName1[0xA]; // data column-name buffer (digit at +8)
using nw4r::math::Atan2FIdx;
class CScn;
ml::CVec3 CamEvtCalcAimPoint(cf::CfObject* src);
#include <nw4r/db/db_assert.h>
using nw4r::db::Warning;

ml::CVec3 CamEvtBlendSlotVecs(cf::CfObject* src, cf::CfObject* other, u16 mode, u16 sel, const ml::CVec3& in);
int CamEvtMapActionToCampaign(int posType, int lookType);

void CamEvtSolveAimPair(ml::CVec3& out1, ml::CVec3& out2, cf::CfObjectActor* a, cf::CfObjectActor* b,
                        const ml::CVec3& offset1, const ml::CVec3& offset2, u16 origin1, u16 origin2, u8 sameHeight,
                            u8 mirror);
using nw4r::math::SinFIdx;


#include "kyoshin/cf/CfMapEffectManager.hpp"
