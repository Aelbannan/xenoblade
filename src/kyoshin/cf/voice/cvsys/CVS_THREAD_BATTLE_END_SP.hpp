#pragma once

#include <types.h>
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

/**
 * cf::CVS_THREAD_BATTLE_END_SP - voice thread for special battle-end sequences.
 *
 * Retail __vt__Q22cf24CVS_THREAD_BATTLE_END_SP = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice (override), GetPriority (override, 0x46), IsReleasable,
 * PlayVoice}; base list {__RTTI__Q22cf10CVS_THREAD, 0}.
 *
 * Object layout (allocated 0x34 bytes):
 *   0x20..0x2B  slots[3]      array of active cf::CfObjectActor pointers
 *   0x2C        count         number of active voice slots
 *   0x30        cmdString     pointer to the current command string
 */
class CVS_THREAD_BATTLE_END_SP : public CVS_THREAD {
public:
    // Bias added to |command param| to obtain the voice ID passed to
    // TryRequestVoice (retail plays IDs 0xCE4..).
    enum { VOICE_ID_BIAS = 0xCE4 };

    CVS_THREAD_BATTLE_END_SP(int n, const u32* cmd, cf::CfObjectActor** active)
        : count(n), cmdString((char*)cmd) {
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

    cf::CfObjectActor* slots[3];  // 0x20: active voice slots
    s32 count;               // 0x2C: number of active slots
    char* cmdString;         // 0x30: current command string
};

} // namespace cf
