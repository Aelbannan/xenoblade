#include "kyoshin/help/CHelp_Pg.hpp"
#include "kyoshin/cf/CBattleManager.hpp"

namespace cf {
bool CHelp_Pg::isTriggered() {
    s32 value = CBattleManager::getInstance()->mPartyGauge.gaugeValue;
    return mThreshold <= static_cast<f32>(value);
}
} // namespace cf
