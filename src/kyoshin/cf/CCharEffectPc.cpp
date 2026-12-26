#include <types.h>
#include "kyoshin/cf/CCharEffect.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// name-guess: default effect of each slot, numbered as sEneEffectIds.
static const u16 sPcEffectIds[cf::CCharEffect::SLOT_COUNT] = {
    0x007B, 0x0051, 0x0065, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x020B, 0x020B, 0x0215, 0x0215, 0x0229, 0x0229,
    0x0000, 0x00A7, 0x00A6, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0055, 0x0056, 0x0057, 0x0052,
    0x0059, 0x0058, 0x0000, 0x0000, 0x0000, 0x0031, 0x0000, 0x0000,
    0x005A, 0x0054, 0x0053, 0x0000,
};

namespace cf {

CfObjectEff* CCharEffectPc::createEffect(u32 idx, s32 id) {
    CfObjectEff* obj = nullptr;
    if (id < 0) {
        u16 entry = sPcEffectIds[idx];
        if (entry != 0) {
            if (entry < 0x200) {
                obj = static_cast<CfObjectEff*>(CfGameManager::createCommonEffect(entry));
                if (obj != nullptr) {
                    obj->setCaster(mManager, nullptr);
                }
            } else {
                obj = mManager->createEffect(entry - 0x200);
            }
        }
    } else {
        obj = mManager->createEffect((u32)id);
    }
    return obj;
}

// Sets up a new effect for a party member. The slots of the weapons and the attach points 2 and 3 tie it to a weapon.
void CCharEffectPc::applyEffect(CfObjectEff* eff, u32 idx, u32 flags) {
    IEffectAct* act;
    if (mManager->mModel == nullptr) return;
    u32 lock = (flags >> 7) & 1;
    u32 point = flags & 0x7F;
    act = nullptr;
    CfObjectActor* actor = static_cast<CfObjectActor*>(mManager);
    CScnItemModel* model = nullptr;
    if (idx == SLOT_WEAPON_A || idx == SLOT_WEAPON_A_2 || idx == SLOT_WEAPON_A_3 || idx == SLOT_STANCE || point == 2) {
        model = actor->mWeaponModels[0];
    } else if (idx == SLOT_WEAPON_B || idx == SLOT_WEAPON_B_2 || idx == SLOT_WEAPON_B_3 || point == 3) {
        model = actor->mWeaponModels[1];
    }
    if (model != nullptr) {
        act = model->getEffectAct();
    }
    eff->setCaster(mManager, act);
    eff->setScaleLocked(lock);
    eff->setScale(&mManager->mModel->mScale);
    eff->setPlaySpeed(mManager->mModel->getAnimSpeed());
}

} // namespace cf
