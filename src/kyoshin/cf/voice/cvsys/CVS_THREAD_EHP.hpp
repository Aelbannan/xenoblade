#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "monolib/math/Random.hpp"
#include <string.h>

namespace cf {

// Voice thread for the lines when an enemy is nearly defeated or defeated.
class CVS_THREAD_EHP : public CVS_THREAD {
public:
    CVS_THREAD_EHP(cf::CfObjectActor* enemy, cf::CfObjectActor* attacker, s32 hpChange)
        : mEnemy(enemy), mAttacker(attacker), mHpChange(hpChange) {
        memset(mSpeakers, 0, sizeof mSpeakers);
        mSpeakerCount = 0;
        mCurrent = 0;
        mFirst = 0;
        mReverseDirection = ml::math::mtRand(2) != 0;
    }

    static CVS_THREAD_EHP* create(cf::CfObjectActor* enemy, cf::CfObjectActor* attacker, s32 hpChange);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // The steps, values of mState. name-guess
    void begin();
    void speak();
    void next();
    void answer();
    void waitEnd();

    cf::CfObjectActor* mEnemy;  // 0x20
    cf::CfObjectActor* mAttacker;  // 0x24
    s32 mHpChange;  // 0x28 negative
    cf::CfObjectActor* mSpeakers[3];  // 0x2C the members other than the attacker
    s32 mCurrent;  // 0x38 index of the one who speaks
    s32 mSpeakerCount;  // 0x3C
    s32 mFirst;  // 0x40 index of the one who began
    u8 mReverseDirection;  // 0x44 they speak in reverse order
};

} // namespace cf

// Plays a line without a thread, always returns nullptr. name-guess
cf::CVS_THREAD* playEnemyCountVoice(int count, int oldCount);
cf::CVS_THREAD* playEscapeVoice(cf::CfObjectActor* actor);
