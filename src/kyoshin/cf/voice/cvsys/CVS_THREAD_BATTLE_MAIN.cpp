// Voice thread for the lines during a battle, and the voices of the enemies.
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "kyoshin/cf/voice/cvsys/BmVoiceTable.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_MAIN.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

// The enemy uses an art.
cf::CVS_THREAD* playEnemyArtsVoice(cf::CfObjectActor* owner) {
    if (!(owner->mKindFlags & cf::CfObject::KIND_ENE))
        return nullptr;
    cf::CfObjectMove* voicePtr = owner;
    int voiceId = findEnemyArtsVoice(owner);
    RequestVoicePlayback(voicePtr, voiceId, 0xA0);
    return nullptr;
}

// `attacker` hit the enemy; `heavy`: by a critical hit, or it was knocked or blown away.
cf::CVS_THREAD* playEnemyHitVoice(cf::CfObjectActor* owner, cf::CfObjectActor* attacker, int heavy) {
    if (!(owner->mKindFlags & cf::CfObject::KIND_ENE))
        return nullptr;
    cf::CfObjectMove* voicePtr = owner;
    int voiceId = findEnemyHitVoice(owner, attacker, heavy);
    RequestVoicePlayback(voicePtr, voiceId, 0x12C);
    return nullptr;
}

cf::CVS_THREAD* playEnemyDeathVoice(cf::CfObjectActor* owner) {
    if (!(owner->mKindFlags & cf::CfObject::KIND_ENE))
        return nullptr;
    cf::CfObjectMove* voicePtr = owner;
    int voiceId = findEnemyDeathVoice(owner);
    RequestVoicePlayback(voicePtr, voiceId, 0xA);
    return nullptr;
}

// The HP of the enemy changed by `change`; a gain is silent.
cf::CVS_THREAD* playEnemyHpVoice(cf::CfObjectActor* owner, int change) {
    if (change >= 0)
        return nullptr;
    if (!(owner->mKindFlags & cf::CfObject::KIND_ENE))
        return nullptr;
    cf::CfObjectMove* voicePtr = owner;
    int voiceId = findEnemyHpVoice(owner, change);
    RequestVoicePlayback(voicePtr, voiceId, 0xB4);
    return nullptr;
}

cf::CVS_THREAD* playEnemyVisionBreakVoice(cf::CfObjectActor* owner) {
    if (!(owner->mKindFlags & cf::CfObject::KIND_ENE))
        return nullptr;
    cf::CfObjectMove* voicePtr = owner;
    int voiceId = findEnemyVisionBreakVoice(owner);
    RequestVoicePlayback(voicePtr, voiceId, 0x32);
    return nullptr;
}

namespace cf {

// Only while the player fights.
CVS_THREAD_BATTLE_MAIN* CVS_THREAD_BATTLE_MAIN::create(int isWinning) {
    cf::CfObjectMove* voice = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* handle = static_cast<cf::CfObjectActor*>(voice);
    if (handle == nullptr)
        return nullptr;

    if (!handle->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE))
        return nullptr;

    if (handle->isDead())
        return nullptr;

    if (CCharVoiceMan::claimChannel(0x10e, 1) == 0)
        return nullptr;
    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_BATTLE_MAIN));
    if (mem == nullptr)
        return nullptr;

    CVS_THREAD_BATTLE_MAIN* thread = new (mem) CVS_THREAD_BATTLE_MAIN(isWinning);
    thread->mState = static_cast<State>(
        &CVS_THREAD_BATTLE_MAIN::speak);
    return thread;
}

// The player speaks first.
void CVS_THREAD_BATTLE_MAIN::speak() {
    mState = static_cast<State>(
        &CVS_THREAD_BATTLE_MAIN::answer);

    cf::CfObjectMove* voice = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* handle = static_cast<cf::CfObjectActor*>(voice);
    if (handle != nullptr && !handle->isDead()) {
        if (mIsWinning != 0) {
            if (tryRequestVoice(handle, ml::math::mtRand(2) + 0x51B) == 0)
                EndThread();
        } else {
            if (tryRequestVoice(handle, ml::math::mtRand(2) + 0x519) == 0)
                EndThread();
        }
    }
}

// Then another member answers.
void CVS_THREAD_BATTLE_MAIN::answer() {
    if (isThreadVoiceActive())
        return;

    mState = static_cast<State>(
        &CVS_THREAD_BATTLE_MAIN::waitEnd);

    cf::CfObjectMove* voice = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* handle = static_cast<cf::CfObjectActor*>(voice);
    cf::CfObjectActor* answerer = pickLivingMember(handle);
    if (handle != nullptr && answerer != nullptr && !answerer->isDead()) {
        if (mIsWinning != 0) {
            if (tryRequestVoice(answerer, ml::math::mtRand(2) + 0x523) == 0)
                EndThread();
        } else {
            if (tryRequestVoice(answerer, ml::math::mtRand(2) + 0x521) == 0)
                EndThread();
        }
    }
}

// Ends the thread when the last line is over.
void CVS_THREAD_BATTLE_MAIN::waitEnd() {
    if (isThreadVoiceActive())
        return;
    EndThread();
}

int CVS_THREAD_BATTLE_MAIN::GetPriority() { return 270; }

} // namespace cf

// A line of a party member who is alive. Always returns nullptr.
cf::CVS_THREAD* playMemberVoice(cf::CfObjectActor* owner, int voiceId, int priority) {
    if (!(owner->mKindFlags & cf::CfObject::KIND_PC))
        return nullptr;
    if (owner->isDead())
        return nullptr;
    if (cf::CCharVoiceMan::claimChannel(priority, 1) == 0)
        return nullptr;
    RequestVoicePlayback(owner, voiceId, priority);
    return nullptr;
}
