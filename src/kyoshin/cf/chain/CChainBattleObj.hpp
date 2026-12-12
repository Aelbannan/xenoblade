#pragma once

#include <types.h>

// Helper types for the battle objects the chain code reaches through its
// actors. Split out of CChainTimer.hpp so the chain headers can share them
// without defining CChainTimer ahead of CChainMember: MWCC emits a TU's weak
// vtables in reverse class-definition order, and retail CChain.o holds
// CChainChance, CChainTimer, CChainMember, CChainActor in that order.
namespace cf {
    class CArtsSet;
    class CArtsParam;
    class CChainVoiceRes;

    // The chain code's battle objects are cf::CfObjectActor (CActorParam at
    // +0x0 with CBattleState at +0x8, CAIAction at +0x3380, CfObjectMove at
    // +0x3E9C); the former CChainBattleObj / CChainSub4 / CChainSub8 /
    // CChainVoiceSub vtable mirrors are gone. Headers only forward-declare the
    // actor (CfObjectActor.hpp cannot be pulled into every CBattleManager.hpp
    // includer); the TUs that dereference it include CfObjectActor.hpp.
    class CfObjectActor;

    // u16 arts id at +0x48 of the holder behind CChainAction::field_50.
    class CChainArtsId {
    public:
        u8 _pad0[0x48];
        u16 field_48;           // 0x48
    };

    // Word holder behind CfObjectMove::mTarget[0] (+0x3F60 of the actor):
    // u32 flags at +0x4EC.
    class CChainField3F60 {
    public:
        u8 _pad[0x4EC];
        u32 field_4EC; // 0x4EC
    };
}
