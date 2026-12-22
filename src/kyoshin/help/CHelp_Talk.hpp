#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

namespace cf {

// CHelp_Talk inherits CHelpSwitch (mFlag at +0xC). Extra fields at +0x10..+0x16.
class CHelp_Talk : public CHelpSwitch {
public:
    CHelp_Talk(u32 owner, u32 param, s32 talkTargetId, u8 checkTouchBit, u8 checkActorState) : CHelpSwitch(owner, param) {
        mTalkTargetId = talkTargetId;
        mCheckTouchBit7D0 = checkTouchBit;
        mCheckActorState = checkActorState;
        mConditionMet = false;
    }

    virtual void reset();
    virtual UNKWORD isTriggered();

    s32 mTalkTargetId;     // 0x10 - 0 = any talk target; else must equal the NPC's object id (CfObject +0x8C)
    u8 mCheckTouchBit7D0;  // 0x14 - if set, also require CtrlRemote_TouchBitByArg(0x7D0) != 0
    u8 mCheckActorState;   // 0x15 - if set, also require the talk NPC's icon type == 3
    bool mConditionMet; // 0x16 - latched trigger result: cleared by reset(), narrowed by each enabled check in isTriggered()
};

// TIPS variant: same trigger, but dispatchHelp refreshes the party menu instead of queueing the
// tutorial popup. All virtuals are inline, so the vtable is emitted (weak) by
// CHelpManager.o, the TU that constructs it.
class CHelp_TalkTIPS : public CHelp_Talk {
public:
    CHelp_TalkTIPS(u32 owner, u32 param, s32 talkTargetId, u8 checkTouchBit, u8 checkActorState)
        : CHelp_Talk(owner, param, talkTargetId, checkTouchBit, checkActorState) {}

    virtual void dispatchHelp() { refreshPartyMenu(); }
};

} // namespace cf
