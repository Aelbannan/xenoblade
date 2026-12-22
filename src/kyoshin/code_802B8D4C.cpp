// The order config-voice request. sOrderConfigTable follows CVS_THREAD_ORDER's
// vtable in retail .data; MWCC emits a TU's vtables last, so this is not part
// of the CVS_THREAD_ORDER TU. Named after its JP address.

#include "kyoshin/code_802B8A3C.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/harness_catalog.hpp"

// Config table for requestOrderConfigVoice: {key (sub-state id), voice
// selector index, voice id}, zero-terminated (retail 0x8053B840).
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

// us-802bb7bc (requestOrderConfigVoice)
// Resolve a config entry from the player's voice selector; failing that, walk
// the gimmick list comparing each object's name against 0x803. Play the found
// entry's voice. Returns 0 unconditionally.
// Look up the order-config row keyed by the object's +0x3F28 id.
static inline OrderConfigEntry* findOrderConfig(cf::CfObjectActor* obj) {
    for (OrderConfigEntry* e = sOrderConfigTable; e->key != 0; e++) {
        if (e->key == obj->unk8C_3) {
            return e;
        }
    }
    return NULL;
}

static OrderConfigEntry* resolveFromPlayer() {
    cf::CfObjectActor* handle = MapFx_ResolveOwner((void*)cf::CfGameManager::getPlayer(0));
    if (handle == NULL) {
        return NULL;
    }
    int sel = handle->CObjectParam_getSelfObjectId();
    cf::CfObjectActor* src = MapFx_ResolveOwner(findObjectById(sel));
    if (src == NULL) {
        return NULL;
    }
    return findOrderConfig(src);
}

static OrderConfigEntry* resolveFromGimmickList() {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if ((s32)bm->mActorList3.size() <= 0) {
        return NULL;
    }
    reslist<cf::CfObject*>* glist = getReslistB48();
    for (reslist<cf::CfObject*>::iterator it = glist->begin(); it != glist->end(); ++it) {
        cf::CfObjectActor* gh = static_cast<cf::CfObjectActor*>(*it);
        u32 val = *gh->cf::CActorState::unk4->getStateData();
        if (testActorStatus(gh, &val, 0x803) != 0) {
            OrderConfigEntry* e = findOrderConfig(gh);
            if (e != NULL) {
                return e;
            }
        }
    }
    return NULL;
}

static OrderConfigEntry* resolveOrderConfig() {
    OrderConfigEntry* cfg = resolveFromPlayer();
    if (cfg != NULL) {
        return cfg;
    }
    cfg = resolveFromGimmickList();
    if (cfg != NULL) {
        return cfg;
    }
    return NULL;
}

static s16 resolveOrderVoice(cf::CfObjectActor*& playHandle) {
    OrderConfigEntry* cfg = resolveOrderConfig();
    if (cfg == NULL) {
        return -1;
    }
    cf::CfObjectActor* h = HpVoice_FindBySubState(cfg->subStateIndex);
    if (h == NULL) {
        return -1;
    }
    playHandle = h;
    return cfg->voiceId;
}

cf::CVS_THREAD* requestOrderConfigVoice() {
    cf::CfObjectActor* playHandle;
    s16 voiceId = resolveOrderVoice(playHandle);
    if (voiceId <= 0) {
        return 0;
    }
    if (CCharVoiceMan_DispatchById(0x14, 1) == NULL) {
        return 0;
    }
    if (CCharVoiceMan_AllocVoiceArena(0x20) == NULL) {
        return 0;
    }
    RequestVoicePlayback(playHandle, voiceId, 0x14);
    return 0;
}
