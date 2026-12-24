#include "kyoshin/cf/chain/UnkClass_8027AD70.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

namespace cf {

void UnkClass_8027AD70::resetIndices() {
    mPlayerIndex = 0;
    mEnemyIndex = 0;
}

// Hands out the next free pool slot for @p obj: party members (flag bit 1)
// come from the 3 player slots, enemies (bit 2) from the 56 enemy slots. The
// cursor skips slots still bound to a battle object, wrapping at the end.
CChainActor* UnkClass_8027AD70::allocActor(CfObjectActor* obj) {
    if (obj->mKindFlags & cf::CfObject::KIND_PC) {
        while (mPlayerActors[mPlayerIndex].unk0 != 0) {
            if (++mPlayerIndex >= 3) {
                mPlayerIndex = 0;
            }
        }
        mPlayerActors[mPlayerIndex].attach(obj);
        return &mPlayerActors[mPlayerIndex];
    }
    if (obj->mKindFlags & cf::CfObject::KIND_ENE) {
        while (mEnemyActors[mEnemyIndex].unk0 != 0) {
            if (++mEnemyIndex >= 0x38) {
                mEnemyIndex = 0;
            }
        }
        mEnemyActors[mEnemyIndex].attach(obj);
        return &mEnemyActors[mEnemyIndex];
    }
    return 0;
}

} // namespace cf
