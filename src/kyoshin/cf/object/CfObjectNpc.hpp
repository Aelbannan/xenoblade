#pragma once

#include <types.h>
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"

#include "kyoshin/plugin/ocBdat.hpp"

u32 CfRes_getAllocHandle();

namespace cf {
    // size: 0x724
    class CfObjectNpc : public CfObjectMove {
    public:
        // heapFlag selects the resource-impl child allocated into +0xB0
        // (1 => CfResPcImpl, 0 => CfResReloadImpl); passed by the spawner.
        CfObjectNpc(int heapFlag);
        virtual ~CfObjectNpc();                       //0x54

        virtual int initialize(CfObjectImpl* impl);       //0x58 (initialise NPC flags)
        virtual void update();      //0x60 (per-frame dialogue update)
        virtual void CObjectParam_loadRow();  //0x48 (load NPC BDAT params)

        virtual void loadIconType();                  //0x224
        virtual int getIconType();                    //0x228 (retail callers compare the full word)
        virtual int getRltMeet();                     //0x22C (callers use the full word: no extsh)

        // 0x0-718: CfObjectMove

        u8  mIconType;    // 0x71C - NPC icon type (from BDAT icon_type column)
        u8  pad_71D;      // 0x71D - alignment padding
        s16 mRltMeet;     // 0x71E - relationship meet value, -1 = uninitialized
        f32 mTimer;       // 0x720 - timer for NPC dialogue trigger
    };
}
