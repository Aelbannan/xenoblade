// Decompiled TU for kyoshin/help/CHelp_ClosePartyMenu.

#include "kyoshin/help/CHelp_ClosePartyMenu.hpp"
#include "kyoshin/help/CHelp_OpenPartyMenu.hpp"
#include "kyoshin/menu/CMenuPTChangeNotice.hpp"
#include "kyoshin/menu/CMenuPTState.hpp"

namespace cf {

// us-802baf5c
// Returns true if either PTNotice or the party-menu state is active.
UNKWORD CHelp_OpenPartyMenu::isTriggered() {
    return CMenuPTChangeNotice::isCreated() || CMenuPTState::isCreated();
}

// us-802bafa4
// Calls setSwitch (vtable +0x1C) with 1 (true) only if both CMenuPTChangeNotice::isCreated and CMenuPTState::isCreated
// return zero; otherwise 0.
UNKWORD CHelp_ClosePartyMenu::isTriggered() {
    u32 flag = (!CMenuPTChangeNotice::isCreated() && !CMenuPTState::isCreated()) ? 1 : 0;
    return setSwitch(flag);
}

} // namespace cf
