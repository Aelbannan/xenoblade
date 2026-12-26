// One voice request with a table of its own. The table stands behind the vtable of CVS_THREAD_ORDER, which comes
// last in a file, so this is another one. Named after its JP address.

#include "kyoshin/OrderConfigVoice.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"

// The table ends with a zero.
OrderConfigEntry sOrderConfigTable[8] = {
    { 0x1E, 1, 0xFA1 },
    { 0x1F, 1, 0xFA1 },
    { 0x3D, 2, 0xFA1 },
    { 0x86, 1, 0xFA4 },
    { 0x1A1, 2, 0xFA3 },
    { 0x27E, 1, 0xFA6 },
    { 0x652, 1, 0xFA7 },
    { 0, 0, 0 },
};

static inline OrderConfigEntry* findOrderConfig(cf::CfObjectActor* obj) {
    for (OrderConfigEntry* e = sOrderConfigTable; e->key != 0; e++) {
        if (e->key == obj->mDataIndex) {
            return e;
        }
    }
    return nullptr;
}

static OrderConfigEntry* resolveFromPlayer() {
    cf::CfObjectActor* player = getObjectActor(cf::CfGameManager::getPlayer(0));
    if (player == nullptr) {
        return nullptr;
    }
    int sel = player->getTargetId();
    cf::CfObjectActor* src = getObjectActor(findObjectById(sel));
    if (src == nullptr) {
        return nullptr;
    }
    return findOrderConfig(src);
}

static OrderConfigEntry* resolveFromGimmickList() {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if ((s32)bm->mEnemyActors.size() <= 0) {
        return nullptr;
    }
    reslist<cf::CfObject*>* glist = getEneObjList();
    for (reslist<cf::CfObject*>::iterator it = glist->begin(); it != glist->end(); ++it) {
        cf::CfObjectActor* gh = static_cast<cf::CfObjectActor*>(*it);
        if (gh->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
            OrderConfigEntry* e = findOrderConfig(gh);
            if (e != nullptr) {
                return e;
            }
        }
    }
    return nullptr;
}

static OrderConfigEntry* resolveOrderConfig() {
    OrderConfigEntry* cfg = resolveFromPlayer();
    if (cfg != nullptr) {
        return cfg;
    }
    cfg = resolveFromGimmickList();
    if (cfg != nullptr) {
        return cfg;
    }
    return nullptr;
}

static s16 resolveOrderVoice(cf::CfObjectActor*& playHandle) {
    OrderConfigEntry* cfg = resolveOrderConfig();
    if (cfg == nullptr) {
        return -1;
    }
    cf::CfObjectActor* h = findLivingMember(cfg->subStateIndex);
    if (h == nullptr) {
        return -1;
    }
    playHandle = h;
    return cfg->voiceId;
}

cf::CVS_THREAD* requestOrderConfigVoice() {
    cf::CfObjectActor* playHandle;
    s16 voiceId = resolveOrderVoice(playHandle);
    if (voiceId <= 0) {
        return nullptr;
    }
    if (cf::CCharVoiceMan::dispatchById(0x14, 1) == 0) {
        return nullptr;
    }
    if (cf::CCharVoiceMan::allocVoiceArena(0x20) == nullptr) {
        return nullptr;
    }
    RequestVoicePlayback(playHandle, voiceId, 0x14);
    return nullptr;
}
