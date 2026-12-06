#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
// size: 0x10
class CHelp_ArtsSet : public CHelp {
public:
    CHelp_ArtsSet(u32 owner, u32 param, s32 id) : CHelp(owner, param) {
        unkC = id;
    }

    // Help-availability predicate (CHelpManager help-list check): false until
    // the sequence counter (CfGameManager::getQueuedFileEventCount) reaches unkC, then
    // true iff the Arts-Set menu instance exists (CMenuArtsSet_isCreated).
    virtual UNKWORD isTriggered();

    s32 unkC; // 0xC
};
} // namespace cf

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
bool CMenuArtsSet_isCreated();
