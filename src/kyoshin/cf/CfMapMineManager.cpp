// CfMapMineManager - mine-point management (field collection points)
#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/UnkClass_805764CC.hpp"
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
#include "kyoshin/code_8025FB10.hpp"
#include <decomp.h>
#include <string.h>
#include <math.h>
#include "kyoshin/plugin/ocBdat.hpp"

// Retail RTTI names reslist<cf::CfMapMineManager::MinePoint>.
typedef cf::CfMapMineManager::MinePoint MinePoint;
typedef _reslist_node<MinePoint> MineNode;
typedef reslist<MinePoint>::iterator MineIter;
using cf::CfMapMineManager;

// Times a freshly spawned point of list row `row` can be mined. Retail only has the inlined
// copies; "cnt_min" and "cnt_max" open the string pool, so it was compiled before them.
int CfMapMineManager::rollCount(u32 row) {
    BdatHeader* file = cf::CfBdat::spCurMineListFileData;
    int min = BdatValue::toU8(getBdatStringColumnValue(file, "cnt_min", row));
    int max = BdatValue::toU8(getBdatStringColumnValue(file, "cnt_max", row));
    return min + ml::math::mtRand(max - min + 1);
}

// Show the point's map object with ore (full) or mined out.
static inline void showPoint(const MinePoint* pt, u32 full) {
    if (pt->mFlagLod) {
        u32 frames = (gmGameFlags & 0x100000) ? 0 : 160;
        CTaskLOD::setLODParam(pt->mPointId1C, full, frames);
    } else {
        cf::CfObjectObj* object =
            static_cast<cf::CfObjectObj*>(cf::CfMapObjList::getEntry(pt->mPointId1C));
        if (object != NULL) {
            object->setMoveId(full ? 1 : 2);
        }
    }
}

CfMapMineManager* CfMapMineManager::sInstance;

CfMapMineManager::CfMapMineManager() : mTime(0.0f) {
    sInstance = this;
    mPoints.reserve(CfRes_getAllocHandle(), 150);
    mineResetAll();
}

// ---------------------------------------------------------------------------
// CfMapMineManager::~CfMapMineManager
// ---------------------------------------------------------------------------
CfMapMineManager::~CfMapMineManager() {
    mPoints.destroy();
    sInstance = 0;
}

// ---------------------------------------------------------------------------
// mineResetAll - global reset via the singleton.
// ---------------------------------------------------------------------------
void mineResetAll() {
    if (CfMapMineManager::sInstance != NULL) {
        CfMapMineManager::sInstance->mPoints.clear();
        MineSoundTimer init;
        CfMapMineManager::sInstance->mMsgs.clear();
        CfMapMineManager::sInstance->mTime = 0.0f;
        MineSoundTimer* timers = CfMapMineManager::sInstance->mSnd;
        for (int i = 0; i < ARRAY_SIZE(CfMapMineManager::sInstance->mSnd); i++) {
            timers[i] = init;
        }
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
    BdatHeader* file = cf::CfBdat::spCurMineListFileData;

    ml::CVec3 pos;
    pos.x = 0.0001f * (s32)getBdatStringColumnValue(file, "posX", rowId);
    pos.y = 0.0001f * (s32)getBdatStringColumnValue(file, "posY", rowId);
    pos.z = 0.0001f * (s32)getBdatStringColumnValue(file, "posZ", rowId);
    BdatValue item;
    item.w = getBdatStringColumnValue(file, "get_id", rowId);
    BdatValue object;
    object.w = getBdatStringColumnValue(file, "obj_id", rowId);
    int type = BdatValue::toU8(getBdatStringColumnValue(file, "mine_type", rowId));

    if (item.h != 0) {
        pt->mPos = pos;
        pt->mFlagId = rowId;
        pt->mId18 = item.h;
        pt->mPointId1C = object.h;
        pt->mObj0 = NULL;
        pt->mObj4 = NULL;
        pt->mUnkFlag12 = 0;
        pt->mFlagInRange = 0;
        pt->mFlagNearby = 0;
        pt->mFlagLod = type == 2;
        pt->mArea1E = gmGlobalFlag42;
        pt->mAreaSub1F = gmGlobalFlag44;
        pt->mCounter1A = 0;
        if (isNew) {
            pt->mFlagCount = rollCount(rowId);
            pt->mTimer14 = 0.0f;
        }
    }
    return item.h != 0;
}

// ---------------------------------------------------------------------------
// mineRespawnPoint - (re)spawn the scene object for a mine point.
// ---------------------------------------------------------------------------
int CfMapMineManager::RespawnPoint(MinePoint* pt) {
    if (pt->mArea1E != gmGlobalFlag42 || pt->mAreaSub1F != gmGlobalFlag44) {
        return 0;
    }
    if (pt->mObj4 != NULL) {
        return 1;
    }

    cf::CfObjectPoint* point =
        static_cast<cf::CfObjectPoint*>(getInstance()->spawnMaskedObject(0x4000, 0, 0));
    if (point != NULL) {
        pt->mObj4 = point;

        BdatHeader* names = getFP("FLD_pointlist");
        u16 nameId = BdatValue::toU16(getBdatStringColumnValue(
            cf::CfBdat::spCurMineListFileData, "point_id", pt->mFlagId));
        ml::FixStr<64> name;
        BdatValue text;
        text.w = getBdatStringColumnValue(names, "name", nameId);
        name = text.str;
        ObjPoint_SetName_13FC(point, name.c_str(), 0xC);
        point->setPointEnabled(1);
        point->CfObject_setMoveTargetVec(&pt->mPos);
        point->mFlag90 = 0;
    }

    return pt->mObj4 != NULL;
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

    BdatHeader* file = cf::CfBdat::spCurMineListFileData;
    *outFlag = 0;
    memset(item, 0, sizeof(CItemData));

    BdatValue crystal;
    crystal.w = getBdatStringColumnValue(file, "get_id", pt->mFlagId);
    if (crystal.h == 0) {
        return 0;
    }

    item->enableFamFlag(crystal.h);
    CItem_initItemImplInstances(item)->setup(item);

    u16 family;
    u16 familyRow;
    BdatHeader* table = CItem_resolveFamilyBdat(crystal.h, &family, &familyRow);
    BdatValue rankType;
    rankType.w = getBdatStringColumnValue(table, "rank_type_up", familyRow);
    u32 rank = rankType.b;

    // Party skills (status 0x91) raise the chance of a good roll.
    cf::CActorParamStatusTable* status;
    int* id;
    int bonus = 0;
    id = CtrlObjectParam_GetSlotTableBase()->ids.arr1;
    for (int i = 0; i < 9; i++, id++) {
        if (1 <= *id && *id <= 8) {
            status = &CtrlObjectParam_GetCharEntry((u16)*id)->mStatusTable;
            if (status != NULL && status->TestBit(0x91)) {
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

    u16 areaRank = CtrlRemote_TouchBitByArg(0x800);
    if (areaRank > rank && gmGlobalFlag42 == 4) {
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
        CItem_initItemImplInstances(item)->setSlotSkill(item, i, 0);
        CItem_initItemImplInstances(item)->setSlotSkillValue(item, i, 0);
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
        BdatValue skill;
        skill.w = getBdatStringColumnValue(file, skillColumn, pt->mFlagId);
        u16 rate = BdatValue::toU8(
            getBdatStringColumnValue(file, rateColumn, pt->mFlagId));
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
                CItem_initItemImplInstances(item)->setSlotSkill(item, count, skill.h);
                CItem_initItemImplInstances(item)->setSlotSkillValue(item, count, value);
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
    BdatHeader* file = cf::CfBdat::spCurMineListFileData;
    int firstRow = Bdat_GetRowBase_B41C(file);
    int rowEnd = firstRow + Bdat_GetMaxRow_B1EC(file);
    u32 area = gmGlobalFlag42;
    u32 sub = gmGlobalFlag44;

    ReleasePoints();

    MinePoint point;
    for (int row = firstRow; row < rowEnd; row++) {
        MineNode* found = findPoint(row, gmGlobalFlag44, gmGlobalFlag42);
        if (found != NULL) {
            FillPointFromRow(row, &found->mItem, 0);
            if (found->mItem.mTimer14 < ml::epsilon) {
                RespawnPoint(&found->mItem);
                showPoint(&found->mItem, 1);
            } else if (area == found->mItem.mArea1E && sub == found->mItem.mAreaSub1F &&
                       mineHasNoActivePoint(found->mItem.mPointId1C, found->mItem.mArea1E,
                                            found->mItem.mAreaSub1F)) {
                showPoint(&found->mItem, 0);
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
    u32 area = gmGlobalFlag42;
    u32 sub = gmGlobalFlag44;
    f32 dt = CfRes_getScene()->getFrameDelta();

    if (pt->mTimer14 > 0.0f) {
        if (mineHasNoActivePoint(pt->mPointId1C, pt->mArea1E, pt->mAreaSub1F)) {
            pt->mTimer14 -= dt;
        }
        return;
    }

    pt->mTimer14 = 0.0f;
    if (pt->mFlagCount == 0 && area == pt->mArea1E && sub == pt->mAreaSub1F) {
        pt->mFlagCount = rollCount(pt->mFlagId);
        if (pt->mFlagCount != 0) {
            showPoint(pt, 1);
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
    BdatHeader* file;
    file = cf::CfBdat::spCurMineListFileData;
    area = gmGlobalFlag42;
    sub = gmGlobalFlag44;
    u16 progress = cf::CfGameManager::getQueuedFileEventCount();
    MineIter nearest(NULL);
    u32 selected = Selector_GetInstance() != NULL ? Selector_GetInstance()->getTargetId() : 0;

    for (MineIter it = points.begin(); it != points.end(); ++it) {
        it->mFlagInRange = 0;
        it->mFlagNearby = 0;
        if (it->mTimer14 > 0.0f || it->mFlagCount == 0) {
            UpdatePoint(&*it);
        } else if (area == it->mArea1E && sub == it->mAreaSub1F) {
            BdatValue first;
            first.w = getBdatStringColumnValue(file, "sflg1", it->mFlagId);
            BdatValue last;
            last.w = getBdatStringColumnValue(file, "eflg1", it->mFlagId);
            if (progress >= first.h && progress <= last.h) {
                it->mFlagInRange = 1;
                ml::CVec3 diff = it->mPos - pos;
                f32 height = ml::math::abs(diff.y);
                f32 distSq = diff.x * diff.x + diff.z * diff.z;
                if (height > 50.0f || distSq > 40000.0f) {
                    if (it->mObj0 != NULL) {
                        it->mObj0->mFlags68 |= 0x40;
                        it->mObj0 = NULL;
                    }
                } else {
                    if (it->mObj0 != NULL && it->mCounter1A > 0) {
                        it->mCounter1A--;
                    }
                    if (it->mCounter1A <= 0 && height < 2.5f && distSq < 6.25f &&
                        it->mObj4 != NULL) {
                        it->mFlagNearby = 1;
                        u32 id = it->mObj4->getTargetId();
                        if (id == selected) {
                            nearest = it;
                        }
                    }
                }
            } else if (it->mObj0 != NULL) {
                it->mObj0->setChildB59__(1);
                it->mObj0 = NULL;
            }
        }
    }
    return nearest;
}

// ---------------------------------------------------------------------------
// mineUpdateMsgRing - advance message-ring timers, pop the oldest when expired.
// ---------------------------------------------------------------------------
void CfMapMineManager::UpdateMsgRing() {
    f32 dt = CfRes_getScene()->getFrameDelta();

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
        CUICfManager_queueGetItemMenuText(mMsgs[0].mText.c_str());
        mMsgs.pop_front();
    }
}

// Play sound `id` a little later. Retail only has the inlined copy in UpdateAll; its 25.0f
// comes before UpdateAll's own constants, so the function was compiled ahead of it.
void CfMapMineManager::delaySound(u16 id) {
    for (MineSoundTimer* timer = mSnd; timer != mSnd + ARRAY_SIZE(mSnd); timer++) {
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
    if (pt->mObj4 != NULL) {
        if (lookupWorkAtAddr(pt->mObj4) != 0) {
            gmFileObject(pt->mObj4);
            pt->mObj4 = NULL;
        }
        pt->mObj4 = NULL;
    }
    if (!pt->mFlagLod || mineHasNoActivePoint(pt->mPointId1C, pt->mArea1E, pt->mAreaSub1F)) {
        showPoint(pt, 0);
    }
    pt->mTimer14 = 60.0f * (30.0f * BdatValue::toU8(getBdatStringColumnValue(
                                        cf::CfBdat::spCurMineListFileData, "reset_time",
                                        pt->mFlagId)));
}

// Play the delayed sounds whose time is up (name-guess: retail only has the inlined copy).
inline void CfMapMineManager::UpdateSounds() {
    f32 dt = CfRes_getScene()->getFrameDelta();
    for (MineSoundTimer* timer = mSnd; timer != mSnd + ARRAY_SIZE(mSnd); timer++) {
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
    if (player == NULL) {
        return;
    }

    UpdateMsgRing();
    UpdateSounds();
    ml::CVec3 pos(*player->CfObject_getPosVector());
    pos.y += 1.0f;

    if (mTime > 0.0f) {
        mTime -= CfRes_getScene()->getFrameDelta();
        if (mTime < 0.0f) {
            mTime = 0.0f;
        }
        return;
    }

    gmGameFlags &= ~0x80000000;
    MineIter nearest = findNearestPoint(mPoints, pos);
    if (nearest == MineIter(NULL) || cf::CfGameManager::isTimerActive() || !nearest->canMine() ||
        UIWin_HasPendingUpdate(1) || CMainMenu_IsOpen() || (gmGameFlags & 0xAFA40000) != 0 ||
        cf::CfGameManager::isAnyFieldFlagSet()) {
        return;
    }
    cf::CfCam* cam = cf::CfGameManager::getCameraDataBlock();
    if ((cam != NULL && cam->testFlag(0x01000000) != 0) ||
        !cf::CfGameManager::isSceneReadyForInput() || (gmGameFlags & 0x2000) != 0) {
        return;
    }
    if ((cf::CfGameManager::getCurrentPad()->mPressedButtonFlags & 0x10) == 0) {
        return;
    }

    CItemData item;
    u8 good;
    if (!DropItem(&*nearest, &item, &good)) {
        return;
    }
    if (item.lookupOrAlloc(NULL)) {
        minePoint(&*nearest);
        mTime = 60.0f;
        PlayCollectSfx(item.mByte7.mAtr, &nearest->mPos);
        cf::CfSoundMan::playActorSound(0, 60, 0, 0, 0.6f);

        delaySound(70 + (good != 0));

        MineMsg msg;
        msg.mText = CItem_initItemImplInstances(&item)->getName(&item);
        msg.mTime = 22.0f;
        if (mMsgs.size() == 16) {
            mMsgs.pop_front();
        }
        mMsgs.push_back(msg);

        u32 total = cf::CfGameManager::getEventValue40(0x70) + 1;
        cf::CfGameManager::setEventManagerValue(0x70, total);
        if (total == 1) {
            cf::CfGameManager::queueEventId(0x70);
        } else if (total == 50) {
            cf::CfGameManager::queueEventId(0x71);
        } else if (total == 500) {
            cf::CfGameManager::queueEventId(0x72);
        }
        if ((u16)CItem_initItemImplInstances(&item)->getRank(&item) >= 5) {
            cf::CfGameManager::queueEventId(0x76);
        }
        if (good != 0) {
            total = cf::CfGameManager::getEventValue40(0x73) + 1;
            cf::CfGameManager::setEventManagerValue(0x73, total);
            if (total == 1) {
                cf::CfGameManager::queueEventId(0x73);
            } else if (total == 7) {
                cf::CfGameManager::queueEventId(0x74);
            } else if (total == 77) {
                cf::CfGameManager::queueEventId(0x75);
            }
        }
        gmGameFlags |= 0x80000000;
    } else {
        UIWin_CreateSysWin0(
            (const char*)getBdatStringColumnValue(getFP("MNU_sysmes"), "name", 0x1B), NULL, 0);
    }
}

// ---------------------------------------------------------------------------
// minePlayCollectSfx - play a collection sound effect based on drop kind.
// ---------------------------------------------------------------------------
void CfMapMineManager::PlayCollectSfx(u32 kind, void* pos) {
    int sfx = 0;
    if (kind == 4) sfx = 0xB;
    else if (kind == 5) sfx = 0xC;
    else if (kind == 6) sfx = 0xD;
    else if (kind == 7) sfx = 0xE;
    else if (kind == 8) sfx = 0xF;
    else if (kind == 9) sfx = 0x10;

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == 0) return;
    cf::CfObjectEff* obj =
        static_cast<cf::CfObjectEff*>(cf::CfGameManager::createNpcActor(sfx));
    if (obj == 0) return;
    obj->bindPartnerO_(player, NULL);
    obj->CfObject_setMoveTargetVec((const ml::CVec3*)pos);
}

// ---------------------------------------------------------------------------
// mineHasNoActivePoint - true when no active point matches (id, area, sub).
// ---------------------------------------------------------------------------
int mineHasNoActivePoint(u32 pointId, int area, int sub) {
    if (CfMapMineManager::sInstance == NULL || pointId == 0) {
        return 1;
    }
    reslist<MinePoint>& points = CfMapMineManager::sInstance->mPoints;
    for (MineIter it = points.begin(); it != points.end(); ++it) {
        if (it->mId18 != 0 && it->isLod() && area == it->mArea1E && sub == it->mAreaSub1F &&
            pointId == it->mPointId1C && it->mFlagCount != 0) {
            return 0;
        }
    }
    return 1;
}

// ---------------------------------------------------------------------------
// mineSnapshotActivePoints - snapshot active points into a 6-byte record array.
// ---------------------------------------------------------------------------
void mineSnapshotActivePoints(MineSaveRecord* records) {
    memset(records, 0, 150 * sizeof(MineSaveRecord));
    for (MineIter it = CfMapMineManager::sInstance->mPoints.begin();
         it != CfMapMineManager::sInstance->mPoints.end(); ++it) {
        records->mTimer = (s16)it->mTimer14;
        records->mCount = it->mFlagCount;
        records->mRow = it->mFlagId;
        records->mArea = it->mArea1E;
        records->mSub = it->mAreaSub1F;
        records++;
    }
}

// ---------------------------------------------------------------------------
// mineLoadFromSave - rebuild point list from a 150-entry save record.
// The position is not saved: ScanPoints fills it from the list row.
// ---------------------------------------------------------------------------
void mineLoadFromSave(const MineSaveRecord* records) {
    mineResetAll();

    MinePoint point;
    point.mObj4 = NULL;
    point.mPointId1C = 0;
    point.mId18 = 0;
    point.mObj0 = NULL;
    point.mTimer14 = 0.0f;
    point.mUnkFlag10 = 0;
    point.mUnkFlag12 = 0;
    point.mCounter1A = 0;
    for (int i = 0; i < 150; i++, records++) {
        if (records->mRow == 0) {
            break;
        }
        point.mTimer14 = records->mTimer;
        point.mFlagCount = records->mCount;
        point.mFlagId = records->mRow;
        point.mArea1E = records->mArea;
        point.mAreaSub1F = records->mSub;
        CfMapMineManager::sInstance->mPoints.push_back(point);
    }
}
