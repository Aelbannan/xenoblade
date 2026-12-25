// Voice thread for the lines about a change of HP.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_HP.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/math/Random.hpp"

#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/ObjListAccess.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

namespace cf {

// name-guess. Chooses the line for a change of HP; -1 when there is none.
static int selectHpVoice(cf::CfObjectActor* handle, int arg) {
    if (handle->isDead() == 0) {
        f32 den = handle->getMaxHp();
        f32 rem = (handle->getHp() - arg) / den;
        den = handle->getMaxHp();
        f32 ratio = handle->getHp() / den;
        if (ratio <= 0.1f && 0.1f < rem) {
            return 0x516;
        }
        if (ratio <= 0.5f && 0.5f < rem) {
            return 0x515;
        }
    }
    return -1;
}

// Creates the thread when a loss of HP (`arg` < 0) crosses 50 or 10 percent.
CVS_THREAD_HP* CVS_THREAD_HP::create(cf::CfObjectActor* handle, int arg) {
    if (arg >= 0) {
        return NULL;
    }
    if ((handle->mKindFlags & cf::CfObject::KIND_PC) == 0) {
        return NULL;
    }

    int voiceId = selectHpVoice(handle, arg);

    if (voiceId <= 0) {
        return NULL;
    }

    // Allocate the handle buffer (0xD2 bytes, discarded) and the object.
    if (CCharVoiceMan::dispatchById(0xD2, 1) == NULL) {
        return NULL;
    }
    void* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_HP));
    if (mem == NULL) {
        return NULL;
    }

    CVS_THREAD_HP* self = new (mem) CVS_THREAD_HP(handle, voiceId);
    self->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_HP::advancePlay);
    return self;
}

// Advance/play handler: install the playChange handler as a real member-function
// pointer, then if the voice handle slot is present and idle, play the HP-change
// voice ID; on failure fire the playback-start virtual (PlayThreadVoice).
void CVS_THREAD_HP::advancePlay() {
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_HP::playChange);

    cf::CfObjectActor* handle = this->mVoiceHandle;
    if (handle != NULL && handle->isDead() == 0) {
        // Bias a non-null handle to its embedded CCharVoice (+0x3E9C).
        cf::CfObjectMove* biased = this->mVoiceHandle;
        if (tryRequestVoice(biased, this->mVoiceId) == 0) {
            this->PlayThreadVoice();
        }
    }
}

// Advance/play: install the notifyComplete handler, then pick
// a random idle voice handle (excluding this thread's own slot) and play the
// HP-change voice; on failure fire the playback-start virtual (blank1).
void CVS_THREAD_HP::playChange() {
    if (isThreadVoiceActive() != 0) {
        return;
    }
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_HP::notifyComplete);

    // Pick a random idle handle, excluding this thread's own voice slot.
    cf::CfObjectActor* handle = pickIdleVoice(this->mVoiceHandle);
    if (handle == NULL) {
        this->PlayThreadVoice();
        return;
    }
    // Bias the handle to its embedded CCharVoice (voice lives at +0x3E9C).
    cf::CfObjectMove* biased = handle;
    if (tryRequestVoice(biased, ml::math::mtRand(2) + 0x51F) == 0) {
        this->PlayThreadVoice();
    }
}

// Completion handler: if no active voice, invoke the playback-start virtual
// (CVS_THREAD::PlayThreadVoice, vtable slot 1).
void CVS_THREAD_HP::notifyComplete() {
    if (isThreadVoiceActive() == 0) {
        this->PlayThreadVoice();
    }
}

// Detach a voice: run the base detach, then clear the slot if its owner's
// embedded CCharVoice (+0x3E9C, or NULL for an empty slot) is that voice.
void CVS_THREAD_HP::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    cf::CfObjectActor* handle = mVoiceHandle;
    cf::CfObjectMove* embedded = handle;
    if (embedded == voice) {
        mVoiceHandle = NULL;
    }
}

// Priority of an HP thread (also the size reserved by create()).
int CVS_THREAD_HP::GetPriority() {
    return 0xD2;
}

} // namespace cf

// Player-voice init: only when the handle's voice is the first player's and
// the handle is idle, allocate a voice buffer and play a random HP-change
// voice (base 0xED9). Always returns null.
cf::CVS_THREAD* playPlayerHpVoice(cf::CfObjectActor* handle) {
    if (handle == NULL) {
        return NULL;
    }
    cf::CfObjectMove* biased = handle;
    if (biased != cf::CfGameManager::getPlayer(0)) {
        return NULL;
    }
    if (handle->isDead() != 0) {
        return NULL;
    }
    if (cf::CCharVoiceMan::dispatchById(0x136, 1) == NULL) {
        return NULL;
    }
    cf::CfObjectMove* handleBiased = handle;
    RequestVoicePlayback(handleBiased, ml::math::mtRand(2) + 0xED9, 0x136);
    return NULL;
}

// Voice-ID init helper. If the handle has its manager flag set, is not
// actively playing, and a handle buffer can be allocated, play a random
// HP-change voice (base 0xC81) through the sound system. Always returns null.
cf::CVS_THREAD* playHpVoice(cf::CfObjectActor* handle) {
    if ((handle->mKindFlags & cf::CfObject::KIND_PC) == 0) {
        return NULL;
    }
    if (handle->isDead() != 0) {
        return NULL;
    }
    if (cf::CCharVoiceMan::dispatchById(0x41, 1) == NULL) {
        return NULL;
    }

    // Bias the handle to its embedded CCharVoice (voice lives at +0x3E9C).
    cf::CfObjectMove* biased = handle;
    RequestVoicePlayback(biased, ml::math::mtRand(3) + 0xC81, 0x41);
    return NULL;
}
