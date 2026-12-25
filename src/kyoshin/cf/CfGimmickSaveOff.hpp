#pragma once

#include <types.h>

#include "kyoshin/cf/CfGimmick.hpp"


void CfGimmick_SetNaviOff();
void CfGimmick_ForbidSave();

namespace cf {

// Area in which saving is forbidden, or the navigation is switched off (size 0x88), while the story is between
// S_FLG_MIN and S_FLG_MAX.
class CfGimmickSaveOff : public CfGimmick {
public:
    CfGimmickSaveOff(s32 row);
    virtual ~CfGimmickSaveOff();
    virtual void CfGimmick_Update();

    /* 0x84 */ u32 mNaviOff;       // naviOff: 0 no saving, 1 no navigation, 2 requestLeaveBattle for every enemy
};

} // namespace cf
