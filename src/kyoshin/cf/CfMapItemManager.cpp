#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/cf/CfGimmick.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfGeometry.hpp"
#include "kyoshin/cf/CHelpManager.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/object/CActorState.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfHikariItemManager.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

// Column names, the "?" is replaced by a digit.
char sMapItemIdScratchKey[] = "itm?ID";
char sMapItemPerScratchKey[] = "itm?Per";

#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include <math.h>
#include "monolib/math.hpp"
#include <new>

#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

#include "kyoshin/Award.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/menu/CMenuMapSelectSC.hpp"
#include "kyoshin/CQuestData.hpp"
#include "kyoshin/CMainMenu.hpp"

// Set by CfGameManager; read by updateMapItems.
u8 gFixedMapItemFlag;

using cf::CfMapItemManager;
using cf::CfValueItemManager;

CfMapItemManager::CfMapItemManager() : mCount(0), mShownCount(0) {
    memset(&mItems, 0, sizeof(mItems));
}

CfMapItemManager::~CfMapItemManager() {}

void CfMapItemManager::clearMapItems() {
    for (u32 i = 1; i < mCount; i++) {
        if (mItems[i].mGlow != nullptr) {
            cf::CfHikariItemManager::getInstance()->removeRecord(mItems[i].mGlow);
            mItems[i].mGlow = nullptr;
        }
    }
    mCount = 0;
    mShownCount = 0;
    memset(&mItems, 0, sizeof(mItems));
}

inline void CfMapItemManager::removeItem(CfMapItem* item) {
    if (item->mGlow != nullptr) {
        cf::CfHikariItemManager::getInstance()->removeRecord(item->mGlow);
        item->mGlow = nullptr;
        if (mShownCount != 0) mShownCount--;
    }
}

inline void CfMapItemManager::expireItem(CfMapItem* item) {
    if (item->mGlow != nullptr) {
        item->mGlow->startFade();
        item->mGlow = nullptr;
        if (mShownCount != 0) mShownCount--;
    }
}

// name-guess: gives the item its glow, then lets it settle for a few frames.
inline void CfMapItemManager::showItem(u32 index) {
    if (mItems[index].mGlow == nullptr) {
        bool visible = !isValueItemManager();
        mItems[index].mGlow = cf::CfHikariItemManager::getInstance()->addRecord(&mItems[index].pos, visible);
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

int CfMapItemManager::placeMapItemPick(u32 row, CfMapItem* item, int pick) {
    BdatHeader* table = this->getItemTable();
    sMapItemIdScratchKey[3] = '1' + pick;

    ml::CVec3 origin;
    BdatValue cellX = getBdatStringColumnValue(table, "posX", row);
    origin.x = cellX.s;

    BdatValue cellY = getBdatStringColumnValue(table, "posY", row);
    origin.y = cellY.s;

    BdatValue cellZ = getBdatStringColumnValue(table, "posZ", row);
    origin.z = cellZ.s;

    BdatValue cellRadius = getBdatStringColumnValue(table, "Radius", row);
    u32 radius = cellRadius.h;

    BdatValue cellSnap = getBdatStringColumnValue(table, "snap", row);
    u8 snap = cellSnap.b;

    u16 itemId = getItemColumn16(table, sMapItemIdScratchKey, row);

    item->mPick = pick;
    item->mFloating = 0;

    if (itemId == 0) {
        // Nothing in this column: takes the first one.
        sMapItemIdScratchKey[3] = '1';
        itemId = getItemColumn16(table, sMapItemIdScratchKey, row);
        if (itemId != 0) {
            item->mPick = 0;
        }
    }

    u16 chosenId = itemId;
    if (chosenId != 0) {
        // Up to 16 tries for a place with ground around the point.
        int placed = 0;
        ml::CVec3 probe;    // where the ground probe starts
        ml::CVec3 place;
        for (int i = 0; i < 16; i++) {
            probe = randomAngleOffset(radius * 100) * 0.01f + origin;
            place = probe;
            if (snap != 0) {
                f32 ang;
                if (isValueItemManager()) {
                    ang = 0.0f;
                } else {
                    ang = nw4r::math::SinRad(ml::math::degToRad(45.0f));
                }
                probe.y -= 1.0f;
                if (probeGroundDown(&probe, &place, SCN_COLI_SKIP_PC, 30.0f, ang)) {
                    placed = 1;
                    break;
                }
            } else {
                placed = 1;
            }
            // Closer to the point next time.
            radius = radius * 15 / 16;
        }

        // A value item is there in any case.
        if (this->isValueItemManager() && placed == 0) {
            placed = 1;
            place = origin;
            item->mFloating = 1;
        }

        if (placed != 0) {
            place.y += 0.5f;
            item->pos = place;
            item->mItemId = chosenId;
            item->mGlow = nullptr;
            item->mRow = row;
            item->mRespawn = 0;
            item->mInRange = 0;
            item->mReady = 0;
            item->mRespawnTime = 0.0f;
            item->mSettleFrames = 0;
        } else {
            this->isValueItemManager();
            chosenId = 0;
        }
    }

    return chosenId != 0;
}

bool CfMapItemManager::isValueItemManager() { return false; }

// Draws one of the eight columns by their shares in percent and places its item.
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

// Value items are always those of the first column.
int CfValueItemManager::placeItem(u32 row, CfMapItem* item) {
    return placeMapItemPick(row, item, 0);
}

BdatHeader* CfMapItemManager::getItemTable() { return ::cf::CfBdat::spCurLItemListFileData; }

BdatHeader* CfValueItemManager::getItemTable() { return ::cf::CfBdat::spFldValPopListFileData; }

// Collects the items of the current map. With gFixedMapItemFlag all places start empty and get their item after a
// minute.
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
                // Only empty slots, as many as the row asks for; tickRespawn puts the items there.
                buf.pos = ml::CVec3::zero;
                buf.mSettleFrames = 0;
                buf.mItemId = 0;
                buf.mGlow = nullptr;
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

// Collects the items of the current map whose flag is not set yet.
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
    cf::CfHikariItemManager::getInstance()->setVisible(enable);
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

// Runs the respawn times, places and takes away items by area, clock, story and season. Returns the index of an
// item that can be picked up, 0 for none; when several are in reach it is the last one.
int CfMapItemManager::updateMapItems(const ml::CVec3* pos) {
    CBdat::getInstance();
    BdatHeader* table = getItemTable();
    u16 weather = getWeather();
    u16 timeOfDay = cf::CfGameManager::getTimeOfDay();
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
        if (popTime != 0 && popTime != timeOfDay) {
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

        if (!isValueItemManager()) {
            BdatValue gimmickId = getBdatStringColumnValue(table, "gimmickID", row);
            if (gimmickId.h != 0 && !cf::CfGimmick::isFlagSet(gimmickId.h)) {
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

    // Too many items are shown: drop the farthest one.
    if (mShownCount > 50 && farthestIndex != 0) {
        removeItem(&mItems[farthestIndex]);
    }
    return found;
}

// Pick up the item under the player, then empty its slot or arm its respawn.
void CfMapItemManager::tryPickupMapItem() {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == nullptr) return;
    if ((gmGameFlags & GAME_FLAG_EVENT) || cf::CfGameManager::isEventActive() ||
        (gmGameFlags & GAME_MASK_BUSY) || cf::CfGameManager::isFadeOutDone() ||
        !cf::CfGameManager::isFadeInDone()) {
        return;
    }

    ml::CVec3 pos = *player->getPosVector();
    pos.y += 1.0f;
    int index = updateMapItems(&pos);
    if (index == 0) return;
    if (!cf::CfGameManager::isPlayerFree(0)) return;
    cf::CfObjectActor* actor = getObjectActor(player);
    if (actor == nullptr) return;
    if (CMainMenu::isAnyScreenOpen() != 0 || CMenuMapSelectSC::isCreated()) return;

    // Not in battle, and only while he stands, walks or jumps.
    bool inBattle = false;
    cf::CBattleManager* battle = cf::CBattleManager::getInstance();
    if (battle != nullptr) {
        inBattle = battle->mActors.size() != 0;
    }
    bool canPickup = !inBattle && (actor->hasActorStatus(cf::ACTOR_STATE_IDLE) ||
        actor->hasActorStatus(cf::ACTOR_STATE_JUMP));
    if (!canPickup) return;

    CfMapItem* item = &mItems[index];
    u16 itemId = item->mItemId;
    CItemData* record = CItemBlock::addItem(itemId, 1);
    if (record == nullptr) return;
    if (record->mWord.mKind == ITEM_KIND_COLLECT) {
        cf::CHelpManager::sInstance->mGotCollectible = true;
    }
    expireItem(item);
    cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_COMMON, 0x45, 0, 0, 0.6f);
    if (isValueItemManager()) {
        // Value items are taken for good.
        CUICfManager::createGetItemMenu(itemId);
        setGameFlag(item->mRow + FLAG_VAL_POP, 1);
        item->clear();
    } else {
        CUICfManager::createGetItemMenu(itemId);
        BdatValue minutes = getBdatStringColumnValue(::cf::CfBdat::spFldMapListFileData, "e_repoptime", gCurFldMapRow);
        if (minutes.b != 0) {
            item->mItemId = 0;
            item->mGlow = nullptr;
            item->mRespawn = 1;
            item->mRespawnTime = 60.0f * (30.0f * minutes.b);
        } else {
            item->clear();
        }
    }
    CQuestData::reportToQuests(QUEST_GOAL_ITEM, itemId, 0);
    cf::CfGameManager::disableButtons(6.0f);
}

bool CfValueItemManager::isValueItemManager() { return true; }
