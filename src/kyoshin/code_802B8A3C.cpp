// code_802B8A3C: cf::CVS_THREAD_ORDER (order/command voice thread) and the
// order config-voice request. The vtable, RTTI and state PMF constants are
// emitted by the compiler.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_ORDER.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/code_802B8A3C.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

namespace cf {

// us-802bb4ac (__ct__CVS_THREAD_ORDER)
// Factory for CVS_THREAD_ORDER: reserves the priority slot (0x78, mode 0),
// placement-constructs the 0x24-byte thread in the voice arena with its
// voice-table slot, then installs the first state handler.
CVS_THREAD_ORDER* CVS_THREAD_ORDER::create(int slot) {
    if (CCharVoiceMan_DispatchById(0x78, 0) == NULL) {
        return NULL;
    }
    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_ORDER));
    if (mem == NULL) {
        return NULL;
    }

    CVS_THREAD_ORDER* self = new (mem) CVS_THREAD_ORDER(slot);
    self->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_ORDER::startOrderThreadPlayback);
    return self;
}

} // namespace cf

// name-guess: values read from retail 0x8053B7F4 (0x9C5, 0x9C6, -1).
s32 OrderThreadVoiceIds[3] = { 0x9C5, 0x9C6, -1 };

namespace cf {

// us-802bb57c (startOrderThreadPlayback)
// (Re)initialise the thread and start playback. If a battle is active, or
// the player's voice is idle and the per-slot voice id allows it, plays the
// configured voice for this thread's slot.
void CVS_THREAD_ORDER::startOrderThreadPlayback() {
    CVS_THREAD_ORDER* self = this;
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_ORDER::dispatchOrderThreadPlayback);

    if (static_cast<s16>(cf::CBattleManager::getInstance()->unk20C8.unk0) != 0) {
        // Battle is active: jump straight to playback.
        self->PlayThreadVoice();
        return;
    }

    CVoiceHandle* handle = (CVoiceHandle*)MapFx_ResolveOwner(cf::CfGameManager::getPlayer(0));
    if (handle == NULL) {
        return;
    }
    // Genuine virtual call via the view class so MWCC emits the retail
    // r12-chain for the vtable-0x2bc probe.
    if (((CVoiceDevView*)handle)->mAt2BC() != 0) {
        return;
    }

    // Look up the voice id for this thread's slot; play only if positive.
    s32 tableVal = OrderThreadVoiceIds[self->mSlot];
    if (tableVal <= 0) {
        return;
    }

    cf::CCharVoice* biased = (cf::CCharVoice*)handle;
    if (handle != NULL) {
        biased = &handle->voice;
    }
    if (TryRequestVoice(self, biased, tableVal) == 0) {
        self->PlayThreadVoice();
    }
}

// us-802bb670 (dispatchOrderThreadPlayback)
// Playback dispatcher. If the voice is already active or a battle is in
// progress, completes early; otherwise copies the init triple, enumerates the
// player's battle-voice list and plays a random voice (mtRand(2)+0x9C9) for
// each idle entry.
void CVS_THREAD_ORDER::dispatchOrderThreadPlayback() {
    CVS_THREAD_ORDER* self = this;
    CVoiceHandle* handle;
    CVoiceHandle* arr[3];
    CVoiceHandle** bb;
    int zz;
    int count;
    int rnd;

    if (IsThreadVoiceActive(self) != 0) {
        return;
    }
    if (static_cast<s16>(cf::CBattleManager::getInstance()->unk20C8.unk0) != 0) {
        self->PlayThreadVoice();
        return;
    }

    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_ORDER::completeOrderThreadVoice);

    handle = (CVoiceHandle*)MapFx_ResolveOwner(cf::CfGameManager::getPlayer(0));
    count = HpVoice_CollectIdle((CVoiceHandle**)arr, 3, handle);

    // Counter/walker loop matching retail's register layout: reusing
    // `handle` as the entry variable (instead of a separate loop local)
    // is what puts its web in r30 like retail.
    bb = arr;
    zz = 0;
    while (zz < count) {
        handle = *bb;
        CCharVoice* biased = (handle != NULL) ? &handle->voice : (CCharVoice*)handle;
        // Rand result held in its own temp; the bias is added at the call
        // site (retail keeps mr/addi separate around the argument setup).
        rnd = ml::math::mtRand(2);
        if (TryRequestVoice(self, biased, rnd + 0x9C9) == 0) {
            self->PlayThreadVoice();
        }
        bb++;
        zz++;
    }
}

// us-802bb76c (completeOrderThreadVoice)
// Completion callback: if no active voice is playing, finish the thread.
void CVS_THREAD_ORDER::completeOrderThreadVoice() {
    if (IsThreadVoiceActive(this) == 0) {
        PlayThreadVoice();
    }
}

// us-802bb7b4 (getOrderThreadBufferSize)
int CVS_THREAD_ORDER::GetPriority() {
    return 0x78;
}

} // namespace cf

// Config table for requestOrderConfigVoice: {key (sub-state id), voice
// selector index, voice id}, zero-terminated (retail 0x8053B840).
OrderConfigEntry lbl_eu_8053B840[8] = {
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
    for (OrderConfigEntry* e = lbl_eu_8053B840; e->key != 0; e++) {
        if (e->key == obj->unk8C_3) {
            return e;
        }
    }
    return NULL;
}

int requestOrderConfigVoice() {
    OrderConfigEntry* cfg;
    cf::CfObjectActor* handle = MapFx_ResolveOwner((void*)cf::CfGameManager::getPlayer(0));
    if (handle == NULL) {
        cfg = NULL;
    } else {
        int sel = handle->CObjectParam_getSelfObjectId();
        cf::CfObjectActor* src = MapFx_ResolveOwner(findObjectById(sel));
        if (src == NULL) {
            cfg = NULL;
        } else {
            cfg = findOrderConfig(src);
        }
    }
    if (cfg == NULL) {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        int count = 0;
        _reslist_node<cf::CfObjectActor*>* p = bm->mActorList3.mStartNodePtr->mNext;
        _reslist_node<cf::CfObjectActor*>* list = bm->mActorList3.mStartNodePtr;
        for (; p != list; p = p->mNext) {
            count++;
        }
        if (count <= 0) {
            cfg = NULL;
        } else {
            cfg = NULL;
            reslist<cf::CfObject*>* glist = getReslistB48();
            for (reslist<cf::CfObject*>::iterator it = glist->begin(); it != glist->end(); ++it) {
                cf::CfObjectActor* gh = static_cast<cf::CfObjectActor*>(*it);
                u32 val = *(u32*)static_cast<cf::CObjectState*>(gh->cf::CActorState::unk4)->getStateData();
                if (testActorStatus(gh, &val, 0x803) != 0) {
                    OrderConfigEntry* e = findOrderConfig(gh);
                    if (e != NULL) {
                        cfg = e;
                        break;
                    }
                }
            }
        }
    }
    s16 voiceId;
    CVoiceHandle* playHandle;
    if (cfg == NULL) {
        voiceId = -1;
    } else {
        CVoiceHandle* h = (CVoiceHandle*)HpVoice_FindBySubState(cfg->field_4);
        if (h == NULL) {
            voiceId = -1;
        } else {
            playHandle = h;
            voiceId = cfg->field_6;
        }
    }
    if (voiceId <= 0) {
        return 0;
    }
    if (CCharVoiceMan_DispatchById(0x14, 1) == NULL) {
        return 0;
    }
    if (CCharVoiceMan_AllocVoiceArena(0x20) == NULL) {
        return 0;
    }
    if (playHandle != NULL) {
        playHandle = (CVoiceHandle*)&playHandle->voice;
    }
    RequestVoicePlayback((cf::CCharVoice*)playHandle, voiceId, 0x14);
    return 0;
}
