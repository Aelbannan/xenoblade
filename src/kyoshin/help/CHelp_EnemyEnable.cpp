#include "kyoshin/help/CHelp_EnemyEnable.hpp"
#include "kyoshin/cf/CfGimmick.hpp"
#include "kyoshin/ObjListAccess.hpp"

// Resolves a game-object list item into the live object. Retail
// linker name is getEffOwner____FPv (extra empty qualifier); a plain
// getEffOwner(void*) declaration mangles to getEffOwner__FPv and misses.
extern "C" cf::CHelp_EnemyEnableObj* getEffOwner____FPv(void* obj);

namespace cf {

// Active-state gate used by the Help subsystem: returns true only when every
// currently-spawned object reports its "enable" flag (the sub-object's vtable
// slot 0x74) as set. Walks the enemy reslist.
UNKWORD CHelp_EnemyEnable::isTriggered() {
    reslist<cf::CfObject*>* list = getReslistB48();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        CHelp_EnemyEnableObj* obj = getEffOwner____FPv(*it);
        if (!obj->mSub.func74()) {
            return false;
        }
    }

    return true;
}

} // namespace cf