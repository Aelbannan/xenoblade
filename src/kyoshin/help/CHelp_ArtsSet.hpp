#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
// size: 0x10
class CHelp_ArtsSet : public CHelp {
public:
    CHelp_ArtsSet(u32 seenFlag, u32 tutorialId, s32 minScenario) : CHelp(seenFlag, tutorialId) {
        mMinScenario = minScenario;
    }

    // Help-availability predicate (CHelpManager help-list check): false until
    // the sequence counter (CfGameManager::getQueuedFileEventCount) reaches
    // mMinScenario (0 disables the gate), then true iff the
    // Arts-Set menu instance exists (CMenuArtsSet::isCreated).
    virtual int isTriggered();

    s32 mMinScenario; // 0xC - name-guess: minimum getQueuedFileEventCount() that arms this help
};
} // namespace cf

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
