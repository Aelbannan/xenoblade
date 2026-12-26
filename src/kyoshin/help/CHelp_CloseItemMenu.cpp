#include "kyoshin/help/CHelp_CloseItemMenu.hpp"
#include "kyoshin/menu/CMenuGetItemMulti.hpp"

namespace cf {

// The window with the items that were received has closed.
bool CHelp_CloseItemMenu::isTriggered() {
    return setSwitch(!CMenuGetItemMulti::isActive());
}

} // namespace cf
