#include "kyoshin/help/CHelp_CloseSysMenu.hpp"

namespace cf {

UNKWORD CHelp_CloseSysMenu::isTriggered() {
    return setSwitch(SysWinGetSingleton() == 0);
}

} // namespace cf