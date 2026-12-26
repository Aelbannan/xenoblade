#include "kyoshin/help/CHelp_CloseQuestMenu.hpp"

namespace cf {

bool CHelp_CloseQuestMenu::isTriggered() {
    return setSwitch(!hasQuestWindow());
}

} // namespace cf