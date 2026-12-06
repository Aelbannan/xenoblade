#include "kyoshin/help/CHelp_CloseQuestMenu.hpp"

namespace cf {

UNKWORD CHelp_CloseQuestMenu::isTriggered() {
    return setSwitch(hasQuestWindow() == 0);
}

} // namespace cf