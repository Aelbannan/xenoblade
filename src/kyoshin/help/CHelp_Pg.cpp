#include "kyoshin/help/CHelp_Pg.hpp"
#include "kyoshin/cf/CBattleManager.hpp"

namespace cf {
int CHelp_Pg::isTriggered() {
    s32 value = CBattleManager::getInstance()->unk194.gaugeValue;
    return mThreshold <= static_cast<f32>(value);
}
} // namespace cf
