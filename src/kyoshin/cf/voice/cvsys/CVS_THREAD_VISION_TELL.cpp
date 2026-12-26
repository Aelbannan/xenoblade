// Voice thread for the lines when the leader tells another member about a vision.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_VISION_TELL.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "monolib/math/Random.hpp"

#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId

namespace cf {

CVS_THREAD_VISION_TELL* CVS_THREAD_VISION_TELL::create(cf::CfObjectActor* teller, cf::CfObjectActor* target) {
    if (CCharVoiceMan::claimChannel(0x32, 1) == 0) return nullptr;

    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_VISION_TELL));
    if (mem == nullptr) return nullptr;

    CVS_THREAD_VISION_TELL* thread = new (mem) CVS_THREAD_VISION_TELL(teller, target);
    thread->mState = static_cast<State>(
        &CVS_THREAD_VISION_TELL::speak);
    return thread;
}

// The leader speaks.
void CVS_THREAD_VISION_TELL::speak() {
    mState = static_cast<State>(
        &CVS_THREAD_VISION_TELL::answer);
    cf::CfObjectActor* speaker = this->mSpeaker;

    if (speaker == nullptr) return;
    if (this->mAnswerer == nullptr) return;

    if (speaker->isDead()) return;

    if (!isVoiceMemberId(getVoiceMemberId(this->mAnswerer))) return;

    // Each member is called by name.
    int voiceId;
    switch (getVoiceMemberId(this->mAnswerer)) {
    case cf::CHARA_REYN:
        voiceId = 0xC9;
        break;
    case cf::CHARA_SHARLA:
        voiceId = 0xCA;
        break;
    case cf::CHARA_DUNBAN:
        voiceId = 0xCB;
        break;
    case cf::CHARA_RIKI:
        voiceId = (!isEarlyReynAndRiki(this->mSpeaker, this->mAnswerer)) ? 0xCC : 0x76F;
        break;
    case cf::CHARA_MELIA:
        voiceId = 0xCD;
        break;
    case cf::CHARA_FIORA:
        voiceId = 0xCE;
        break;
    case cf::CHARA_SHULK:
        voiceId = (isEarlyMeliaAndShulk(this->mSpeaker, this->mAnswerer) == 0) ? 0xCF : 0x51A;
        break;
    default:
        this->EndThread();
        return;
    }

    cf::CfObjectMove* voicePtr = this->mSpeaker;

    if (tryRequestVoice(voicePtr, voiceId) == 0) {
        this->EndThread();
    }
}

// The member who was told answers.
void CVS_THREAD_VISION_TELL::answer() {
    if (isThreadVoiceActive()) {
        return;
    }

    mState = static_cast<State>(
        &CVS_THREAD_VISION_TELL::waitEnd);
    cf::CfObjectActor* speaker = this->mAnswerer;

    if (speaker == nullptr) return;
    if (speaker->isDead()) return;

    if (isVoiceMemberId(getVoiceMemberId(this->mAnswerer))) {
        // An answer to Shulk.
        if (this->mSpeaker != nullptr && getVoiceMemberId(this->mSpeaker) == cf::CHARA_SHULK) {
            cf::CfObjectMove* voicePtr = this->mAnswerer;
            if (tryRequestVoice(voicePtr, 0x12D) == 0) {
                this->EndThread();
            }
            return;
        }

        cf::CfObjectMove* voicePtr = this->mAnswerer;
        if (tryRequestVoice(voicePtr, sVisionTellAnswerVoiceIds[ml::math::mtRand(4)]) == 0) {
            this->EndThread();
        }
        return;
    }

    if (getVoiceMemberId(this->mAnswerer) == 8 ||
        getVoiceMemberId(this->mAnswerer) == 10) {
        cf::CfObjectMove* voicePtr = this->mAnswerer;
        if (tryRequestVoice(voicePtr, sVisionTellGuestAnswerVoiceIds[ml::math::mtRand(3)]) == 0) {
            this->EndThread();
        }
    }
}

// Ends the thread when the last line is over.
void CVS_THREAD_VISION_TELL::waitEnd() {
    if (!isThreadVoiceActive()) {
        EndThread();
    }
}

void CVS_THREAD_VISION_TELL::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD::DetachThreadVoice(voicePtr);

    if (mSpeaker == voicePtr) {
        this->mSpeaker = nullptr;
    }

    if (mAnswerer == voicePtr) {
        this->mAnswerer = nullptr;
    }
}

int CVS_THREAD_VISION_TELL::GetPriority() {
    return 0x32;
}

} // namespace cf

// Answers of the seven party members. name-guess
s16 sVisionTellAnswerVoiceIds[4] = {
    0x12E,
    0x131,
    0x132,
    0x133,
};

// Answers of the voice members 8 and 10; the last entry is not used. name-guess
s16 sVisionTellGuestAnswerVoiceIds[4] = {
    0x131,
    0x132,
    0x133,
    0,
};
