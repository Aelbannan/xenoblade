#include "kyoshin/help/CHelp_CloseSysMenu.hpp"
#include "kyoshin/CSystemWindow.hpp"

namespace cf {

bool CHelp_CloseSysMenu::isTriggered() {
    return setSwitch(CSystemWindow::getInstance() == nullptr);
}

} // namespace cf