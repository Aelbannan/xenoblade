#include "kyoshin/help/CHelp_CloseQuestMenu.hpp"
#include "kyoshin/CQuestWindow.hpp"

namespace cf {

bool CHelp_CloseQuestMenu::isTriggered() {
    return setSwitch(!hasQuestWindow());
}

} // namespace cf