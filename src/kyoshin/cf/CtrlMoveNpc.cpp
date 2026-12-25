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
#include "monolib/scn/CScnColiHandle.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

using cf::CtrlMoveNpc;

int isNpcRowUsable(u32 idx, const char* questCol, const char* questMinCol, const char* questMaxCol,
                  const char* storyMinCol1, const char* storyMaxCol1, const char* storyMinCol2, const char* storyMaxCol2);

extern void (CtrlMoveNpc::*const __ptmf_null)();

namespace cf {

CtrlMoveNpc::CtrlMoveNpc(CtrlNpc* owner) : CtrlMoveBase(owner) {
    this->mStateFunc = __ptmf_null;
}

}

// beginNpcMove - pick a movement target, initialise move fields and
// set the state fn. Approached-fraction is clamped into [0, max].
namespace cf {

void CtrlMoveNpc::beginMove(const ml::CVec3* vec, f32 scale, f32 paramB) {
    mField64 = 4;
    mTargetPos = *vec;
    mMoveScale = scale;
    mHeadAngleDeg = paramB;

    mMoveRateScale = *mCtrl->mMoveObj->getRunSpeed();
    mStartFrame = gCfTEventFrameCounter;
    mApproachSpeed = 0.1f;
    mCtrl->mMoveRate = 0.0f;

    ml::CVec3* pos = mCtrl->mMoveObj->getPosVector();
    ml::CVec3 diff = *vec - *pos;
    float len2 = diff.x * diff.x + diff.z * diff.z;

    float sq = nw4r::math::FSqrt(len2);

    float t = 0.2f + 3.6f * sq / scale;
    if (t > ml::epsilon) {
        float v = t / mMoveRateScale;
        mApproachSpeed = v;
        mApproachSpeed = (v < 0.1f) ? 0.1f : (v > 1.0f) ? 1.0f : v;
    }

    clearNodeFlags();
    mVelocity = ml::CVec3::zero;
    mStateFunc = &CtrlMoveNpc::tick;
}

}

// Run the state function. 1 while the move goes on.
namespace cf {

int CtrlMoveNpc::dispatchState() {
    if (mStateFunc) {
        (this->*mStateFunc)();
    }
    return mStateFunc != 0 ? 1 : 0;
}

}


// State function: one step toward the target.
namespace cf {
void CtrlMoveNpc::tick() {
    const ml::CVec3* pos =
        mCtrl->mMoveObj->getPosVector();

    ml::CVec3 v2;
    ml::CVec3 v = mTargetPos - *pos;

    const f32 len2 = v.x * v.x + v.z * v.z;

    if (len2 > 0.040000003f) {
        f32 speed = mApproachSpeed;
        if (len2 < 4.0f) {
            // Slow down on the last two units.
            f32 len = nw4r::math::FSqrt(len2);
            speed = (mApproachSpeed - 0.1f) * ((len - 0.2f) / 2.0f) + 0.1f;
        }

        v2.set(0.0f, 0.0f, 0.0f);
        updateMove(&v2, &mTargetPos, 1, 0);
        setFacing(&v2, speed);
        if (isCircleOverlapXZ(pos, &mTargetPos, speed, 0.2f) == 0) {
            return;
        }
    }

    // Arrived.
    mCtrl->mMoveRate = 0.0f;
    if (mHeadAngleDeg < 360.0f) {
        mCtrl->commitHeadAngle(
                      mHeadAngleDeg * ml::deg2rad);
        mStateFunc = __ptmf_null;
        releaseWalkNode();
    } else {
        mStateFunc = __ptmf_null;
        releaseWalkNode();
    }
}
}


void clearNpcRowBitmap() {
    memset(sNpcRowUsableBitmap, 0, 0x10);
}



// Whether a table row applies now: the columns name the quest with the first and last step
// and two ranges of the story progress. Rows marked "erase" are off during events.
int isNpcRowUsable(u32 idx, const char* questCol, const char* questMinCol, const char* questMaxCol,
                  const char* storyMinCol1, const char* storyMaxCol1, const char* storyMinCol2, const char* storyMaxCol2) {
    BdatHeader* bdat = ::cf::CfBdat::spCurMapLodListFileData;
    BdatValue erase = getBdatStringColumnValue(bdat, "erase", idx);
    int erased = erase.b;
    if ((gmGameFlags & (0x02000000u | 0x400u)) && erased != 0) {
        return 0;
    }

    u16 story = (u16)cf::CfGameManager::getStoryProgress();
    BdatValue storyMin1 = getBdatStringColumnValue(bdat, storyMinCol1, idx);
    BdatValue storyMax1 = getBdatStringColumnValue(bdat, storyMaxCol1, idx);
    BdatValue storyMin2 = getBdatStringColumnValue(bdat, storyMinCol2, idx);
    BdatValue storyMax2 = getBdatStringColumnValue(bdat, storyMaxCol2, idx);
    int storyResult = 1;
    if (storyMax1.h != 0 && (u32)storyMin1.h <= (u32)story &&
        (u32)story <= (u32)storyMax1.h) storyResult = 0;
    if (storyMax2.h != 0 && (u32)storyMin2.h <= (u32)story &&
        (u32)story <= (u32)storyMax2.h) storyResult = 0;

    BdatValue quest = getBdatStringColumnValue(bdat, questCol, idx);
    int questResult = 1;
    if (quest.h != 0) {
        u16 progress = (u16)cf::CfGameManager::getQuestProgress((u32)quest.h);
        BdatValue questMin = getBdatStringColumnValue(bdat, questMinCol, idx);
        BdatValue questMax = getBdatStringColumnValue(bdat, questMaxCol, idx);
        int questMaxValue = questMax.b;
        if ((u32)questMin.b <= (u32)progress && (u32)progress <= (u32)questMaxValue)
            questResult = 0;

        if (storyMax1.h != 0 || storyMax2.h != 0) {
            int ret = 0;
            if (storyResult != 0 || questResult != 0) {
                ret = 1;
            }
            return ret;
        }
        return questResult;
    }
    return storyResult;
}

// name-guess: checks a row of the map LOD list against its quest and story flag columns. Inlined into
// refreshNpcRowFlags, the copy here is stripped. Evidence: its seven column names stand in the string pool between
// "erase" of isNpcRowUsable and "model" of refreshNpcRowFlags.
int isMapLodRowUsable(u32 idx) {
    return isNpcRowUsable(idx, "questID", "qst_sflg", "qst_eflg",
                          "sflg1", "eflg1", "sflg2", "eflg2");
}

// Walks the table rows, toggling the per-row bit in the bitmap and notifying
// LOD when the usable flag flips.
void refreshNpcRowFlags() {
    CBdat::getInstance();
    BdatHeader* bdat = ::cf::CfBdat::spCurMapLodListFileData;
    cf::CfGameManager::getMap();

    s32 base = (s32)CBdat::getRowBase(bdat);
    s32 count = (s32)CBdat::getMaxRow(bdat);
    s32 end = base + count;

    for (s32 idx = base; idx < end; idx++) {
        BdatValue vfull = getBdatStringColumnValue(bdat, "model", idx);
        int v = vfull.b;
        if (isMapLodRowUsable(idx) != 0) {
            if (sNpcRowUsableBitmap[idx >> 5] & (1 << (idx & 31))) {
                sNpcRowUsableBitmap[idx >> 5] &= ~(1 << (idx & 31));
                CTaskLOD::showLOD(v);
                getScnHandle()->enableVolume(v);
            }
        } else {
            if (!(sNpcRowUsableBitmap[idx >> 5] & (1 << (idx & 31)))) {
                sNpcRowUsableBitmap[idx >> 5] |= 1 << (idx & 31);
                CTaskLOD::hideLOD(v);
                getScnHandle()->disableVolume(v);
            }
        }
    }
}

u32 sNpcRowUsableBitmap[4];
