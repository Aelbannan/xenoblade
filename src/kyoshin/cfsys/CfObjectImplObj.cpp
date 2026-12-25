#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"  // mModel -> CScnItemModel slot-name source
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include <stdlib.h> // atoi

#include "kyoshin/cfsys/CfObjectImplObj.hpp"

// The driver of a map object, with its effect table and its exchangeable parts.

void cf::CfObjectImplObj::initFields() {
    CfObjectImplMove::initFields();
    getCharEffect()->init(mDriver, mActor);
}

cf::CCharEffect* cf::CfObjectImplObj::getCharEffect() {
    return &mEffect;
}

void cf::CfObjectImplObj::addModelCallback() {
    CfObjectImplMove::addModelCallback();
    mPartsChange.setModel(0, mDriver->mModel);
}

void cf::CfObjectImplObj::syncSlotState(u32 idx) {
    mPartsChange.setPartVisible(idx, 1);
}

void cf::CfObjectImplObj::onBattleChange() {}

// Requests addressed to this driver with mode 0x10 or 0x11 carry a digit
// ('0'-'9', else -1) that is forwarded as driver command 0x23.
void cf::CfObjectImplObj::dispatchRequest(CActParamAnim* src, const CfMoveReqParam* param) {
    if (src != mDriver->mTarget[0]) {
        return;
    }
    u8 mode = param->mMode;
    if (mode == CfMoveReqParam::CF_MOVE_REQUEST_MODE_OBJ_ATTACH_23_A) {
        mDriver->startEffect(0x23, nullptr, param->getNumber(-1), 0, 0);
    } else if (mode == CfMoveReqParam::CF_MOVE_REQUEST_MODE_OBJ_ATTACH_23_B) {
        mDriver->startEffect(0x23, nullptr, param->getNumber(-1), 0, 0);
    }
}

cf::CfObjectImplObj::~CfObjectImplObj() {}
