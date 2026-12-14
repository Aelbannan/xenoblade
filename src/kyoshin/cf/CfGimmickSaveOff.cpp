// CfGimmickSaveOff - save point gimmick

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGimmickSaveOff.hpp"
#include "kyoshin/cf/CtrlMoveEne.hpp"
#include "kyoshin/cf/CtrlEnemy.hpp"


cf::CfGimmickSaveOff::CfGimmickSaveOff(s32 row) {
    field_82 = 8;

    UnkClass_8003AA34* mgr = (UnkClass_8003AA34*)Bdat_GetTable_AA34();
    BdatFileData* holder = ::cf::CfBdat::spCurGimSvOffFileData;
    field_64 = (u16)row;

    LoadBdatAreaPos(&field_04.x, mgr, &holder);
    LoadBdatAreaExtents(&mCollider, mgr, &holder);
    LoadBdatAreaRotation(&field_10.x, mgr, &holder);

    // Read three bdat string cells (the cells are string pointers); lower
    // 16 bits go into the u16 bounds, the low byte into the type.
    // Byte offsets into the pointer table (gGimmickBdatColumns is void*[]).
    u8* colTab = (u8*)gGimmickBdatColumns;
    u32 vMin = getBdatStringColumnValue(holder, *(const char**)(colTab + 0x34), row);
    field_6C = *(u16*)&vMin;
    u32 vMax = getBdatStringColumnValue(holder, *(const char**)(colTab + 0x38), row);
    field_6E = *(u16*)&vMax;
    u32 vType = getBdatStringColumnValue(holder, "naviOff", row);
    mType = *(u8*)&vType;

    CfGimmick_UpdateColliderMatrix();
}

cf::CfGimmickSaveOff::~CfGimmickSaveOff() {}

// State machine tick: optional range gate on the game-manager counter,
// then dispatch through the state jump table, then act on mType.
void cf::CfGimmickSaveOff::CfGimmick_Update() {
    if (field_6E != 0) {
        u32 count = cf::CfGameManager::getQueuedFileEventCount();
        if (field_6C > count || count > field_6E) {
            return;
        }
    }

    // State dispatch via jumptable_eu_80535830 (5 case handlers); a zero
    // handler result returns early (retail checks the dispatched call's r3).
    int dispatchResult =
        jumptable_eu_80535830[mCollider.kind](&mCollider, &gGimmickAnchorPoint, &field_04);
    if (dispatchResult == 0) {
        return;
    }

    if ((s32)mType == 2) {
        // Mark the move controller (CtrlEnemy +0x84) of every fight-list
        // entry's current target steady.
        reslist<cf::CfObject*>* list = getReslistB48();
        _reslist_node<cf::CfObject*>* entry = list->mStartNodePtr->mNext;
        while (entry != list->mStartNodePtr) {
            cf::CtrlEnemy* target = static_cast<cf::CtrlEnemy*>(entry->mItem->CfObject_getCurrentTarget());
            if (target != NULL) {
                ((cf::CtrlMoveEne*)target->mSub84)->markActiveSteady();
            }
            entry = entry->mNext;
        }
    } else if ((s32)mType == 1) {
        CfGimmick_SetGlobalFlag200000();
    } else {
        CfGimmick_SetGlobalFlag8();
    }
}
