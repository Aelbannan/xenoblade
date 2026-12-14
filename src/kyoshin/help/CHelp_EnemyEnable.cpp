#include "kyoshin/help/CHelp_EnemyEnable.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/CfGimmick.hpp"
#include "kyoshin/ObjListAccess.hpp"


namespace cf {

// Active-state gate used by the Help subsystem: returns true only when every
// currently-spawned object reports its "enable" flag (the sub-object's vtable
// slot 0x74) as set. Walks the enemy reslist.
UNKWORD CHelp_EnemyEnable::isTriggered() {
    reslist<cf::CfObject*>* list = getReslistB48();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        CfObjectEne* obj = getEffOwner__(*it);
        if (!obj->CfObject_isMoveActiveNow()) {
            return false;
        }
    }

    return true;
}

} // namespace cf