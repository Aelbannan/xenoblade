#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include <string.h>
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"


#include "kyoshin/cf/CVisionSub.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/CFlagBuffer.hpp"


// CFlagBuffer::build is owned by kyoshin/CUIWindowManager.hpp.

// Rounds to a whole number.
static inline f32 roundf_to_f32(f32 v) {
    double round;
    if (v > 0.0f)
        round = 0.5;
    else
        round = -0.5;
    return (f32)((s32)((double)v + round));
}

// Seconds until the vision comes true, rounded.
f32 cf::CVisionSub::getTimeLeft() {
    if (mArts == nullptr)
        return 0.0f;

    cf::CfObjectActor* actor = getObjectActor(findObjectById((int)mActorId));
    if (actor->isStatusActive(cf::BATTLE_STATUS_DOWN) != 0) {
        cf::CBattleStateEntry* entry = actor->findStatusEntry(cf::BATTLE_STATUS_DOWN);
        double round;
        f32 a = entry->mTimeLeft;
        f32 b = mArts->mCastLeft;
        f32 sum = a + b;
        if (sum > 0.0f)
            round = 0.5;
        else
            round = -0.5;
        return (f32)((s32)((double)sum + round));
    }
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT))
        return roundf_to_f32(mTimeMax);
    return roundf_to_f32(mArts->mCastLeft);
}

// Share of the time that is left; 1 during a vision.
f32 cf::CVisionSub::getRatio() {
    if (mFlags & VISION_CARRIED_OUT)
        return 0.0f;
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT))
        return 1.0f;
    if (mArts == nullptr)
        return 0.0f;
    return mArts->mCastLeft / mTimeMax;
}

/// (Re)initialises the record: clears all slots, resets the first five
/// mMoves and zeroes the status flags. When VISION_FATAL is set,
/// first tears down the window with id 0x375.
void cf::CVisionSub::reset() {
    if (mFlags & VISION_FATAL) {
        if (CFlagBuffer::queryPageFlag(0x375) == 0) {
            setGameFlag(0x30e3, 0);
            CFlagBuffer::build(0x375)->forget();
        }
    }
    mTargetId = 0;
    mActorId = 0;
    field_08 = 0;
    mArts = nullptr;
    mTimeMax = 0.0f;
    memset(mStatusIds, 0, 8);
    mMove.init();
    for (int i = 0; i < 5; i++) {
        mMoves[i].init();
    }
    mFlags = 0;
}

/// Applies status-flag priority to a combined size value, rounding to int.
/// VISION_FATAL -> 99999; otherwise the move block's rounded damage.
int cf::CVisionSub::getVisionDamage() {
    if (mFlags & VISION_FATAL)
        return 99999;
    return mMove.getRoundedDamage();
}

/// Returns whether neither the actor's self object id nor its own id word
/// matches the engaged target id (field_04).
int cf::CVisionSub::isDistinctFrom(cf::CfObjectActor* actor) {
    void* target = (void*)mTargetId;
    int result = 0;
    // Compared as pointers, a comparison as u32 changes the code.
    if ((void*)actor->getTargetId() != target && (void*)actor->mObjectId != target)
        result = 1;
    return result;
}

/// Decodes low 5 bits of mFlags: returns 5/4/3/2 for the top-priority bit
/// that is set, else the value of bit 4.
int cf::CVisionSub::decodeFlagPriority() {
    u32 flags = mFlags;
    if (flags & VISION_ATTACKER_DEAD)
        return 5;
    if (flags & VISION_ATTACKER_STOPPED)
        return 4;
    if (flags & VISION_NEW_TARGET)
        return 3;
    if (flags & VISION_NEW_DAMAGE)
        return 2;
    return (flags & VISION_WENT_DOWN) != 0 ? 1 : 0;
}

cf::CAttackParam* cf::CVisionSub::getArts() {
    return mArts;
}

cf::CAttackParam* cf::CVisionSub::getOptArts() {
    return mArts ? mArts : nullptr;
}
