#pragma once

#include <types.h>
#include "kyoshin/cf/object/IObjectInfo.hpp"
#include "kyoshin/ObjListAccess.hpp"

namespace cf {
    class CChainActor;
    class CfObjectActor;

    //size: 0xC
    class CChainEffect : public IObjectInfo {
    public:
        CChainEffect();
        virtual void releaseEffect(CfObjectEff* eff);
        virtual ~CChainEffect() {}

        // Forgets the effect without ending it.
        void clearLink();
        // Ends the effect.
        void teardownLink();
        // Starts effect `effectId` on `from`, pointing at `to` (on != 0), or ends the running one.
        void bindLink(int on, int effectId, CChainActor* from, CChainActor* to, int soundId);
        // Ends the effect when it points at object `obj`.
        void unlinkOnOwnerMatch(u32 obj);

        CfObjectEff* mEffect; // 0x4 running effect; its mListener points back here
        CChainActor* mNext;   // 0x8 actor the effect points at
    };
}

cf::CfObjectEff* chainResolveMemberPtr(u32 cls, cf::CfObjectActor* actor);
cf::CfObjectEff* chainResolveMemberFromSrc(u32 cls, cf::CChainActor* src);
int chainUnbindMatchingObjects(s32 id, u32 p2);


// TU-private imports for kyoshin/cf/chain/CChainEffect.cpp (moved out of the public
// CChainEffect.hpp, which keeps the classes).

// Cross-TU C-ABI imports. These retail symbols are emitted unmangled, so they
// are declared with C linkage (matches the C-linkage import blocks used across
// the codebase). getInstance is a plain global C++ function whose retail
// symbol already carries the MWCC `__Fv` mangle, so it is left as-is.
cf::CfObjectEff* getObjectEff(cf::CfObject* object);
class UnkClass_805764CC;
// Plain global C++ callee (retail symbol getInstance__Fv); canonical
// declaration lives in the owning code_800B06A4.hpp.
UnkClass_805764CC* getInstance(void);
