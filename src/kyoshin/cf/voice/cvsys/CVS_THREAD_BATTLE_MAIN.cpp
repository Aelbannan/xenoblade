// Voice thread state machines for the battle-main voice system.
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActParamAnimForeign.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_MAIN.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

// The voice of a move, by its weapon.
cf::CVS_THREAD* playBattleVoiceA0(cf::CfObjectActor* owner) {
    if (!(owner->mKindFlags & cf::CfObject::KIND_ENE))
        return NULL;
    cf::CfObjectMove* voicePtr = owner;
    int voiceId = findEquipBattleVoice(owner);
    RequestVoicePlayback(voicePtr, voiceId, 0xA0);
    return NULL;
}

// The voice of an attack on `handle`.
cf::CVS_THREAD* playBattleVoice12C(cf::CfObjectActor* owner, cf::CfObjectActor* handle, int id) {
    if (!(owner->mKindFlags & cf::CfObject::KIND_ENE))
        return NULL;
    cf::CfObjectMove* voicePtr = owner;
    int voiceId = findGatedBattleVoice(owner, handle, id);
    RequestVoicePlayback(voicePtr, voiceId, 0x12C);
    return NULL;
}


cf::CVS_THREAD* playBattleVoice0A(cf::CfObjectActor* owner) {
    if (!(owner->mKindFlags & cf::CfObject::KIND_ENE))
        return NULL;
    cf::CfObjectMove* voicePtr = owner;
    int voiceId = findBattleVoiceB(owner);
    RequestVoicePlayback(voicePtr, voiceId, 0xA);
    return NULL;
}

// The voice for a loss of `param` HP; gains are silent.
cf::CVS_THREAD* playBattleVoiceB4(cf::CfObjectActor* owner, int param) {
    if (param >= 0)
        return NULL;
    if (!(owner->mKindFlags & cf::CfObject::KIND_ENE))
        return NULL;
    cf::CfObjectMove* voicePtr = owner;
    int voiceId = findRatioBattleVoice(owner, param);
    RequestVoicePlayback(voicePtr, voiceId, 0xB4);
    return NULL;
}

cf::CVS_THREAD* playBattleVoice32(cf::CfObjectActor* owner) {
    if (!(owner->mKindFlags & cf::CfObject::KIND_ENE))
        return NULL;
    cf::CfObjectMove* voicePtr = owner;
    int voiceId = findBattleVoiceC(owner);
    RequestVoicePlayback(voicePtr, voiceId, 0x32);
    return NULL;
}

namespace cf {

// Starts the thread if the player can act and no more important voice is playing.
CVS_THREAD_BATTLE_MAIN* CVS_THREAD_BATTLE_MAIN::create(int arg) {
    cf::CfObjectMove* voice = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* handle = static_cast<cf::CfObjectActor*>(voice);
    if (handle == NULL)
        return NULL;

    if (handle->hasActorStatus(0x803) == 0)
        return NULL;

    if (handle->isDead() != 0)
        return NULL;

    if (CCharVoiceMan::dispatchById(0x10e, 1) == NULL)
        return NULL;
    void* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_BATTLE_MAIN));
    if (mem == NULL)
        return NULL;

    CVS_THREAD_BATTLE_MAIN* self = new (mem) CVS_THREAD_BATTLE_MAIN(arg);
    self->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_BATTLE_MAIN::refreshBase);
    return self;
}

// The player speaks first.
void CVS_THREAD_BATTLE_MAIN::refreshBase() {
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_BATTLE_MAIN::refreshRemap);

    cf::CfObjectMove* voice = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* handle = static_cast<cf::CfObjectActor*>(voice);
    if (handle != NULL && handle->isDead() == 0) {
        if (field_0x20 != 0) {
            cf::CfObjectMove* v = handle;
            if (tryRequestVoice(v, ml::math::mtRand(2) + 0x51B) == 0)
                PlayThreadVoice();
        } else {
            cf::CfObjectMove* v = handle;
            if (tryRequestVoice(v, ml::math::mtRand(2) + 0x519) == 0)
                PlayThreadVoice();
        }
    }
}

// Then another member answers.
void CVS_THREAD_BATTLE_MAIN::refreshRemap() {
    if (isThreadVoiceActive() != 0)
        return;

    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_BATTLE_MAIN::dispatchUpdate);

    cf::CfObjectMove* voice = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* handle = static_cast<cf::CfObjectActor*>(voice);
    cf::CfObjectActor* mapped = pickIdleVoice(handle);
    if (handle != NULL && mapped != NULL && mapped->isDead() == 0) {
        if (field_0x20 != 0) {
            cf::CfObjectMove* v = mapped;
            if (tryRequestVoice(v, ml::math::mtRand(2) + 0x523) == 0)
                PlayThreadVoice();
        } else {
            cf::CfObjectMove* v = mapped;
            if (tryRequestVoice(v, ml::math::mtRand(2) + 0x521) == 0)
                PlayThreadVoice();
        }
    }
}

// Waits for the answer to end.
void CVS_THREAD_BATTLE_MAIN::dispatchUpdate() {
    if (isThreadVoiceActive() != 0)
        return;
    PlayThreadVoice();
}

int CVS_THREAD_BATTLE_MAIN::GetPriority() { return 270; }

} // namespace cf

// Plays a voice of an actor who is alive. Always returns null.
cf::CVS_THREAD* playGatedBattleVoice(cf::CfObjectActor* owner, int param, int size) {
    if (!(owner->mKindFlags & cf::CfObject::KIND_PC))
        return NULL;
    if (owner->isDead() != 0)
        return NULL;
    if (cf::CCharVoiceMan::dispatchById(size, 1) == NULL)
        return NULL;
    cf::CfObjectMove* voicePtr = owner;
    RequestVoicePlayback(voicePtr, param, size);
    return NULL;
}
