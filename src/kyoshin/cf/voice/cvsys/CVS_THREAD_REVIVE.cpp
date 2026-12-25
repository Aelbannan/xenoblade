// Voice thread for the lines when a member is revived.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_REVIVE.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

namespace cf {

// Factory for CVS_THREAD_REVIVE. Both owners must have their factory-active
// flag (bit 1 of 0x3F00) set; the priority slot is reserved first, then the
// object is placement-constructed in the voice arena and the first
// voice-event handler is installed.
CVS_THREAD_REVIVE* CVS_THREAD_REVIVE::create(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2) {
    if (!(owner1->mKindFlags & cf::CfObject::KIND_PC)) return NULL;
    if (!(owner2->mKindFlags & cf::CfObject::KIND_PC)) return NULL;

    if (CCharVoiceMan::dispatchById(0xE6, 1) == NULL) return NULL;

    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_REVIVE));
    if (mem == NULL) return NULL;

    CVS_THREAD_REVIVE* thread = new (mem) CVS_THREAD_REVIVE(owner1, owner2);
    thread->mState = static_cast<State>(
        &CVS_THREAD_REVIVE::playSlot1);
    return thread;
}

// Advance/play function. Copies init data from lbl_eu_80539CA4, then if both
// voice slots are populated and slot 1 is inactive, plays a state-based voice
// (slot-2 iterator + 0x204) or a fallback voice (0x21E) depending on iterator
// validity, slot conflict, and a random gate.
void CVS_THREAD_REVIVE::playSlot1() {
    mState = static_cast<State>(
        &CVS_THREAD_REVIVE::playSlot2);

    // Both voice slots must be populated
    if (mActor == NULL) return;
    if (mTarget == NULL) return;

    if (mActor->isDead() != 0) return;

    // Get voice iterator from slot 2 handle
    int iter = getVoiceMemberId(mTarget);

    if (isVoiceMemberId(iter) != 0 &&
        isVoicePair26(mActor, mTarget) == 0 &&
        ml::math::mtRand(2) != 0) {
        // Valid state -- play the state-specific voice (iter + 0x204)
        if (tryRequestVoice(mActor, iter + 0x204) == 0) {
            PlayThreadVoice();
        }
    } else {
        // Fallback voice 0x21E
        if (tryRequestVoice(mActor, 0x21E) == 0) {
            PlayThreadVoice();
        }
    }
}

// The revived character answers: 0x711 at a high tension, else one of two at random.
void CVS_THREAD_REVIVE::playSlot2() {
    if (isThreadVoiceActive() != 0) {
        return;
    }

    mState = static_cast<State>(
        &CVS_THREAD_REVIVE::onComplete);

    if (mTarget != NULL) {
        if (mTarget->getTensionLevel() >= 3) {
            // High state -- play 0x711
            if (tryRequestVoice(mTarget, 0x711) == 0) {
                PlayThreadVoice();
            }
        } else {
            // Low state -- play weighted random voice
            int voiceId = ml::math::mtRand(2) != 0 ? 0x710 : 0x714;
            if (tryRequestVoice(mTarget, voiceId) == 0) {
                PlayThreadVoice();
            }
        }
    }
}

// Completion callback: if no active voice, call the playback-start virtual.
void CVS_THREAD_REVIVE::onComplete() {
    if (isThreadVoiceActive() == 0) {
        PlayThreadVoice();
    }
}

void CVS_THREAD_REVIVE::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    cf::CfObjectActor* handle = mActor;
    cf::CfObjectMove* embedded = handle;
    if (embedded == voice) {
        mActor = NULL;
    }

    handle = mTarget;
    embedded = handle;
    if (embedded == voice) {
        mTarget = NULL;
    }
}

// Priority of a revive thread (also the size reserved by create()).
int CVS_THREAD_REVIVE::GetPriority() {
    return 0xE6;
}

} // namespace cf

// Voice-ID init helper: if the handle is active-gated, allocate a 0x6E-byte
// handle buffer, then play voice (arg + 0x1005) via RequestVoicePlayback.
cf::CVS_THREAD* ReviveVxInitVoice6E(cf::CfObjectActor* handle, int arg) {
    // Handle must have its 0x3F00 field's bit 1 set
    if (!(handle->mKindFlags & cf::CfObject::KIND_PC)) return NULL;

    if (handle->isDead() != 0) return NULL;

    // Allocate voice-handle buffer (0x6E bytes)
    if (cf::CCharVoiceMan::dispatchById(0x6E, 1) == NULL) return NULL;

    RequestVoicePlayback(handle, arg + 0x1005, 0x6E);
    return NULL;
}

// Voice-ID init helper: if the handle is active-gated, allocate a 0x3C-byte
// handle buffer, then play voice 0x100E via RequestVoicePlayback.
cf::CVS_THREAD* ReviveVxInitVoice3C(cf::CfObjectActor* handle) {
    // Handle must have its 0x3F00 field's bit 1 set
    if (!(handle->mKindFlags & cf::CfObject::KIND_PC)) return NULL;

    if (handle->isDead() != 0) return NULL;

    // Allocate voice-handle buffer (0x3C bytes)
    if (cf::CCharVoiceMan::dispatchById(0x3C, 1) == NULL) return NULL;

    RequestVoicePlayback(handle, 0x100E, 0x3C);
    return NULL;
}
