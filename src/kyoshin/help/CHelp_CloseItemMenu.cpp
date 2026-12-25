#include "kyoshin/help/CHelp_CloseItemMenu.hpp"
#include "kyoshin/menu/CMenuGetItemMulti.hpp"

namespace cf {

// Arms the close-item-menu help switch (CHelpSwitch::setSwitch) with
// "item-get menu not open": CMenuGetItemMulti::isActive reports the live get-item-multi
// object, so the switch is set while no block condition is active.
int CHelp_CloseItemMenu::isTriggered() {
    return setSwitch(CMenuGetItemMulti::isActive() == 0);
}

} // namespace cf
