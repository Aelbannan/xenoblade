#include "kyoshin/help/CHelp.hpp"
#include "kyoshin/CUIWindowManagerApi.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"

namespace cf {

CHelp::CHelp(u32 owner, u32 param) {
    mOwner = owner;
    mParam = param;
}

void CHelp::dispatchHelp() {
    UNKWORD flag = getMenuFlag();
    UNKWORD arg = getMenuArg();
    CUICfManager_queueTutorialMenu(static_cast<u8>(mParam), arg, flag);
    CtrlRemote_SetSharedBit(mOwner, 1);
}

} // namespace cf

// Unmangled retail free function (symbols.txt `CHelp_ForwardPartyNotice`): a C-style
// thunk that tail-jumps to CMenuTutorial::isCreated (the party-change-notice gate).
// CHelpManager.cpp calls it as a bare free function, so C linkage is required
// to emit the unmangled symbol name.
u32 CHelp_ForwardPartyNotice() {
    return CMenuTutorial::isCreated();
}

namespace cf {

// Close/refresh the party menu: UIWin_CreateMenuUpdate(mode 3) on this instance's
// parameter, then re-arms the interface via CtrlRemote_SetSharedBit.
void CHelp::refreshPartyMenu() {
    UIWin_CreateMenuUpdate(3, mParam, 0, 0);
    CtrlRemote_SetSharedBit(mOwner, 1);
}

void CHelpSwitch::reset() {
    mFlag = 1;
}

u32 CHelpSwitch::setSwitch(u32 flag) {
    u32 result = 0;
    u32 prev = mFlag;
    mFlag = static_cast<u8>(flag);
    if (prev == 0) {
        if (flag != 0) {
            result = 1;
        }
    }
    return result;
}

u32 CHelpSwitch::changeSwitch(u8 flag) {
    u8 prev = mFlag;
    mFlag = flag;
    return prev != flag;
}

} // namespace cf
