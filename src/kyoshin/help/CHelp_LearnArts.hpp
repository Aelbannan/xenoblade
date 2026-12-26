#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"
#include "kyoshin/CQuestWindowApi.hpp"

namespace cf {
// size: 0xF
class CHelp_LearnArts : public CHelp {
public:
    CHelp_LearnArts(u32 seenFlag, u32 tutorialId, s16 wpnTypeCount) : CHelp(seenFlag, tutorialId) {
        mWpnTypeCount = wpnTypeCount;
    }

    virtual void reset();
    virtual bool isTriggered();

    s16 mWpnTypeCount; // 0xC
    u8 mLearnArtsFlag; // 0xE
};

} // namespace cf


#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
