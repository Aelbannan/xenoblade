#include "kyoshin/help/CHelp_CloseSysMenu.hpp"
#include "kyoshin/CSystemWindow.hpp"

namespace cf {

int CHelp_CloseSysMenu::isTriggered() {
    return setSwitch(CSystemWindow::getInstance() == 0);
}

} // namespace cf