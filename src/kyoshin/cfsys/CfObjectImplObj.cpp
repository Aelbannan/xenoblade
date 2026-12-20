#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"  // mSubObj98 -> CScnItemModel slot-name source
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include <stdlib.h> // atoi

#include "kyoshin/cfsys/CfObjectImplObj.hpp"

// Object-kind move implementation: a CfObjectImplMove with the Obj effect
// table at +0x68 and a CPartsChange at +0x368.

void cf::CfObjectImplObj::initFields() {
    CfObjectImplMove::initFields();
    getCharEffect()->init(mDriver, mActor);
}

cf::CCharEffect* cf::CfObjectImplObj::getCharEffect() {
    return &mEffect;
}

// After the base pushes the event id, point the parts-change table at the
// driver's +0x98 event object.
void cf::CfObjectImplObj::pushEventId() {
    CfObjectImplMove::pushEventId();
    mPartsChange.ResolveSlotNames(0, mDriver->mSubObj98);
}

extern "C" void ObjImplSyncSlotState(cf::CfObjectImplObj* impl, u32 idx) {
    impl->mPartsChange.SyncSlotState(idx, 1);
}

void cf::CfObjectImplObj::onBattleChange() {}

// Requests addressed to this driver with mode 0x10 or 0x11 carry a digit
// ('0'-'9', else -1) that is forwarded as driver command 0x23.
void cf::CfObjectImplObj::dispatchRequest(void* src, const CfMoveReqParam* param) {
    if (src != mDriver->mTarget[0]) {
        return;
    }
    u8 mode = param->field_A;
    if (mode == CfMoveReqParam::CF_MOVE_REQUEST_MODE_OBJ_ATTACH_23_A) {
        u8 c = param->field_1C[0];
        int val = -1;
        if ((u8)(c - '0') <= 9) {
            val = atoi(param->field_1C);
        }
        mDriver->CfObjectMove_attachEffectSlot(0x23, 0, val, 0, 0);
    } else if (mode == CfMoveReqParam::CF_MOVE_REQUEST_MODE_OBJ_ATTACH_23_B) {
        u8 c = param->field_1C[0];
        int val = -1;
        if ((u8)(c - '0') <= 9) {
            val = atoi(param->field_1C);
        }
        mDriver->CfObjectMove_attachEffectSlot(0x23, 0, val, 0, 0);
    }
}

cf::CfObjectImplObj::~CfObjectImplObj() {}
