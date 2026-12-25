#pragma once

#include <types.h>
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"

namespace cf {

// Voice thread for the special conversations after a battle.
class CVS_THREAD_BATTLE_END_SP : public CVS_THREAD {
public:
    // Added to the line number to get the voice id.
    enum { VOICE_ID_BIAS = 0xCE4 };

    CVS_THREAD_BATTLE_END_SP(int n, const char* cmd, cf::CfObjectActor** active)
        : count(n), cmdString(cmd) {
        for (int k = 0; k < n; k++) {
            slots[k] = active[k];
        }
    }

    static CVS_THREAD_BATTLE_END_SP* create();

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void resetAndSweep();
    void resetState();

    // The speaker with a sub state, or null. name-guess
    cf::CfObjectActor* findSpeaker(int subState) const {
        if (subState <= 0) {
            return nullptr;
        }
        for (int i = 0; i < count; i++) {
            if (slots[i] != nullptr && getVoiceMemberId(slots[i]) == subState) {
                return slots[i];
            }
        }
        return nullptr;
    }

    cf::CfObjectActor* slots[3];  // 0x20: active voice slots
    s32 count;               // 0x2C: number of active slots
    const char* cmdString;   // 0x30: current command string
};

} // namespace cf

extern const char BattleEndSpVoiceShutdownCmd[8];
