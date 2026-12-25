// CfMapMineManager - mine-point management (field collection points)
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
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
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

// Show the point's map object with ore (full) or mined out.
inline void MinePoint::show(u32 full) const {
    if (mFlagLod) {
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

// ---------------------------------------------------------------------------
// CfMapMineManager::~CfMapMineManager
// ---------------------------------------------------------------------------
CfMapMineManager::~CfMapMineManager() {
    mPoints.destroy();
    sInstance = nullptr;
}

// ---------------------------------------------------------------------------
// CfMapMineManager::resetAll - global reset via the singleton.
// ---------------------------------------------------------------------------
void cf::CfMapMineManager::resetAll() {
    if (CfMapMineManager::sInstance != nullptr) {
        CfMapMineManager::sInstance->mPoints.clear();
        MineSoundTimer init;
        CfMapMineManager::sInstance->mMsgs.clear();
        CfMapMineManager::sInstance->mTime = 0.0f;
        CfMapMineManager::sInstance->mSnd.fill(init);
    }
}

// ---------------------------------------------------------------------------
// mineReleasePoints - release every point's scene objects and reset state.
// ---------------------------------------------------------------------------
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
        pt->mFlagId = rowId;
        pt->mItemId = item.h;
        pt->mMapObjId = object.h;
        pt->mEffect = nullptr;
        pt->mPointObject = nullptr;
        pt->mUnkFlag12 = 0;
        pt->mFlagInRange = 0;
        pt->mFlagNearby = 0;
        pt->mFlagLod = type == 2;
        pt->mMapId = gmMapId;
        pt->mAreaId = gmAreaId;
        pt->mSelectDelay = 0;
        if (isNew) {
            pt->mFlagCount = rollCount(rowId);
            pt->mResetTimer = 0.0f;
        }
    }
    return item.h != 0;
}

// ---------------------------------------------------------------------------
// mineRespawnPoint - (re)spawn the scene object for a mine point.
// ---------------------------------------------------------------------------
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
            cf::CfBdat::getCurMineList(), "point_id", pt->mFlagId).h;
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

// ---------------------------------------------------------------------------
// mineDropItem - generate a collectible item drop for a mine point.
// ---------------------------------------------------------------------------
// Fills the caller's crystal item record (crs_type 1 = normal, 2 = rare drop).
int CfMapMineManager::DropItem(MinePoint* pt, CItemData* item, u8* outFlag) {
    // Skill value range [min, max], indexed by rare point * 2 + good roll.
    static u8 valueRange[4][2] = {{40, 45}, {52, 60}, {80, 90}, {92, 99}};
    // Columns "skill1" to "skill4" and "skill1_per" to "skill4_per".
    static char skillColumn[] = "skill1";
    static char rateColumn[] = "skill1_per";
    static int goodChance[2] = {10, 10};
    static const int digit = strlen(skillColumn) - 1;

    BdatHeader* file = cf::CfBdat::getCurMineList();
    *outFlag = 0;
    memset(item, 0, sizeof(CItemData));

    BdatValue crystal = getBdatStringColumnValue(file, "get_id", pt->mFlagId);
    if (crystal.h == 0) {
        return 0;
    }

    item->enableFamFlag(crystal.h);
    item->getImpl()->setup(item);

    u16 family;
    u16 familyRow;
    BdatHeader* table = getItemFamilyBdat(crystal.h, &family, &familyRow);
    BdatValue rankType = getBdatStringColumnValue(table, "rank_type_up", familyRow);
    u32 rank = rankType.b;

    // Party skills (status 0x91) raise the chance of a good roll.
    cf::CActorParamStatusTable* status;
    int* id;
    int bonus = 0;
    id = cf::CtrlObjectParamWork::getSlots()->ids.all;
    for (int i = 0; i < 9; i++, id++) {
        if (1 <= *id && *id <= 8) {
            status = &cf::CtrlObjectParamWork::getCharEntry((u16)*id)->mStatusTable;
            if (status != nullptr && status->TestBit(0x91)) {
                bonus += status->SumValues(0x91);
            }
        }
    }
    *outFlag = ml::math::mtRand(10000) < (bonus + goodChance[pt->mFlagLod]) * 100;
    if (*outFlag != 0) {
        item->mCrystal.mCrystalType = 2;
    } else {
        item->mCrystal.mCrystalType = 1;
    }

    u16 areaRank = getGameFlag(FLAG_COL6_LEVEL + 2);
    if (areaRank > rank && gmMapId == 4) {
        rank = areaRank;
    }
    item->setRank((u16)rank);

    u8 good = *outFlag;
    int range = pt->mFlagLod ? 2 : 0;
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
    if (pt->mFlagLod) {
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
        BdatValue skill = getBdatStringColumnValue(file, skillColumn, pt->mFlagId);
        u16 rate = getBdatStringColumnValue(file, rateColumn, pt->mFlagId).b;
        if (*outFlag != 0 && rate != 0) {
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

// ---------------------------------------------------------------------------
// mineScanPoints - main per-frame point scan: spawn/despawn and insert new.
// ---------------------------------------------------------------------------
void CfMapMineManager::ScanPoints() {
    BdatHeader* file = cf::CfBdat::getCurMineList();
    int firstRow = CBdat::getRowBase(file);
    int rowEnd = firstRow + CBdat::getMaxRow(file);
    u32 area = gmMapId;
    u32 sub = gmAreaId;

    ReleasePoints();

    MinePoint point;
    for (int row = firstRow; row < rowEnd; row++) {
        MineNode* found = findPoint(row, gmAreaId, gmMapId);
        if (found != nullptr) {
            FillPointFromRow(row, &found->mItem, 0);
            if (found->mItem.mResetTimer < ml::epsilon) {
                RespawnPoint(&found->mItem);
                found->mItem.show(1);
            } else if (area == found->mItem.mMapId && sub == found->mItem.mAreaId &&
                       hasNoActivePoint(found->mItem.mMapObjId, found->mItem.mMapId,
                                            found->mItem.mAreaId)) {
                found->mItem.show(0);
            }
        } else if (FillPointFromRow(row, &point, 1)) {
            RespawnPoint(&point);
            mPoints.push_back(point);
        }
    }
}

// ---------------------------------------------------------------------------
// mineUpdatePoint - per-point update: timers, respawn, LOD registration.
// ---------------------------------------------------------------------------
void CfMapMineManager::UpdatePoint(MinePoint* pt) {
    u32 area = gmMapId;
    u32 sub = gmAreaId;
    f32 dt = cf::CfRes::getScene()->getFrameDelta();

    if (pt->mResetTimer > 0.0f) {
        if (hasNoActivePoint(pt->mMapObjId, pt->mMapId, pt->mAreaId)) {
            pt->mResetTimer -= dt;
        }
        return;
    }

    pt->mResetTimer = 0.0f;
    if (pt->mFlagCount == 0 && area == pt->mMapId && sub == pt->mAreaId) {
        pt->mFlagCount = rollCount(pt->mFlagId);
        if (pt->mFlagCount != 0) {
            pt->show(1);
        }
        RespawnPoint(pt);
    }
}

// ---------------------------------------------------------------------------
// mineFindNearestPoint - find the nearest activatable point to a position.
// ---------------------------------------------------------------------------
// For each point: refresh timers via mineUpdatePoint, gate on the player-id
// bdat range, then compare horizontal distance (X/Z only; Y is only used as
// an absolute threshold of 50).
reslist<MinePoint>::iterator CfMapMineManager::findNearestPoint(reslist<MinePoint>& points,
                                                                const ml::CVec3& pos) {
    u32 area;
    u32 sub;
    BdatHeader* file = cf::CfBdat::getCurMineList();
    area = gmMapId;
    sub = gmAreaId;
    u16 progress = cf::CfGameManager::getStoryProgress();
    MineIter nearest(nullptr);
    u32 selected = cf::CfObjectSelectorData::getInstance() != nullptr ? cf::CfObjectSelectorData::getInstance()->getTargetId() : 0;

    for (MineIter it = points.begin(); it != points.end(); ++it) {
        it->mFlagInRange = 0;
        it->mFlagNearby = 0;
        if (it->mResetTimer > 0.0f || it->mFlagCount == 0) {
            UpdatePoint(&*it);
        } else if (area == it->mMapId && sub == it->mAreaId) {
            BdatValue first = getBdatStringColumnValue(file, "sflg1", it->mFlagId);
            BdatValue last = getBdatStringColumnValue(file, "eflg1", it->mFlagId);
            if (progress >= first.h && progress <= last.h) {
                it->mFlagInRange = 1;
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
                        it->mFlagNearby = 1;
                        u32 id = it->mPointObject->getObjectId();
                        if (id == selected) {
                            nearest = it;
                        }
                    }
                }
            } else if (it->mEffect != nullptr) {
                it->mEffect->setSignal(1);
                it->mEffect = nullptr;
            }
        }
    }
    return nearest;
}

// ---------------------------------------------------------------------------
// mineUpdateMsgRing - advance message-ring timers, pop the oldest when expired.
// ---------------------------------------------------------------------------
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
        CUICfManager::queueGetItemTextMenu(mMsgs[0].mText.c_str());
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

// Use the point up once; an exhausted point disappears and starts its respawn timer.
static inline void minePoint(MinePoint* pt) {
    if (pt->mFlagCount == 0) {
        return;
    }
    pt->mFlagCount--;
    if (pt->mFlagCount != 0) {
        return;
    }
    if (pt->mPointObject != nullptr) {
        if (isLiveObject(pt->mPointObject) != 0) {
            gmRemoveObject(pt->mPointObject);
            pt->mPointObject = nullptr;
        }
        pt->mPointObject = nullptr;
    }
    if (!pt->mFlagLod || cf::CfMapMineManager::hasNoActivePoint(pt->mMapObjId, pt->mMapId, pt->mAreaId)) {
        pt->show(0);
    }
    pt->mResetTimer = 60.0f * (30.0f * getBdatStringColumnValue(
                                        cf::CfBdat::getCurMineList(), "reset_time",
                                        pt->mFlagId).b);
}

// Play the delayed sounds whose time is up. name-guess
inline void CfMapMineManager::UpdateSounds() {
    f32 dt = cf::CfRes::getScene()->getFrameDelta();
    for (MineSoundTimer* timer = mSnd.begin(); timer != mSnd.end(); timer++) {
        if (timer->mId != 0) {
            timer->mTime -= dt;
            if (timer->mTime <= 0.0) {
                cf::CfSoundMan::playActorSound(0, timer->mId, 0, 0, 0.6f);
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
    MineIter nearest = findNearestPoint(mPoints, pos);
    if (nearest == MineIter(nullptr) || cf::CfGameManager::isInBattle() || !nearest->canMine() ||
        CUIWindowManager::isBlocking(1) || CMainMenu::isOpen() || (gmGameFlags & GAME_MASK_BUSY) != 0 ||
        cf::CfGameManager::isEventActive()) {
        return;
    }
    cf::CfCam* cam = cf::CfGameManager::getCamera();
    if ((cam != nullptr && cam->testFlag(0x01000000) != 0) ||
        !cf::CfGameManager::isFadeInDone() || (gmGameFlags & GAME_FLAG_PC_CTRL_OFF) != 0) {
        return;
    }
    if ((cf::CfGameManager::getCurrentPad()->mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) == 0) {
        return;
    }

    CItemData item;
    u8 good;
    if (!DropItem(&*nearest, &item, &good)) {
        return;
    }
    if (item.addToItemBlock(nullptr)) {
        minePoint(&*nearest);
        mTime = 60.0f;
        PlayCollectSfx(item.mAttr.mAtr, &nearest->mPos);
        cf::CfSoundMan::playActorSound(0, 60, 0, 0, 0.6f);

        delaySound(70 + (good != 0));

        MineMsg msg;
        msg.mText = item.getImpl()->getName(&item);
        msg.mTime = 22.0f;
        if (mMsgs.size() == 16) {
            mMsgs.pop_front();
        }
        mMsgs.push_back(msg);

        u32 total = cf::CfGameManager::getAwardCount(0x70) + 1;
        cf::CfGameManager::setAwardCount(0x70, total);
        if (total == 1) {
            cf::CfGameManager::queueAward(0x70);
        } else if (total == 50) {
            cf::CfGameManager::queueAward(0x71);
        } else if (total == 500) {
            cf::CfGameManager::queueAward(0x72);
        }
        if ((u16)item.getImpl()->getRank(&item) >= 5) {
            cf::CfGameManager::queueAward(0x76);
        }
        if (good != 0) {
            total = cf::CfGameManager::getAwardCount(0x73) + 1;
            cf::CfGameManager::setAwardCount(0x73, total);
            if (total == 1) {
                cf::CfGameManager::queueAward(0x73);
            } else if (total == 7) {
                cf::CfGameManager::queueAward(0x74);
            } else if (total == 77) {
                cf::CfGameManager::queueAward(0x75);
            }
        }
        gmGameFlags |= GAME_FLAG_MINING;
    } else {
        CUIWindowManager::createSystemWindow(
            getBdatStringColumnValue(CBdat::getFP("MNU_sysmes"), "name", 0x1B).str, nullptr, 0);
    }
}

// ---------------------------------------------------------------------------
// minePlayCollectSfx - play a collection sound effect based on drop kind.
// ---------------------------------------------------------------------------
void CfMapMineManager::PlayCollectSfx(u32 kind, const ml::CVec3* pos) {
    int sfx = 0;
    if (kind == 4) sfx = 0xB;
    else if (kind == 5) sfx = 0xC;
    else if (kind == 6) sfx = 0xD;
    else if (kind == 7) sfx = 0xE;
    else if (kind == 8) sfx = 0xF;
    else if (kind == 9) sfx = 0x10;

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == nullptr) return;
    cf::CfObjectEff* obj =
        static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(sfx));
    if (obj == nullptr) return;
    obj->setCaster(player, nullptr);
    obj->setPos(pos);
}

// ---------------------------------------------------------------------------
// CfMapMineManager::hasNoActivePoint - true when no active point matches (id, area, sub).
// ---------------------------------------------------------------------------
int cf::CfMapMineManager::hasNoActivePoint(u32 pointId, int area, int sub) {
    if (CfMapMineManager::sInstance == nullptr || pointId == 0) {
        return 1;
    }
    reslist<MinePoint>& points = CfMapMineManager::sInstance->mPoints;
    for (MineIter it = points.begin(); it != points.end(); ++it) {
        if (it->mItemId != 0 && it->isLod() && area == it->mMapId && sub == it->mAreaId &&
            pointId == it->mMapObjId && it->mFlagCount != 0) {
            return 0;
        }
    }
    return 1;
}

// ---------------------------------------------------------------------------
// CfMapMineManager::snapshotActivePoints - snapshot active points into a 6-byte record array.
// ---------------------------------------------------------------------------
void cf::CfMapMineManager::snapshotActivePoints(MineSaveRecord* records) {
    memset(records, 0, 150 * sizeof(MineSaveRecord));
    for (MineIter it = CfMapMineManager::sInstance->mPoints.begin();
         it != CfMapMineManager::sInstance->mPoints.end(); ++it) {
        records->mTimer = (s16)it->mResetTimer;
        records->mCount = it->mFlagCount;
        records->mRow = it->mFlagId;
        records->mArea = it->mMapId;
        records->mSub = it->mAreaId;
        records++;
    }
}

// ---------------------------------------------------------------------------
// CfMapMineManager::loadFromSave - rebuild point list from a 150-entry save record.
// The position is not saved: ScanPoints fills it from the list row.
// ---------------------------------------------------------------------------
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
        point.mFlagCount = records->mCount;
        point.mFlagId = records->mRow;
        point.mMapId = records->mArea;
        point.mAreaId = records->mSub;
        CfMapMineManager::sInstance->mPoints.push_back(point);
    }
}
