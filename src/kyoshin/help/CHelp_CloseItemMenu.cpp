#include "kyoshin/help/CHelp_CloseItemMenu.hpp"

namespace cf {

// Arms the close-item-menu help switch (CHelpSwitch::setSwitch) with
// "item-get menu not open": GetItemMulti_IsActiveFlag reports the live get-item-multi
// object, so the switch is set while no block condition is active.
UNKWORD CHelp_CloseItemMenu::isTriggered() {
    return setSwitch(GetItemMulti_IsActiveFlag() == 0);
}

} // namespace cf
