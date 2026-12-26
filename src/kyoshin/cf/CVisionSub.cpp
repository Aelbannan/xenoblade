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
    if (actor->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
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

// Forgets the vision. The hits 5 to 9 are not cleared.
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

// Damage the vision shows.
int cf::CVisionSub::getVisionDamage() {
    if (mFlags & VISION_FATAL)
        return 99999;
    return mMove.getRoundedDamage();
}

// Whether the actor now aims at somebody else. Attacks on itself do not count.
bool cf::CVisionSub::hasOtherTarget(cf::CfObjectActor* actor) {
    void* target = (void*)mTargetId;
    bool result = false;
    // Compared as pointers, a comparison as u32 changes the code.
    if ((void*)actor->getTargetId() != target && (void*)actor->mObjectId != target)
        result = true;
    return result;
}

// The greatest change (CVision::VisionChange) that is being shown.
int cf::CVisionSub::getChange() {
    u32 flags = mFlags;
    if (flags & VISION_ATTACKER_DEAD)
        return cf::CVision::CHANGE_DEAD;
    if (flags & VISION_ATTACKER_STOPPED)
        return cf::CVision::CHANGE_STOPPED;
    if (flags & VISION_NEW_TARGET)
        return cf::CVision::CHANGE_TARGET;
    if (flags & VISION_NEW_DAMAGE)
        return cf::CVision::CHANGE_DAMAGE;
    return (flags & VISION_WENT_DOWN) != 0 ? cf::CVision::CHANGE_WENT_DOWN : cf::CVision::CHANGE_NONE;
}

cf::CAttackParam* cf::CVisionSub::getArts() {
    return mArts;
}

cf::CAttackParam* cf::CVisionSub::getOptArts() {
    return mArts ? mArts : nullptr;
}
