#include "kyoshin/help/CHelp_Kizuna.hpp"

#include "kyoshin/cf/CHelpManager.hpp"

namespace cf {
bool CHelp_Kizuna::isTriggered() {
    return cf::CHelpManager::sInstance->mKizunaChanged;
}
} // namespace cf
