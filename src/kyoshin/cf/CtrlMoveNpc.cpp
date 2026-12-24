#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/code_800A3B24.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include <monolib/math/CVec3.hpp>
#include <revolution/MTX.h>
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/math/FloatUtils.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/CtrlNpc.hpp"
#include "kyoshin/cf/CfTFile.hpp"
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }
#include "monolib/scn/code_804BC9EC.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

using cf::CtrlMoveNpc;

int isNpcRowUsable(u32 idx, const char* p1, const char* p2, const char* p3,
                  const char* p4, const char* p5, const char* p6, const char* p7);

extern void (CtrlMoveNpc::*const __ptmf_null)();

// One bit per row of the map LOD list: set while the row is unusable.
extern u32 sNpcRowUsableBitmap[];

namespace cf {

CtrlMoveNpc::CtrlMoveNpc(CtrlNpc* owner) : CtrlMoveBase(owner) {
    this->mStateFunc = __ptmf_null;
}

}

// beginNpcMove - pick a movement target, initialise move fields and
// set the state fn. Approached-fraction is clamped into [0, max].
namespace cf {

void beginNpcMove(CtrlMoveNpc* ths, const ml::CVec3* vec, f32 scale, f32 paramB) {
    ths->mField64 = 4;
    ths->mTargetPos = *vec;
    ths->mMoveScale = scale;
    ths->mHeadAngleDeg = paramB;

    ths->mMoveRateScale =
        *reinterpret_cast<float*>(ths->mpDataPtr->mField28->CfObject_getMoveRateScale());
    ths->mStartFrame = gCfTEventFrameCounter;
    ths->mApproachSpeed = 0.1f;
    ths->mpDataPtr->mField14 = 0.0f;

    ml::CVec3* pos = ths->mpDataPtr->mField28->CfObject_getPosVector();
    ml::CVec3 diff = *vec - *pos;
    float len2 = diff.x * diff.x + diff.z * diff.z;

    float sq;
    sq = nw4r::math::FSqrt(len2);

    float t = 0.2f + 3.6f * sq / scale;
    if (t > ml::epsilon) {
        float v = t / ths->mMoveRateScale;
        ths->mApproachSpeed = v;
        ths->mApproachSpeed = (v < 0.1f) ? 0.1f : (v > 1.0f) ? 1.0f : v;
    }

    ths->clearNodeFlags();
    ths->mVelocity = ml::CVec3::zero;
    ths->mStateFunc = &CtrlMoveNpc::tickNpcMove;
}

}

// Run the state function. 1 while the move goes on.
namespace cf {

int NpcMove_DispatchState(CtrlMoveNpc* ths) {
    if (ths->mStateFunc) {
        (ths->*ths->mStateFunc)();
    }
    return ths->mStateFunc != 0 ? 1 : 0;
}

}


// State function: one step toward the target.
namespace cf {
void CtrlMoveNpc::tickNpcMove() {
    const ml::CVec3* pos =
        mpDataPtr->mField28->CfObject_getPosVector();

    ml::CVec3 v2;
    ml::CVec3 v = mTargetPos - *pos;

    const f32 len2 = v.x * v.x + v.z * v.z;

    if (len2 > 0.040000003f) {
        f32 speed = mApproachSpeed;
        if (len2 < 4.0f) {
            // Slow down on the last two units.
            f32 len;
            len = nw4r::math::FSqrt(len2);
            speed = (mApproachSpeed - 0.1f) * ((len - 0.2f) / 2.0f) + 0.1f;
        }

        v2.set(0.0f, 0.0f, 0.0f);
        updateMove(&v2, &mTargetPos, 1, 0);
        setFacing(&v2, speed);
        if (VecMath_CircleOverlapXZ(pos, &mTargetPos, speed, 0.2f) == 0) {
            return;
        }
    }

    // Arrived.
    mpDataPtr->mField14 = 0.0f;
    if (mHeadAngleDeg < 360.0f) {
        mpDataPtr->commitHeadAngle(
                      mHeadAngleDeg * ml::deg2rad);
        mStateFunc = __ptmf_null;
        releaseWalkNode();
    } else {
        mStateFunc = __ptmf_null;
        releaseWalkNode();
    }
}
}


void NpcMove_ClearRowBmp() {
    memset(sNpcRowUsableBitmap, 0, 0x10);
}



// Whether a table row applies now: p1..p3 name the quest and its first and last flag,
// p4..p7 two ranges of the story flag. Rows marked "erase" are off during events.
int isNpcRowUsable(u32 idx, const char* p1, const char* p2, const char* p3,
                  const char* p4, const char* p5, const char* p6, const char* p7) {
    BdatHeader* bdat = ::cf::CfBdat::spCurMapLodListFileData;
    BdatValue v0 = getBdatStringColumnValue(bdat, "erase", idx);
    u32 f = gmGameFlags;
    int v0b = v0.b;
    if ((f & (0x02000000u | 0x400u)) && v0b != 0) {
        return 0;
    }

    u16 range0 = (u16)cf::CfGameManager::getQueuedFileEventCount();
    BdatValue v20, v1c, v18, v14;
    v20 = getBdatStringColumnValue(bdat, p4, idx);
    v1c = getBdatStringColumnValue(bdat, p5, idx);
    v18 = getBdatStringColumnValue(bdat, p6, idx);
    v14 = getBdatStringColumnValue(bdat, p7, idx);
    int flag1 = 1;
    if (v1c.h != 0 && (u32)v20.h <= (u32)range0 &&
        (u32)range0 <= (u32)v1c.h) flag1 = 0;
    if (v14.h != 0 && (u32)v18.h <= (u32)range0 &&
        (u32)range0 <= (u32)v14.h) flag1 = 0;

    BdatValue v10 = getBdatStringColumnValue(bdat, p1, idx);
    int flag2 = 1;
    if (v10.h != 0) {
        u16 range1 = (u16)cf::CfGameManager::getResourceFromTable((u32)v10.h);
        BdatValue v0c, v08;
        v0c = getBdatStringColumnValue(bdat, p2, idx);
        v08 = getBdatStringColumnValue(bdat, p3, idx);
        int v08b = v08.b;
        if ((u32)v0c.b <= (u32)range1 && (u32)range1 <= (u32)v08b)
            flag2 = 0;

        if (v1c.h != 0 || v14.h != 0) {
            int ret = 0;
            if (flag1 != 0 || flag2 != 0) {
                ret = 1;
            }
            return ret;
        }
        return flag2;
    }
    return flag1;
}

// Range check a map LOD list row with that table's quest / story flag columns.
// Auto-inlined into refreshNpcRowFlags; the out-of-line copy is dead-stripped
// from retail. Evidence: retail pools the seven column names right after
// isNpcRowUsable's "erase" and before refreshNpcRowFlags' own "model".
// name-guess: isMapLodRowUsable
int isMapLodRowUsable(u32 idx) {
    return isNpcRowUsable(idx, "questID", "qst_sflg", "qst_eflg",
                          "sflg1", "eflg1", "sflg2", "eflg2");
}

// Walks the table rows, toggling the per-row bit in the bitmap and notifying
// LOD when the usable flag flips.
void refreshNpcRowFlags() {
    Bdat_GetTable_AA34();
    BdatHeader* bdat = ::cf::CfBdat::spCurMapLodListFileData;
    cf::CfGameManager::getGameSubManager();

    s32 base = (s32)Bdat_GetRowBase_B41C(bdat);
    s32 count = (s32)Bdat_GetMaxRow_B1EC(bdat);
    s32 end = base + count;

    for (s32 idx = base; idx < end; idx++) {
        BdatValue vfull = getBdatStringColumnValue(bdat, "model", idx);
        int v = vfull.b;
        if (isMapLodRowUsable(idx) != 0) {
            if (sNpcRowUsableBitmap[idx >> 5] & (1 << (idx & 31))) {
                sNpcRowUsableBitmap[idx >> 5] &= ~(1 << (idx & 31));
                CTaskLOD::activateLOD(v);
                getScnHandle()->clrSeenBit(v);
            }
        } else {
            if (!(sNpcRowUsableBitmap[idx >> 5] & (1 << (idx & 31)))) {
                sNpcRowUsableBitmap[idx >> 5] |= 1 << (idx & 31);
                CTaskLOD::deactivateLOD(v);
                getScnHandle()->setSeenBit(v);
            }
        }
    }
}

u32 sNpcRowUsableBitmap[4];
