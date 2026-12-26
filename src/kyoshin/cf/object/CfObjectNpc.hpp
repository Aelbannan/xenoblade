#pragma once

#include <types.h>
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"

#include "kyoshin/plugin/ocBdat.hpp"


namespace cf {
    // size: 0x724
    class CfObjectNpc : public CfObjectMove {
    public:
        // name-guess: the values of column icon_type with a known meaning. An NPC with 9 can not be talked to.
        enum IconType {
            ICON_TYPE_EXCHANGE = 2, // exchanges items
            ICON_TYPE_SHOP = 3
        };

        // isHuman: with all files of a character (CfResPcImpl) or only the model (CfResReloadImpl).
        CfObjectNpc(int isHuman);
        virtual ~CfObjectNpc();                       //0x54

        virtual int initialize(CfObjectImpl* impl);       //0x58 (initialise NPC flags)
        virtual void update();      //0x60 (per-frame dialogue update)
        virtual void loadRow();  //0x48 (load NPC BDAT params)

        virtual void loadIconType();                  //0x224
        virtual int getIconType();  // 0x228
        virtual int getRltMeet();                     //0x22C (callers use the full word: no extsh)

        // 0x0-718: CfObjectMove

        u8  mIconType;    // 0x71C IconType, column icon_type
        u8  pad_71D;      // 0x71D - alignment padding
        s16 mRltMeet;     // 0x71E - relationship meet value, -1 = uninitialized
        f32 mTimer;       // 0x720 - timer for NPC dialogue trigger
    };
}
