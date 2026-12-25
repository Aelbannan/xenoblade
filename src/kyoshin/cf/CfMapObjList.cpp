#include "kyoshin/cf/CfMapObjList.hpp"

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfMapMineManager.hpp" // isLiveObject / gmRemoveObject
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/Utility.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

cf::CfMapObjList* cf::CfMapObjList::spInstance;

cf::CfMapObjList::CfMapObjList() {
    spInstance = this;
    memset(mObjects, 0, sizeof(mObjects));
    memset(mStates, 0, sizeof(mStates));
}

// Frees every object.
cf::CfMapObjList::~CfMapObjList() {
    freeSlots();
    spInstance = nullptr;
}

// Frees every object.
void cf::CfMapObjList::freeSlots() {
    // Only a slot in use is cleared.
    for (s32 i = 0; i < 64; i++) {
        if (mObjects[i] != nullptr) {
            if (isLiveObject(mObjects[i]) != 0) {
                gmRemoveObject(mObjects[i]);
                mObjects[i] = nullptr;
            }
            mObjects[i] = nullptr;
            mStates[i] = 0;
        }
    }
}

// Creates and places the object of a row. Positions are stored in 1/10000, rotations in hundredths of a degree, the
// scale in tenths.
void cf::CfMapObjList::spawnRow(int row) {
    // The result is not used.
    CBdat::getInstance();
    BdatHeader* bdat = ::cf::CfBdat::spCurMapObjListFileData;

    u8 model = getBdatStringColumnValue(bdat, "model", row).b;
    u8 motion = getBdatStringColumnValue(bdat, "motion", row).b;
    mObjects[row] = static_cast<cf::CfObjectObj*>(cf::CfGameManager::createObjByKey(model, motion));
    if (mObjects[row] == nullptr) {
        return;
    }

    ml::CVec3 pos;
    pos.x = 0.0001f * (s32)getBdatStringColumnValue(bdat, "posX", row).w;
    pos.y = 0.0001f * (s32)getBdatStringColumnValue(bdat, "posY", row).w;
    pos.z = 0.0001f * (s32)getBdatStringColumnValue(bdat, "posZ", row).w;

    ml::CVec3 rotDeg;
    rotDeg.x = 0.01f * getBdatStringColumnValue(bdat, "rotX", row).s;
    rotDeg.y = 0.01f * getBdatStringColumnValue(bdat, "rotY", row).s;
    rotDeg.z = 0.01f * getBdatStringColumnValue(bdat, "rotZ", row).s;

    u8 ground = getBdatStringColumnValue(bdat, "ground", row).b;
    int gravity = getBdatStringColumnValue(bdat, "gravity", row).b;
    f32 scale = 0.1f * getBdatStringColumnValue(bdat, "scale", row).h;

    ml::CVec3 rot;
    rot.x = ml::math::degToRad(rotDeg.x);
    rot.y = ml::math::degToRad(rotDeg.y);
    rot.z = ml::math::degToRad(rotDeg.z);
    if (ground != 0) {
        mObjects[row]->warpToGround(&pos, 1000.0f);
    } else {
        mObjects[row]->warp(&pos);
    }
    // The position is copied and never used.
    ml::CVec3 curPos = *mObjects[row]->getPosVector();
    mObjects[row]->setRot(&rot);
    mObjects[row]->setObjScale(scale);
    int visible = (gravity == 0);
    mObjects[row]->setGravityOff(visible);
    mObjects[row]->setPosLocked(visible);

    u8 disp = getBdatStringColumnValue(bdat, "disp", row).b;
    cf::CfObject* obj = mObjects[row];
    if (disp != 0) {
        obj->mLoadFlags |= cf::CfObject::LOAD_HIDE_CULLED;
    } else {
        obj->mLoadFlags &= ~cf::CfObject::LOAD_HIDE_CULLED;
    }
}

// Whether the object of `row` is there at this point of the game: the progress of the quest in questCol, if there is
// one, must be in its range, and the story progress in one of the two story ranges. An upper limit of 0 switches a
// story range off.
int cf::CfMapObjList::checkAvail(s32 row, const char* questCol, const char* questMinCol,
                  const char* questMaxCol, const char* storyMin1Col, const char* storyMax1Col,
                  const char* storyMin2Col, const char* storyMax2Col) {
    u16 cur;
    BdatHeader* bdat = ::cf::CfBdat::spCurMapObjListFileData;
    BdatValue quest = getBdatStringColumnValue(bdat, questCol, row);
    if (quest.h != 0) {
        cur = cf::CfGameManager::getQuestProgress(quest.h);
        BdatValue questMin = getBdatStringColumnValue(bdat, questMinCol, row);
        BdatValue questMax = getBdatStringColumnValue(bdat, questMaxCol, row);
        u32 lo = questMin.b;
        u32 hi = questMax.b;
        if (cur < lo || cur > hi) {
            return 0;
        }
    }
    cur = cf::CfGameManager::getStoryProgress();
    BdatValue storyMin1 = getBdatStringColumnValue(bdat, storyMin1Col, row);
    BdatValue storyMax1 = getBdatStringColumnValue(bdat, storyMax1Col, row);
    BdatValue storyMin2 = getBdatStringColumnValue(bdat, storyMin2Col, row);
    BdatValue storyMax2 = getBdatStringColumnValue(bdat, storyMax2Col, row);
    if ((cur >= storyMin1.h && cur <= storyMax1.h && storyMax1.h != 0) ||
        (cur >= storyMin2.h && cur <= storyMax2.h && storyMax2.h != 0)) {
        return 1;
    }
    return 0;
}

// Object of the row `id`, NULL if there is none.
cf::CfObjectObj* cf::CfMapObjList::getEntry(int id) {
    if (spInstance != nullptr && id != 0) {
        BdatHeader* bdat = ::cf::CfBdat::spCurMapObjListFileData;
        int rowBase = (int)CBdat::getRowBase(bdat);
        int rowCount = (int)CBdat::getMaxRow(bdat) + rowBase;
        cf::CfObjectObj** entries = spInstance->mObjects;
        for (int i = rowBase; i < rowCount; i++) {
            if (entries[i] != nullptr && i == id) {
                return entries[i];
            }
        }
    }
    return nullptr;
}

// Shows or hides the models of all objects of the list. An object without its enable flag stays hidden. The list is
// fetched again for each slot.
void cf::CfMapObjList::notifyAll(int enable) {
    if (spInstance != nullptr) {
        for (s32 i = 0; i < 64; i++) {
            cf::CfObjectObj** entries = spInstance->mObjects;
            cf::CfObjectObj* object = entries[i];
            if (object == nullptr) {
                continue;
            }
            CScnItemModelNw4r* model = object->mModel;
            if (model == nullptr) {
                continue;
            }
            int armed = 0;
            u32 loadFlags = object->mLoadFlags;
            if ((loadFlags & cf::CfObject::LOAD_HIDE_CULLED) != 0 && enable != 0) {
                armed = 1;
            }
            model->setHideWhenCulled(armed);
        }
    }
}

// Apply the row's visibility and action columns to its spawned object. Inlined into syncRows, the copy here is
// stripped. Evidence: its column names stand in the string pool in front of those of syncRows.
void cf::CfMapObjList::updateRow(int row) {
    u32 action;
    bool flag = (gmGameFlags & GAME_MASK_REALTIME_EVENT) != 0;
    BdatHeader* bdat = ::cf::CfBdat::spCurMapObjListFileData;
    if (getBdatStringColumnValue(bdat, "erase", row).b != 0) {
        mObjects[row]->setVisible(!flag);
    }
    if (!flag || (gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0) {
        action = getBdatStringColumnValue(bdat, "action", row).b;
        if (action != 0 &&
            checkAvail(row, "act_questID", "act_qst_sflg", "act_qst_eflg", "act_sflg1",
                             "act_eflg1", "act_sflg2", "act_eflg2") != 0 &&
            action != mStates[row]) {
            mObjects[row]->startAct(action, 1, -1, 1);
            mStates[row] = action;
        }
    }
}

// Creates the objects that have become available, frees those that no longer are, and updates the others.
void cf::CfMapObjList::syncRows() {
    BdatHeader* bdat = ::cf::CfBdat::spCurMapObjListFileData;
    int start = CBdat::getRowBase(bdat);
    int end = start + CBdat::getMaxRow(bdat);
    for (int row = start; row < end; row++) {
        int avail = checkAvail(row, "pos_questID", "pos_qst_sflg", "pos_qst_eflg", "pos_sflg1",
                               "pos_eflg1", "pos_sflg2", "pos_eflg2");
        cf::CfObject* entry = mObjects[row];
        if (entry == nullptr && avail != 0) {
            spawnRow(row);
        } else if (entry != nullptr && avail == 0) {
            entry->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
            mObjects[row] = nullptr;
            mStates[row] = 0;
        }
        if (mObjects[row] != nullptr) {
            updateRow(row);
        }
    }
}
