// The line of a party member at the start of the battle against certain enemies. The table stands behind the vtable of
// CVS_THREAD_ORDER, which comes last in a file, so this is another one. Named after its JP address.

#include "kyoshin/OrderConfigVoice.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"

// Ends with a zero. name-guess
EncounterVoice sEncounterVoices[8] = {
    { 0x1E, 1, 0xFA1 },
    { 0x1F, 1, 0xFA1 },
    { 0x3D, 2, 0xFA1 },
    { 0x86, 1, 0xFA4 },
    { 0x1A1, 2, 0xFA3 },
    { 0x27E, 1, 0xFA6 },
    { 0x652, 1, 0xFA7 },
    { 0, 0, 0 },
};

static inline EncounterVoice* findEncounterVoice(cf::CfObjectActor* obj) {
    for (EncounterVoice* e = sEncounterVoices; e->enemyId != 0; e++) {
        if (e->enemyId == obj->mDataIndex) {
            return e;
        }
    }
    return nullptr;
}

static EncounterVoice* findVoiceForTarget() {
    cf::CfObjectActor* player = getObjectActor(cf::CfGameManager::getPlayer(0));
    if (player == nullptr) {
        return nullptr;
    }
    int targetId = player->getTargetId();
    cf::CfObjectActor* target = getObjectActor(findObjectById(targetId));
    if (target == nullptr) {
        return nullptr;
    }
    return findEncounterVoice(target);
}

static EncounterVoice* findVoiceForAnyEnemy() {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if ((s32)bm->mEnemyActors.size() <= 0) {
        return nullptr;
    }
    reslist<cf::CfObject*>* list = getEneObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectActor* enemy = static_cast<cf::CfObjectActor*>(*it);
        if (enemy->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
            EncounterVoice* e = findEncounterVoice(enemy);
            if (e != nullptr) {
                return e;
            }
        }
    }
    return nullptr;
}

static EncounterVoice* findVoice() {
    EncounterVoice* voice = findVoiceForTarget();
    if (voice != nullptr) {
        return voice;
    }
    voice = findVoiceForAnyEnemy();
    if (voice != nullptr) {
        return voice;
    }
    return nullptr;
}

static s16 selectVoice(cf::CfObjectActor*& speaker) {
    EncounterVoice* voice = findVoice();
    if (voice == nullptr) {
        return -1;
    }
    cf::CfObjectActor* actor = findLivingMember(voice->memberId);
    if (actor == nullptr) {
        return -1;
    }
    speaker = actor;
    return voice->voiceId;
}

cf::CVS_THREAD* playEncounterVoice() {
    cf::CfObjectActor* speaker;
    s16 voiceId = selectVoice(speaker);
    if (voiceId <= 0) {
        return nullptr;
    }
    if (cf::CCharVoiceMan::claimChannel(0x14, 1) == 0) {
        return nullptr;
    }
    if (cf::CCharVoiceMan::allocVoiceArena(0x20) == nullptr) {
        return nullptr;
    }
    RequestVoicePlayback(speaker, voiceId, 0x14);
    return nullptr;
}
