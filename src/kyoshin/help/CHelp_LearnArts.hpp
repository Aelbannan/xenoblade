#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
// size: 0xF
class CHelp_LearnArts : public CHelp {
public:
    CHelp_LearnArts(u32 owner, u32 param, s16 wpnTypeCount) : CHelp(owner, param) {
        mWpnTypeCount = wpnTypeCount;
    }

    virtual void reset();
    virtual UNKWORD isTriggered();

    s16 mWpnTypeCount; // 0xC
    u8 mLearnArtsFlag; // 0xE
};

} // namespace cf


// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// CHelpManager singleton is declared (with mLearnArtsFlag @0x16) in
// kyoshin/cf/CHelpManager.hpp; see that header.
UNKWORD hasQuestWindow();
u32 GetItemMulti_IsActiveFlag();
extern "C" void* CtrlObjectParam_GetCharEntry(u32 index);
bool ResTbox_IsCellBitSet(unsigned char* p, int i, int j);

