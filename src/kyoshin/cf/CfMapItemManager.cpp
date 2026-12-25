#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfGimmick.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/code_800A3B24.hpp"
#include "kyoshin/cf/CHelpManager.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfRes.hpp"  // CfRes_getD80Flag (owner)
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/CtrlPlayerObj.hpp"
#include "kyoshin/cf/object/CActorState.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfHikariItemManager.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

// Column names, the "?" is replaced by a digit.
char sMapItemIdScratchKey[] = "itm?ID";
char sMapItemPerScratchKey[] = "itm?Per";

#include "kyoshin/harness_catalog.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include <math.h>
#include "monolib/math.hpp"
#include <new>

#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CfGameManager.hpp"





#include "kyoshin/code_8028130C.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
#include "kyoshin/menu/CMenuMapSelectSC.hpp"
#include "kyoshin/CFlagBuffer.hpp"
#include "kyoshin/CMainMenu.hpp"


// Set by CfGameManager; read by updateMapItems.
u8 gFixedMapItemFlag;

// Buffer filled by the +0x10 virtual (rollItemLottery / placeValueItem).
// Layout is identical to CfMapItem - callers copy it record-wise.

using cf::CfMapItemManager;
using cf::CfValueItemManager;

CfMapItemManager::CfMapItemManager() : mCount(0), mShownCount(0) {
    memset(&mItems, 0, sizeof(mItems));
}

CfMapItemManager::~CfMapItemManager() {}

// Clear every loaded map item (releasing each through the hikari-item
// manager singleton), then reset the manager's bookkeeping and item array.
void CfMapItemManager::clearMapItems() {
    for (u32 i = 1; i < mCount; i++) {
        if (mItems[i].handle != 0) {
            cf::CfHikariItemManager::getInstance()->removeRecord(mItems[i].handle);
            mItems[i].handle = 0;
        }
    }
    mCount = 0;
    mShownCount = 0;
    memset(&mItems, 0, sizeof(mItems));
}

inline void CfMapItemManager::removeItem(CfMapItem* item) {
    if (item->handle != 0) {
        cf::CfHikariItemManager::getInstance()->removeRecord(item->handle);
        item->handle = 0;
        if (mShownCount != 0) mShownCount--;
    }
}

inline void CfMapItemManager::expireItem(CfMapItem* item) {
    if (item->handle != 0) {
        item->handle->startFade();
        item->handle = 0;
        if (mShownCount != 0) mShownCount--;
    }
}

// name-guess: give the item its glow record, then let it settle for a few frames.
inline void CfMapItemManager::showItem(u32 index) {
    if (mItems[index].handle == 0) {
        bool visible = !isEventActive();
        mItems[index].handle = cf::CfHikariItemManager::getInstance()->addRecord(&mItems[index].pos, visible);
        mItems[index].mSettleFrames = 3;
        mShownCount++;
    } else if (mItems[index].mSettleFrames > 0) {
        mItems[index].mSettleFrames--;
    }
}

// name-guess: a u16 column of the item table.
static inline u16 getItemColumn16(BdatHeader* table, const char* column, u32 row) {
    return getBdatStringColumnValue(table, column, row).h;
}

int CfMapItemManager::placeMapItemPick(u32 row, CfMapItem* buf, int pick) {

    BdatHeader* table = this->getItemTable();
    // Build the "itm<pick>Per" weight-column key for this lottery slot.
    sMapItemIdScratchKey[3] = '1' + pick;

    // Spawn-offset columns (x/y/z) arrive as signed shorts converted to float.
    ml::CVec3 offs;
    BdatValue cellX = getBdatStringColumnValue(table, "posX", row);
    offs.x = cellX.s;

    BdatValue cellY = getBdatStringColumnValue(table, "posY", row);
    offs.y = cellY.s;

    BdatValue cellZ = getBdatStringColumnValue(table, "posZ", row);
    offs.z = cellZ.s;

    BdatValue cellCount = getBdatStringColumnValue(table, "Radius", row);
    u32 count = cellCount.h;

    BdatValue cellFlag = getBdatStringColumnValue(table, "snap", row);
    u8 flag = cellFlag.b;

    u16 weight = getItemColumn16(table, sMapItemIdScratchKey, row);

    buf->mPick = pick;
    buf->mFloating = 0;

    if (weight == 0) {
        // No weight for this pick: fall back to the plain itm1Per column.
        sMapItemIdScratchKey[3] = '1';
        weight = getItemColumn16(table, sMapItemIdScratchKey, row);
        if (weight != 0) {
            buf->mPick = 0;
        }
    }

    u16 sel = weight;
    if (sel != 0) {
        // Try up to 16 randomized offsets around the spawn point until a
        // ground probe succeeds.
        int placed = 0;
        ml::CVec3 probe;    // where the ground probe starts
        ml::CVec3 cur;      // accepted position
        for (int i = 0; i < 16; i++) {
            probe = randomAngleOffset(count * 100) * 0.01f + offs;
            cur = probe;
            if (flag != 0) {
                f32 ang;
                if (isEventActive()) {
                    ang = 0.0f;
                } else {
                    ang = nw4r::math::SinRad(ml::math::degToRad(45.0f));
                }
                probe.y -= 1.0f;
                if (probeGroundDown(&probe, &cur, 0x4a05, 30.0f, ang)) {
                    placed = 1;
                    break;
                }
            } else {
                // Unsnapped rows take any offset drawn.
                placed = 1;
            }
            // Try closer to the spawn point next.
            count = count * 15 / 16;
        }

        // Snap to the ground height when the object supports it.
        if (this->isEventActive() && placed == 0) {
            placed = 1;
            cur = offs;
            buf->mFloating = 1;
        }

        if (placed != 0) {
            // Lift the item off the ground.
            cur.y += 0.5f;
            buf->pos = cur;
            buf->mItemId = sel;
            buf->handle = 0;
            buf->mRow = row;
            buf->mRespawn = 0;
            buf->mInRange = 0;
            buf->mReady = 0;
            buf->mRespawnTime = 0.0f;
            buf->mSettleFrames = 0;
        } else {
            this->isEventActive();
            sel = 0;
        }
    }

    return sel != 0;
}

// cf::CfMapItemManager +0x0C slot: no event active.
int CfMapItemManager::isEventActive() { return 0; }

// Weighted lottery over up to 8 columns: roll mtRand(100), walk cumulative
// weights from the bdat row, and forward the winning column index.
// cf::CfMapItemManager +0x10 slot: weighted lottery over itm1Per..itm8Per,
// then place via placeMapItemPick with the winning column.
int CfMapItemManager::placeItem(u32 row, CfMapItem* item) {
    BdatValue col;
    int total = 0;
    int rnd = ml::math::mtRand(100);
    int pick = 0;
    BdatHeader* table = getItemTable();
    for (int i = 0; i < 8; i++) {
        sMapItemPerScratchKey[3] = '1' + i;
        col = getBdatStringColumnValue(table, sMapItemPerScratchKey, row);
        int next = col.b + total;
        if (rnd >= total && rnd < next) {
            pick = i;
            break;
        }
        total = next;
    }
    return placeMapItemPick(row, item, pick);
}

// cf::CfValueItemManager +0x10 override: place with lottery pick 0.
int CfValueItemManager::placeItem(u32 row, CfMapItem* item) {
    return placeMapItemPick(row, item, 0);
}

// cf::CfMapItemManager +0x14: bdat table handle cached by CfBdat at 806640C0.
BdatHeader* CfMapItemManager::getItemTable() { return ::cf::CfBdat::spCurLItemListFileData; }

// cf::CfValueItemManager +0x14 override: table handle at 806640D0.
BdatHeader* CfValueItemManager::getItemTable() { return ::cf::CfBdat::spFldValPopListFileData; }

// cf::CfMapItemManager +0x08 slot: collect the current map's item entries
// into mItems.  When gFixedMapItemFlag (fixed-position flag) is set, synthesize
// each entry from ml::CVec3::zero instead of asking the +0x10 virtual.
void CfMapItemManager::collectItems() {
    CBdat::getInstance();
    // `end` is declared in front: at its first use it changes the code.
    BdatHeader* table = getItemTable();
    s32 end;
    s32 row = (s32)CBdat::getRowBase(table);
    end = row + (s32)CBdat::getMaxRow(table);
    f32 respawnTime = 0.0f;
    if (gFixedMapItemFlag) {
        u8 minutes = 1;
        respawnTime = 60.0f * (30.0f * minutes);
    }
    this->mCount = 1;

    while (row < end) {
        // Column value consumed as its low byte.
        u32 count = getBdatStringColumnValue(table, "popNum", row).b;
        CfMapItem buf;
        for (u16 i = 0; i < count; i++) {
            if (gFixedMapItemFlag) {
                // Every row gets one waiting slot; updateMapItems places it.
                buf.pos = ml::CVec3::zero;
                buf.mSettleFrames = 0;
                buf.mItemId = 0;
                buf.handle = 0;
                buf.mRow = 0;
                buf.mPick = 0;
                buf.mRespawn = 0;
                buf.mFloating = 0;
                buf.mRow = row;
                buf.mRespawn = 1;
                buf.mRespawnTime = respawnTime;
                mItems[mCount++] = buf;
            } else if (placeItem(row, &buf)) {
                mItems[mCount++] = buf;
            }
        }
        row++;
    }
}

// cf::CfValueItemManager +0x08 override: collect item entries, filtering by
// the map's item-type column and the flag table at row + 0x2b9c.
void CfValueItemManager::collectItems() {
    CBdat::getInstance();
    BdatHeader* table = getItemTable();
    s32 end;
    s32 row = (s32)CBdat::getRowBase(table);
    end = row + (s32)CBdat::getMaxRow(table);
    this->mCount = 1;

    while (row < end) {
        int mapId = getBdatStringColumnValue(table, "mapID", row).b;
        if (mapId == gCurFldMapRow && getGameFlag((u32)(row + FLAG_VAL_POP)) == 0) {
            u32 count = getBdatStringColumnValue(table, "popNum", row).b;
            CfMapItem buf;
            for (u16 i = 0; i < count; i++) {
                if (placeItem(row, &buf)) {
                    mItems[mCount] = buf;
                    mCount++;
                }
            }
        }
        row++;
    }
}

void CfMapItemManager::setItemEnable(u32 enable) {
    cf::CfHikariItemManager::getInstance()->SetEnableBit0(enable);
}

// Counts an empty place down and puts an item there again when its time is up; when that fails it tries again after a
// minute.
// An ordinary member that is inlined below and stripped. Evidence: its 3600.0f stands in the pool in front of the
// constants of updateMapItems, which an inline member does not give.
void CfMapItemManager::tickRespawn(CfMapItem* item) {
    f32 delta = cf::CfRes::getScene()->getFrameDelta();
    if (item->mRespawnTime > 0.0f) {
        item->mRespawnTime -= delta;
    } else {
        item->mRespawnTime = 0.0f;
        if (CfMapItemManager::placeItem(item->mRow, item) == 0) {
            item->mRespawnTime = 3600.0f;
        }
    }
}


// Runs the respawn times, places and takes away items by area, clock, story and season. Returns the index of the
// nearest item that can be picked up.
int CfMapItemManager::updateMapItems(const ml::CVec3* pos) {
    CBdat::getInstance();
    BdatHeader* table = getItemTable();
    u16 weather = getWeather();
    u16 time = cf::CfGameManager::getTimeOfDay();
    u16 story = cf::CfGameManager::getStoryProgress();
    f32 farthest = 100.0f;
    int found = 0;
    int farthestIndex = 0;

    for (u32 i = 1; i < mCount; i++) {
        CfMapItem* item = &mItems[i];
        item->mInRange = 0;
        item->mReady = 0;
        if (item->mItemId == 0) {
            if (item->mRespawn) {
                tickRespawn(item);
            }
            continue;
        }

        u32 row = item->mRow;
        if (row == 0) continue;
        item->mStoryHidden = 0;
        item->mQuestHidden = 0;
        item->mTimeHidden = 0;

        ml::CVec3 diff = item->pos - *pos;
        f32 height = ml::math::abs(diff.y);
        f32 distSq = diff.x * diff.x + diff.z * diff.z;
        if (distSq > 40000.0f || ml::math::abs(height) > 100.0f) {
            removeItem(&mItems[i]);
            continue;
        }

        BdatValue popTimeCell = getBdatStringColumnValue(table, "popTime", row);
        u32 popTime = popTimeCell.b;
        BdatValue wtrTypeCell = getBdatStringColumnValue(table, "wtrType", row);
        u32 wtrType = wtrTypeCell.b;
        if (popTime != 0 && popTime != time) {
            mItems[i].mTimeHidden = 1;
            expireItem(&mItems[i]);
            continue;
        }
        if (wtrType != 0 && wtrType != weather) {
            mItems[i].mTimeHidden = 1;
            expireItem(&mItems[i]);
            continue;
        }

        BdatValue questId = getBdatStringColumnValue(table, "questID", row);
        if (questId.h != 0) {
            BdatValue stepCell = getBdatStringColumnValue(table, "quest_STFLG", row);
            u32 step = stepCell.asU8();
            if (step != cf::CfGameManager::getQuestProgress(questId.h)) {
                mItems[i].mQuestHidden = 1;
                expireItem(&mItems[i]);
                continue;
            }
        }

        if (!isEventActive()) {
            BdatValue gimmickId = getBdatStringColumnValue(table, "gimmickID", row);
            if (gimmickId.h != 0 && cf::CfGimmick::isFlagSet(gimmickId.h) == 0) {
                expireItem(&mItems[i]);
                continue;
            }
        }

        BdatValue storyMin = getBdatStringColumnValue(table, "S_FLG_MIN", row);
        BdatValue storyMax = getBdatStringColumnValue(table, "S_FLG_MAX", row);
        if (story >= storyMin.h && story <= storyMax.h) {
            mItems[i].mInRange = 1;
            if (height > 50.0f || distSq > 22500.0f) {
                removeItem(&mItems[i]);
                continue;
            }

            showItem(i);

            if (mItems[i].mSettleFrames <= 0) {
                mItems[i].mReady = 1;
                if (height < 1.5f && distSq < 2.25f) {
                    found = i;
                } else if (distSq > farthest) {
                    farthest = distSq;
                    farthestIndex = i;
                }
            }
        } else {
            mItems[i].mStoryHidden = 1;
            expireItem(&mItems[i]);
        }
    }

    // Too many visible items: drop the farthest one.
    if (mShownCount > 50 && farthestIndex != 0) {
        removeItem(&mItems[farthestIndex]);
    }
    return found;
}

// Pick up the item under the player, then empty its slot or arm its respawn.
void CfMapItemManager::tryPickupMapItem() {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == 0) return;
    if ((gmGameFlags & 0x00400000) || cf::CfGameManager::isEventActive() != 0 ||
        (gmGameFlags & 0xAFA40000) || cf::CfGameManager::isSceneActive() != 0 ||
        cf::CfGameManager::isSceneReadyForInput() == 0) {
        return;
    }

    ml::CVec3 pos = *player->getPosVector();
    pos.y += 1.0f;
    int index = updateMapItems(&pos);
    if (index == 0) return;
    if (cf::CfGameManager::isPlayerFree(0) == 0) return;
    cf::CfObjectActor* actor = getObjectActor(player);
    if (actor == 0) return;
    if (CMainMenu::checkOpenState() != 0 || CMenuMapSelectSC::isCreated()) return;

    // Not in battle, and in one of the statuses 3 / 4.
    bool inBattle = false;
    cf::CBattleManager* battle = cf::CBattleManager::getInstance();
    if (battle != 0) {
        inBattle = battle->mActorList1.size() != 0;
    }
    bool canPickup = !inBattle && (actor->hasActorStatus(3) || actor->hasActorStatus(4));
    if (!canPickup) return;

    CfMapItem* item = &mItems[index];
    u16 itemId = item->mItemId;
    CItemData* record = CItemBlock::addItem(itemId, 1);
    if (record == 0) return;
    if (record->mWord.mKind == 10) {
        cf::CHelpManager::sInstance->mGotCollectible = 1;
    }
    expireItem(item);
    cf::CfSoundMan::playActorSound(0, 0x45, 0, 0, 0.6f);
    if (isEventActive()) {
        // Value items are taken for good.
        CUICfManager::queueGetItemMenu(itemId);
        setGameFlag(item->mRow + FLAG_VAL_POP, 1);
        item->clear();
    } else {
        CUICfManager::queueGetItemMenu(itemId);
        BdatValue minutes = getBdatStringColumnValue(::cf::CfBdat::spFldMapListFileData, "e_repoptime", gCurFldMapRow);
        if (minutes.b != 0) {
            item->mItemId = 0;
            item->handle = 0;
            item->mRespawn = 1;
            item->mRespawnTime = 60.0f * (30.0f * minutes.b);
        } else {
            item->clear();
        }
    }
    CFlagBuffer::updateRecord(2, itemId, 0);
    cf::CfGameManager::disableButtons(6.0f);
}

// cf::CfValueItemManager +0x0C override: an event is always active.
int CfValueItemManager::isEventActive() { return 1; }
