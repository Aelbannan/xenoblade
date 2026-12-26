#pragma once

#include <types.h>
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"

namespace cf {

// Voice thread for the special conversations after a battle.
class CVS_THREAD_BATTLE_END_SP : public CVS_THREAD {
public:
    // Added to the line number to get the voice id.
    enum { VOICE_ID_BASE = 0xCE4 };

    CVS_THREAD_BATTLE_END_SP(int count, const char* conversation, cf::CfObjectActor** speakers)
        : mSpeakerCount(count), mConversation(conversation) {
        for (int i = 0; i < count; i++) {
            mSpeakers[i] = speakers[i];
        }
    }

    static CVS_THREAD_BATTLE_END_SP* create();

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // The steps, values of mState. name-guess
    void speak();
    void waitLine();

    // A speaker by voice member id, or null. name-guess
    cf::CfObjectActor* findSpeaker(int memberId) const {
        if (memberId <= 0) {
            return nullptr;
        }
        for (int i = 0; i < mSpeakerCount; i++) {
            if (mSpeakers[i] != nullptr && getVoiceMemberId(mSpeakers[i]) == memberId) {
                return mSpeakers[i];
            }
        }
        return nullptr;
    }

    cf::CfObjectActor* mSpeakers[3];  // 0x20
    s32 mSpeakerCount;               // 0x2C
    const char* mConversation;  // 0x30 the rest of the conversation: pairs of speaker and line number
};

} // namespace cf

extern const char sBattleEndSpSet33_Cmd1[8];
