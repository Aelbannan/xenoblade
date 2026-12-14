#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
// size: 0x10
class CHelp_ArtsSet : public CHelp {
public:
    CHelp_ArtsSet(u32 owner, u32 param, s32 minQueuedFileEventCount) : CHelp(owner, param) {
        mMinQueuedFileEventCount = minQueuedFileEventCount;
    }

    // Help-availability predicate (CHelpManager help-list check): false until
    // the sequence counter (CfGameManager::getQueuedFileEventCount) reaches
    // mMinQueuedFileEventCount (0 disables the gate), then true iff the
    // Arts-Set menu instance exists (CMenuArtsSet_isCreated).
    virtual UNKWORD isTriggered();

    s32 mMinQueuedFileEventCount; // 0xC - name-guess: minimum getQueuedFileEventCount() that arms this help
};
} // namespace cf

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
bool CMenuArtsSet_isCreated();
