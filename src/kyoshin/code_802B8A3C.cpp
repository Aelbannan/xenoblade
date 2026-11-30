// code_802B8A3C: cf::CVS_THREAD_ORDER (order/command voice thread) and the
// order config-voice request. The vtable, RTTI and state PMF constants are
// emitted by the compiler.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_ORDER.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/code_802B8A3C.hpp"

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

    if (((BattleMgrView*)cf::CBattleManager::getInstance())->field_0x20C8 != 0) {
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
    if (((BattleMgrView*)cf::CBattleManager::getInstance())->field_0x20C8 != 0) {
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
int requestOrderConfigVoice() {
    OrderConfigEntry* cfg;

    // First resolution path: player's embedded voice selector. The virtual
    // probe runs on the biased voice pointer (handle + 0x3E9C), which retail
    // fuses into an lwzu.
    CVoiceHandle* handle = (CVoiceHandle*)MapFx_ResolveOwner((void*)cf::CfGameManager::getPlayer(0));
    if (handle == NULL) {
        cfg = NULL;
    } else {
        int sel = ((CVoiceSelView*)&handle->voice)->mAt4C();
        GimmickHandleData* src = (GimmickHandleData*)MapFx_ResolveOwner(findObjectById(sel));
        if (src == NULL) {
            cfg = NULL;
        } else {
            OrderConfigEntry* e = lbl_eu_8053B840;
            while (e->key != 0) {
                if (e->key == src->field_3F28) {
                    break;
                }
                e++;
            }
            if (e->key == 0) {
                e = NULL;
            }
            cfg = e;
        }
    }

    // Second resolution path: count live battle objects, then scan the
    // gimmick list for one whose probed name matches key 0x803.
    if (cfg == NULL) {
        BattleMgrView* bm = (BattleMgrView*)cf::CBattleManager::getInstance();
        int count = 0;
        u8* p = *(u8**)bm->listHead;
        u8* list = bm->listHead;
        for (; p != list; p = *(u8**)p) {
            count++;
        }

        if (count <= 0) {
            cfg = NULL;
        } else {
            OrderGimmickList* glist = getReslistB48();
            OrderGimmickNode* cur;
            for (cur = glist->head->next; cur != glist->head; cur = cur->next) {
                // De-bias the gimmick object pointer back to its handle.
                GimmickHandleData* gh = (GimmickHandleData*)cur->object;
                if (gh != NULL) {
                    gh = (GimmickHandleData*)((char*)gh - 0x3E9C);
                }

                GimmickNameValue* nameObj = ((CGimmickNameView*)gh->field_4)->mAt30();
                u32 val = nameObj->name;
                if (testActorStatus(gh, &val, 0x803) != 0) {
                    OrderConfigEntry* e = lbl_eu_8053B840;
                    while (e->key != 0) {
                        if (e->key == gh->field_3F28) {
                            break;
                        }
                        e++;
                    }
                    if (e->key == 0) {
                        e = NULL;
                    }
                    if (e != NULL) {
                        cfg = e;
                        break;
                    }
                }
            }
            cfg = NULL;
        }
    }

    // Retail carries a redundant self-reassignment here (the inlined search
    // helper's merge point); reproduced as a ternary.
    cfg = (cfg != NULL) ? cfg : NULL;

    // Play the configured voice, if any.
    s16 voiceId;
    CVoiceHandle* playHandle;
    if (cfg != NULL) {
        playHandle = (CVoiceHandle*)HpVoice_FindBySubState(cfg->field_4);
        if (playHandle == NULL) {
            voiceId = -1;
        } else {
            voiceId = cfg->field_6;
        }
    } else {
        voiceId = -1;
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

    // Bias the handle to its embedded voice object (+0x3E9C) in place,
    // matching retail's single r26 web.
    if (playHandle != NULL) {
        playHandle = (CVoiceHandle*)&playHandle->voice;
    }
    RequestVoicePlayback((cf::CCharVoice*)playHandle, voiceId, 0x14);
    return 0;
}