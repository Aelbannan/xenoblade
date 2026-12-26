#include <types.h>
#include "kyoshin/cf/CCharEffect.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// name-guess: default effect of each slot, 0 = none; all are effects of the character.
static const u16 sNpcEffectIds[cf::CCharEffect::SLOT_COUNT] = {
    0x007B, 0x0051, 0x0065, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x00A7, 0x00A6, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0055, 0x0056, 0x0057, 0x0052,
    0x0059, 0x0058, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x005A, 0x0054, 0x0053, 0x0000,
};

namespace cf {

CfObjectEff* CCharEffectNpc::createEffect(u32 idx, s32 id) {
    CfObjectEff* obj = nullptr;
    if (id < 0) {
        u16 entry = sNpcEffectIds[idx];
        if (entry != 0) {
            obj = mManager->createEffect(entry);
        }
    } else {
        obj = mManager->createEffect((u32)id);
    }
    if (obj != nullptr) {
        obj->setCaster(mManager, nullptr);
    }
    return obj;
}

} // namespace cf
