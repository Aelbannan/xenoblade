#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

#include "kyoshin/cf/CfMapEffectManager.hpp"

namespace cf {

// The player has ended a talk.
class CHelp_Talk : public CHelpSwitch {
public:
    CHelp_Talk(u32 seenFlag, u32 tutorialId, s32 npcId, u8 checkSelectFlag, u8 mustBeShop) : CHelpSwitch(seenFlag, tutorialId) {
        mNpcId = npcId;
        mCheckSelectFlag = checkSelectFlag;
        mMustBeShop = mustBeShop;
        mConditionMet = false;
    }

    virtual void reset();
    virtual bool isTriggered();

    s32 mNpcId;          // 0x10 number of the NPC, 0 for any
    u8 mCheckSelectFlag; // 0x14 only when answer 56 (FLAG_SELECT) is set
    u8 mMustBeShop;      // 0x15 only for an NPC with the icon of a shop
    bool mConditionMet;  // 0x16 the talk that runs fits
};

// The same condition, but only a notice is shown and not the tutorial.
class CHelp_TalkTIPS : public CHelp_Talk {
public:
    CHelp_TalkTIPS(u32 seenFlag, u32 tutorialId, s32 npcId, u8 checkSelectFlag, u8 mustBeShop)
        : CHelp_Talk(seenFlag, tutorialId, npcId, checkSelectFlag, mustBeShop) {}

    virtual void dispatchHelp() { showTips(); }
};

} // namespace cf
