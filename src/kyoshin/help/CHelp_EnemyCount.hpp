#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {

// Circular linked-list node returned by getReslistC08; mNext is a pointer at +0x0.
struct CHelp_EnemyListNode {
    CHelp_EnemyListNode* mNext; // 0x0
};

// Container returned by getReslistC08; the sentinel head lives at +0x4.
struct CHelp_EnemyList {
    u8* field_0x0;        // 0x0
    CHelp_EnemyListNode* mHead; // 0x4
};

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
cf::CHelp_EnemyList* getReslistC08();
