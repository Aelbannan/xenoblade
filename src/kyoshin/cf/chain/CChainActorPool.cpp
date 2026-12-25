#include "kyoshin/cf/chain/CChainActorPool.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

namespace cf {

void CChainActorPool::resetIndices() {
    mPlayerIndex = 0;
    mEnemyIndex = 0;
}

// Hands out the next free pool slot for @p obj: party members (flag bit 1)
// come from the 3 player slots, enemies (bit 2) from the 56 enemy slots. The
// cursor skips slots still bound to a battle object, wrapping at the end.
CChainActor* CChainActorPool::allocActor(CfObjectActor* obj) {
    if (obj->mKindFlags & cf::CfObject::KIND_PC) {
        while (mPlayerActors[mPlayerIndex].mObj != nullptr) {
            if (++mPlayerIndex >= 3) {
                mPlayerIndex = 0;
            }
        }
        mPlayerActors[mPlayerIndex].attach(obj);
        return &mPlayerActors[mPlayerIndex];
    }
    if (obj->mKindFlags & cf::CfObject::KIND_ENE) {
        while (mEnemyActors[mEnemyIndex].mObj != nullptr) {
            if (++mEnemyIndex >= 0x38) {
                mEnemyIndex = 0;
            }
        }
        mEnemyActors[mEnemyIndex].attach(obj);
        return &mEnemyActors[mEnemyIndex];
    }
    return nullptr;
}

} // namespace cf
