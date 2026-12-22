// code_802B8A3C: cf::CVS_THREAD_ORDER (order/command voice thread). The vtable, RTTI and state PMF constants are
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
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_ORDER::dispatchOrderThreadPlayback);

    if (cf::CBattleManager::getInstance()->unk20C8.field_0 != 0) {
        // Battle is active: jump straight to playback.
        this->PlayThreadVoice();
        return;
    }

    cf::CfObjectActor* handle = MapFx_ResolveOwner(cf::CfGameManager::getPlayer(0));
    if (handle == NULL) {
        return;
    }
    // Genuine virtual call via the view class so MWCC emits the retail
    // r12-chain for the vtable-0x2bc probe.
    if (((CVoiceDevView*)handle)->mAt2BC() != 0) {
        return;
    }

    // Look up the voice id for this thread's slot; play only if positive.
    s32 tableVal = OrderThreadVoiceIds[this->mSlot];
    if (tableVal <= 0) {
        return;
    }

    cf::CfObjectMove* biased = handle;
    if (TryRequestVoice(this, biased, tableVal) == 0) {
        this->PlayThreadVoice();
    }
}

// us-802bb670 (dispatchOrderThreadPlayback)
// Playback dispatcher. If the voice is already active or a battle is in
// progress, completes early; otherwise copies the init triple, enumerates the
// player's battle-voice list and plays a random voice (mtRand(2)+0x9C9) for
// each idle entry.
void CVS_THREAD_ORDER::dispatchOrderThreadPlayback() {
    cf::CfObjectActor* handle;
    cf::CfObjectActor* arr[3];
    cf::CfObjectActor** bb;
    int zz;
    int count;
    int rnd;

    if (IsThreadVoiceActive(this) != 0) {
        return;
    }
    if (cf::CBattleManager::getInstance()->unk20C8.field_0 != 0) {
        this->PlayThreadVoice();
        return;
    }

    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_ORDER::completeOrderThreadVoice);

    handle = MapFx_ResolveOwner(cf::CfGameManager::getPlayer(0));
    count = HpVoice_CollectIdle((cf::CfObjectActor**)arr, 3, handle);

    // Counter/walker loop matching retail's register layout: reusing
    // `handle` as the entry variable (instead of a separate loop local)
    // is what puts its web in r30 like retail.
    bb = arr;
    zz = 0;
    while (zz < count) {
        handle = *bb;
        cf::CfObjectMove* biased = handle;
        // Rand result held in its own temp; the bias is added at the call
        // site (retail keeps mr/addi separate around the argument setup).
        rnd = ml::math::mtRand(2);
        if (TryRequestVoice(this, biased, rnd + 0x9C9) == 0) {
            this->PlayThreadVoice();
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
