// The points of the map where ether crystals are mined.
#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/cf/CfMapMineManager.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

#include <types.h>
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
#include <decomp.h>
#include <string.h>
#include <math.h>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/CMainMenu.hpp"
#include "kyoshin/cf/CfRes.hpp"

typedef cf::CfMapMineManager::MinePoint MinePoint;
typedef _reslist_node<MinePoint> MineNode;
typedef reslist<MinePoint>::iterator MineIter;
using cf::CfMapMineManager;

// Times a freshly spawned point of list row `row` can be mined. Inlined everywhere, the copy here is stripped.
// Evidence: "cnt_min" and "cnt_max" open the string pool.
int CfMapMineManager::rollCount(u32 row) {
    BdatHeader* file = cf::CfBdat::getCurMineList();
    int min = getBdatStringColumnValue(file, "cnt_min", row).b;
    int max = getBdatStringColumnValue(file, "cnt_max", row).b;
    return min + ml::math::mtRand(max - min + 1);
}

// Shows the ore of the map object, or that it is mined out.
inline void MinePoint::show(u32 full) const {
    if (mIsRare) {
        u32 frames = (gmGameFlags & GAME_FLAG_RESTORE_SAVE) ? 0 : 160;
        CTaskLOD::fadeLOD(mMapObjId, full, frames);
    } else {
        cf::CfObjectObj* object =
            cf::CfMapObjList::getEntry(mMapObjId);
        if (object != nullptr) {
            object->setMoveId(full ? 1 : 2);
        }
    }
}

CfMapMineManager* CfMapMineManager::sInstance;

CfMapMineManager::CfMapMineManager() : mTime(0.0f), mMsgs() {
    sInstance = this;
    mPoints.reserve(cf::CfRes::getAllocHandle(), 150);
    resetAll();
}

CfMapMineManager::~CfMapMineManager() {
    mPoints.destroy();
    sInstance = nullptr;
}

// Forgets all points.
void cf::CfMapMineManager::resetAll() {
    if (CfMapMineManager::sInstance != nullptr) {
        CfMapMineManager::sInstance->mPoints.clear();
        MineSoundTimer init;
        CfMapMineManager::sInstance->mMsgs.clear();
        CfMapMineManager::sInstance->mTime = 0.0f;
        CfMapMineManager::sInstance->mSnd.fill(init);
    }
}

// Takes the objects of all points away; the points stay.
void CfMapMineManager::ReleasePoints() {
    for (MineIter it = mPoints.begin(); it != mPoints.end(); ++it) {
        it->release();
    }

    clearTimers();
}

int CfMapMineManager::FillPointFromRow(u32 rowId, MinePoint* pt, int isNew) {
    BdatHeader* file = cf::CfBdat::getCurMineList();

    ml::CVec3 pos;
    pos.x = 0.0001f * (s32)getBdatStringColumnValue(file, "posX", rowId).w;
    pos.y = 0.0001f * (s32)getBdatStringColumnValue(file, "posY", rowId).w;
    pos.z = 0.0001f * (s32)getBdatStringColumnValue(file, "posZ", rowId).w;
    BdatValue item = getBdatStringColumnValue(file, "get_id", rowId);
    BdatValue object = getBdatStringColumnValue(file, "obj_id", rowId);
    int type = getBdatStringColumnValue(file, "mine_type", rowId).b;

    if (item.h != 0) {
        pt->mPos = pos;
        pt->mRow = rowId;
        pt->mItemId = item.h;
        pt->mMapObjId = object.h;
        pt->mEffect = nullptr;
        pt->mPointObject = nullptr;
        pt->mUnkFlag12 = 0;
        pt->mIsInStory = 0;
        pt->mIsNear = 0;
        pt->mIsRare = type == 2;
        pt->mMapId = gmMapId;
        pt->mAreaId = gmAreaId;
        pt->mSelectDelay = 0;
        if (isNew) {
            pt->mCount = rollCount(rowId);
            pt->mResetTimer = 0.0f;
        }
    }
    return item.h != 0;
}

// Creates the object by which the player selects a point; 0 when the point is on another map.
int CfMapMineManager::RespawnPoint(MinePoint* pt) {
    if (pt->mMapId != gmMapId || pt->mAreaId != gmAreaId) {
        return 0;
    }
    if (pt->mPointObject != nullptr) {
        return 1;
    }

    cf::CfObjectPoint* point =
        static_cast<cf::CfObjectPoint*>(getInstance()->createObject(cf::CfObject::KIND_POINT, nullptr, nullptr));
    if (point != nullptr) {
        pt->mPointObject = point;

        BdatHeader* names = CBdat::getFP("FLD_pointlist");
        u16 nameId = getBdatStringColumnValue(
            cf::CfBdat::getCurMineList(), "point_id", pt->mRow).h;
        ml::FixStr<64> name;
        BdatValue text = getBdatStringColumnValue(names, "name", nameId);
        name = text.str;
        point->setName(name.c_str(), 0xC);
        point->setVisible(1);
        point->setPos(&pt->mPos);
        point->mIsGimmick = 0;
    }

    return pt->mPointObject != nullptr;
}

// Makes the crystal that is mined from a point. `isGood`: it is one of the better ones, which have higher values and the
// crystal type 2. 0 when the row has no crystal.
int CfMapMineManager::MakeCrystal(MinePoint* pt, CItemData* item, u8* isGood) {
    // Least and greatest value of a skill: a good crystal has the second row, a rare point the last two.
    static u8 valueRange[4][2] = {{40, 45}, {52, 60}, {80, 90}, {92, 99}};
    // Columns "skill1" to "skill4" and "skill1_per" to "skill4_per".
    static char skillColumn[] = "skill1";
    static char rateColumn[] = "skill1_per";
    static int goodChance[2] = {10, 10};
    static const int digit = strlen(skillColumn) - 1;

    BdatHeader* file = cf::CfBdat::getCurMineList();
    *isGood = 0;
    memset(item, 0, sizeof(CItemData));

    BdatValue crystal = getBdatStringColumnValue(file, "get_id", pt->mRow);
    if (crystal.h == 0) {
        return 0;
    }

    item->initListCrystal(crystal.h);
    item->getImpl()->setup(item);

    u16 itemKind;
    u16 kindRow;
    BdatHeader* table = getItemKindBdat(crystal.h, &itemKind, &kindRow);
    BdatValue rankType = getBdatStringColumnValue(table, "rank_type_up", kindRow);
    u32 rank = rankType.b;

    cf::CActorParamSkillTable* status;
    int* id;
    int bonus = 0;
    id = cf::CtrlObjectParamWork::getSlots()->ids.all;
    for (int i = 0; i < 9; i++, id++) {
        if (1 <= *id && *id <= 8) {
            status = &cf::CtrlObjectParamWork::getCharEntry((u16)*id)->mSkillTable;
            if (status != nullptr && status->TestBit(SKILL_MINE_CHANCE_UP)) {
                bonus += status->SumValues(SKILL_MINE_CHANCE_UP);
            }
        }
    }
    *isGood = ml::math::mtRand(10000) < (bonus + goodChance[pt->mIsRare]) * 100;
    if (*isGood != 0) {
        item->mCrystal.mCrystalType = 2;
    } else {
        item->mCrystal.mCrystalType = 1;
    }

    u16 colonyRank = getGameFlag(FLAG_COL6_LEVEL + 2);
    if (colonyRank > rank && gmMapId == 4) {
        rank = colonyRank;
    }
    item->setRank((u16)rank);

    u8 good = *isGood;
    int range = pt->mIsRare ? 2 : 0;
    if (good != 0) {
        range++;
    }
    u8 min = valueRange[range][0];
    u8 max = valueRange[range][1];

    for (int i = 0; i < 4; i++) {
        item->getImpl()->setSlotSkill(item, i, 0);
        item->getImpl()->setSlotSkillValue(item, i, 0);
    }

    int need;
    int limit;
    if (pt->mIsRare) {
        need = 2;
        limit = 4;
    } else {
        need = 1;
        limit = 2;
    }

    u16 picked[4];
    int column = 0;
    int count = 0;
    memset(picked, 0, sizeof(picked));
    while (true) {
        skillColumn[digit] = column + '1';
        rateColumn[digit] = column + '1';
        BdatValue skill = getBdatStringColumnValue(file, skillColumn, pt->mRow);
        u16 rate = getBdatStringColumnValue(file, rateColumn, pt->mRow).b;
        if (*isGood != 0 && rate != 0) {
            rate += 100;
        }
        int roll = ml::math::mtRand(100);
        if (skill.h != 0 && roll < rate) {
            bool duplicate = false;
            for (int i = 0; i < count; i++) {
                if (skill.h == picked[i]) {
                    duplicate = true;
                    break;
                }
            }
            if (!duplicate) {
                u16 value = ml::math::mtRand(min, max);
                item->getImpl()->setSlotSkill(item, count, skill.h);
                item->getImpl()->setSlotSkillValue(item, count, value);
                picked[count] = skill.h;
                count++;
                if (count >= limit) {
                    break;
                }
            }
        }
        column++;
        if (column >= limit) {
            column %= limit;
            if (count >= need) {
                break;
            }
        }
    }
    return 1;
}

// Goes through the table of the map: shows the known points as they are and adds the new ones.
void CfMapMineManager::ScanPoints() {
    BdatHeader* file = cf::CfBdat::getCurMineList();
    int firstRow = CBdat::getRowBase(file);
    int rowEnd = firstRow + CBdat::getMaxRow(file);
    u32 mapId = gmMapId;
    u32 areaId = gmAreaId;

    ReleasePoints();

    MinePoint point;
    for (int row = firstRow; row < rowEnd; row++) {
        MineNode* found = findPoint(row, gmAreaId, gmMapId);
        if (found != nullptr) {
            FillPointFromRow(row, &found->mItem, 0);
            if (found->mItem.mResetTimer < ml::epsilon) {
                RespawnPoint(&found->mItem);
                found->mItem.show(1);
            } else if (mapId == found->mItem.mMapId && areaId == found->mItem.mAreaId &&
                       isRareOreGone(found->mItem.mMapObjId, found->mItem.mMapId,
                                            found->mItem.mAreaId)) {
                found->mItem.show(0);
            }
        } else if (FillPointFromRow(row, &point, 1)) {
            RespawnPoint(&point);
            mPoints.push_back(point);
        }
    }
}

// Counts the reset time of a point down and fills it again.
void CfMapMineManager::UpdatePoint(MinePoint* pt) {
    u32 mapId = gmMapId;
    u32 areaId = gmAreaId;
    f32 dt = cf::CfRes::getScene()->getFrameDelta();

    if (pt->mResetTimer > 0.0f) {
        if (isRareOreGone(pt->mMapObjId, pt->mMapId, pt->mAreaId)) {
            pt->mResetTimer -= dt;
        }
        return;
    }

    pt->mResetTimer = 0.0f;
    if (pt->mCount == 0 && mapId == pt->mMapId && areaId == pt->mAreaId) {
        pt->mCount = rollCount(pt->mRow);
        if (pt->mCount != 0) {
            pt->show(1);
        }
        RespawnPoint(pt);
    }
}

// Updates the points and returns the one that stands at `pos` and is the target of the player.
reslist<MinePoint>::iterator CfMapMineManager::findSelectedPoint(reslist<MinePoint>& points,
                                                                const ml::CVec3& pos) {
    u32 mapId;
    u32 areaId;
    BdatHeader* file = cf::CfBdat::getCurMineList();
    mapId = gmMapId;
    areaId = gmAreaId;
    u16 progress = cf::CfGameManager::getStoryProgress();
    MineIter selected(nullptr);
    u32 targetId = cf::CfObjectSelectorData::getInstance() != nullptr ? cf::CfObjectSelectorData::getInstance()->getTargetId() : 0;

    for (MineIter it = points.begin(); it != points.end(); ++it) {
        it->mIsInStory = 0;
        it->mIsNear = 0;
        if (it->mResetTimer > 0.0f || it->mCount == 0) {
            UpdatePoint(&*it);
        } else if (mapId == it->mMapId && areaId == it->mAreaId) {
            BdatValue first = getBdatStringColumnValue(file, "sflg1", it->mRow);
            BdatValue last = getBdatStringColumnValue(file, "eflg1", it->mRow);
            if (progress >= first.h && progress <= last.h) {
                it->mIsInStory = 1;
                ml::CVec3 diff = it->mPos - pos;
                f32 height = ml::math::abs(diff.y);
                f32 distSq = diff.x * diff.x + diff.z * diff.z;
                if (height > 50.0f || distSq > 40000.0f) {
                    if (it->mEffect != nullptr) {
                        it->mEffect->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
                        it->mEffect = nullptr;
                    }
                } else {
                    if (it->mEffect != nullptr && it->mSelectDelay > 0) {
                        it->mSelectDelay--;
                    }
                    if (it->mSelectDelay <= 0 && height < 2.5f && distSq < 6.25f &&
                        it->mPointObject != nullptr) {
                        it->mIsNear = 1;
                        u32 id = it->mPointObject->getObjectId();
                        if (id == targetId) {
                            selected = it;
                        }
                    }
                }
            } else if (it->mEffect != nullptr) {
                it->mEffect->setSignal(1);
                it->mEffect = nullptr;
            }
        }
    }
    return selected;
}

// Announces a mined crystal when its time has come.
void CfMapMineManager::UpdateMsgRing() {
    f32 dt = cf::CfRes::getScene()->getFrameDelta();

    bool expired = false;
    int count = mMsgs.size();
    for (int i = 0; i < count; i++) {
        MineMsg& msg = mMsgs[i];
        if (msg.mTime >= 0.0f) {
            msg.mTime -= dt;
            if (msg.mTime < 0.0) {
                msg.mTime = 0.0f;
                expired = true;
            }
        }
    }

    if (expired) {
        CUICfManager::createGetItemTextMenu(mMsgs[0].mText.c_str());
        mMsgs.pop_front();
    }
}

// Play sound `id` a little later. Inlined into UpdateAll, the copy here is stripped. Evidence: its 25.0f stands in the
// pool in front of the constants of UpdateAll.
void CfMapMineManager::delaySound(u16 id) {
    for (MineSoundTimer* timer = mSnd.begin(); timer != mSnd.end(); timer++) {
        if (timer->mId == 0) {
            timer->mId = id;
            timer->mTime = 25.0f;
            break;
        }
    }
}

// Takes one crystal from a point; an empty point disappears and starts its reset time.
static inline void minePoint(MinePoint* pt) {
    if (pt->mCount == 0) {
        return;
    }
    pt->mCount--;
    if (pt->mCount != 0) {
        return;
    }
    if (pt->mPointObject != nullptr) {
        if (isLiveObject(pt->mPointObject)) {
            gmRemoveObject(pt->mPointObject);
            pt->mPointObject = nullptr;
        }
        pt->mPointObject = nullptr;
    }
    if (!pt->mIsRare || cf::CfMapMineManager::isRareOreGone(pt->mMapObjId, pt->mMapId, pt->mAreaId)) {
        pt->show(0);
    }
    pt->mResetTimer = 60.0f * (30.0f * getBdatStringColumnValue(
                                        cf::CfBdat::getCurMineList(), "reset_time",
                                        pt->mRow).b);
}

// Play the delayed sounds whose time is up. name-guess
inline void CfMapMineManager::UpdateSounds() {
    f32 dt = cf::CfRes::getScene()->getFrameDelta();
    for (MineSoundTimer* timer = mSnd.begin(); timer != mSnd.end(); timer++) {
        if (timer->mId != 0) {
            timer->mTime -= dt;
            if (timer->mTime <= 0.0) {
                cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_COMMON, timer->mId, 0, 0, 0.6f);
                timer->mId = 0;
                timer->mTime = 0.0f;
            }
        }
    }
}

void CfMapMineManager::UpdateAll() {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == nullptr) {
        return;
    }

    UpdateMsgRing();
    UpdateSounds();
    ml::CVec3 pos(*player->getPosVector());
    pos.y += 1.0f;

    if (mTime > 0.0f) {
        mTime -= cf::CfRes::getScene()->getFrameDelta();
        if (mTime < 0.0f) {
            mTime = 0.0f;
        }
        return;
    }

    gmGameFlags &= ~GAME_FLAG_MINING;
    MineIter point = findSelectedPoint(mPoints, pos);
    if (point == MineIter(nullptr) || cf::CfGameManager::isInBattle() || !point->canMine() ||
        CUIWindowManager::isBlocking(1) || CMainMenu::isOpen() || (gmGameFlags & GAME_MASK_BUSY) != 0 ||
        cf::CfGameManager::isEventActive()) {
        return;
    }
    cf::CfCam* cam = cf::CfGameManager::getCamera();
    if ((cam != nullptr && cam->testFlag(cf::CfCam::CAM_PAD_FREE) != 0) ||
        !cf::CfGameManager::isFadeInDone() || (gmGameFlags & GAME_FLAG_PC_CTRL_OFF) != 0) {
        return;
    }
    if ((cf::CfGameManager::getCurrentPad()->mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) == 0) {
        return;
    }

    CItemData item;
    u8 good;
    if (!MakeCrystal(&*point, &item, &good)) {
        return;
    }
    if (item.addToItemBlock(nullptr)) {
        minePoint(&*point);
        mTime = 60.0f;
        PlayMineEffect(item.mAttr.mAtr, &point->mPos);
        cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_COMMON, 60, 0, 0, 0.6f);

        delaySound(70 + (good != 0));

        MineMsg msg;
        msg.mText = item.getImpl()->getName(&item);
        msg.mTime = 22.0f;
        if (mMsgs.size() == 16) {
            mMsgs.pop_front();
        }
        mMsgs.push_back(msg);

        u32 total = cf::CfGameManager::getAwardCount(AWARD_MINED_1) + 1;
        cf::CfGameManager::setAwardCount(AWARD_MINED_1, total);
        if (total == 1) {
            cf::CfGameManager::queueAward(AWARD_MINED_1);
        } else if (total == 50) {
            cf::CfGameManager::queueAward(AWARD_MINED_50);
        } else if (total == 500) {
            cf::CfGameManager::queueAward(AWARD_MINED_500);
        }
        if ((u16)item.getImpl()->getRank(&item) >= 5) {
            cf::CfGameManager::queueAward(AWARD_MINED_RANK_5);
        }
        if (good != 0) {
            total = cf::CfGameManager::getAwardCount(AWARD_GOOD_MINED_1) + 1;
            cf::CfGameManager::setAwardCount(AWARD_GOOD_MINED_1, total);
            if (total == 1) {
                cf::CfGameManager::queueAward(AWARD_GOOD_MINED_1);
            } else if (total == 7) {
                cf::CfGameManager::queueAward(AWARD_GOOD_MINED_7);
            } else if (total == 77) {
                cf::CfGameManager::queueAward(AWARD_GOOD_MINED_77);
            }
        }
        gmGameFlags |= GAME_FLAG_MINING;
    } else {
        CUIWindowManager::createSystemWindow(
            getBdatStringColumnValue(CBdat::getFP("MNU_sysmes"), "name", 0x1B).str, nullptr, 0);
    }
}

// Shows an effect at a point in the colour of the element of the crystal.
void CfMapMineManager::PlayMineEffect(u32 element, const ml::CVec3* pos) {
    int effectId = 0;
    if (element == 4) effectId = 0xB;
    else if (element == 5) effectId = 0xC;
    else if (element == 6) effectId = 0xD;
    else if (element == 7) effectId = 0xE;
    else if (element == 8) effectId = 0xF;
    else if (element == 9) effectId = 0x10;

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == nullptr) return;
    cf::CfObjectEff* effect =
        static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(effectId));
    if (effect == nullptr) return;
    effect->setCaster(player, nullptr);
    effect->setPos(pos);
}

bool cf::CfMapMineManager::isRareOreGone(u32 mapObjId, int mapId, int areaId) {
    if (CfMapMineManager::sInstance == nullptr || mapObjId == 0) {
        return true;
    }
    reslist<MinePoint>& points = CfMapMineManager::sInstance->mPoints;
    for (MineIter it = points.begin(); it != points.end(); ++it) {
        if (it->mItemId != 0 && it->isRare() && mapId == it->mMapId && areaId == it->mAreaId &&
            mapObjId == it->mMapObjId && it->mCount != 0) {
            return false;
        }
    }
    return true;
}

// Writes all points to the save data.
void cf::CfMapMineManager::saveToRecords(MineSaveRecord* records) {
    memset(records, 0, 150 * sizeof(MineSaveRecord));
    for (MineIter it = CfMapMineManager::sInstance->mPoints.begin();
         it != CfMapMineManager::sInstance->mPoints.end(); ++it) {
        records->mTimer = (s16)it->mResetTimer;
        records->mCount = it->mCount;
        records->mRow = it->mRow;
        records->mMapId = it->mMapId;
        records->mAreaId = it->mAreaId;
        records++;
    }
}

// Reads the points from the save data. ScanPoints fills in what is not saved, from the table.
void cf::CfMapMineManager::loadFromSave(const MineSaveRecord* records) {
    resetAll();

    MinePoint point;
    point.mPointObject = nullptr;
    point.mMapObjId = 0;
    point.mItemId = 0;
    point.mEffect = nullptr;
    point.mResetTimer = 0.0f;
    point.mUnkFlag10 = 0;
    point.mUnkFlag12 = 0;
    point.mSelectDelay = 0;
    for (int i = 0; i < 150; i++, records++) {
        if (records->mRow == 0) {
            break;
        }
        point.mResetTimer = records->mTimer;
        point.mCount = records->mCount;
        point.mRow = records->mRow;
        point.mMapId = records->mMapId;
        point.mAreaId = records->mAreaId;
        CfMapMineManager::sInstance->mPoints.push_back(point);
    }
}
