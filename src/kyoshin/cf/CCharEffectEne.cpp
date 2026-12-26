#include <types.h>
#include "kyoshin/cf/CCharEffect.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// name-guess: default effect of each slot, 0 = none. Below 0x200 it is a common effect, from there on effect id - 0x200 of
// the character.
static const u16 sEneEffectIds[cf::CCharEffect::SLOT_COUNT] = {
    0x0079, 0x0051, 0x0065, 0x0201, 0x0202, 0x0203, 0x0204, 0x0205,
    0x0206, 0x020F, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x00A7, 0x00A6, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0055, 0x0056, 0x0057, 0x0052,
    0x0059, 0x0058, 0x0246, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x005A, 0x0054, 0x0053, 0x0000,
};

namespace cf {

CCharEffectEne::CCharEffectEne() {
    mFlags |= FLAG_ENEMY;
}

CfObjectEff* CCharEffectEne::createEffect(u32 idx, s32 id) {
    CfObjectEff* result = nullptr;
    if (id < 0) {
        u16 entry = sEneEffectIds[idx];
        if (entry != 0) {
            if (entry < 0x200) {
                result = static_cast<CfObjectEff*>(CfGameManager::createCommonEffect(entry));
            } else {
                result = mManager->createEffect(entry - 0x200);
            }
        }
    } else {
        result = mManager->createEffect((u32)id);
    }
    return result;
}

} // namespace cf
