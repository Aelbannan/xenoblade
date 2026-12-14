#include <types.h>
#include "kyoshin/cf/CCharEffect.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

namespace cf {

// name-guess: per-slot effect ids (same encoding as sEneEffectIds).
static const u16 sPcEffectIds[44] = {
    0x007B, 0x0051, 0x0065, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x020B, 0x020B, 0x0215, 0x0215, 0x0229, 0x0229,
    0x0000, 0x00A7, 0x00A6, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0055, 0x0056, 0x0057, 0x0052,
    0x0059, 0x0058, 0x0000, 0x0000, 0x0000, 0x0031, 0x0000, 0x0000,
    0x005A, 0x0054, 0x0053, 0x0000,
};

CfObjectEff* CCharEffectPc::getObj(u32 idx, s32 id) {
    CfObjectEff* obj = nullptr;
    if (id < 0) {
        u16 entry = sPcEffectIds[idx];
        if (entry != 0) {
            if (entry < 0x200) {
                obj = static_cast<CfObjectEff*>(CfGameManager::createNpcActor(entry));
                if (obj != nullptr) {
                    obj->bindPartnerO_(mManager, NULL);
                }
            } else {
                obj = static_cast<CfObjectEff*>(mManager->CfObjectMove_loadResourceById(entry - 0x200));
            }
        }
    } else {
        obj = static_cast<CfObjectEff*>(mManager->CfObjectMove_loadResourceById((u32)id));
    }
    return obj;
}

// Binds a party member's effect: the partner effect act comes from the
// weapon model matching the effect type (right: 0xA/0xC/0xE/0x19 or subtype
// 2, left: 0xB/0xD/0xF or subtype 3).
void CCharEffectPc::applyEffect(CfObjectEff* eff, u32 type, u32 flags) {
    CfObjectMove* mgr;
    CScnItemModel* model;
    IEffectAct* act;
    u32 lock, subtype;
    mgr = mManager;
    if (mgr->mSubObj98 == nullptr) return;
    lock = (flags >> 7) & 1;
    subtype = flags & 0x7F;
    act = 0;
    CfObjectActor* actor = static_cast<CfObjectActor*>(mgr);
    model = nullptr;
    if (type == 0xA || type == 0xC || type == 0xE || type == 0x19 || subtype == 2) {
        model = actor->mField6F8[0];
    } else if (type == 0xB || type == 0xD || type == 0xF || subtype == 3) {
        model = actor->mField6F8[1];
    }
    if (model != nullptr) {
        act = model->vfuncA8();
    }
    eff->bindPartnerO_(mManager, act);
    eff->setEffLockFg_(lock);
    eff->setChild34Sc_(&mManager->mSubObj98->mScale);
    eff->setChildF50G_(simGetLeafDist7B0(mManager->mSubObj98));
}

} // namespace cf
