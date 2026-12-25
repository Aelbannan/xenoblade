#include "kyoshin/help/CHelp_ClosePartyMenu.hpp"
#include "kyoshin/help/CHelp_OpenPartyMenu.hpp"
#include "kyoshin/menu/CMenuPTChangeNotice.hpp"
#include "kyoshin/menu/CMenuPTState.hpp"

namespace cf {

// us-802baf5c
// Returns true if either PTNotice or the party-menu state is active.
int CHelp_OpenPartyMenu::isTriggered() {
    return CMenuPTChangeNotice::isCreated() || CMenuPTState::isCreated();
}

// The party menu and its change notice are closed.
int CHelp_ClosePartyMenu::isTriggered() {
    u32 flag = (!CMenuPTChangeNotice::isCreated() && !CMenuPTState::isCreated()) ? 1 : 0;
    return setSwitch(flag);
}

} // namespace cf
