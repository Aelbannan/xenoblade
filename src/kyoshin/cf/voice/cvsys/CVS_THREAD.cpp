#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActParamAnimForeign.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"          // gmScene
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_HAGE.hpp"

// cf::CVS_THREAD::CVS_THREAD (0x802A61B4): vptr, clear the node link and
// the voice target, then draw a fresh voice-event id. The id helper keeps
// the low 16 bits of its argument; retail passes `this` straight through.
cf::CVS_THREAD::CVS_THREAD() {
    mNext = 0;
    mTarget = 0;
    mId = CCharVoiceMan_MakeVoiceEventId((unsigned int)this);
}

// Scene-voice tuning (.sdata): volume scale and the two audible ranges
// (the long one for actors flagged with bit 2 of CfObject+0x64).
float sVoiceVolumeScale = 1.0f;
float sVoiceRange = 30.0f;
float sVoiceRangeFar = 1000.0f;

// Inline thread helpers shared by the virtuals and the C-ABI entry points.
static inline int isVoicePlaying(cf::CVS_THREAD* thread) {
    if (thread->mTarget != 0 && thread->mTargetSub >= 0) {
        int active = ((cf::CfObjectMove*)thread->mTarget)->checkSubCounter(thread->mTargetSub);
        if (!active) {
            thread->mTarget = 0;
            thread->mTargetSub = -1;
        }
        return active;
    }
    return 0;
}

static inline void stopVoice(cf::CVS_THREAD* thread) {
    if (thread->mTarget != 0) {
        ((cf::CfObjectMove*)thread->mTarget)->releaseVoiceHandle();
    }
    thread->mTarget = 0;
    thread->mTargetSub = -1;
}

static inline int requestSceneVoice(cf::CfObjectMove* voice, int voiceId, int priority) {
    if (voiceId < 0) {
        return 0;
    }
    if (cf::CfGameManager::isSceneLoading()) {
        return 0;
    }
    cf::CfObject* obj = (cf::CfObject*)voice;
    if (obj->unk64 & 4) {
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
void RunVoiceNodeHandler(cf::CVS_THREAD* node) {
    bool active = false;
    if (node->mState != &cf::CVS_THREAD::voiceNoop && node->mState) {
        active = true;
    }
    if (active && node->mState) {
        (node->*(node->mState))();
    }
}

void cf::CVS_THREAD::PlayThreadVoice() {
    mState = &voiceNoop;
    if (isVoicePlaying(this)) {
        mTarget = 0;
        mTargetSub = -1;
    }
}

void cf::CVS_THREAD::DetachThreadVoice(cf::CfObjectMove* voice) {
    if (mTarget != 0 && mTarget == voice) {
        stopVoice(this);
    }
}

int TryRequestVoice(cf::CVS_THREAD* thread, cf::CfObjectMove* voice, int voiceId) {
    if (voiceId < 0) {
        return 0;
    }
    int priority = thread->GetPriority();
    int result = requestSceneVoice(voice, voiceId, priority);
    if (result) {
        thread->mTarget = voice;
        thread->mTargetSub = voiceId;
    }
    return result;
}

int RequestVoicePlayback(cf::CfObjectMove* voice, int voiceId, int priority) {
    return requestSceneVoice(voice, voiceId, priority);
}

void StopThreadVoice(cf::CVS_THREAD* thread) {
    stopVoice(thread);
}

// Stop the thread's voice handle via the sound system call (ported from the
// ctx draft; gives this TU its .text anchor for the retail symbol).
void releaseThreadVoice(cf::CVS_THREAD* thread) {
    if (thread->mTarget != 0) {
        ((cf::CfObjectMove*)thread->mTarget)->releaseVoiceHandle();
    }
}

int IsThreadVoiceActive(cf::CVS_THREAD* thread) {
    return isVoicePlaying(thread);
}
