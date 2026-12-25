#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"

namespace cf {

// Voice thread for the lines during a battle.
class CVS_THREAD_BATTLE_MAIN : public CVS_THREAD {
public:
    CVS_THREAD_BATTLE_MAIN(int isGaugeReady) : mIsGaugeReady(isGaugeReady) {}

    static CVS_THREAD_BATTLE_MAIN* create(int isGaugeReady);

    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void refreshBase();
    void refreshRemap();
    void dispatchUpdate();

    u8 mIsGaugeReady; // 0x20 1 = the party gauge became ready, 0 = the idle members are low on hp
};

} // namespace cf

// Requests that play a line without a thread; they always return NULL.
cf::CVS_THREAD* playBattleVoiceA0(cf::CfObjectActor* owner);
cf::CVS_THREAD* playBattleVoice12C(cf::CfObjectActor* owner, cf::CfObjectActor* handle, int id);
cf::CVS_THREAD* playBattleVoice0A(cf::CfObjectActor* owner);
cf::CVS_THREAD* playBattleVoiceB4(cf::CfObjectActor* owner, int change);
cf::CVS_THREAD* playBattleVoice32(cf::CfObjectActor* owner);
cf::CVS_THREAD* playGatedBattleVoice(cf::CfObjectActor* owner, int voiceId, int size);
