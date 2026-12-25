// CVS_THREAD_VISION_BREAK: Voice thread for vision-break status effect.
// Five matched functions: completion callback, voice removal, voice selector,
// factory constructor, and the playback/iteration dispatcher.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_VISION_BREAK.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/util/reslist.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/ObjListAccess.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

// Voice-ID tables indexed by mtRand(3) (halfword entries).
extern s16 visionBreakLateVoiceIds[4]; // Voice IDs for mPhase >= 3 phase
extern s16 visionBreakEarlyVoiceIds[4]; // Voice IDs for mPhase < 3 phase

namespace cf {

// Factory for CVS_THREAD_VISION_BREAK. The phase must be positive, the
// owner's factory-active flag (bit 1 of 0x3F00) set and its voice idle; the
// priority slot is reserved first, then the object is placement-constructed
// in the voice arena and the first voice-event handler is installed.
CVS_THREAD_VISION_BREAK* CVS_THREAD_VISION_BREAK::create(cf::CfObjectActor* handle, int param) {
    if (param <= 0) return NULL;
    if ((handle->mKindFlags & cf::CfObject::KIND_PC) == 0) return NULL;

    if (handle->isDead() != 0) return NULL;

    if (CCharVoiceMan::dispatchById(0xF, 1) == NULL) return NULL;

    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_VISION_BREAK));
    if (mem == NULL) return NULL;

    CVS_THREAD_VISION_BREAK* obj = new (mem) CVS_THREAD_VISION_BREAK(handle, param);
    obj->mState = static_cast<State>(
        &CVS_THREAD_VISION_BREAK::dispatchPlayback);
    return obj;
}

// A character speaks about the vision that did not come true.
void CVS_THREAD_VISION_BREAK::dispatchPlayback() {
    mState = static_cast<State>(
        &CVS_THREAD_VISION_BREAK::tryRunSlotAction);
    cf::CfObjectActor* handle = this->mOwnerActor;

    if (handle == NULL) {
        return;
    }

    if (handle->isDead() != 0) {
        return;
    }

    // Iterate through the global object list, processing voice handles.
    reslist<cf::CfObject*>* list = getPcObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObject* obj = *it;
        cf::CfObjectActor* resultHandle = getObjectActor(obj);
        if (resultHandle != NULL) {
            resultHandle->stopVoice();
        }
    }

    // Select a voice ID from the appropriate phase table based on mPhase.
    if (this->mPhase >= 3) {
        // Late phase: handle + voice IDs from visionBreakLateVoiceIds.
        if (tryRequestVoice(this->mOwnerActor, visionBreakLateVoiceIds[ml::math::mtRand(3)]) == 0) {
            this->PlayThreadVoice();
        }
    } else {
        // Early phase: handle + voice IDs from visionBreakEarlyVoiceIds.
        if (tryRequestVoice(this->mOwnerActor, visionBreakEarlyVoiceIds[ml::math::mtRand(3)]) == 0) {
            this->PlayThreadVoice();
        }
    }
}


void CVS_THREAD_VISION_BREAK::tryRunSlotAction() {
    if (isThreadVoiceActive() == 0) {
        PlayThreadVoice();
    }
}



// Removes a voice that goes away.
void CVS_THREAD_VISION_BREAK::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD::DetachThreadVoice(voicePtr);

    if (this->mOwnerActor == voicePtr) {
        this->mOwnerActor = NULL;
    }
}


int CVS_THREAD_VISION_BREAK::GetPriority() {
    return 0xF;
}

} // namespace cf

// Plays the line for a broken vision without a thread; always returns NULL. The line
// depends on the story.
cf::CVS_THREAD* playVisionBreakVoice() {
    cf::CfObjectActor* handle = findIdleVoiceById(1);
    if (handle == NULL) {
        return NULL;
    }

    // Allocate a 0x32-byte playback buffer.
    if (cf::CCharVoiceMan::dispatchById(0x32, 1) == NULL) {
        return NULL;
    }

    int voiceId;
    if (cf::CfGameManager::getStoryProgress() < 0x38u) {
        // Early phase: voice IDs 0x65-0x66.
        voiceId = ml::math::mtRand(2) + 0x65;
    } else if (cf::CfGameManager::getStoryProgress() < 0x62u) {
        // Mid phase: voice IDs 0x67-0x68.
        voiceId = ml::math::mtRand(2) + 0x67;
    } else {
        // Late phase: voice IDs 0x69-0x6A.
        voiceId = ml::math::mtRand(2) + 0x69;
    }

    // Bias the handle to its embedded CCharVoice.

    RequestVoicePlayback(handle, voiceId, 0x32);
    return NULL;
}

// name-guess: late-phase vision-break voice IDs from usage in dispatchPlayback.
s16 visionBreakLateVoiceIds[4] = {
    0x192,
    0x195,
    0x196,
    0,
};

// name-guess: early-phase vision-break voice IDs from usage in dispatchPlayback.
s16 visionBreakEarlyVoiceIds[4] = {
    0x191,
    0x193,
    0x194,
    0,
};
