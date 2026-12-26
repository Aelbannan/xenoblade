#include "kyoshin/help/CHelp_ItemCole.hpp"

#include "kyoshin/cf/CHelpManager.hpp"

namespace cf {
bool CHelp_ItemCole::isTriggered() {
    return cf::CHelpManager::sInstance->mGotCollectible;
}
} // namespace cf
