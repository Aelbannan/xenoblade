#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"          // gmScene
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_HAGE.hpp"

cf::CVS_THREAD::CVS_THREAD() {
    mNext = nullptr;
    mPlayingActor = nullptr;
    mId = CCharVoiceMan::makeVoiceEventId((unsigned int)this);
}

// Volume of the voices, and how far one hears those of the party and those of the enemies.
float sVoiceVolumeScale = 1.0f;
float sVoiceRange = 30.0f;
float sVoiceRangeFar = 1000.0f;

// Plays a voice unless the scene stands still; the fade of the screen makes it quieter. name-guess
static inline int requestSceneVoice(cf::CfObjectMove* voice, int voiceId, int priority) {
    if (voiceId < 0) {
        return 0;
    }
    if (cf::CfGameManager::isSceneStopped()) {
        return 0;
    }
    cf::CfObject* obj = voice;
    if (obj->mKindFlags & cf::CfObject::KIND_ENE) {
        return obj->requestVoice(voiceId, priority,
            sVoiceVolumeScale * (1.0f - gmScene->getFadeColor()->a),
            sVoiceRangeFar);
    } else {
        return obj->requestVoice(voiceId, priority,
            sVoiceVolumeScale * (1.0f - gmScene->getFadeColor()->a),
            sVoiceRange);
    }
}

// Run the node's installed state handler unless it is idle.
void cf::CVS_THREAD::runHandler() {
    if (isActive() && mState) {
        (this->*(mState))();
    }
}

void cf::CVS_THREAD::EndThread() {
    mState = &CVS_THREAD::voiceNoop;
    if (isThreadVoiceActive()) {
        mPlayingActor = nullptr;
        mPlayingVoiceId = -1;
    }
}

void cf::CVS_THREAD::DetachThreadVoice(cf::CfObjectMove* voice) {
    if (mPlayingActor != nullptr && mPlayingActor == voice) {
        stopThreadVoice();
    }
}

int cf::CVS_THREAD::tryRequestVoice(cf::CfObjectMove* voice, int voiceId) {
    if (voiceId < 0) {
        return 0;
    }
    int priority = GetPriority();
    int result = requestSceneVoice(voice, voiceId, priority);
    if (result) {
        mPlayingActor = voice;
        mPlayingVoiceId = voiceId;
    }
    return result;
}

int RequestVoicePlayback(cf::CfObjectMove* voice, int voiceId, int priority) {
    return requestSceneVoice(voice, voiceId, priority);
}

void cf::CVS_THREAD::stopThreadVoice() {
    if (mPlayingActor != nullptr) {
        mPlayingActor->stopVoice();
    }
    mPlayingActor = nullptr;
    mPlayingVoiceId = -1;
}

// Stops the voice, but the thread still waits for it.
void cf::CVS_THREAD::releaseThreadVoice() {
    if (mPlayingActor != nullptr) {
        mPlayingActor->stopVoice();
    }
}

bool cf::CVS_THREAD::isThreadVoiceActive() {
    if (mPlayingActor != nullptr && mPlayingVoiceId >= 0) {
        bool active = mPlayingActor->isVoicePlaying(mPlayingVoiceId);
        if (!active) {
            mPlayingActor = nullptr;
            mPlayingVoiceId = -1;
        }
        return active;
    }
    return false;
}
