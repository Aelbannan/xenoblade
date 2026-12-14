#pragma once

#include <types.h>
#include "kyoshin/cf/object/CfObjectMove.hpp"

namespace cf {
    class CfObjectPc;
}

// Find the containing CfObjectPc for a CfObjectMove subobject (global scope:
// retail getCfObjectPc__FPQ22cf12CfObjectMove).
cf::CfObjectPc* getCfObjectPc(cf::CfObjectMove* objMove);

namespace cf {
    // 0x71C CfObjectMove base (mField718 at 0x718-0x71B) + u16 field_71C
    // This TU owns __vt__Q22cf11CfObjectObj and its RTTI (key function:
    // the out-of-line virtual destructor).
    class CfObjectObj : public CfObjectMove {
    public:
        //0x0: vtable 1
        //0x0-71C: CfObjectMove (mField718 is the base's last field)

        // name-guess (slot 0x48, retail empty): reset.
        virtual void CObjectParam_UnkVirtualFunc4();
        int CfObject_initialize(CfObjectImpl* impl);
        // name-guess (slot 0x60): update. Runs the move update, then flushes a
        // pending helper id.
        virtual void CfObject_UnkVirtualFunc4();

        CfObjectObj();
        virtual ~CfObjectObj();

        int setup(u32 flagA, u32 flagB);
        void setMoveId(u16 id);

        //0x71C helper field (first field past the 0x71C base)
        u16 field_71C;
    };
}

// C-ABI import (retail unmangled name): ObjImplSyncSlotState dispatches a helper
// id on the +0x38 sub-object (ABI void* - shared with CfObjectImplObj stub).
extern "C" void ObjImplSyncSlotState(void* self, u16 id);