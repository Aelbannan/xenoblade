#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"  // mModel -> CScnItemModel slot-name source
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include <stdlib.h> // atoi

#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include <cstdlib>

// The impl of a map object, with its effect table and its exchangeable parts.

void cf::CfObjectImplObj::init() {
    CfObjectImplMove::init();
    getCharEffect()->init(mMoveObject, mActor);
}

cf::CCharEffect* cf::CfObjectImplObj::getCharEffect() {
    return &mEffect;
}

void cf::CfObjectImplObj::addModelCallback() {
    CfObjectImplMove::addModelCallback();
    mPartsChange.setModel(0, mMoveObject->mModel);
}

void cf::CfObjectImplObj::showPart(u32 idx) {
    mPartsChange.setPartVisible(idx, 1);
}

void cf::CfObjectImplObj::updateBattle() {}

// Both requests start the effect in SLOT_OBJ; the name may be the number of the effect to use.
void cf::CfObjectImplObj::onRequest(CActParamAnim* src, const ActParamRequestRec* rec) {
    if (src != mMoveObject->mTarget[0]) {
        return;
    }
    u8 mode = rec->mMode;
    if (mode == ActParamRequestRec::REQUEST_OBJ_EFFECT_A) {
        mMoveObject->startEffect(cf::CCharEffect::SLOT_OBJ, nullptr, rec->getNumber(-1), 0, 0);
    } else if (mode == ActParamRequestRec::REQUEST_OBJ_EFFECT_B) {
        mMoveObject->startEffect(cf::CCharEffect::SLOT_OBJ, nullptr, rec->getNumber(-1), 0, 0);
    }
}

cf::CfObjectImplObj::~CfObjectImplObj() {}
