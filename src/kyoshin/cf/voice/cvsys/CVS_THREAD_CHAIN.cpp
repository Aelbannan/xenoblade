// Voice thread for the lines of a chain attack.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_CHAIN.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

// Factory for CVS_THREAD_CHAIN: reserve the priority slot, placement-construct
// the thread in the voice arena, then install the first voice-event handler.
cf::CVS_THREAD_CHAIN* cf::CVS_THREAD_CHAIN::create() {
    if (CCharVoiceMan::dispatchById(1, 0) == NULL) {
        return NULL;
    }
    void* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_CHAIN));
    if (mem == NULL) {
        return NULL;
    }

    CVS_THREAD_CHAIN* thread = new (mem) CVS_THREAD_CHAIN();
    thread->mState = static_cast<void (CVS_THREAD::*)()>(
        &cf::CVS_THREAD_CHAIN::clearIdleSlot);
    return thread;
}

// If the thread reports no active voice, clear the voice handle slot.
void cf::CVS_THREAD_CHAIN::clearIdleSlot() {
    if (isThreadVoiceActive() == 0) {
        mVoiceHandle = nullptr;
    }
}

// Detach a voice: run the base detach, then clear the slot if its owner's
// embedded CCharVoice (+0x3E9C, or NULL for an empty slot) is that voice.
void cf::CVS_THREAD_CHAIN::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    cf::CfObjectActor* handle = mVoiceHandle;
    cf::CfObjectMove* embedded = handle;
    if (embedded == voice) {
        mVoiceHandle = NULL;
    }
}

// Play a voice: stop the active one first, store the voice's owner (the
// cf::CfObjectActor embedding it at +0x3E9C) in the slot, then request playback
// through the owner's embedded voice.
int cf::CVS_THREAD_CHAIN::PlayVoice(cf::CfObjectMove* voice, int voiceId) {
    if (isThreadVoiceActive() != 0) {
        stopThreadVoice();
    }

    cf::CfObjectActor* handle = static_cast<cf::CfObjectActor*>(voice);
    mVoiceHandle = handle;

    cf::CfObjectMove* embedded = handle;
    return tryRequestVoice(embedded, voiceId);
}

int cf::CVS_THREAD_CHAIN::GetPriority() {
    return 1;
}

// Chain voice lifetime handler. Validates the factory-active flag, that the
// voice is not already active (vtable[0x2BC/4]), and that the previous sound
// is not the chain-stop marker; then reserves a 0x12C buffer and plays either
// a random chain voice (flag==0) or a fixed chain voice (flag!=0). Returns NULL.
cf::CVS_THREAD* chainVoiceLifetimeHandler(cf::CfObjectActor* handle, int flag) {
    if ((handle->mKindFlags & cf::CfObject::KIND_PC) == 0) {
        return NULL;
    }
    if (handle->isDead() != 0) {
        return NULL;
    }
    if (getVoicePriority(&static_cast<cf::CfObjectMove&>(*handle)) == 0x12C) {
        return NULL;
    }
    if (cf::CCharVoiceMan::dispatchById(0x12C, 1) == nullptr) {
        return NULL;
    }
    if (flag == 0) {
        cf::CfObjectMove* embedded = handle;
        RequestVoicePlayback(embedded, ml::math::mtRand(2) + 0x2BD, 0x12C);
    } else {
        cf::CfObjectMove* embedded = handle;
        RequestVoicePlayback(embedded, 0x2BF, 0x12C);
    }
    return NULL;
}



// Chain actor voice trigger. The actor handle must have its factory-active
// flag (bit 1 of the 0x3F00 manager word) set; a thread buffer (0xA) is
// reserved, then a random chain voice (mtRand(2) + 0x321) is played. Always
// returns NULL.
cf::CVS_THREAD* chainVoiceActorTrigger(cf::CfObjectActor* handle, int flag) {
    if ((handle->mKindFlags & cf::CfObject::KIND_PC) == 0) {
        return NULL;
    }
    if (cf::CCharVoiceMan::dispatchById(0xA, 1) == nullptr) {
        return NULL;
    }
    cf::CfObjectMove* embedded = handle;
    RequestVoicePlayback(embedded, ml::math::mtRand(2) + 0x321, 0xA);
    return NULL;
}
