#pragma once

#include <types.h>
#include "kyoshin/cf/object/CfObjectMove.hpp"

namespace cf {
    class CfObjectPc;
}

// The PC that the object is, null for all others.
cf::CfObjectPc* getCfObjectPc(cf::CfObject* obj);

namespace cf {
    // 0x71C CfObjectMove base (mShownTransparency at 0x718-0x71B) + u16 mPendingMoveId
    // This TU owns __vt__Q22cf11CfObjectObj and its RTTI (key function:
    // the out-of-line virtual destructor).
    class CfObjectObj : public CfObjectMove {
    public:
        //0x0: vtable 1
        //0x0-71C: CfObjectMove (mShownTransparency is the base's last field)

        // Slot 0x48, empty.
        virtual void loadRow();
        int initialize(CfObjectImpl* impl);
        // name-guess (slot 0x60): update. Runs the move update, then flushes a
        // pending helper id.
        virtual void update();

        CfObjectObj();
        virtual ~CfObjectObj();

        int setup(u32 flagA, u32 flagB);
        void setMoveId(u16 id);

        //0x71C helper field (first field past the 0x71C base)
        u16 mPendingMoveId; // motion that setMoveId keeps until the object is ready
    };
}

