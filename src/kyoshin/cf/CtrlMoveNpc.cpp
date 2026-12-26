#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGeometry.hpp"
#include "monolib/lod/CTaskLOD.hpp"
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

bool isLodRowVisible(u32 idx, const char* questCol, const char* questMinCol, const char* questMaxCol,
                  const char* storyMinCol1, const char* storyMaxCol1, const char* storyMinCol2, const char* storyMaxCol2);

namespace cf {

CtrlMoveNpc::CtrlMoveNpc(CtrlNpc* owner) : CtrlMoveBase(owner) {
    this->mStateFunc = nullptr;
}

}

// Starts to walk to `vec` within `time` seconds, with 0.1 to 1 of the run speed.
namespace cf {

void CtrlMoveNpc::beginMove(const ml::CVec3* vec, f32 time, f32 headAngleDeg) {
    mField64 = 4;
    mTargetPos = *vec;
    mMoveTime = time;
    mHeadAngleDeg = headAngleDeg;

    mRunSpeed = *mCtrl->mMoveObj->getRunSpeed();
    mStartFrame = gCfTSceneFrames;
    mApproachSpeed = 0.1f;
    mCtrl->mMoveRate = 0.0f;

    ml::CVec3* pos = mCtrl->mMoveObj->getPosVector();
    ml::CVec3 diff = *vec - *pos;
    float len2 = diff.x * diff.x + diff.z * diff.z;

    float dist = nw4r::math::FSqrt(len2);

    float speed = 0.2f + 3.6f * dist / time; // km/h
    if (speed > ml::epsilon) {
        float rate = speed / mRunSpeed;
        mApproachSpeed = rate;
        mApproachSpeed = (rate < 0.1f) ? 0.1f : (rate > 1.0f) ? 1.0f : rate;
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
    return mStateFunc != nullptr ? 1 : 0;
}

}


// State function: one step toward the target.
namespace cf {
void CtrlMoveNpc::tick() {
    const ml::CVec3* pos =
        mCtrl->mMoveObj->getPosVector();

    ml::CVec3 moveDir;
    ml::CVec3 v = mTargetPos - *pos;

    const f32 len2 = v.x * v.x + v.z * v.z;

    if (len2 > 0.2f * 0.2f) {
        f32 speed = mApproachSpeed;
        if (len2 < 4.0f) {
            // Slow down on the last two units.
            f32 len = nw4r::math::FSqrt(len2);
            speed = (mApproachSpeed - 0.1f) * ((len - 0.2f) / 2.0f) + 0.1f;
        }

        moveDir.set(0.0f, 0.0f, 0.0f);
        updateMove(&moveDir, &mTargetPos, 1, 0);
        setFacing(&moveDir, speed);
        if (!isCircleOverlapXZ(pos, &mTargetPos, speed, 0.2f)) {
            return;
        }
    }

    // Arrived.
    mCtrl->mMoveRate = 0.0f;
    if (mHeadAngleDeg < 360.0f) {
        mCtrl->commitHeadAngle(
                      mHeadAngleDeg * ml::deg2rad);
        mStateFunc = nullptr;
        releaseWalkNode();
    } else {
        mStateFunc = nullptr;
        releaseWalkNode();
    }
}
}


void clearHiddenLodRows() {
    memset(sHiddenLodRows, 0, 0x10);
}



// Whether a part of the map is to be seen now. The columns name a quest with the first and last step and two ranges of
// the story progress for which it is hidden; when a row has both, both have to hold. Rows marked "erase" are also hidden
// during realtime events.
bool isLodRowVisible(u32 idx, const char* questCol, const char* questMinCol, const char* questMaxCol,
                  const char* storyMinCol1, const char* storyMaxCol1, const char* storyMinCol2, const char* storyMaxCol2) {
    BdatHeader* bdat = ::cf::CfBdat::spCurMapLodListFileData;
    BdatValue erase = getBdatStringColumnValue(bdat, "erase", idx);
    int erased = erase.b;
    if ((gmGameFlags & GAME_MASK_REALTIME_EVENT) && erased != 0) {
        return false;
    }

    u16 story = (u16)cf::CfGameManager::getStoryProgress();
    BdatValue storyMin1 = getBdatStringColumnValue(bdat, storyMinCol1, idx);
    BdatValue storyMax1 = getBdatStringColumnValue(bdat, storyMaxCol1, idx);
    BdatValue storyMin2 = getBdatStringColumnValue(bdat, storyMinCol2, idx);
    BdatValue storyMax2 = getBdatStringColumnValue(bdat, storyMaxCol2, idx);
    bool storyResult = true;
    if (storyMax1.h != 0 && (u32)storyMin1.h <= (u32)story &&
        (u32)story <= (u32)storyMax1.h) storyResult = false;
    if (storyMax2.h != 0 && (u32)storyMin2.h <= (u32)story &&
        (u32)story <= (u32)storyMax2.h) storyResult = false;

    BdatValue quest = getBdatStringColumnValue(bdat, questCol, idx);
    bool questResult = true;
    if (quest.h != 0) {
        u16 progress = (u16)cf::CfGameManager::getQuestProgress((u32)quest.h);
        BdatValue questMin = getBdatStringColumnValue(bdat, questMinCol, idx);
        BdatValue questMax = getBdatStringColumnValue(bdat, questMaxCol, idx);
        int questMaxValue = questMax.b;
        if ((u32)questMin.b <= (u32)progress && (u32)progress <= (u32)questMaxValue)
            questResult = false;

        if (storyMax1.h != 0 || storyMax2.h != 0) {
            bool ret = false;
            if (storyResult != 0 || questResult != 0) {
                ret = true;
            }
            return ret;
        }
        return questResult;
    }
    return storyResult;
}

// name-guess: checks a row of the map LOD list against its quest and story flag columns. Inlined into
// updateMapLodRows, the copy here is stripped. Evidence: its seven column names stand in the string pool between
// "erase" of isLodRowVisible and "model" of updateMapLodRows.
bool isMapLodRowVisible(u32 idx) {
    return isLodRowVisible(idx, "questID", "qst_sflg", "qst_eflg",
                          "sflg1", "eflg1", "sflg2", "eflg2");
}

// Shows or hides the parts of the map whose conditions have changed.
void updateMapLodRows() {
    CBdat::getInstance();
    BdatHeader* bdat = ::cf::CfBdat::spCurMapLodListFileData;
    cf::CfGameManager::getMap();

    s32 base = (s32)CBdat::getRowBase(bdat);
    s32 count = (s32)CBdat::getMaxRow(bdat);
    s32 end = base + count;

    for (s32 idx = base; idx < end; idx++) {
        BdatValue vfull = getBdatStringColumnValue(bdat, "model", idx);
        int v = vfull.b;
        if (isMapLodRowVisible(idx)) {
            if (sHiddenLodRows[idx >> 5] & (1 << (idx & 31))) {
                sHiddenLodRows[idx >> 5] &= ~(1 << (idx & 31));
                CTaskLOD::showLOD(v);
                getScnHandle()->enableVolume(v);
            }
        } else {
            if (!(sHiddenLodRows[idx >> 5] & (1 << (idx & 31)))) {
                sHiddenLodRows[idx >> 5] |= 1 << (idx & 31);
                CTaskLOD::hideLOD(v);
                getScnHandle()->disableVolume(v);
            }
        }
    }
}

u32 sHiddenLodRows[4];
