#pragma once

#include <types.h>

#include "kyoshin/cf/CfGimmick.hpp"


namespace cf {

// Area in which something is forbidden (size 0x88) while the story is between S_FLG_MIN and S_FLG_MAX.
class CfGimmickSaveOff : public CfGimmick {
public:
    // name-guess: values of mNaviOff.
    enum AreaKind {
        AREA_NO_SAVING = 0,
        AREA_NO_NAVIGATION = 1,
        AREA_NO_BATTLE = 2 // every enemy leaves the battle
    };

    CfGimmickSaveOff(s32 row);
    virtual ~CfGimmickSaveOff();
    virtual void update();

    /* 0x84 */ u32 mNaviOff;       // naviOff: AreaKind
};

} // namespace cf
