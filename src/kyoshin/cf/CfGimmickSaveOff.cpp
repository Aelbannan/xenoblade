#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/harness_catalog.hpp"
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

    // Read three bdat string cells (the cells are string pointers); lower
    // 16 bits go into the u16 bounds, the low byte into the type.
    mStoryMin = getBdatStringColumnValue(holder, gGimmickBdatColumns[13], row).h;
    mStoryMax = getBdatStringColumnValue(holder, gGimmickBdatColumns[14], row).h;
    mNaviOff = getBdatStringColumnValue(holder, "naviOff", row).b;

    CfGimmick_UpdateColliderMatrix();
}

cf::CfGimmickSaveOff::~CfGimmickSaveOff() {}

void cf::CfGimmickSaveOff::CfGimmick_Update() {
    if (mStoryMax != 0) {
        u32 count = cf::CfGameManager::getStoryProgress();
        if (mStoryMin > count || count > mStoryMax) {
            return;
        }
    }

    int dispatchResult =
        gGimmickCheckers[mCollider.kind](&mCollider, &gGimmickPlayerPos, &mPos);
    if (dispatchResult == 0) {
        return;
    }

    if ((s32)mNaviOff == 2) {
        reslist<cf::CfObject*>* list = getEneObjList();
        _reslist_node<cf::CfObject*>* entry = list->mStartNodePtr->mNext;
        while (entry != list->mStartNodePtr) {
            cf::CtrlEnemy* target = static_cast<cf::CtrlEnemy*>(entry->mItem->getController());
            if (target != NULL) {
                target->mMove.requestLeaveBattle();
            }
            entry = entry->mNext;
        }
    } else if ((s32)mNaviOff == 1) {
        CfGimmick::setNaviOff();
    } else {
        CfGimmick::forbidSave();
    }
}
