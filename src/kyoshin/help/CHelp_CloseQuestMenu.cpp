#include "kyoshin/help/CHelp_CloseQuestMenu.hpp"

namespace cf {

int CHelp_CloseQuestMenu::isTriggered() {
    return setSwitch(hasQuestWindow() == 0);
}

} // namespace cf