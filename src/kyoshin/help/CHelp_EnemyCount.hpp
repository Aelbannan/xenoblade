#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"
#include "kyoshin/ObjListAccess.hpp"

namespace cf {

class CHelp_EnemyCount : public CHelp {
public:
    CHelp_EnemyCount(u32 owner, u32 param) : CHelp(owner, param) {
        unkC = 0;
    }

    virtual void reset();
    virtual UNKWORD isTriggered();

    s32 unkC; // 0xC
    u32 unk10; // 0x10
};
} // namespace cf

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
