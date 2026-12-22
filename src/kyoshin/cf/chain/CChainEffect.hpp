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

        // Clears the two link words (+0x04/+0x08).
        void clearLink();
        // Unbinds the current link, then clears.
        void teardownLink();
        // Binds (a != 0) the effect to the resolved owner/target, or tears the
        // current link down (a == 0).
        void bindLink(int a, int b, CChainActor* c, CChainActor* d, int e);
        // Unbinds the effect when its owner is @p obj.
        void unlinkOnOwnerMatch(u32 obj);

        //0x0: vtable
        //0x0-4: IObjectInfo
        CfObjectEff* unk4;   // bound effect (its mFieldB0 points back here)
        CChainActor* unk8;   // linked chain actor (owner of the bound effect)
    };
}

// Real C++ linkage helpers defined in CChainEffect.cpp (retail symbols carry
// these manglings). Callers include this owning header instead of keeping
// per-TU extern "C" copies.
void* chainResolveMemberPtr(u32 cls, cf::CfObjectActor* actor);
void* chainResolveMemberFromSrc(u32 cls, cf::CChainActor* src);
int chainUnbindMatchingObjects(s32 id, u32 p2);


// ---------------------------------------------------------------------------
// Effect linkage / registry shapes (global scope members of this TU).
// ---------------------------------------------------------------------------

// Singleton chain manager returned by getReslistBE8.
struct CChainManager {
    u32 field_00;                        //0x0
    struct CChainNode* field_04;         //0x4: head of circular node list
};

// Node in the manager's circular list.
struct CChainNode {
    struct CChainNode* field_00;         //0x0: next
    u32 field_04;                        //0x4
    void* field_08;                      //0x8: object pointer
};

// TU-private imports for kyoshin/cf/chain/CChainEffect.cpp (moved out of the public
// CChainEffect.hpp, which keeps the classes).

// Cross-TU C-ABI imports. These retail symbols are emitted unmangled, so they
// are declared with C linkage (matches the C-linkage import blocks used across
// the codebase). getInstance is a plain global C++ function whose retail
// symbol already carries the MWCC `__Fv` mangle, so it is left as-is.
extern "C" {

// Canonical signature from the definition in code_800B06A4.cpp.

// Definition (code_800B06A4.cpp) returns the raw manager pointer with C linkage.


}
void* CollObjHasFlag64Bit5(void* param);
class UnkClass_805764CC;
// Plain global C++ callee (retail symbol getInstance__Fv); canonical
// declaration lives in the owning code_800B06A4.hpp.
UnkClass_805764CC* getInstance(void);
