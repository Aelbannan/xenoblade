#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
// size: 0xF
class CHelp_LearnArts : public CHelp {
public:
    CHelp_LearnArts(u32 seenFlag, u32 tutorialId, s16 wpnTypeCount) : CHelp(seenFlag, tutorialId) {
        mWpnTypeCount = wpnTypeCount;
    }

    virtual void reset();
    virtual int isTriggered();

    s16 mWpnTypeCount; // 0xC
    u8 mLearnArtsFlag; // 0xE
};

} // namespace cf


// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// CHelpManager singleton is declared (with mLearnedArts @0x16) in
// kyoshin/cf/CHelpManager.hpp; see that header.
bool hasQuestWindow();
u32 GetItemMulti_IsActiveFlag();
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

