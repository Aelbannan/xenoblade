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
    if (CCharVoiceMan::dispatchById(1, 0) == 0) {
        return nullptr;
    }
    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_CHAIN));
    if (mem == nullptr) {
        return nullptr;
    }

    CVS_THREAD_CHAIN* thread = new (mem) CVS_THREAD_CHAIN();
    thread->mState = static_cast<State>(
        &cf::CVS_THREAD_CHAIN::clearIdleSlot);
    return thread;
}

// If the thread reports no active voice, clear the voice handle slot.
void cf::CVS_THREAD_CHAIN::clearIdleSlot() {
    if (isThreadVoiceActive() == 0) {
        mVoiceHandle = nullptr;
    }
}

void cf::CVS_THREAD_CHAIN::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    if (mVoiceHandle == voice) {
        mVoiceHandle = nullptr;
    }
}

int cf::CVS_THREAD_CHAIN::PlayVoice(cf::CfObjectMove* voice, int voiceId) {
    if (isThreadVoiceActive() != 0) {
        stopThreadVoice();
    }

    cf::CfObjectActor* handle = static_cast<cf::CfObjectActor*>(voice);
    mVoiceHandle = handle;

    return tryRequestVoice(handle, voiceId);
}

int cf::CVS_THREAD_CHAIN::GetPriority() {
    return 1;
}

// Voice of a chain attack: one of two at random, or a fixed one for flag != 0. Always returns null.
cf::CVS_THREAD* chainVoiceLifetimeHandler(cf::CfObjectActor* handle, int flag) {
    if ((handle->mKindFlags & cf::CfObject::KIND_PC) == 0) {
        return nullptr;
    }
    if (handle->isDead() != 0) {
        return nullptr;
    }
    if (static_cast<cf::CfObjectMove&>(*handle).getVoicePriority() == 0x12C) {
        return nullptr;
    }
    if (cf::CCharVoiceMan::dispatchById(0x12C, 1) == nullptr) {
        return nullptr;
    }
    if (flag == 0) {
        RequestVoicePlayback(handle, ml::math::mtRand(2) + 0x2BD, 0x12C);
    } else {
        RequestVoicePlayback(handle, 0x2BF, 0x12C);
    }
    return nullptr;
}



// Chain actor voice trigger. The actor handle must have its factory-active
// flag (bit 1 of the 0x3F00 manager word) set; a thread buffer (0xA) is
// reserved, then a random chain voice (mtRand(2) + 0x321) is played. Always
// returns NULL.
cf::CVS_THREAD* chainVoiceActorTrigger(cf::CfObjectActor* handle, int flag) {
    if ((handle->mKindFlags & cf::CfObject::KIND_PC) == 0) {
        return nullptr;
    }
    if (cf::CCharVoiceMan::dispatchById(0xA, 1) == nullptr) {
        return nullptr;
    }
    RequestVoicePlayback(handle, ml::math::mtRand(2) + 0x321, 0xA);
    return nullptr;
}
