#include "kyoshin/help/CHelp_EnemyEnable.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/CfGimmick.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"


namespace cf {

// Whether every enemy is ready.
bool CHelp_EnemyEnable::isTriggered() {
    reslist<cf::CfObject*>* list = getEneObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        CfObjectEne* obj = getObjectEne(*it);
        if (!obj->isReady()) {
            return false;
        }
    }

    return true;
}

} // namespace cf