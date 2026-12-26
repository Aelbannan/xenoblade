#pragma once

#include <types.h>
#include <cstring>

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "monolib/math/Random.hpp"

namespace cf {

// Voice thread for the lines after a battle. The members speak one after the other,
// starting with a random one, in a random direction.
class CVS_THREAD_BATTLE_END : public CVS_THREAD {
public:
    CVS_THREAD_BATTLE_END(int wasLong) : mWasLong(wasLong) {
        memset(mSpeakers, 0, sizeof(mSpeakers));
        mFirst = 0;
        mCurrent = 0;
        mSpeakerCount = 0;
        mWasHard = 0;
        mReverseDirection = (ml::math::mtRand(2) != 0);
    }

    static CVS_THREAD_BATTLE_END* create(int wasLong);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // The steps, values of mState. name-guess
    void begin();
    void speak();
    void next();

    cf::CfObjectActor* mSpeakers[3];  // 0x20
    s32 mFirst;  // 0x2c index of the one who began
    s32 mCurrent;  // 0x30 index of the one who speaks
    s32 mSpeakerCount;  // 0x34
    u8  mReverseDirection;  // 0x38 they speak in reverse order
    u8  mWasHard;  // 0x39 the battle was long, or a member has fallen
    u8  mWasLong;  // 0x3a the battle lasted three minutes or more
};

} // namespace cf

extern u32 sBattleEndVoiceIds[8];
extern u32 sBattleEndAnswerVoiceIds[4];
extern u32 sHardBattleEndVoiceIds[2];
extern u32 sHardBattleEndAnswerVoiceIds[2];
