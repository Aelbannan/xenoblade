#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include "kyoshin/CMiniMap.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/FixStr.hpp"
#include <nw4r/lyt.h>
#include <types.h>
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "kyoshin/cf/object/CfObjectNpc.hpp"
#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/menu/CMenuVision.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

u16 sMiniMapRowIds[0x24] = {
    0x0000, 0x0065, 0x00C9, 0x012D, 0x0191, 0x0192, 0x01F5, 0x0259,
    0x02BD, 0x0321, 0x0385, 0x03E9, 0x044D, 0x04B1, 0x04B2, 0x0515,
    0x0579, 0x05DD, 0x0641, 0x0641, 0x06A5, 0x0709, 0x076D, 0x07D1,
    0x0835, 0x0899, 0x08FD, 0x0961, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000,
};

const char* sMiniMapGroupPaneNames[12] = {
    "txt_obj", "txt_land", "txt_map_jump", "txt_crystal", "txt_commu",
    "txt_shop", "txt_qst1", "txt_qst2", "txt_navi", "txt_qst3", "txt_scene", nullptr,
};
const char* sMiniMapClearedPaneNames[12] = {
    "txt_obj", "txt_map_jump", "txt_crystal", "txt_commu", "txt_shop",
    "txt_qst1", "txt_qst2", "txt_navi", "txt_qst3", "txt_scene", nullptr, nullptr,
};
const char* sMiniMapMarkerListNames[28] = {
    "markerlist0000", "markerlist0101", "markerlist0201", "markerlist0301",
    "markerlist0401", "markerlist0402", "markerlist0501", "markerlist0601",
    "markerlist0701", "markerlist0801", "markerlist0901", "markerlist1001",
    "markerlist1101", "markerlist1201", "markerlist1202", "markerlist1301",
    "markerlist1401", "markerlist1501", "markerlist1601", "markerlist1601",
    "markerlist1701", "markerlist1801", "markerlist1901", "markerlist2001",
    "markerlist2101", "markerlist2201", "markerlist2301", "markerlist2401",
};

#include <revolution/gx/GXPixel.h>
#include <stdio.h>
#include "kyoshin/CfEnumListHolder.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CScriptObjectTable.hpp"
#include "kyoshin/cf/CfObjEnumList.hpp"
#include "kyoshin/menu/CMenuMapSelect.hpp"
#include "kyoshin/menu/CMenuMapSelectSC.hpp"
#include "kyoshin/menu/CMenuSymbolMark.hpp"
#include "kyoshin/CUICfManager.hpp"

CMenuMiniMap2* spMiniMap2;
float sClockFrameStep = 0.2f;                               // clock-hand frames per game minute
f32 sClockFrameBase = 11.0f * (60.0f * sClockFrameStep);   // the dial starts at 11:00
BdatHeader* spMiniMapBdat;   // current map's "minimaplist%04d" floor table
s32 sMiniMapFrameCounter;   // frame counter (periodic cleanup gate)

// A picture with an icon of SYS_iconlist, or NULL when there is none.
static inline nw4r::lyt::Pane* MiniMapCreatePicture(u32 iconId, const char* name, f32 x, f32 y, u32 color) {
    if (!iconId) return nullptr;
    if (!name) return nullptr;
    char* texName = MakeIconTplName(iconId);
    TPLPalette* tpl = static_cast<TPLPalette*>(
        CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
    if (tpl == nullptr) return nullptr;
    nw4r::lyt::Pane* pane = CLibLayout::createPicture(tpl);
    pane->SetName(name);
    pane->SetTranslate(nw4r::math::VEC3(x, y, 0.0f));
    PaneSetVtxColorAll(pane, color);
    pane->SetVisible(true);
    return pane;
}

// Pull a marker offset back to the edge of the visible circle.
inline void CMiniMapGimmickData::ClampToRadius(ml::CVec3& v, f32 radius) {
    if (PSVECMag(v) > radius) {
        f32 k = radius / nw4r::math::FSqrt(nw4r::math::VEC3LenSq(v));
        v.x *= k;
        v.z *= k;
    }
}

// Unlink a named pane from its parent and destroy it.
static inline void MiniMapDeletePane(nw4r::lyt::Layout* layout, const char* name) {
    nw4r::lyt::Pane* pane = layout->GetRootPane()->FindPaneByName(name, true);
    CLibLayout::destroyPane(pane);
}

// Destroy every child of a pane of the minimap layout.
inline void CMiniMap::DeleteChildren(nw4r::lyt::Pane* parent) {
    nw4r::lyt::PaneList& children = parent->GetChildList();
    nw4r::lyt::Layout* layout = mLayout;
    for (nw4r::lyt::PaneList::Iterator it = children.GetBeginIter(); it != children.GetEndIter();) {
        nw4r::lyt::PaneList::Iterator next = it;
        ++next;
        MiniMapDeletePane(layout, it->GetName());
        it = next;
    }
}

MiniMapTable::MiniMapTable() {
    mTable = nullptr;
    mLayout = nullptr;
    mScale = 0.0f;
    mMarkerParentPane = nullptr;
    mLandmarkTable = CBdat::getInstance()->getFP("landmarklist");
    // The two flag columns are flat, so they are indexed through a running row offset.
    u32 idx = 0;
    for (u32 i = 0; i < 3; i++) {
        for (u32 j = 0; j < 5; j++) {
            mMarkerIds[i][j] = 0;
            mMarkerPanes[i][j] = nullptr;
            field_2E[idx + j] = 0;
            mPaneAttached[idx + j] = 0;
        }
        idx += 5;
    }
}

// Build one marker picture pane per landmark row of the current map (at most 15).
void MiniMapTable::BuildMarkerPanes(BdatHeader* table, nw4r::lyt::Layout* layout, f32 scale) {
    mLayout = layout;
    mTable = table;
    mScale = scale;
    mMarkerParentPane = layout->GetRootPane()->FindPaneByName("txt_land", true);

    CBdat::getInstance();
    u16 count = CBdat::getMaxRow(mLandmarkTable);
    u8 n = 0;
    for (u16 i = 1; i <= count; i++) {
        int mapId = BdatGetU8Direct(mLandmarkTable, "mapID", i);
        if (mapId != gCurFldMapRow)
            continue;
        if (BdatGetU8Direct(mLandmarkTable, "category", i) == 2)
            continue;

        char buf[0x20];
        sprintf(buf, "pic_land%d", i);
        nw4r::lyt::Pane* pane = MiniMapCreatePicture(CMenuSymbolMark::ICON_LANDMARK, buf, 0.0f, 0.0f, -1);
        if (pane != nullptr) {
            mMarkerPanes[0][n] = pane;
            mMarkerIds[0][n] = i;
            ml::CVec3 pos;
            cf::CfBdat::readLandmarkPos(pos, i);
            mMarkerPositions[0][n] = pos;
            mPaneAttached[n] = 0;
            n++;
            if (n >= 15) break;
        }
    }
}

// Shows the landmarks that the player knows, on his floor and in range.
void MiniMapTable::PlaceMarkers(u32 row) {
    if (mLayout == nullptr) return;

    cf::CfObjectActor* player =
        static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (player == nullptr) return;

    BdatHeader* bdat = spMiniMapBdat;
    u8 count = CBdat::getMaxRow(bdat);
    u8 playerFloor = 0;
    for (u8 i = 1; i <= count; i++) {
        s16 height = BdatGetS16Direct(bdat, "height", i);
        if (height > player->getPosVector()->y) {
            playerFloor = i;
            break;
        }
    }

    f32 range = 45.0f * mScale;
    f32 rangeSq = range * range;
    for (u8 j = 0; j < 15; j++) {
        u16 markerId = mMarkerIds[0][j];
        if (markerId == 0) break;
        if (mMarkerPanes[0][j] == nullptr) continue;
        if (getGameFlag(markerId + FLAG_LANDMARK) == 0) continue;

        bool found = false;
        for (u8 k = 1; k <= count; k++) {
            s16 height = BdatGetS16Direct(bdat, "height", k);
            if (height > mMarkerPositions[0][j].y) {
                if (playerFloor == k) found = true;
                break;
            }
        }

        ml::CVec3 diff = *player->getPosVector() - mMarkerPositions[0][j];
        if (diff.lenSq() > rangeSq || !found) {
            if (mPaneAttached[j] != 0) {
                mMarkerParentPane->RemoveChild(mMarkerPanes[0][j]);
                mPaneAttached[j] = 0;
            }
        } else {
            if (mPaneAttached[j] == 0) {
                mMarkerParentPane->PrependChild(mMarkerPanes[0][j]);
                mMarkerPanes[0][j]->SetVisible(true);
                mPaneAttached[j] = 1;
            }
            s32 gx = diff.x / mScale;
            s32 gz = diff.z / mScale;
            gx *= -1;
            mMarkerPanes[0][j]->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
        }
    }
}

CMiniMapGimmickData::CMiniMapGimmickData() {
    mBdatTable = nullptr;
    mLayout = nullptr;
    mScale = 0.0f;
    mRowCount = 0;
    mNextRow = 0;
    mMarkerParentPane = nullptr;
    mShownTableIndex = 0;
    mMarkCount = 0;
    for (int i = 0; i < 25 * 8; i++) {
        mShownTableA[i] = 0;
        mShownTableB[i] = 0;
    }
}

void CMiniMapGimmickData::InitGimmickTables(BdatHeader* table, nw4r::lyt::Layout* layout, f32 scale) {
    mBdatTable = table;
    mLayout = layout;
    mScale = scale;
    mMarkerParentPane = layout->GetRootPane()->FindPaneByName("txt_qst3", true);
    mRowCount = CBdat::getMaxRow(table);

    for (s32 i = 0; i < mRowCount; i++) {
        mRowTypes[i] = BdatGetU8Direct(mBdatTable, "type", i + 1);
        if (mRowTypes[i] == 0) continue;
        mMarkerIds[i] = BdatGetU16Direct(mBdatTable, "marker", i + 1);
        u16 id = BdatGetU16Direct(mBdatTable, "quest_no", i + 1);
        BdatHeader* entry = GetQuestTable(id);
        mIsStoryQuest[i] = BdatGetU8Direct(entry, "qst_genre", id) == QUEST_GENRE_STORY;
        if (!mIsStoryQuest[i]) {
            u16 relate = BdatGetU16Direct(mBdatTable, "relate_no", i + 1);
            if (relate != 0) {
                mIsStoryQuest[i] = BdatGetU8Direct(entry, "qst_genre", relate) == QUEST_GENRE_STORY;
            }
        }
    }

    for (s32 j = 0; j < mRowCount; j++) {
        bool res = isMapMarkShown(mBdatTable, j + 1);
        mShownTableA[j] = res;
        mShownTableB[j] = res;
    }
}

// Finds out which gimmicks have a mark now. True when all rows are done.
u32 CMiniMapGimmickData::UpdateShownRows() {
    u32 ret = 0;
    s32 end;
    s32 count = mRowCount;
    s32 i = mNextRow;
    if (i >= count) {
        ret = 1;
    } else {
        u8* tab = ((mShownTableIndex != 0) ? mShownTableA
                                            : mShownTableB);
        end = i + count;
        while (i < end) {
            *(tab + i) = isMapMarkShown(mBdatTable, i + 1);
            mNextRow += 1;
            if (mNextRow >= mRowCount) {
                ret = 1;
                break;
            }
            i++;
        }
    }
    UpdateGimmickRows();
    return ret;
}

// Moves the marks with the player. Quest marks stay at the edge of the map, others disappear out of range.
void CMiniMapGimmickData::UpdateGimmickRows() {
    cf::CfObjectActor* player =
        static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (player == nullptr) return;

    ml::CVec3 ppos = *player->getPosVector();
    f32 radius = 60.0f * mScale;
    f32 rangeSq = (45.0f * mScale) * (45.0f * mScale);

    for (s32 i = 0; i < mMarkCount; i++) {
        ml::CVec3 diff = ppos - mRowPositions[i];

        if (mIsStoryMark[i] != 0) {
            ClampToRadius(diff, radius);
        } else if (diff.lenSq() > rangeSq) {
            mMarkerPanes[i]->SetVisible(false);
            continue;
        }

        s32 gx = diff.x / mScale;
        s32 gz = diff.z / mScale;
        gx *= -1;
        mMarkerPanes[i]->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
    }
}

// Makes the marks again, for the gimmicks that are shown and on the player's floor.
void CMiniMapGimmickData::RebuildGimmickPanes() {
    if (mLayout == nullptr) return;

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == nullptr) return;

    mNextRow = 0;
    mShownTableIndex = !mShownTableIndex;
    mMarkCount = 0;

    nw4r::lyt::Pane* scene = mLayout->GetRootPane()->FindPaneByName("txt_scene", true);
    if (scene != nullptr) scene->SetVisible(true);

    BdatHeader* bdat = spMiniMapBdat;
    u8 count = CBdat::getMaxRow(bdat);
    u8 playerFloor = 0;
    for (u8 i = 1; i <= count; i++) {
        s16 height = BdatGetS16Direct(bdat, "height", i);
        if (height > player->getPosVector()->y) {
            playerFloor = i;
            break;
        }
    }

    for (s32 i = 0; i < mRowCount; i++) {
        const u8* enabled = mShownTableIndex ? mShownTableB : mShownTableA;
        if (enabled[i] == 0) continue;
        if (mRowTypes[i] == 0) continue;

        u32 id = mMarkerIds[i];
        bool found = false;
        char name[0x20];
        switch (mRowTypes[i]) {
        case QUEST_MARK_NPC: {
            reslist<cf::CfObject*>* list = getNpcObjList();
            for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                cf::CfObject* obj = *it;
                if (id != obj->mDataIndex) continue;
                if (!mIsStoryQuest[i] && !obj->isVisible()) continue;
                bool onFloor = false;
                for (u8 k = 1; k <= count; k++) {
                    s16 height = BdatGetS16Direct(bdat, "height", k);
                    if (height > obj->getPosVector()->y) {
                        if (playerFloor == k) onFloor = true;
                        break;
                    }
                }
                if (onFloor) {
                    mRowPositions[mMarkCount] = *obj->getPosVector();
                    found = true;
                    sprintf(name, "pic_obj%d", obj->mObjectId);
                }
                break;
            }
            break;
        }
        case QUEST_MARK_POINT: {
            reslist<cf::CfObject*>* list = getAreaObjList();
            for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                cf::CfObject* obj = *it;
                if (!(obj->mKindFlags & cf::CfObject::KIND_POINT) && !(obj->mKindFlags & cf::CfObject::KIND_ATTR)) continue;
                if (id != obj->mDataIndex) continue;
                if (!mIsStoryQuest[i] && !obj->isVisible()) continue;
                bool onFloor = false;
                for (u8 k = 1; k <= count; k++) {
                    s16 height = BdatGetS16Direct(bdat, "height", k);
                    if (height > obj->getPosVector()->y) {
                        if (playerFloor == k) onFloor = true;
                        break;
                    }
                }
                if (onFloor) {
                    mRowPositions[mMarkCount] = *obj->getPosVector();
                    found = true;
                    sprintf(name, "pic_point%d", obj->mObjectId);
                }
                break;
            }
            break;
        }
        case QUEST_MARK_ENEMY: {
            cf::CfPopManager* parts = cf::CfPopManager::getInstanceForMap();
            CfPopPoint* end = parts->mPoints.end();
            for (CfPopPoint* pop = parts->mPoints.begin(); pop != end; pop++) {
                if (pop->mRow != id) continue;
                bool onFloor = false;
                for (u8 k = 1; k <= count; k++) {
                    s16 height = BdatGetS16Direct(bdat, "height", k);
                    if (height > pop->mPos.y) {
                        if (playerFloor == k) onFloor = true;
                        break;
                    }
                }
                if (onFloor) {
                    mRowPositions[mMarkCount] = pop->mPos;
                    found = true;
                    sprintf(name, "pic_pop%d", pop->mRow);
                }
                break;
            }
            break;
        }
        case QUEST_MARK_LANDMARK: {
            bool onFloor = false;
            for (u8 k = 1; k <= count; k++) {
                s16 height = BdatGetS16Direct(bdat, "height", k);
                ml::CVec3 landPos;
                cf::CfBdat::readLandmarkPos(landPos, id);
                f32 landY = landPos.y;
                if (height > landY) {
                    if (playerFloor == k) onFloor = true;
                    break;
                }
            }
            if (onFloor) {
                ml::CVec3 pos;
                cf::CfBdat::readLandmarkPos(pos, id);
                mRowPositions[mMarkCount] = pos;
                found = true;
                sprintf(name, "pic_land%d", i + 1);
            }
            break;
        }
        case QUEST_MARK_VALUABLE: {
            BdatHeader* valpop = CBdat::getFP("FLD_valpoplist");
            BdatGetU16Direct(valpop, "itm1ID", id);
            if (getGameFlag(id + FLAG_VAL_POP) != 0) break;
            s16 x = BdatGetS16Direct(valpop, "posX", id);
            s16 y = BdatGetS16Direct(valpop, "posY", id);
            s16 z = BdatGetS16Direct(valpop, "posZ", id);
            bool onFloor = false;
            for (u8 k = 1; k <= count; k++) {
                s16 height = BdatGetS16Direct(bdat, "height", k);
                if (height > y) {
                    if (playerFloor == k) onFloor = true;
                    break;
                }
            }
            if (onFloor) {
                ml::CVec3 pos;
                *static_cast<nw4r::math::VEC3*>(pos) = nw4r::math::VEC3(x, y, z);
                mRowPositions[mMarkCount] = pos;
                found = true;
                sprintf(name, "pic_val%d", id);
            }
            break;
        }
        case QUEST_MARK_GIMMICK: {
            if (isGimmickMarkDone(id)) break;
            bool onFloor = false;
            for (u8 k = 1; k <= count; k++) {
                s16 height = BdatGetS16Direct(bdat, "height", k);
                if (height > getGimmickGlobal()->findPosByRow(id).y) {
                    if (playerFloor == k) onFloor = true;
                    break;
                }
            }
            if (onFloor) {
                mRowPositions[mMarkCount] = getGimmickGlobal()->findPosByRow(id);
                found = true;
                sprintf(name, "pic_gmk%d", id);
            }
            break;
        }
        }
        if (!found) continue;

        // The active quest gets its own icon; story quests use the scene icon.
        u16 quest = BdatGetU16Direct(mBdatTable, "quest_no", i + 1);
        u32 icon = CMenuSymbolMark::ICON_QUEST;
        mIsActiveQuest[mMarkCount] = 0;
        if (quest == cf::CtrlObjectParamWork::getActiveQuest()) {
            icon = CMenuSymbolMark::ICON_ACTIVE_QUEST;
            mIsActiveQuest[mMarkCount] = 1;
        }

        mIsStoryMark[mMarkCount] = mIsStoryQuest[i];
        if (mIsStoryQuest[i]) {
            icon = CMenuSymbolMark::ICON_STORY_QUEST;
            if (scene != nullptr) scene->SetVisible(false);
        } else {
            u16 relate = BdatGetU16Direct(mBdatTable, "relate_no", i + 1);
            if (relate != 0 && (u8)getGameFlag(relate + FLAG_QUEST) == QUEST_STATE_NONE) {
                icon = CMenuSymbolMark::ICON_NEW_QUEST;
            }
        }

        if (mMarkerParentPane->FindPaneByName(name, true) != nullptr) continue;
        nw4r::lyt::Pane* pane = MiniMapCreatePicture(icon, name, 0.0f, 0.0f, -1);
        if (pane != nullptr) {
            mMarkerParentPane->PrependChild(pane);
            mMarkerPanes[mMarkCount++] = pane;
        }
    }

    UpdateGimmickRows();
}

CMMClock::CMMClock()
    : mFileHandle(nullptr), mAccessor(nullptr), mLayout(nullptr), mAnimIn(nullptr),
      mAnimTime(nullptr), mState(CLOCK_STATE_HIDDEN), mTransDone(1), mReady(0) {}

CMMClock::~CMMClock() {}

// Request the clock layout archive.
void CMMClock::Load() {
    if (mReady == 0) {
        mFileHandle = CDeviceFile::readFile(
            mtl::MemManager::getHandleMEM2(), "menu/jp/mmClock.arc", this, 0, 0);
    }
}

bool CMMClock::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        mScratchHeap.createRegion(mtl::MemManager::getHandleMEM2(), 0x4000,
                            "CMMClock", 0);
        CLayoutRegionScope guard(&mScratchHeap);
        u8* data = mFileHandle->getData();
        mAccessor = CLibLayout::createArcResourceAccessor();
        mAccessor->Attach(data, "arc");
        buildLayout(&mLayout, mAccessor, "mf70_cf30_clock00.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimIn, mAccessor, "mf70_cf30_clock00_clock_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimTime, mAccessor, "mf70_cf30_clock00_time_all.brlan");
        mLayout->SetAnimationEnable(mAnimTime, false);
        mLayout->SetAnimationEnable(mAnimIn, true);
        mLayout->Animate(0);
        mReady = 1;
        mFileHandle = nullptr;
        mScratchHeap.validateHeap();
        return true;
    }
    return false;
}

// Opening animation played backwards.
void CMMClock::FadeOut() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mState = CLOCK_STATE_HIDDEN;
        mTransDone = 1;
    }
}

// Clock state machine: fade in, then track the play time, then fade out.
inline void CMMClock::Move() {
    if (mLayout == nullptr) return;
    switch (mState) {
    case CLOCK_STATE_FADE_IN:
        if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
            mState = CLOCK_STATE_VISIBLE;
            mTransDone = 1;
            mLayout->SetAnimationEnable(mAnimIn, false);
            mLayout->SetAnimationEnable(mAnimTime, true);
            mLayout->Animate(0);
            SyncHand();
        }
        break;
    case CLOCK_STATE_VISIBLE:
        SyncHand();
        break;
    case CLOCK_STATE_FADE_OUT:
        FadeOut();
        break;
    }
    mLayout->Animate(0);
}

// Snap the clock hand animation to the current play time.
void CMMClock::SyncHand() {
    u16 hour = 0;
    u16 minute = 0;
    getPlayClock(&hour, &minute);
    f32 frame = sClockFrameStep * (f32)(hour * 60 + minute) + sClockFrameBase;
    f32 maxFrame = mAnimTime->GetFrameSize();
    if (frame > maxFrame) frame -= maxFrame;
    mAnimTime->SetFrame(frame);
}

CMMTex::CMMTex() : mFileHandle(nullptr), mData(nullptr), mReady(0), mRow(0), mMode(0) {
    spMiniMapBdat = nullptr;
    char buf[0x20];
    sprintf(buf, "minimaplist%04d", sMiniMapRowIds[gCurFldMapRow - 1]);
    spMiniMapBdat = CBdat::getFP(buf);
}

CMMTex::~CMMTex() {}

// Floor row of spMiniMapBdat the player stands on (0 = none).
static inline u8 MiniMapGetPlayerRow() {
    u8 row = 0;
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == nullptr) return 0;
    ml::CVec3 pos = *player->getPosVector();
    u8 count = CBdat::getMaxRow(spMiniMapBdat);
    for (u8 i = 1; i <= count; i++) {
        if (BdatGetS16Direct(spMiniMapBdat, "height", i) > pos.y) {
            row = i;
            break;
        }
    }
    return row;
}

// Is a height on the same floor as the player?
static inline bool MiniMapIsOnPlayerFloor(f32 y) {
    u8 row = MiniMapGetPlayerRow();
    bool onFloor = false;
    u8 count = CBdat::getMaxRow(spMiniMapBdat);
    for (u8 i = 1; i <= count; i++) {
        if (BdatGetS16Direct(spMiniMapBdat, "height", i) > y) {
            if (i == row) onFloor = true;
            break;
        }
    }
    return onFloor;
}

// Which of the floor's images the scenario ("sflag") and quest ("qflag1")
// progress unlock.
static inline int MiniMapGetUnlockMode(int row) {
    u16 sflag = BdatGetU16Direct(spMiniMapBdat, "sflag", row);
    u16 qflag = BdatGetU16Direct(spMiniMapBdat, "qflag1", row);
    u8 val = BdatGetU8Direct(spMiniMapBdat, "val1", row);
    if (sflag != 0 && getGameFlag(FLAG_SCENARIO) >= sflag) {
        if (qflag != 0) {
            if (getGameFlag(qflag + FLAG_QUEST) >= val) return 2;
            return 1;
        }
        return 1;
    }
    if (qflag != 0 && getGameFlag(qflag + FLAG_QUEST) >= val) return 1;
    return 0;
}

// The loaded image no longer fits the player's floor or progress.
bool CMMTex::IsOutdated() const {
    u8 playerRow = MiniMapGetPlayerRow();
    int row = mRow;
    if (row != playerRow) return true;
    return MiniMapGetUnlockMode(row) != mMode;
}

// Requests the picture of the player's floor with the parts that are revealed.
void CMMTex::RequestMapImage() {
    Release();

    mRow = MiniMapGetPlayerRow();
    if (mRow == 0) mRow = 1;

    const char* column = nullptr;
    mMode = MiniMapGetUnlockMode(mRow);
    switch (mMode) {
    case 0:
        column = "mapimg";
        break;
    case 1:
        column = "mapimg1";
        break;
    case 2:
        column = "mapimg2";
        break;
    }

    char* name = MakeTplNameSysFile(BdatGetU16Direct(spMiniMapBdat, column, mRow));
    ml::FixStr<128> path;
    path.format("menu/jp/tpl/%s", name);
    mFileHandle = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), path.mString, this, 0, 0);
    mReady = 0;
}

bool CMMTex::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        mData = reinterpret_cast<TPLPalette*>(mFileHandle->getData());
        mReady = 1;
        mFileHandle = nullptr;
        return true;
    }
    return false;
}

CMiniMap::CMiniMap()
  : mFileHandle(nullptr), mAccessor(nullptr), mLayout(nullptr), mAnimIn(nullptr),
    mAnimFade(nullptr), mState(MINIMAP_STATE_IDLE), mTransDone(1), mReady(0), mIsMapVisible(0),
    mMinimapX(0), mMinimapY(0), mMarkerScale(0.0f), mMarkerListTable(nullptr), mGimmickTable(nullptr) {
    BdatHeader* bdat = cf::CfBdat::spFldMapListFileData;
    u8 row = gCurFldMapRow;
    mMinimapX = BdatGetS16Direct(bdat, "minimap_x", row);
    mMinimapY = BdatGetS16Direct(bdat, "minimap_y", row);
    mMarkerScale = BdatGetU8Direct(bdat, "minimap_rate", row);
    mMarkerScale *= 0.1f;
    mMarkerListTable = CBdat::getFP("scmarkerlist");
    mGimmickTable = CBdat::getFP(sMiniMapMarkerListNames[gCurFldMapRow - 1]);
}

CMiniMap::~CMiniMap() {}

// Request the current map's minimap archive and its map image.
void CMiniMap::Load() {
    if (mReady == 0) {
        mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
        mtl::MemManager::getHandleMEM2();
        mMemRegion.createRegion(handle, 0x4000, "MiniMap2", 0);
        mObjMemRegion.createRegion(handle, 0x8000, "MiniMap2_ObjM", 0);

        char path[0x80];
        sprintf(path, "menu/jp/mm%04d.arc", sMiniMapRowIds[gCurFldMapRow - 1]);
        mFileHandle = CDeviceFile::readFile(
            mtl::MemManager::getHandleMEM2(), path, this, 0, 0);

        mSub = CMMTex();
        mSub.RequestMapImage();
    }
}

// Fades the map in and out, and out and in again when it needs another picture.
void CMiniMap::UpdateSubobject() {
    if (mLayout == nullptr) return;

    if (mState == CMiniMap::MINIMAP_STATE_VISIBLE ||
        mState == CMiniMap::MINIMAP_STATE_REFRESH_OUT ||
        mState == CMiniMap::MINIMAP_STATE_WAIT_IMAGE) {
        if (mSub.IsOutdated()) {
            mState = MINIMAP_STATE_REFRESH_IN;
        }
    }

    switch (mState) {
    case MINIMAP_STATE_FADE_IN:
        // The map is there: from now on only its picture fades.
        if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
            mState = MINIMAP_STATE_VISIBLE;
            mTransDone = 1;
            mLayout->SetAnimationEnable(mAnimIn, false);
            mLayout->SetAnimationEnable(mAnimFade, true);
            mLayout->Animate(0);
        }
        break;
    case MINIMAP_STATE_FADE_OUT:
        // Fade-out done -> idle.
        if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
            mState = MINIMAP_STATE_IDLE;
            mTransDone = 1;
        }
        break;
    case MINIMAP_STATE_REFRESH_IN:
        // The old picture has gone; an empty one stands in until the new one is loaded.
        if (advanceAnimTransform(mAnimFade, 1.0f) != 0) {
            mState = MINIMAP_STATE_LOAD_IMAGE;
            TPLPalette* res = static_cast<TPLPalette*>(
                mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            if (res != nullptr) {
                PaneSetTexPaletteByName(mLayout, "pic_map", res);
            }
        }
        break;
    case MINIMAP_STATE_REFRESH_OUT:
        if (AnimRewindFrame(mAnimFade, 1.0f) != 0) {
            mState = MINIMAP_STATE_VISIBLE;
        }
        break;
    case MINIMAP_STATE_LOAD_IMAGE:
        // Kick off the map-image load request for the current row.
        mState = MINIMAP_STATE_WAIT_IMAGE;
        mSub.RequestMapImage();
        break;
    case MINIMAP_STATE_WAIT_IMAGE:
        // Map image ready -> show it (uses the cached timg when present).
        if (mSub.mReady == 0) break;
        mState = MINIMAP_STATE_REFRESH_OUT;
        {
            TPLPalette* res = mSub.mData;
            if (res == nullptr) {
                TPLPalette* dummy = static_cast<TPLPalette*>(mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                                                   "mf00_com00_dmy.tpl", nullptr));
                if (dummy == nullptr) break;
                res = dummy;
            }
            PaneSetTexPaletteByName(mLayout, "pic_map", res);
        }
        break;
    }

    UpdateMapIcons();
    UpdateMapView();
    mLayout->Animate(0);
}

// Release the panes, layout, archives and heaps of the minimap.
void CMiniMap::TeardownMarkerPanes() {
    mReady = 0;
    closeFileHandle(&mFileHandle);
    if (mLayout != nullptr) {
        for (u8 i = 0; sMiniMapClearedPaneNames[i] != nullptr; i++) {
            DeleteChildren(mLayout->GetRootPane()->FindPaneByName(sMiniMapClearedPaneNames[i], true));
        }
    }
    if (mLayout != nullptr) {
        MiniMapDeletePane(mLayout, "pic_cam");
        MiniMapDeletePane(mLayout, "txt_rot");
        MiniMapDeletePane(mLayout, "pic_pc");
        DeleteChildren(mLayout->GetRootPane()->FindPaneByName("pic_map", true));
    }

    mMarkerTable.Clear();
    mGimmickData.Clear();
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mAccessor);
    mMemRegion.deleteRegion();
    mObjMemRegion.deleteRegion();
    mSub.Release();
}

// Name-guess: OnFileEvent expands this step one inline level down and its string is in the unit's pool, so it is a
// member whose own copy the linker dropped.
void CMiniMap::createGroupPanes() {
    nw4r::lyt::Pane* parent = mLayout->GetRootPane()->FindPaneByName(
        "pic_map", true);
    if (parent != nullptr) {
        for (u8 i = 0; sMiniMapGroupPaneNames[i] != nullptr; i++) {
            nw4r::lyt::Pane* tb = CLibLayout::createTextbox();
            tb->SetName(sMiniMapGroupPaneNames[i]);
            tb->SetVisible(true);
            parent->AppendChild(tb);
        }
    }
}

bool CMiniMap::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        if (pEventFile->mResult == CBM_DONE) {
        CLayoutRegionScope guard(&mMemRegion);
        u8* data = mFileHandle->getData();
        mAccessor = CLibLayout::createArcResourceAccessor();
        mAccessor->Attach(data, "arc");

        // Resolve the per-row layout/animation names from the row table.
        s32 rowIdx = gCurFldMapRow - 1;
        u16 row = sMiniMapRowIds[rowIdx];
        char buf[0x40];
        sprintf(buf, "mf75_minimap00_ma%04d_f01.brlyt", row);
        buildLayout(&mLayout, mAccessor, buf);
        sprintf(buf, "mf75_minimap00_ma%04d_f01_in.brlan", row);
        bindLayoutAnimTransform(mLayout, &mAnimIn, mAccessor, buf);
        sprintf(buf, "mf75_minimap00_ma%04d_f01_fade.brlan", row);
        bindLayoutAnimTransform(mLayout, &mAnimFade, mAccessor, buf);

        mLayout->SetAnimationEnable(mAnimFade, false);
        mLayout->SetAnimationEnable(mAnimIn, true);
        mLayout->Animate(0);

        createGroupPanes();
        nw4r::lyt::Pane* pic = MiniMapCreatePicture(CMenuSymbolMark::ICON_CAMERA, "pic_cam", 0.0f, 0.0f, -1);
        nw4r::lyt::Size size = pic->GetSize();
        pic->SetTranslate(nw4r::math::VEC3(0.0f, size.height * 0.5f, 0.0f));

        nw4r::lyt::Pane* rot = CLibLayout::createTextbox();
        rot->SetName("txt_rot");
        rot->SetVisible(true);
        mLayout->GetRootPane()->FindPaneByName("pic_map", true)->AppendChild(rot);
        rot->AppendChild(pic);

        nw4r::lyt::Pane* pc = MiniMapCreatePicture(CMenuSymbolMark::ICON_PLAYER, "pic_pc", 0.0f, 0.0f, -1);
        mLayout->GetRootPane()->FindPaneByName("nul_all", true)->AppendChild(pc);

        mMarkerTable.BuildMarkerPanes(spMiniMapBdat, mLayout, mMarkerScale);
        mGimmickData.InitGimmickTables(mGimmickTable, mLayout, mMarkerScale);
        mReady = 1;
        (&mMemRegion)->validateHeap();
        }
        mFileHandle = nullptr;
        return true;
    }
    return false;
}

// The scenario goal, map icons, people with quests, shops, targets, other objects, map jumps and landmarks on the
// player's floor.
void CMiniMap::UpdateMapIcons() {
    if (mLayout == nullptr) return;
    if (cf::CfGameManager::getPlayer(0) == nullptr) return;
    cf::CfObjectPc* obj = getCfObjectPc(cf::CfGameManager::getPlayer(0));

    CfEnumListHolder holder;
    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_ENE | cf::CfObjEnumList::ENUM_NPC |
            cf::CfObjEnumList::ENUM_POINT, 0);
    holder.get()->filterInRange(cf::CfGameManager::getPlayer(0)->getPosVector(), 0, 36.0f * mMarkerScale);

    if (sMiniMapFrameCounter++ > 30) {
        sMiniMapFrameCounter = 0;
        for (u8 i = 0; sMiniMapClearedPaneNames[i] != nullptr; i++) {
            DeleteChildren(mLayout->GetRootPane()->FindPaneByName(sMiniMapClearedPaneNames[i], true));
        }
        mGimmickData.RebuildGimmickPanes();
        mObjMemRegion.clearFrmHeap();
    }

    CLayoutRegionScope guard(&mObjMemRegion);

    // Where the current scenario step wants the player to go.
    u16 scenario = getGameFlag(FLAG_SCENARIO);
    if (scenario != 0) {
        u8 mapRow = gCurFldMapRow;
        u8 goalMap = BdatGetU8Direct(mMarkerListTable, "map", scenario);
        if (goalMap == mapRow) {
            f32 radius = 60.0f * mMarkerScale;
            u8 type = BdatGetU8Direct(mMarkerListTable, "type", scenario);
            u16 id = BdatGetU16Direct(mMarkerListTable, "marker", scenario);
            if (id == 0) {
                char name[0x20];
                name[0] = '\0';
                ml::CVec3 diff(0.0f, 0.0f, 0.0f);
                switch (type) {
                case STORY_MARK_AREA: {
                    reslist<cf::CfObject*>* list = findAttrAreas(1);
                    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                        cf::CfObject* o = *it;
                        if (MiniMapIsOnPlayerFloor(o->getPosVector()->y)) {
                            diff = *obj->getPosVector() - *o->getPosVector();
                            sprintf(name, "pic_attr%d", o->mDataIndex);
                        }
                    }
                    break;
                }
                }
                if (name[0] != '\0') {
                    f32 lenSq = diff.lenSq();
                    if (lenSq > radius * radius) {
                        f32 k = radius / nw4r::math::FSqrt(lenSq);
                        diff.x *= k;
                        diff.z *= k;
                    }
                    s32 gx = diff.x / mMarkerScale;
                    s32 gz = diff.z / mMarkerScale;
                    gx *= -1;
                    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(name, true);
                    if (pane != nullptr) {
                        pane->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
                    } else {
                        nw4r::lyt::Pane* pic = MiniMapCreatePicture(CMenuSymbolMark::ICON_STORY_TARGET, name, gx, gz, -1);
                        if (pic != nullptr) {
                            mLayout->GetRootPane()->FindPaneByName("txt_scene", true)->AppendChild(pic);
                        }
                    }
                }
            } else {
                char name[0x20];
                name[0] = '\0';
                ml::CVec3 diff(0.0f, 0.0f, 0.0f);
                switch (type) {
                case STORY_MARK_ENEMY: {
                    cf::CfPopManager* parts = cf::CfPopManager::getInstanceForMap();
                    for (CfPopPoint* pop = parts->mPoints.mItems; pop != parts->mPoints.mItems + parts->mPoints.mCount; pop++) {
                        if (pop->mRow != id) continue;
                        if (MiniMapIsOnPlayerFloor(pop->mPos.y)) {
                            diff = *obj->getPosVector() - pop->mPos;
                            sprintf(name, "pic_pop%d", pop->mRow);
                            break;
                        }
                    }
                    break;
                }
                case STORY_MARK_POINT: {
                    reslist<cf::CfObject*>* list = getAreaObjList();
                    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                        cf::CfObject* o = *it;
                        if (!(o->mKindFlags & cf::CfObject::KIND_POINT) && !(o->mKindFlags & cf::CfObject::KIND_ATTR)) continue;
                        if (id != o->mDataIndex) continue;
                        if (MiniMapIsOnPlayerFloor(o->getPosVector()->y)) {
                            diff = *obj->getPosVector() - *o->getPosVector();
                            sprintf(name, "pic_point%d", o->mObjectId);
                            break;
                        }
                    }
                    break;
                }
                case STORY_MARK_NPC: {
                    reslist<cf::CfObject*>* list = getNpcObjList();
                    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                        cf::CfObject* o = *it;
                        if (id != o->mDataIndex) continue;
                        if (MiniMapIsOnPlayerFloor(o->getPosVector()->y)) {
                            diff = *obj->getPosVector() - *o->getPosVector();
                            sprintf(name, "pic_objnpc%d", o->mObjectId);
                            break;
                        }
                    }
                    break;
                }
                case STORY_MARK_PC_NPC: {
                    reslist<cf::CfObject*>* list = getNpcObjList();
                    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                        cf::CfObject* o = *it;
                        if (id != o->mDataIndex) continue;
                        if (MiniMapIsOnPlayerFloor(o->getPosVector()->y)) {
                            diff = *obj->getPosVector() - *o->getPosVector();
                            sprintf(name, "pic_objpcnpc%d", o->mObjectId);
                            break;
                        }
                    }
                    break;
                }
                }
                if (name[0] != '\0') {
                    f32 lenSq = diff.lenSq();
                    if (lenSq > radius * radius) {
                        f32 k = radius / nw4r::math::FSqrt(lenSq);
                        diff.x *= k;
                        diff.z *= k;
                    }
                    s32 gx = diff.x / mMarkerScale;
                    s32 gz = diff.z / mMarkerScale;
                    gx *= -1;
                    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(name, true);
                    if (pane != nullptr) {
                        pane->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
                    } else {
                        nw4r::lyt::Pane* pic = MiniMapCreatePicture(CMenuSymbolMark::ICON_STORY_TARGET, name, gx, gz, -1);
                        if (pic != nullptr) {
                            mLayout->GetRootPane()->FindPaneByName("txt_scene", true)->AppendChild(pic);
                        }
                    }
                }
            }
        }
    }

    u32 filled = mGimmickData.UpdateShownRows();

    // Map-icon points, once unlocked.
    bool locked = getGameFlag(FLAG_TUTORIAL_MAP) == 0;
    if (!locked) {
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            u32 objId = holder.get()->getObjectIdAt(i);
            cf::CfObject* o = findObjectById(objId);
            if (o == nullptr) continue;
            if (!o->isVisible()) continue;
            if (!(o->mKindFlags & cf::CfObject::KIND_POINT) && !(o->mKindFlags & cf::CfObject::KIND_ATTR)) continue;
            if (!MiniMapIsOnPlayerFloor(o->getPosVector()->y)) continue;

            ml::CVec3 diff = *obj->getPosVector() - *o->getPosVector();
            s32 gx = diff.x / mMarkerScale;
            s32 gz = diff.z / mMarkerScale;
            gx *= -1;
            char name[0x20];
            sprintf(name, "pic_point%d", objId);
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(name, true);
            if (pane != nullptr) {
                pane->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
            } else if (static_cast<cf::CfObjectPoint*>(o)->getKind() == cf::CfObjectPoint::CF_OBJECT_POINT_KIND_MAP_ICON) {
                nw4r::lyt::Pane* pic = MiniMapCreatePicture(CMenuSymbolMark::ICON_MAP, name, gx, gz, -1);
                if (pic != nullptr) {
                    mLayout->GetRootPane()->FindPaneByName("txt_commu", true)->AppendChild(pic);
                }
            }
        }
    }

    // Characters offering one of the map's quests.
    u8 mapId = gCurFldMapRow;
    u16 firstQuest = getFirstQuestId(mapId);
    BdatHeader* quests = gQuestBdatTables[mapId - 1];
    u16 questCount = CBdat::getMaxRow(quests);
    if (filled) {
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObject* o = findObjectById(holder.get()->getObjectIdAt(i));
            if (o == nullptr) continue;
            if ((o->mKindFlags & cf::CfObject::KIND_NPC) == 0) continue;
            if (!MiniMapIsOnPlayerFloor(o->getPosVector()->y)) continue;

            for (u16 quest = firstQuest; quest < firstQuest + questCount; quest++) {
                u16 npc = BdatGetU16Direct(quests, "npc_id", quest);
                if (npc != o->mDataIndex) continue;
                if (!canTakeQuest(quests, quest)) continue;

                ml::CVec3 diff = *obj->getPosVector() - *o->getPosVector();
                s32 gx = diff.x / mMarkerScale;
                s32 gz = diff.z / mMarkerScale;
                gx *= -1;
                char name[0x20];
                sprintf(name, "pic_obj%d", o->mObjectId);
                nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(name, true);
                if (pane != nullptr) {
                    pane->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
                } else {
                    nw4r::lyt::Pane* pic = MiniMapCreatePicture(CMenuSymbolMark::ICON_NEW_QUEST, name, gx, gz, -1);
                    if (pic != nullptr) {
                        mLayout->GetRootPane()->FindPaneByName("txt_qst1", true)->AppendChild(pic);
                    }
                }
            }
        }
    }

    // Shops.
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        u32 objId = holder.get()->getObjectIdAt(i);
        cf::CfObject* o = findObjectById(objId);
        if (o == nullptr) continue;
        if (!o->isVisible()) continue;
        if ((o->mKindFlags & cf::CfObject::KIND_NPC) == 0) continue;
        if (static_cast<cf::CfObjectNpc*>(static_cast<cf::CfObjectMove*>(o)->getNpc())->getIconType() !=
            cf::CfObjectNpc::ICON_TYPE_SHOP) {
            continue;
        }
        if (!MiniMapIsOnPlayerFloor(o->getPosVector()->y)) continue;

        ml::CVec3 diff = *obj->getPosVector() - *o->getPosVector();
        s32 gx = diff.x / mMarkerScale;
        s32 gz = diff.z / mMarkerScale;
        gx *= -1;
        char name[0x20];
        sprintf(name, "pic_obj%d", objId);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(name, true);
        if (pane != nullptr) {
            pane->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
        } else {
            nw4r::lyt::Pane* pic = MiniMapCreatePicture(CMenuSymbolMark::ICON_SHOP, name, gx, gz, -1);
            if (pic != nullptr) {
                mLayout->GetRootPane()->FindPaneByName("txt_shop", true)->AppendChild(pic);
            }
        }
    }

    // Targets.
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        u32 objId = holder.get()->getObjectIdAt(i);
        cf::CfObject* o = findObjectById(objId);
        if (o == nullptr) continue;
        if (!o->isVisible()) continue;
        if (!(o->mKindFlags & cf::CfObject::KIND_POINT) && !(o->mKindFlags & cf::CfObject::KIND_ATTR)) continue;
        if (static_cast<cf::CfObjectPoint*>(o)->getKind() != cf::CfObjectPoint::CF_OBJECT_POINT_KIND_TARGET) continue;
        if (!MiniMapIsOnPlayerFloor(o->getPosVector()->y)) continue;

        ml::CVec3 diff = *obj->getPosVector() - *o->getPosVector();
        s32 gx = diff.x / mMarkerScale;
        s32 gz = diff.z / mMarkerScale;
        gx *= -1;
        char name[0x20];
        sprintf(name, "pic_point%d", objId);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(name, true);
        if (pane != nullptr) {
            pane->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
        } else {
            nw4r::lyt::Pane* pic = MiniMapCreatePicture(CMenuSymbolMark::ICON_TARGET, name, gx, gz, -1);
            if (pic != nullptr) {
                mLayout->GetRootPane()->FindPaneByName("txt_crystal", true)->AppendChild(pic);
            }
        }
    }

    // Everything else, by object kind.
    if (filled) {
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            u32 objId = holder.get()->getObjectIdAt(i);
            cf::CfObject* o = findObjectById(objId);
            if (o == nullptr) continue;
            if (!o->isVisible()) continue;
            if (!MiniMapIsOnPlayerFloor(o->getPosVector()->y)) continue;

            ml::CVec3 diff = *obj->getPosVector() - *o->getPosVector();
            s32 gx = diff.x / mMarkerScale;
            s32 gz = diff.z / mMarkerScale;
            gx *= -1;
            char name[0x20];
            sprintf(name, "pic_obj%d", objId);
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(name, true);
            if (pane != nullptr) {
                pane->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
            } else {
                u32 icon = 0;
                u32 color = -1;
                if (o->isKind(cf::CfObject::KIND_HUMAN_NPC)) {
                    icon = CMenuSymbolMark::ICON_NPC_17;
                    color = 0xFF8C1EFF;
                } else if (o->isKind(cf::CfObject::KIND_NPC)) {
                    switch (static_cast<cf::CfObjectNpc*>(o)->getIconType()) {
                    case cf::CfObjectNpc::ICON_TYPE_EXCHANGE:
                        icon = CMenuSymbolMark::ICON_NPC_18;
                        color = 0x3232C8FF;
                        break;
                    case 9:
                    case 13:
                        icon = CMenuSymbolMark::ICON_NPC_17;
                        color = 0xFF8C1EFF;
                        break;
                    }
                } else if (o->isKind(cf::CfObject::KIND_ENE)) {
                    icon = CMenuSymbolMark::ICON_ENEMY;
                    color = 0xEE1100FF;
                }
                nw4r::lyt::Pane* pic = MiniMapCreatePicture(icon, name, gx, gz, color);
                if (pic != nullptr) {
                    mLayout->GetRootPane()->FindPaneByName("txt_obj", true)->AppendChild(pic);
                }
            }
        }
    }

    // Map jumps.
    reslist<cf::CfObject*>* jumps = findJumpAreas();
    for (reslist<cf::CfObject*>::iterator it = jumps->begin(); it != jumps->end(); ++it) {
        cf::CfObject* o = *it;
        if (!MiniMapIsOnPlayerFloor(o->getPosVector()->y)) continue;

        f32 range = 36.0f * mMarkerScale;
        ml::CVec3 diff = ml::CVec3::difference(*obj->getPosVector(), static_cast<cf::CfObjectColl*>(o)->getCenterPos());
        if (diff.lenSq() > range * range) continue;

        s32 gx = diff.x / mMarkerScale;
        s32 gz = diff.z / mMarkerScale;
        gx *= -1;
        char name[0x20];
        sprintf(name, "pic_map_jump%d", o->mObjectId);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(name, true);
        if (pane != nullptr) {
            pane->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
        } else {
            nw4r::lyt::Pane* pic = MiniMapCreatePicture(CMenuSymbolMark::ICON_MAP_JUMP, name, gx, gz, -1);
            if (pic != nullptr) {
                mLayout->GetRootPane()->FindPaneByName("txt_map_jump", true)->PrependChild(pic);
            }
        }
    }

    mMarkerTable.PlaceMarkers(gCurFldMapRow);
}

// Scrolls the picture to the player and turns the arrow, the map and the icons as the option "rotate map" says.
void CMiniMap::UpdateMapView() {
    nw4r::lyt::Pane* map = mLayout->GetRootPane()->FindPaneByName("pic_map", true);
    nw4r::lyt::Material* material = map->GetMaterial();
    nw4r::lyt::TexSRT srt = material->GetTexSRT(0);
    nw4r::lyt::TexMap texture = material->GetTexture(0);
    nw4r::lyt::Size size = texture.GetSize();

    f32 heading = 0.0f;
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    ml::CVec3 pos;
    if (player != nullptr) {
        pos = *player->getPosVector();
        heading = 180.0f * player->getRotY() / ml::pi;
    } else {
        pos.set(0.0f, 0.0f, 0.0f);
    }

    // Offset of the player and of the map origin from the image centre.
    srt.translate.x = 1.0f / size.width * (0.5f * size.width + mMinimapX) - 0.5f;
    srt.translate.y = 1.0f / size.height * (0.5f * size.height + mMinimapY) - 0.5f;
    s32 x = pos.x / mMarkerScale;
    s32 z = pos.z / mMarkerScale;
    s32 width = size.width;
    s32 height = size.height;
    srt.translate.x += 1.0f / width * (0.5f * width + x) - 0.5f;
    srt.translate.y += 1.0f / height * (0.5f * height + z) - 0.5f;
    material->SetTexSRT(0, srt);

    nw4r::lyt::Pane* arrow = mLayout->GetRootPane()->FindPaneByName("pic_pc", true);
    nw4r::math::VEC3 rot(0.0f, 0.0f, heading);
    if (!isMiniMapRotating()) {
        rot.z += 180.0f;
        arrow->SetRotate(rot);
        map->SetRotate(nw4r::math::VEC3(0.0f, 0.0f, 0.0f));
        for (u8 i = 0; sMiniMapGroupPaneNames[i] != nullptr; i++) {
            nw4r::lyt::Pane* group = map->FindPaneByName(sMiniMapGroupPaneNames[i], true);
            if (group == nullptr) continue;
            nw4r::lyt::PaneList& icons = group->GetChildList();
            for (nw4r::lyt::PaneList::Iterator it = icons.GetBeginIter(); it != icons.GetEndIter(); ++it) {
                it->SetRotate(nw4r::math::VEC3(0.0f, 0.0f, 0.0f));
            }
        }
    } else {
        f32 angle = 180.0f * cf::CfGameManager::getInstance()->getCamera()->getDir()->y / ml::pi;
        arrow->SetRotate(nw4r::math::VEC3(0.0f, 0.0f, rot.z - angle + 180.0f));
        rot.z = -angle;
        map->SetRotate(rot);
        rot.z *= -1.0f;
        for (u8 i = 0; sMiniMapGroupPaneNames[i] != nullptr; i++) {
            nw4r::lyt::Pane* group = map->FindPaneByName(sMiniMapGroupPaneNames[i], true);
            if (group == nullptr) continue;
            nw4r::lyt::PaneList& icons = group->GetChildList();
            for (nw4r::lyt::PaneList::Iterator it = icons.GetBeginIter(); it != icons.GetEndIter(); ++it) {
                it->SetRotate(rot);
            }
        }
    }

    // The camera marker keeps pointing where the camera looks.
    nw4r::lyt::Pane* camera = mLayout->GetRootPane()->FindPaneByName("txt_rot", true);
    if (camera != nullptr && cf::CfGameManager::getInstance()->getCamera() != nullptr) {
        f32 angle = 180.0f * cf::CfGameManager::getInstance()->getCamera()->getDir()->y / ml::pi;
        camera->SetRotate(nw4r::math::VEC3(0.0f, 0.0f, angle));
    }

    if (mSub.mReady != 0) {
        mIsMapVisible = 1;
    } else {
        mIsMapVisible = 0;
    }
}

CMenuMiniMap2::~CMenuMiniMap2() {}

void CMenuMiniMap2::Init() {
    mScn->addRenderCB(this, 0xA, 0);

    mClock = CMMClock();
    mClock.Load();
    mMiniMap = CMiniMap();
    mMiniMap.Load();
}

void CMenuMiniMap2::Term() {
    mScn->removeRenderCB(this);
    CDeviceVI::waitForDrawDone();

    mClock.mReady = 0;
    if (mClock.mFileHandle != nullptr) {
        CDeviceFile::cancel(mClock.mFileHandle);
        mClock.mFileHandle = nullptr;
    }
    if (mClock.mLayout != nullptr) {
        delete mClock.mLayout;
        mClock.mLayout = nullptr;
    }
    releaseArcResourceAccessor(mClock.mAccessor);
    mClock.mScratchHeap.deleteRegion();
    mMiniMap.TeardownMarkerPanes();
    spMiniMap2 = nullptr;
}

// Shows and hides the clock and the map.
void CMenuMiniMap2::Move() {
    if (CTaskGame::getInstance()->isExiting() ||
        (gmPauseFlags & PAUSE_FLAG_EXITING)) return;
    if (CMenuMapSelect::isCreated() || CMenuMapSelectSC::isCreated()) return;

    switch (mDisplayState) {
    case DISPLAY_STATE_HIDDEN: {
        // Fades in.
        if (gmGameFlags & (GAME_MASK_BUSY | GAME_FLAG_EVENT | GAME_FLAG_VOICE_EVENT)) break;
        if (mClock.mReady == 0) break;
        if ((mMiniMap.mSub.mReady != 0 ? mMiniMap.mReady : 0) == 0) break;
        TPLPalette* res = mMiniMap.mSub.mData;
        mDisplayState = DISPLAY_STATE_FADE_IN;
        mClock.mState = CMMClock::CLOCK_STATE_FADE_IN;
        mClock.mTransDone = 0;
        mMiniMap.mState = CMiniMap::MINIMAP_STATE_FADE_IN;
        mMiniMap.mTransDone = 0;
        if (res == nullptr) {
            TPLPalette* fetched = static_cast<TPLPalette*>(mMiniMap.mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                                                       "mf00_com00_dmy.tpl", nullptr));
            if (fetched == nullptr) break;
            res = fetched;
        }
        PaneSetTexPaletteByName(mMiniMap.mLayout, "pic_map", res);
        break;
    }
    case DISPLAY_STATE_FADE_IN:
        // Fade-in done once both sub-layouts report finished.
        if (mClock.mTransDone != 0 && mMiniMap.mTransDone != 0) {
            mDisplayState = DISPLAY_STATE_VISIBLE;
        }
        break;
    case DISPLAY_STATE_VISIBLE:
        // Fades out.
        if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VOICE_EVENT)) {
            mDisplayState = DISPLAY_STATE_FADE_OUT;
            mClock.mState = CMMClock::CLOCK_STATE_FADE_OUT;
            mClock.mTransDone = 0;
            if (mClock.mLayout != nullptr) {
                mClock.mLayout->SetAnimationEnable(mClock.mAnimTime, 0);
                mClock.mLayout->SetAnimationEnable(mClock.mAnimIn, 1);
                mClock.mLayout->Animate(0);
            }
            mMiniMap.mState = CMiniMap::MINIMAP_STATE_FADE_OUT;
            mMiniMap.mTransDone = 0;
            if (mMiniMap.mLayout != nullptr) {
                mMiniMap.mLayout->SetAnimationEnable(mMiniMap.mAnimFade, 0);
                mMiniMap.mLayout->SetAnimationEnable(mMiniMap.mAnimIn, 1);
                mMiniMap.mLayout->Animate(0);
            }
        }
        break;
    case DISPLAY_STATE_FADE_OUT:
        // Fade-out done -> back to idle.
        if (mClock.mReady != 0) {
            if ((mMiniMap.mSub.mReady != 0 ? mMiniMap.mReady : 0) != 0) {
                mDisplayState = DISPLAY_STATE_HIDDEN;
            }
        }
        break;
    }

    mClock.Move();
    mMiniMap.UpdateSubobject();
    if (gmGameFlags & (GAME_MASK_BUSY | GAME_FLAG_EVENT | GAME_FLAG_VOICE_EVENT)) return;
    if (CMenuVision::isAnyShown()) return;
    // Minus, or 1 on the Wii Remote, opens the map of the area.
    if (mDisplayState == DISPLAY_STATE_VISIBLE) {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        int btn;
        if (cf::CfGameManager::isClassicController(-1)) {
            btn = (pad->mPressedButtonFlags >> PAD_INPUT_MINUS) & 1;
        } else {
            btn = (pad->mPressedButtonFlags >> PAD_INPUT_1) & 1;
        }
        if (btn) CUICfManager::createMapSelectSCMenu();
    }
    RevealMinimapArea();
    if (mCloseRequest != 0) mRemoveRequest = true;
}

void CMenuMiniMap2::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;
    if (!isMiniMapShown()) return;
    if (getGimmickGlobal()->mFlags & CGimmickGlobal::FLAG_HUD_HIDDEN) return;
    if (gmGameFlags & GAME_MASK_BUSY) return;
    if (CMenuVision::isAnyShown()) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    if (mClock.mLayout != nullptr) {
        drawLayout(mClock.mLayout, &drawInfo, 0, 1);
    }
    if (mMiniMap.mLayout != nullptr && mMiniMap.mIsMapVisible != 0) {
        drawLayout(mMiniMap.mLayout, &drawInfo, 0, 1);
    }
}

CMenuMiniMap2::CMenuMiniMap2(CScn* scn) : mScn(scn), mDisplayState(DISPLAY_STATE_HIDDEN) {}

CMenuMiniMap2* CMenuMiniMap2::create(CProcess* parent, CScn* scene) {
    if (spMiniMap2 != nullptr) {
        return nullptr;
    }
    CMenuMiniMap2* obj = new (CWorkThreadSystem::getWorkMem()) CMenuMiniMap2(scene);
    spMiniMap2 = obj;
    obj->Regist(parent, false);
    return spMiniMap2;
}

bool CMenuMiniMap2::isCreated() {
    return spMiniMap2 != nullptr;
}

void CMenuMiniMap2::resetLayoutAnims(void) {
    CMenuMiniMap2* g = spMiniMap2;
    if (g != nullptr) {
        g->mDisplayState = DISPLAY_STATE_FADE_OUT;
        g->mClock.mState = CMMClock::CLOCK_STATE_FADE_OUT;
        g->mClock.mTransDone = 0;
        if (g->mClock.mLayout != nullptr) {
            g->mClock.mLayout->SetAnimationEnable(
                g->mClock.mAnimTime, false);
            g->mClock.mLayout
                ->SetAnimationEnable(
                    g->mClock.mAnimIn, true);
            g->mClock.mLayout->Animate(0);
        }
        g->mMiniMap.mState = CMiniMap::MINIMAP_STATE_FADE_OUT;
        g->mMiniMap.mTransDone = 0;
        if (g->mMiniMap.mLayout != nullptr) {
            g->mMiniMap.mLayout->SetAnimationEnable(
                g->mMiniMap.mAnimFade, false);
            g->mMiniMap.mLayout
                ->SetAnimationEnable(
                    g->mMiniMap.mAnimIn, true);
            g->mMiniMap.mLayout->Animate(0);
        }
    }
}

void CMenuMiniMap2::requestClose()
{
    if (spMiniMap2 != nullptr)
    {
        spMiniMap2->mRemoveRequest = true;
    }
}
