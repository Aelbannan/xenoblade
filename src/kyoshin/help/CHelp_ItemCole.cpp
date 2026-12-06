#include "kyoshin/help/CHelp_ItemCole.hpp"

#include "kyoshin/cf/CHelpManager.hpp"

namespace cf {
UNKWORD CHelp_ItemCole::isTriggered() {
    return cf::CHelpManager::sInstance->mField14;
}
} // namespace cf
