#include "kyoshin/help/CHelp_ArtsAttack.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/CEquipItemBox.hpp"



namespace cf {

bool CHelp_ArtsAttack::isTriggered() {
    CfObjectPc* objPc = getCfObjectPc(CfGameManager::getPlayer(0));

    if (objPc != nullptr) {
        return setSwitch(!objPc->hasActorStatus(ACTOR_STATE_ARTS));
    }

    return false;
}

} // namespace cf
