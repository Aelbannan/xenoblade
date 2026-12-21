#pragma once

#include <types.h>

namespace cf { class CfObjectActor; }

// Result record filled by CfCmd_PickChain (code_8018F8D8.cpp). Lives at
// CfObjectImplPc+0x368 (mChainPick); CAIAction and CtrlRemote hand it in.
struct CfChainPickResult {
    // Reset order (+0x4, +0x8, +0xC, +0x0) is the retail store order in the
    // CfObjectImplPc ctor and its battle-change case 27.
    void reset() {
        mResult = 0;
        mVisionPick = 0;
        mTarget = 0;
        mField0 = 0;
    }

    u32 mField0;                  // +0x0 (caller-owned, untouched by the pick)
    s32 mResult;                  // +0x4 selected mode (CfObjectImplPc::BattleState; 0 = none)
    s32 mVisionPick;              // +0x8 1 when the vision pick (mode 4) won (signed: cmpwi)
    cf::CfObjectActor* mTarget;   // +0xC chosen candidate
};

extern "C" int CfCmd_PickChain(CfChainPickResult* result, cf::CfObjectActor* actor, u32 mode,
                               cf::CfObjectActor* filter);
