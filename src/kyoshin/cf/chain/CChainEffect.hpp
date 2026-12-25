#pragma once

#include <types.h>
#include "kyoshin/cf/object/IObjectInfo.hpp"
#include "kyoshin/ObjListAccess.hpp"
#include "kyoshin/code_800B06A4Api.hpp"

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

cf::CfObjectEff* getObjectEff(cf::CfObject* object);
class UnkClass_805764CC;
