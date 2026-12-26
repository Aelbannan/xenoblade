#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGimmickSaveOff.hpp"
#include "kyoshin/cf/CtrlMoveEne.hpp"
#include "kyoshin/cf/CtrlEnemy.hpp"


cf::CfGimmickSaveOff::CfGimmickSaveOff(s32 row) {
    mGimmickType = GIMMICK_SAVE_OFF;

    CBdat* mgr = CBdat::getInstance();
    BdatHeader* holder = ::cf::CfBdat::spCurGimSvOffFileData;
    mRowId = (u16)row;

    LoadBdatAreaPos(&mPos.x, mgr, &holder);
    LoadBdatAreaExtents(&mCollider, mgr, &holder);
    LoadBdatAreaRotation(&mRot.x, mgr, &holder);

    mStoryMin = getBdatStringColumnValue(holder, gGimmickBdatColumns[13], row).h;
    mStoryMax = getBdatStringColumnValue(holder, gGimmickBdatColumns[14], row).h;
    mNaviOff = getBdatStringColumnValue(holder, "naviOff", row).b;

    updateColliderMatrix();
}

cf::CfGimmickSaveOff::~CfGimmickSaveOff() {}

void cf::CfGimmickSaveOff::update() {
    if (mStoryMax != 0) {
        u32 progress = cf::CfGameManager::getStoryProgress();
        if (mStoryMin > progress || progress > mStoryMax) {
            return;
        }
    }

    int isInside =
        gGimmickCheckers[mCollider.kind](&mCollider, &gGimmickPlayerPos, &mPos);
    if (isInside == 0) {
        return;
    }

    if ((s32)mNaviOff == AREA_NO_BATTLE) {
        reslist<cf::CfObject*>* list = getEneObjList();
        for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
            cf::CtrlEnemy* target = static_cast<cf::CtrlEnemy*>((*it)->getController());
            if (target != nullptr) {
                target->mMove.requestLeaveBattle();
            }
        }
    } else if ((s32)mNaviOff == AREA_NO_NAVIGATION) {
        CfGimmick::setNaviOff();
    } else {
        CfGimmick::forbidSave();
    }
}
