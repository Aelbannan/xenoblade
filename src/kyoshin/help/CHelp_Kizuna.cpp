#include "kyoshin/help/CHelp_Kizuna.hpp"

#include "kyoshin/cf/CHelpManager.hpp"

namespace cf {
UNKWORD CHelp_Kizuna::isTriggered() {
    return cf::CHelpManager::sInstance->mField15;
}
} // namespace cf
