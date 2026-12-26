#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"

namespace cf {

// Voice thread for the lines during a battle.
class CVS_THREAD_BATTLE_MAIN : public CVS_THREAD {
public:
    CVS_THREAD_BATTLE_MAIN(int isWinning) : mIsWinning(isWinning) {}

    static CVS_THREAD_BATTLE_MAIN* create(int isWinning);

    virtual int GetPriority();

    // The steps, values of mState. name-guess
    void speak();
    void answer();
    void waitEnd();

    u8 mIsWinning;  // 0x20 the battle goes well, otherwise the party is in trouble
};

} // namespace cf

// These play a line without a thread and always return nullptr. name-guess
cf::CVS_THREAD* playEnemyArtsVoice(cf::CfObjectActor* owner);
cf::CVS_THREAD* playEnemyHitVoice(cf::CfObjectActor* owner, cf::CfObjectActor* attacker, int heavy);
cf::CVS_THREAD* playEnemyDeathVoice(cf::CfObjectActor* owner);
cf::CVS_THREAD* playEnemyHpVoice(cf::CfObjectActor* owner, int change);
cf::CVS_THREAD* playEnemyVisionBreakVoice(cf::CfObjectActor* owner);
cf::CVS_THREAD* playMemberVoice(cf::CfObjectActor* owner, int voiceId, int priority);
