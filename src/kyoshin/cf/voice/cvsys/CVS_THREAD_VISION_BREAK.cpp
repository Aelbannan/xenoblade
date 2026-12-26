// Voice thread for the line when a vision has been averted.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_VISION_BREAK.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/util/reslist.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

namespace cf {

CVS_THREAD_VISION_BREAK* CVS_THREAD_VISION_BREAK::create(cf::CfObjectActor* handle, int degree) {
    if (degree <= 0) return nullptr;
    if ((handle->mKindFlags & cf::CfObject::KIND_PC) == 0) return nullptr;

    if (handle->isDead()) return nullptr;

    if (CCharVoiceMan::claimChannel(0xF, 1) == 0) return nullptr;

    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_VISION_BREAK));
    if (mem == nullptr) return nullptr;

    CVS_THREAD_VISION_BREAK* obj = new (mem) CVS_THREAD_VISION_BREAK(handle, degree);
    obj->mState = static_cast<State>(
        &CVS_THREAD_VISION_BREAK::speak);
    return obj;
}

void CVS_THREAD_VISION_BREAK::speak() {
    mState = static_cast<State>(
        &CVS_THREAD_VISION_BREAK::waitEnd);
    cf::CfObjectActor* handle = this->mSpeaker;

    if (handle == nullptr) {
        return;
    }

    if (handle->isDead()) {
        return;
    }

    // Everybody else is silent.
    reslist<cf::CfObject*>* list = getPcObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObject* obj = *it;
        cf::CfObjectActor* resultHandle = getObjectActor(obj);
        if (resultHandle != nullptr) {
            resultHandle->stopVoice();
        }
    }

    if (this->mDegree >= cf::CVision::CHANGE_TARGET) {
        if (tryRequestVoice(this->mSpeaker, sVisionBreakHighVoiceIds[ml::math::mtRand(3)]) == 0) {
            this->EndThread();
        }
    } else {
        if (tryRequestVoice(this->mSpeaker, sVisionBreakVoiceIds[ml::math::mtRand(3)]) == 0) {
            this->EndThread();
        }
    }
}


// Ends the thread when the last line is over.
void CVS_THREAD_VISION_BREAK::waitEnd() {
    if (!isThreadVoiceActive()) {
        EndThread();
    }
}


void CVS_THREAD_VISION_BREAK::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD::DetachThreadVoice(voicePtr);

    if (this->mSpeaker == voicePtr) {
        this->mSpeaker = nullptr;
    }
}


int CVS_THREAD_VISION_BREAK::GetPriority() {
    return 0xF;
}

} // namespace cf

// Shulk sees a vision. The line depends on the story. Always returns nullptr.
cf::CVS_THREAD* playVisionStartVoice() {
    cf::CfObjectActor* handle = findLivingMember(cf::CHARA_SHULK);
    if (handle == nullptr) {
        return nullptr;
    }

    if (cf::CCharVoiceMan::claimChannel(0x32, 1) == 0) {
        return nullptr;
    }

    int voiceId;
    if (cf::CfGameManager::getStoryProgress() < 0x38u) {
        voiceId = ml::math::mtRand(2) + 0x65;
    } else if (cf::CfGameManager::getStoryProgress() < 0x62u) {
        voiceId = ml::math::mtRand(2) + 0x67;
    } else {
        voiceId = ml::math::mtRand(2) + 0x69;
    }

    RequestVoicePlayback(handle, voiceId, 0x32);
    return nullptr;
}

// For a degree of 3 or more; the last entry is not used. name-guess
s16 sVisionBreakHighVoiceIds[4] = {
    0x192,
    0x195,
    0x196,
    0,
};

// For a lower degree. name-guess
s16 sVisionBreakVoiceIds[4] = {
    0x191,
    0x193,
    0x194,
    0,
};
