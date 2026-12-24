#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/code_800B06A4Api.hpp"


#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "kyoshin/CMiniMap.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/FixStr.hpp"
#include <nw4r/lyt.h>
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "kyoshin/cf/object/CfObjectNpc.hpp"
#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "kyoshin/cf/CfCamBase.hpp"

// Retail minimap row-id table (owned by this TU in retail .data at 0x8052C740).
u16 sMiniMapRowIds[0x24] = {
    0x0000, 0x0065, 0x00C9, 0x012D, 0x0191, 0x0192, 0x01F5, 0x0259,
    0x02BD, 0x0321, 0x0385, 0x03E9, 0x044D, 0x04B1, 0x04B2, 0x0515,
    0x0579, 0x05DD, 0x0641, 0x0641, 0x06A5, 0x0709, 0x076D, 0x07D1,
    0x0835, 0x0899, 0x08FD, 0x0961, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000,
};

// Retail pane-name tables.  The strings are emitted in this order by MWCC,
// ahead of the RTTI name strings and the ordinary code string pool.
const char* sMiniMapClockPaneNames[12] = {
    "txt_obj", "txt_land", "txt_map_jump", "txt_crystal", "txt_commu",
    "txt_shop", "txt_qst1", "txt_qst2", "txt_navi", "txt_qst3", "txt_scene", 0,
};
const char* sMiniMapCleanupPaneNames[12] = {
    "txt_obj", "txt_map_jump", "txt_crystal", "txt_commu", "txt_shop",
    "txt_qst1", "txt_qst2", "txt_navi", "txt_qst3", "txt_scene", 0, 0,
};
const char* sMiniMapLayoutNames[28] = {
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
#include "kyoshin/code_801862C0.hpp"  // Bdat_GetMaxRow_B1EC
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/ObjListAccess.hpp"
#include "kyoshin/menu/CMenuMapSelect.hpp"
#include "kyoshin/menu/CMenuMapSelectSC.hpp"
#include "kyoshin/CUICfManager.hpp"

CMenuMiniMap2* spMiniMap2;
float sClockFrameStep = 0.2f;                               // clock-hand frames per game minute
f32 sClockFrameBase = 11.0f * (60.0f * sClockFrameStep);   // the dial starts at 11:00
BdatHeader* spMiniMapBdat;   // current map's "minimaplist%04d" floor table
s32 sMiniMapFrameCounter;   // frame counter (periodic cleanup gate)


// Create the marker picture for a SYS_iconlist icon at (x, y); NULL when the
// icon, the name or its texture is missing.
static inline nw4r::lyt::Pane* MiniMapCreatePicture(u32 iconId, const char* name, f32 x, f32 y, u32 color) {
    if (!iconId) return NULL;
    if (!name) return NULL;
    char* texName = MakeIconTplName(iconId);
    TPLPalette* tpl = static_cast<TPLPalette*>(
        CUICfManager_getArcResourceAccessor()->GetResource('timg', texName, NULL));
    if (tpl == NULL) return NULL;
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
    if (pane != NULL && pane->GetParent() != NULL) {
        pane->GetParent()->RemoveChild(pane);
        // Destroyed in place; CLibLayout owns the storage and frees it.
        pane->~Pane();
        CLibLayout::deleteTextboxOrPicture(pane);
    }
}

// Destroy every child of a pane of the minimap layout.
inline void CMiniMap::DeleteChildren(nw4r::lyt::Pane* parent) {
    nw4r::lyt::PaneList& children = parent->GetChildList();
    nw4r::lyt::Layout* layout = mLayout0C;
    for (nw4r::lyt::PaneList::Iterator it = children.GetBeginIter(); it != children.GetEndIter();) {
        nw4r::lyt::PaneList::Iterator next = it;
        ++next;
        MiniMapDeletePane(layout, it->GetName());
        it = next;
    }
}


MiniMapTable::MiniMapTable() {
    f32 zero = 0.0f;
    mTable = 0;
    mLayout = 0;
    mScale = zero;
    mMarkerParentPane = 0;
    Bdat_GetTable_AA34();
    mLandmarkTable = getFP("landmarklist");
    // The two flag columns are flat, so they are indexed through a running row offset.
    u32 idx = 0;
    for (u32 i = 0; i < 3; i++) {
        for (u32 j = 0; j < 5; j++) {
            mMarkerIds[i][j] = 0;
            mMarkerPanes[i][j] = 0;
            field_2E[idx + j] = 0;
            mPaneAttached[idx + j] = 0;
        }
        idx += 5;
    }
}

// Build one marker picture pane per landmark row of the current map (at most 15).
void MiniMapTable::BuildMarkerPanes(void* table, nw4r::lyt::Layout* layout, f32 scale) {
    mLayout = layout;
    mTable = table;
    mScale = scale;
    mMarkerParentPane = layout->GetRootPane()->FindPaneByName("txt_land", true);

    Bdat_GetTable_AA34();
    u16 count = Bdat_GetMaxRow_B1EC(mLandmarkTable);
    u8 n = 0;
    for (u16 i = 1; i <= count; i++) {
        int mapId = BdatGetU8Direct(mLandmarkTable, "mapID", i);
        if (mapId != gCurFldMapRow)
            continue;
        if (BdatGetU8Direct(mLandmarkTable, "category", i) == 2)
            continue;

        char buf[0x20];
        sprintf(buf, "pic_land%d", i);
        nw4r::lyt::Pane* pane = MiniMapCreatePicture(14, buf, 0.0f, 0.0f, -1);
        if (pane != NULL) {
            mMarkerPanes[0][n] = pane;
            mMarkerIds[0][n] = i;
            ml::CVec3 pos;
            bdatGetPosXYZ(pos, i);
            mMarkerPositions[0][n] = pos;
            mPaneAttached[n] = 0;
            n++;
            if (n >= 15) break;
        }
    }
}

// Attach each unlocked landmark marker that is in range and on the player's
// floor, and pin it to its grid cell.
void MiniMapTable::PlaceMarkers(u32 row) {
    if (mLayout == NULL) return;

    cf::CfObjectActor* player =
        static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (player == NULL) return;

    BdatHeader* bdat = spMiniMapBdat;
    u8 count = Bdat_GetMaxRow_B1EC(bdat);
    u8 best = 0;
    for (u8 i = 1; i <= count; i++) {
        s16 height = BdatGetS16Direct(bdat, "height", i);
        if (height > player->CfObject_getPosVector()->y) {
            best = i;
            break;
        }
    }

    f32 range = 45.0f * mScale;
    f32 rangeSq = range * range;
    for (u8 j = 0; j < 15; j++) {
        u16 markerId = mMarkerIds[0][j];
        if (markerId == 0) break;
        if (mMarkerPanes[0][j] == NULL) continue;
        if (CtrlRemote_TouchBitByArg(markerId + 0x20c8) == 0) continue;

        bool found = false;
        for (u8 k = 1; k <= count; k++) {
            s16 height = BdatGetS16Direct(bdat, "height", k);
            if (height > mMarkerPositions[0][j].y) {
                if (best == k) found = true;
                break;
            }
        }

        ml::CVec3 diff = *player->CfObject_getPosVector() - mMarkerPositions[0][j];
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
            s32 gx = (s32)(diff.x / mScale);
            s32 gz = (s32)(diff.z / mScale);
            gx *= -1;
            mMarkerPanes[0][j]->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
        }
    }
}

CMiniMapGimmickData::CMiniMapGimmickData() {
    f32 zero = 0.0f;
    mBdatTable = 0;
    u32 off = 0;
    mLayout = 0;
    mScale = zero;
    mRowCount = 0;
    mFillCursor = 0;
    mMarkerParentPane = 0;
    mEnableTableIndex = 0;
    mLiveRowCount = 0;
    // Byte-offset cursor; trip count stays 25.
    for (u32 k = 0; k < 25; k++, off += 8) {
        mEnableTableA[off + 0] = 0;
        mEnableTableB[off + 0] = 0;
        mEnableTableA[off + 1] = 0;
        mEnableTableB[off + 1] = 0;
        mEnableTableA[off + 2] = 0;
        mEnableTableB[off + 2] = 0;
        mEnableTableA[off + 3] = 0;
        mEnableTableB[off + 3] = 0;
        mEnableTableA[off + 4] = 0;
        mEnableTableB[off + 4] = 0;
        mEnableTableA[off + 5] = 0;
        mEnableTableB[off + 5] = 0;
        mEnableTableA[off + 6] = 0;
        mEnableTableB[off + 6] = 0;
        mEnableTableA[off + 7] = 0;
        mEnableTableB[off + 7] = 0;
    }
}

// Bind the gimmick marker list and layout, then cache each row's type, marker
// id, quest genre and enable state.
void CMiniMapGimmickData::InitGimmickTables(void* table, nw4r::lyt::Layout* layout, f32 scale) {
    mBdatTable = table;
    mLayout = layout;
    mScale = scale;
    mMarkerParentPane = layout->GetRootPane()->FindPaneByName("txt_qst3", true);
    mRowCount = Bdat_GetMaxRow_B1EC(table);

    for (s32 i = 0; i < mRowCount; i++) {
        mRowTypes[i] = BdatGetU8Direct(mBdatTable, "type", i + 1);
        if (mRowTypes[i] == 0) continue;
        mMarkerIds[i] = BdatGetU16Direct(mBdatTable, "marker", i + 1);
        u16 id = BdatGetU16Direct(mBdatTable, "quest_no", i + 1);
        const void* entry = GetQuestTable(id);
        mQuestValidFlags[i] = BdatGetU8Direct(entry, "qst_genre", id) == 1;
        if (!mQuestValidFlags[i]) {
            u16 relate = BdatGetU16Direct(mBdatTable, "relate_no", i + 1);
            if (relate != 0) {
                mQuestValidFlags[i] = BdatGetU8Direct(entry, "qst_genre", relate) == 1;
            }
        }
    }

    for (s32 j = 0; j < mRowCount; j++) {
        u8 res = isMapMarkShown(mBdatTable, j + 1);
        mEnableTableA[j] = res;
        mEnableTableB[j] = res;
    }
}

// MiniMapFillMarkerEntry - fill one marker-visibility table entry per call; returns 1
// when the row budget ran out (the result is only used as a bool).
u32 CMiniMapGimmickData::FillMarkerEntry() {
    // Declaration order tuned for MWCC reverse-declaration reg allocation
    // (ret=r30, end=r29, i=r28).
    u32 ret = 0;
    s32 end;
    s32 count = this->mRowCount;
    s32 i = this->mFillCursor;
    if (i >= count) {
        ret = 1;
    } else {
        u8* tab = ((this->mEnableTableIndex != 0) ? this->mEnableTableA
                                            : this->mEnableTableB);
        end = i + count;
        while (i < end) {
            *(tab + i) = (u8)isMapMarkShown(this->mBdatTable, i + 1);
            this->mFillCursor += 1;
            if (this->mFillCursor >= this->mRowCount) {
                ret = 1;
                break;
            }
            i++;
        }
    }
    UpdateGimmickRows();
    return ret;
}

// Re-place every live gimmick marker relative to the player. Quest markers are
// clamped to the edge of the map; the others are hidden once out of range.
void CMiniMapGimmickData::UpdateGimmickRows() {
    cf::CfObjectActor* player =
        static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (player == NULL) return;

    ml::CVec3 ppos = *player->CfObject_getPosVector();
    f32 radius = 60.0f * mScale;
    f32 rangeSq = (45.0f * mScale) * (45.0f * mScale);

    for (s32 i = 0; i < mLiveRowCount; i++) {
        ml::CVec3 diff = ppos - mRowPositions[i];

        if (mUpdateFlags[i] != 0) {
            ClampToRadius(diff, radius);
        } else if (diff.lenSq() > rangeSq) {
            mMarkerPanes[i]->SetVisible(false);
            continue;
        }

        s32 gx = (s32)(diff.x / mScale);
        s32 gz = (s32)(diff.z / mScale);
        gx *= -1;
        mMarkerPanes[i]->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
    }
}

// Rebuild the gimmick markers: for every enabled row find the quest object the
// row points at, and when it is on the player's floor give it a marker picture.
void CMiniMapGimmickData::RebuildGimmickPanes() {
    if (mLayout == NULL) return;

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == NULL) return;

    mFillCursor = 0;
    mEnableTableIndex = !mEnableTableIndex;
    mLiveRowCount = 0;

    nw4r::lyt::Pane* scene = mLayout->GetRootPane()->FindPaneByName("txt_scene", true);
    if (scene != NULL) scene->SetVisible(true);

    BdatHeader* bdat = spMiniMapBdat;
    u8 count = Bdat_GetMaxRow_B1EC(bdat);
    u8 best = 0;
    for (u8 i = 1; i <= count; i++) {
        s16 height = BdatGetS16Direct(bdat, "height", i);
        if (height > player->CfObject_getPosVector()->y) {
            best = i;
            break;
        }
    }

    for (s32 i = 0; i < mRowCount; i++) {
        const u8* enabled = mEnableTableIndex ? mEnableTableB : mEnableTableA;
        if (enabled[i] == 0) continue;
        if (mRowTypes[i] == 0) continue;

        char name[0x20];
        u32 id = mMarkerIds[i];
        bool found = false;
        switch (mRowTypes[i]) {
        case 1: {
            reslist<cf::CfObject*>* list = getReslistB68();
            for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                cf::CfObject* obj = *it;
                if (id != obj->unk8C_3) continue;
                if (!mQuestValidFlags[i] && !obj->CfObject_checkSubReady()) continue;
                bool onFloor = false;
                for (u8 k = 1; k <= count; k++) {
                    s16 height = BdatGetS16Direct(bdat, "height", k);
                    if (height > obj->CfObject_getPosVector()->y) {
                        if (best == k) onFloor = true;
                        break;
                    }
                }
                if (onFloor) {
                    mRowPositions[mLiveRowCount] = *obj->CfObject_getPosVector();
                    found = true;
                    sprintf(name, "pic_obj%d", obj->field_0x74);
                }
                break;
            }
            break;
        }
        case 2: {
            reslist<cf::CfObject*>* list = getReslistBC8();
            for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                cf::CfObject* obj = *it;
                if (!(obj->unk64 & 0x4000) && !(obj->unk64 & 0x8000)) continue;
                if (id != obj->unk8C_3) continue;
                if (!mQuestValidFlags[i] && !obj->CfObject_checkSubReady()) continue;
                bool onFloor = false;
                for (u8 k = 1; k <= count; k++) {
                    s16 height = BdatGetS16Direct(bdat, "height", k);
                    if (height > obj->CfObject_getPosVector()->y) {
                        if (best == k) onFloor = true;
                        break;
                    }
                }
                if (onFloor) {
                    mRowPositions[mLiveRowCount] = *obj->CfObject_getPosVector();
                    found = true;
                    sprintf(name, "pic_point%d", obj->field_0x74);
                }
                break;
            }
            break;
        }
        case 3: {
            cf::CPartsChangeMan* parts = CPartsChange_GetLandmarkTable();
            CfPartsElem4C* end = parts->mElems.end();
            for (CfPartsElem4C* pop = parts->mElems.begin(); pop != end; pop++) {
                if (pop->field_1C != id) continue;
                bool onFloor = false;
                for (u8 k = 1; k <= count; k++) {
                    s16 height = BdatGetS16Direct(bdat, "height", k);
                    if (height > pop->mPos.y) {
                        if (best == k) onFloor = true;
                        break;
                    }
                }
                if (onFloor) {
                    mRowPositions[mLiveRowCount] = pop->mPos;
                    found = true;
                    sprintf(name, "pic_pop%d", pop->field_1C);
                }
                break;
            }
            break;
        }
        case 4: {
            bool onFloor = false;
            for (u8 k = 1; k <= count; k++) {
                s16 height = BdatGetS16Direct(bdat, "height", k);
                ml::CVec3 landPos;
                bdatGetPosXYZ(landPos, id);
                f32 landY = landPos.y;
                if (height > landY) {
                    if (best == k) onFloor = true;
                    break;
                }
            }
            if (onFloor) {
                ml::CVec3 pos;
                bdatGetPosXYZ(pos, id);
                mRowPositions[mLiveRowCount] = pos;
                found = true;
                sprintf(name, "pic_land%d", i + 1);
            }
            break;
        }
        case 5: {
            BdatHeader* valpop = getFP("FLD_valpoplist");
            BdatGetU16Direct(valpop, "itm1ID", id);
            if (CtrlRemote_TouchBitByArg(id + 0x2b9c) != 0) break;
            s16 x = BdatGetS16Direct(valpop, "posX", id);
            s16 y = BdatGetS16Direct(valpop, "posY", id);
            s16 z = BdatGetS16Direct(valpop, "posZ", id);
            bool onFloor = false;
            for (u8 k = 1; k <= count; k++) {
                s16 height = BdatGetS16Direct(bdat, "height", k);
                if (height > y) {
                    if (best == k) onFloor = true;
                    break;
                }
            }
            if (onFloor) {
                ml::CVec3 pos;
                *static_cast<nw4r::math::VEC3*>(pos) = nw4r::math::VEC3(x, y, z);
                mRowPositions[mLiveRowCount] = pos;
                found = true;
                sprintf(name, "pic_val%d", id);
            }
            break;
        }
        case 6: {
            if (isGimmickMarkDone(id)) break;
            bool onFloor = false;
            for (u8 k = 1; k <= count; k++) {
                s16 height = BdatGetS16Direct(bdat, "height", k);
                if (height > getUnk80664658()->findPosByRow(id)->y) {
                    if (best == k) onFloor = true;
                    break;
                }
            }
            if (onFloor) {
                mRowPositions[mLiveRowCount] = *getUnk80664658()->findPosByRow(id);
                found = true;
                sprintf(name, "pic_gmk%d", id);
            }
            break;
        }
        }
        if (!found) continue;

        // The active quest gets its own icon; story quests use the scene icon.
        u16 quest = BdatGetU16Direct(mBdatTable, "quest_no", i + 1);
        u32 icon = 9;
        field_0x4C8[mLiveRowCount] = 0;
        if (quest == CtrlObjectParam_GetWorkField50()) {
            icon = 8;
            field_0x4C8[mLiveRowCount] = 1;
        }

        mUpdateFlags[mLiveRowCount] = mQuestValidFlags[i];
        if (mQuestValidFlags[i]) {
            icon = 5;
            if (scene != NULL) scene->SetVisible(false);
        } else {
            u16 relate = BdatGetU16Direct(mBdatTable, "relate_no", i + 1);
            if (relate != 0 && (u8)CtrlRemote_TouchBitByArg(relate + 0x220) == 0) icon = 10;
        }

        if (mMarkerParentPane->FindPaneByName(name, true) != NULL) continue;
        nw4r::lyt::Pane* pane = MiniMapCreatePicture(icon, name, 0.0f, 0.0f, -1);
        if (pane != NULL) {
            mMarkerParentPane->PrependChild(pane);
            mMarkerPanes[mLiveRowCount++] = pane;
        }
    }

    UpdateGimmickRows();
}

CMMClock::CMMClock()
    : mFileHandle(0), mAccessor(0), mLayout(0), mAnimTrans0(0),
      mAnimTrans1(0), mState(0), mTransDone(1), mReady(0) {}

CMMClock::~CMMClock() {}

// Request the clock layout archive.
void CMMClock::Load() {
    if (mReady == 0) {
        mFileHandle = CDeviceFile::readFile(
            mtl::MemManager::getHandleMEM2(), "menu/jp/mmClock.arc", this, 0, 0);
    }
}

// ============================================================================
// CMMClock::OnFileEvent - build the clock layout + animations once the arc
// file (mFileHandle) reports it is loaded. Mirrors CBattery/CFade's OnFileEvent:
// scratch region, accessor attach, layout + anim transforms, then enable.
// ============================================================================
bool CMMClock::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        mScratchHeap.createRegion(mtl::MemManager::getHandleMEM2(), 0x4000,
                            "CMMClock", 0);
        CLayoutRegionScope guard(&mScratchHeap);
        u8* data = (u8*)mFileHandle->getData();
        mAccessor = CLibLayout::createArcResourceAccessor();
        mAccessor->Attach(data, "arc");
        buildLayout(&mLayout, mAccessor, "mf70_cf30_clock00.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTrans0, mAccessor, "mf70_cf30_clock00_clock_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimTrans1, mAccessor, "mf70_cf30_clock00_time_all.brlan");
        mLayout->SetAnimationEnable(mAnimTrans1, false);
        mLayout->SetAnimationEnable(mAnimTrans0, true);
        mLayout->Animate(0);
        mReady = 1;
        mFileHandle = 0;
        mScratchHeap.validateHeap();
        return true;
    }
    return false;
}

// Opening animation played backwards.
void CMMClock::FadeOut() {
    if (AnimRewindFrame(mAnimTrans0, 1.0f) != 0) {
        mState = 0;
        mTransDone = 1;
    }
}

// Clock state machine: fade in, then track the play time, then fade out.
inline void CMMClock::Move() {
    if (mLayout == NULL) return;
    switch (mState) {
    case 1:
        if (advanceAnimTransform(mAnimTrans0, 1.0f) != 0) {
            mState = 2;
            mTransDone = 1;
            mLayout->SetAnimationEnable(mAnimTrans0, false);
            mLayout->SetAnimationEnable(mAnimTrans1, true);
            mLayout->Animate(0);
            SyncHand();
        }
        break;
    case 2:
        SyncHand();
        break;
    case 3:
        FadeOut();
        break;
    }
    mLayout->Animate(0);
}

// Snap the clock hand animation to the current play time.
void CMMClock::SyncHand() {
    u16 hour = 0;
    u16 minute = 0;
    CfT_GetPlayClock(&hour, &minute);
    f32 frame = sClockFrameStep * (f32)(hour * 60 + minute) + sClockFrameBase;
    f32 maxFrame = mAnimTrans1->GetFrameSize();
    if (frame > maxFrame) frame -= maxFrame;
    mAnimTrans1->SetFrame(frame);
}

CMMTex::CMMTex() : mFileHandle(0), mData(0), mReady(0), mRow(0), mMode(0) {
    spMiniMapBdat = 0;
    char buf[0x20];
    sprintf(buf, "minimaplist%04d", sMiniMapRowIds[gCurFldMapRow - 1]);
    spMiniMapBdat = getFP(buf);
}

CMMTex::~CMMTex() {}

// Floor row of spMiniMapBdat the player stands on (0 = none).
static inline u8 MiniMapGetPlayerRow() {
    u8 row = 0;
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == NULL) return 0;
    ml::CVec3 pos = *player->CfObject_getPosVector();
    u8 count = Bdat_GetMaxRow_B1EC(spMiniMapBdat);
    for (u8 i = 1; i <= count; i++) {
        s16 height = BdatGetS16Direct(spMiniMapBdat, "height", i);
        if (height > pos.y) {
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
    u8 count = Bdat_GetMaxRow_B1EC(spMiniMapBdat);
    for (u8 i = 1; i <= count; i++) {
        s16 height = BdatGetS16Direct(spMiniMapBdat, "height", i);
        if (height > y) {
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
    if (sflag != 0 && CtrlRemote_TouchBitByArg(0x20) >= sflag) {
        if (qflag != 0) {
            if (CtrlRemote_TouchBitByArg(qflag + 0x220) >= val) return 2;
            return 1;
        }
        return 1;
    }
    if (qflag != 0 && CtrlRemote_TouchBitByArg(qflag + 0x220) >= val) return 1;
    return 0;
}

// The loaded image no longer fits the player's floor or progress.
bool CMMTex::IsOutdated() const {
    u8 playerRow = MiniMapGetPlayerRow();
    int row = mRow;
    if (row != playerRow) return true;
    return MiniMapGetUnlockMode(row) != mMode;
}

// Drop the previous map image and request the one for the player's floor and
// the current unlock state.
void CMMTex::RequestMapImage() {
    Release();

    mRow = MiniMapGetPlayerRow();
    if (mRow == 0) mRow = 1;

    const char* column = NULL;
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
        mData = static_cast<TPLPalette*>(mFileHandle->getData());
        mReady = 1;
        mFileHandle = 0;
        return true;
    }
    return false;
}

CMiniMap::CMiniMap()
  : mFileHandle(0), mAccessor(0), mLayout0C(0), mAnimTrans0(0),
    mAnimTrans1(0), mState(MINIMAP_STATE_IDLE), mTransDone(1), mReady(0), mFlag1B(0),
    mMinimapX(0), mMinimapY(0), mMarkerScale(0.0f), mMarkerListTable(0), mGimmickTable(0) {
    BdatHeader* bdat = cf::CfBdat::spFldMapListFileData;
    u8 row = gCurFldMapRow;
    mMinimapX = BdatGetS16Direct(bdat, "minimap_x", row);
    mMinimapY = BdatGetS16Direct(bdat, "minimap_y", row);
    mMarkerScale = BdatGetU8Direct(bdat, "minimap_rate", row);
    mMarkerScale *= 0.1f;
    mMarkerListTable = getFP("scmarkerlist");
    mGimmickTable = getFP(sMiniMapLayoutNames[gCurFldMapRow - 1]);
}

CMiniMap::~CMiniMap() {}

// Request the current map's minimap archive and its map image.
void CMiniMap::Load() {
    if (mReady == 0) {
        mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
        mtl::MemManager::getHandleMEM2();
        m824.createRegion(handle, 0x4000, "MiniMap2", 0);
        m834.createRegion(handle, 0x8000, "MiniMap2_ObjM", 0);

        char path[0x80];
        sprintf(path, "menu/jp/mm%04d.arc", sMiniMapRowIds[gCurFldMapRow - 1]);
        mFileHandle = CDeviceFile::readFile(
            mtl::MemManager::getHandleMEM2(), path, this, 0, 0);

        mSub = CMMTex();
        mSub.RequestMapImage();
    }
}

// ============================================================================
// CMiniMap::UpdateSubobject - per-frame minimap subobject update: while visible (states
// 2/5/7) recompute the player's floor-height band and the row's unlock flags,
// run the layout fade state machine on mState, then refresh the markers.
// ============================================================================
void CMiniMap::UpdateSubobject() {
    if (mLayout0C == NULL) return;

    u8 state = mState;
    if (state == CMiniMap::MINIMAP_STATE_VISIBLE ||
        state == CMiniMap::MINIMAP_STATE_REFRESH_OUT ||
        state == CMiniMap::MINIMAP_STATE_WAIT_IMAGE) {
        if (mSub.IsOutdated()) {
            mState = CMiniMap::MINIMAP_STATE_REFRESH_IN;
        }
    }

    switch (mState) {
    case CMiniMap::MINIMAP_STATE_FADE_IN:
        // Fade-in done -> switch to the loop animation.
        if (advanceAnimTransform(mAnimTrans0, 1.0f) != 0) {
            mState = CMiniMap::MINIMAP_STATE_VISIBLE;
            mTransDone = 1;
            mLayout0C->SetAnimationEnable(mAnimTrans0, false);
            mLayout0C->SetAnimationEnable(mAnimTrans1, true);
            mLayout0C->Animate(0);
        }
        break;
    case CMiniMap::MINIMAP_STATE_FADE_OUT:
        // Fade-out done -> idle.
        if (AnimRewindFrame(mAnimTrans0, 1.0f) != 0) {
            mState = CMiniMap::MINIMAP_STATE_IDLE;
            mTransDone = 1;
        }
        break;
    case CMiniMap::MINIMAP_STATE_REFRESH_IN:
        // Fade-in finished: bind the shared 'timg' picture onto 'pic_map'.
        if (advanceAnimTransform(mAnimTrans1, 1.0f) != 0) {
            mState = CMiniMap::MINIMAP_STATE_LOAD_IMAGE;
            TPLPalette* res = static_cast<TPLPalette*>(
                mAccessor->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0));
            if (res != NULL) {
                PaneSetTexPaletteByName(mLayout0C, "pic_map", res);
            }
        }
        break;
    case CMiniMap::MINIMAP_STATE_REFRESH_OUT:
        if (AnimRewindFrame(mAnimTrans1, 1.0f) != 0) {
            mState = CMiniMap::MINIMAP_STATE_VISIBLE;
        }
        break;
    case CMiniMap::MINIMAP_STATE_LOAD_IMAGE:
        // Kick off the map-image load request for the current row.
        mState = CMiniMap::MINIMAP_STATE_WAIT_IMAGE;
        mSub.RequestMapImage();
        break;
    case CMiniMap::MINIMAP_STATE_WAIT_IMAGE:
        // Map image ready -> show it (uses the cached timg when present).
        if (mSub.mReady == 0) break;
        mState = CMiniMap::MINIMAP_STATE_REFRESH_OUT;
        {
            TPLPalette* res = mSub.mData;
            if (res == NULL) {
                TPLPalette* dummy = static_cast<TPLPalette*>(mAccessor->GetResource(0x74696D67,
                                                   "mf00_com00_dmy.tpl", 0));
                if (dummy == NULL) break;
                res = dummy;
            }
            PaneSetTexPaletteByName(mLayout0C, "pic_map", res);
        }
        break;
    }

    UpdateMapIcons();
    UpdateMapView();
    mLayout0C->Animate(0);
}

// Release the panes, layout, archives and heaps of the minimap.
void CMiniMap::TeardownMarkerPanes() {
    mReady = 0;
    closeFileHandle(&mFileHandle);
    if (mLayout0C != NULL) {
        for (u8 i = 0; sMiniMapCleanupPaneNames[i] != NULL; i++) {
            DeleteChildren(mLayout0C->GetRootPane()->FindPaneByName(sMiniMapCleanupPaneNames[i], true));
        }
    }
    if (mLayout0C != NULL) {
        MiniMapDeletePane(mLayout0C, "pic_cam");
        MiniMapDeletePane(mLayout0C, "txt_rot");
        MiniMapDeletePane(mLayout0C, "pic_pc");
        DeleteChildren(mLayout0C->GetRootPane()->FindPaneByName("pic_map", true));
    }

    mMarkerTable.Clear();
    mGimmickData.Clear();
    if (mLayout0C != NULL) {
        delete mLayout0C;
        mLayout0C = NULL;
    }
    releaseArcResourceAccessor(mAccessor);
    m824.deleteRegion();
    m834.deleteRegion();
    mSub.Release();
}

// Clock label textboxes, attached to the 'pic_map' pane. Name-guess: OnFileEvent expands this
// step one inline level down, and its literal shares the unit's string pool, so it is an ordinary
// member whose own copy the linker dropped.
void CMiniMap::createClockPanes() {
    nw4r::lyt::Pane* parent = mLayout0C->GetRootPane()->FindPaneByName(
        "pic_map", true);
    if (parent != 0) {
        for (u8 i = 0; sMiniMapClockPaneNames[i] != 0; i++) {
            nw4r::lyt::Pane* tb = (nw4r::lyt::Pane*)CLibLayout::createTextbox();
            tb->SetName(sMiniMapClockPaneNames[i]);
            tb->SetVisible(true);
            parent->AppendChild(tb);
        }
    }
}

// ============================================================================
// CMiniMap::OnFileEvent - build the minimap layout + animations once the arc
// file (mFileHandle) reports it is loaded, then seed the clock textboxes and
// the shared 'timg' picture onto the layout root and hand the tables to the
// per-frame marker routines.
// ============================================================================
bool CMiniMap::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        if (pEventFile->unk0 == 1) {
        CLayoutRegionScope guard(&m824);
        // Take the loaded buffer, then clear the handle's data pointer before
        // building the accessor (retail order).
        void* data = mFileHandle->getData();
        mAccessor = CLibLayout::createArcResourceAccessor();
        mAccessor->Attach(data, "arc");

        // Resolve the per-row layout/animation names from the row table.
        s32 rowIdx = gCurFldMapRow - 1;
        u16 row = sMiniMapRowIds[rowIdx];
        char buf[0x40];
        sprintf(buf, "mf75_minimap00_ma%04d_f01.brlyt", row);
        buildLayout(&mLayout0C, mAccessor, buf);
        sprintf(buf, "mf75_minimap00_ma%04d_f01_in.brlan", row);
        bindLayoutAnimTransform(mLayout0C, &mAnimTrans0, mAccessor, buf);
        sprintf(buf, "mf75_minimap00_ma%04d_f01_fade.brlan", row);
        bindLayoutAnimTransform(mLayout0C, &mAnimTrans1, mAccessor, buf);

        mLayout0C->SetAnimationEnable(mAnimTrans1, false);
        mLayout0C->SetAnimationEnable(mAnimTrans0, true);
        mLayout0C->Animate(0);

        createClockPanes();
        nw4r::lyt::Pane* pic = MiniMapCreatePicture(2, "pic_cam", 0.0f, 0.0f, -1);
        nw4r::lyt::Size size = pic->GetSize();
        pic->SetTranslate(nw4r::math::VEC3(0.0f, size.height * 0.5f, 0.0f));

        nw4r::lyt::Pane* rot = CLibLayout::createTextbox();
        rot->SetName("txt_rot");
        rot->SetVisible(true);
        mLayout0C->GetRootPane()->FindPaneByName("pic_map", true)->AppendChild(rot);
        rot->AppendChild(pic);

        nw4r::lyt::Pane* pc = MiniMapCreatePicture(1, "pic_pc", 0.0f, 0.0f, -1);
        mLayout0C->GetRootPane()->FindPaneByName("nul_all", true)->AppendChild(pc);

        mMarkerTable.BuildMarkerPanes(spMiniMapBdat, mLayout0C, mMarkerScale);
        mGimmickData.InitGimmickTables(mGimmickTable, mLayout0C, mMarkerScale);
        mReady = 1;
        (&m824)->validateHeap();
        }
        mFileHandle = 0;
        return true;
    }
    return false;
}

// Refresh the map icons: the scenario goal, map-icon points, quest givers, shops,
// targets, other objects, map jumps and landmarks on the player's floor.
void CMiniMap::UpdateMapIcons() {
    if (mLayout0C == NULL) return;
    if (cf::CfGameManager::getPlayer(0) == NULL) return;
    cf::CfObjectPc* obj = getCfObjectPc(cf::CfGameManager::getPlayer(0));

    CfEnumListHolder holder;
    holder.get()->startEnumObjects(0xB00, 0);
    holder.get()->filterInRange(cf::CfGameManager::getPlayer(0)->CfObject_getPosVector(), 0, 36.0f * mMarkerScale);

    if (sMiniMapFrameCounter++ > 30) {
        sMiniMapFrameCounter = 0;
        for (u8 i = 0; sMiniMapCleanupPaneNames[i] != NULL; i++) {
            DeleteChildren(mLayout0C->GetRootPane()->FindPaneByName(sMiniMapCleanupPaneNames[i], true));
        }
        mGimmickData.RebuildGimmickPanes();
        m834.clearFrmHeap();
    }

    CLayoutRegionScope guard(&m834);

    // Where the current scenario step wants the player to go.
    u16 scenario = CtrlRemote_TouchBitByArg(0x20);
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
                case 1: {
                    reslist<cf::CfObject*>* list = prepareReslistArg(1);
                    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                        cf::CfObject* o = *it;
                        if (MiniMapIsOnPlayerFloor(o->CfObject_getPosVector()->y)) {
                            diff = *obj->CfObject_getPosVector() - *o->CfObject_getPosVector();
                            sprintf(name, "pic_attr%d", o->unk8C_3);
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
                    s32 gx = (s32)(diff.x / mMarkerScale);
                    s32 gz = (s32)(diff.z / mMarkerScale);
                    gx *= -1;
                    nw4r::lyt::Pane* pane = mLayout0C->GetRootPane()->FindPaneByName(name, true);
                    if (pane != NULL) {
                        pane->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
                    } else {
                        nw4r::lyt::Pane* pic = MiniMapCreatePicture(7, name, gx, gz, -1);
                        if (pic != NULL) {
                            mLayout0C->GetRootPane()->FindPaneByName("txt_scene", true)->AppendChild(pic);
                        }
                    }
                }
            } else {
                char name[0x20];
                name[0] = '\0';
                ml::CVec3 diff(0.0f, 0.0f, 0.0f);
                switch (type) {
                case 2: {
                    cf::CPartsChangeMan* parts = CPartsChange_GetLandmarkTable();
                    for (CfPartsElem4C* pop = parts->mElems.mItems; pop != parts->mElems.mItems + parts->mElems.mCount; pop++) {
                        if (pop->field_1C != id) continue;
                        if (MiniMapIsOnPlayerFloor(pop->mPos.y)) {
                            diff = *obj->CfObject_getPosVector() - pop->mPos;
                            sprintf(name, "pic_pop%d", pop->field_1C);
                            break;
                        }
                    }
                    break;
                }
                case 3: {
                    reslist<cf::CfObject*>* list = getReslistBC8();
                    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                        cf::CfObject* o = *it;
                        if (!(o->unk64 & 0x4000) && !(o->unk64 & 0x8000)) continue;
                        if (id != o->unk8C_3) continue;
                        if (MiniMapIsOnPlayerFloor(o->CfObject_getPosVector()->y)) {
                            diff = *obj->CfObject_getPosVector() - *o->CfObject_getPosVector();
                            sprintf(name, "pic_point%d", o->field_0x74);
                            break;
                        }
                    }
                    break;
                }
                case 4: {
                    reslist<cf::CfObject*>* list = getReslistB68();
                    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                        cf::CfObject* o = *it;
                        if (id != o->unk8C_3) continue;
                        if (MiniMapIsOnPlayerFloor(o->CfObject_getPosVector()->y)) {
                            diff = *obj->CfObject_getPosVector() - *o->CfObject_getPosVector();
                            sprintf(name, "pic_objnpc%d", o->field_0x74);
                            break;
                        }
                    }
                    break;
                }
                case 5: {
                    reslist<cf::CfObject*>* list = getReslistB68();
                    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                        cf::CfObject* o = *it;
                        if (id != o->unk8C_3) continue;
                        if (MiniMapIsOnPlayerFloor(o->CfObject_getPosVector()->y)) {
                            diff = *obj->CfObject_getPosVector() - *o->CfObject_getPosVector();
                            sprintf(name, "pic_objpcnpc%d", o->field_0x74);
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
                    s32 gx = (s32)(diff.x / mMarkerScale);
                    s32 gz = (s32)(diff.z / mMarkerScale);
                    gx *= -1;
                    nw4r::lyt::Pane* pane = mLayout0C->GetRootPane()->FindPaneByName(name, true);
                    if (pane != NULL) {
                        pane->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
                    } else {
                        nw4r::lyt::Pane* pic = MiniMapCreatePicture(7, name, gx, gz, -1);
                        if (pic != NULL) {
                            mLayout0C->GetRootPane()->FindPaneByName("txt_scene", true)->AppendChild(pic);
                        }
                    }
                }
            }
        }
    }

    u32 filled = mGimmickData.FillMarkerEntry();

    // Map-icon points, once unlocked.
    bool locked = CtrlRemote_TouchBitByArg(0x3354) == 0;
    if (!locked) {
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            u32 objId = holder.get()->getObjectIdAt(i);
            cf::CfObject* o = findObjectById(objId);
            if (o == NULL) continue;
            if (!o->CfObject_checkSubReady()) continue;
            if (!(o->unk64 & 0x4000) && !(o->unk64 & 0x8000)) continue;
            if (!MiniMapIsOnPlayerFloor(o->CfObject_getPosVector()->y)) continue;

            char name[0x20];
            ml::CVec3 diff = *obj->CfObject_getPosVector() - *o->CfObject_getPosVector();
            s32 gx = (s32)(diff.x / mMarkerScale);
            s32 gz = (s32)(diff.z / mMarkerScale);
            gx *= -1;
            sprintf(name, "pic_point%d", objId);
            nw4r::lyt::Pane* pane = mLayout0C->GetRootPane()->FindPaneByName(name, true);
            if (pane != NULL) {
                pane->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
            } else if (static_cast<cf::CfObjectPoint*>(o)->getKind() == cf::CfObjectPoint::CF_OBJECT_POINT_KIND_MAP_ICON) {
                nw4r::lyt::Pane* pic = MiniMapCreatePicture(15, name, gx, gz, -1);
                if (pic != NULL) {
                    mLayout0C->GetRootPane()->FindPaneByName("txt_commu", true)->AppendChild(pic);
                }
            }
        }
    }

    // Characters offering one of the map's quests.
    u8 mapId = gCurFldMapRow;
    u16 firstQuest = getFirstQuestId(mapId);
    void* quests = gQuestBdatTables[mapId - 1];
    u16 questCount = Bdat_GetMaxRow_B1EC(quests);
    if (filled) {
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObject* o = findObjectById(holder.get()->getObjectIdAt(i));
            if (o == NULL) continue;
            if ((o->unk64 & 8) == 0) continue;
            if (!MiniMapIsOnPlayerFloor(o->CfObject_getPosVector()->y)) continue;

            for (u16 quest = firstQuest; quest < firstQuest + questCount; quest++) {
                u16 npc = BdatGetU16Direct(quests, "npc_id", quest);
                if (npc != o->unk8C_3) continue;
                if (!canTakeQuest(quests, quest)) continue;

                char name[0x20];
                ml::CVec3 diff = *obj->CfObject_getPosVector() - *o->CfObject_getPosVector();
                s32 gx = (s32)(diff.x / mMarkerScale);
                s32 gz = (s32)(diff.z / mMarkerScale);
                gx *= -1;
                sprintf(name, "pic_obj%d", o->field_0x74);
                nw4r::lyt::Pane* pane = mLayout0C->GetRootPane()->FindPaneByName(name, true);
                if (pane != NULL) {
                    pane->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
                } else {
                    nw4r::lyt::Pane* pic = MiniMapCreatePicture(10, name, gx, gz, -1);
                    if (pic != NULL) {
                        mLayout0C->GetRootPane()->FindPaneByName("txt_qst1", true)->AppendChild(pic);
                    }
                }
            }
        }
    }

    // Shops.
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        u32 objId = holder.get()->getObjectIdAt(i);
        cf::CfObject* o = findObjectById(objId);
        if (o == NULL) continue;
        if (!o->CfObject_checkSubReady()) continue;
        if ((o->unk64 & 8) == 0) continue;
        if (static_cast<cf::CfObjectNpc*>(static_cast<cf::CfObjectMove*>(o)->getSelfIfActive())->getIconType() != 3) continue;
        if (!MiniMapIsOnPlayerFloor(o->CfObject_getPosVector()->y)) continue;

        char name[0x20];
        ml::CVec3 diff = *obj->CfObject_getPosVector() - *o->CfObject_getPosVector();
        s32 gx = (s32)(diff.x / mMarkerScale);
        s32 gz = (s32)(diff.z / mMarkerScale);
        gx *= -1;
        sprintf(name, "pic_obj%d", objId);
        nw4r::lyt::Pane* pane = mLayout0C->GetRootPane()->FindPaneByName(name, true);
        if (pane != NULL) {
            pane->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
        } else {
            nw4r::lyt::Pane* pic = MiniMapCreatePicture(12, name, gx, gz, -1);
            if (pic != NULL) {
                mLayout0C->GetRootPane()->FindPaneByName("txt_shop", true)->AppendChild(pic);
            }
        }
    }

    // Targets.
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        u32 objId = holder.get()->getObjectIdAt(i);
        cf::CfObject* o = findObjectById(objId);
        if (o == NULL) continue;
        if (!o->CfObject_checkSubReady()) continue;
        if (!(o->unk64 & 0x4000) && !(o->unk64 & 0x8000)) continue;
        if (static_cast<cf::CfObjectPoint*>(o)->getKind() != cf::CfObjectPoint::CF_OBJECT_POINT_KIND_TARGET) continue;
        if (!MiniMapIsOnPlayerFloor(o->CfObject_getPosVector()->y)) continue;

        char name[0x20];
        ml::CVec3 diff = *obj->CfObject_getPosVector() - *o->CfObject_getPosVector();
        s32 gx = (s32)(diff.x / mMarkerScale);
        s32 gz = (s32)(diff.z / mMarkerScale);
        gx *= -1;
        sprintf(name, "pic_point%d", objId);
        nw4r::lyt::Pane* pane = mLayout0C->GetRootPane()->FindPaneByName(name, true);
        if (pane != NULL) {
            pane->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
        } else {
            nw4r::lyt::Pane* pic = MiniMapCreatePicture(16, name, gx, gz, -1);
            if (pic != NULL) {
                mLayout0C->GetRootPane()->FindPaneByName("txt_crystal", true)->AppendChild(pic);
            }
        }
    }

    // Everything else, by object kind.
    if (filled) {
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            u32 objId = holder.get()->getObjectIdAt(i);
            cf::CfObject* o = findObjectById(objId);
            if (o == NULL) continue;
            if (!o->CfObject_checkSubReady()) continue;
            if (!MiniMapIsOnPlayerFloor(o->CfObject_getPosVector()->y)) continue;

            char name[0x20];
            ml::CVec3 diff = *obj->CfObject_getPosVector() - *o->CfObject_getPosVector();
            s32 gx = (s32)(diff.x / mMarkerScale);
            s32 gz = (s32)(diff.z / mMarkerScale);
            gx *= -1;
            sprintf(name, "pic_obj%d", objId);
            nw4r::lyt::Pane* pane = mLayout0C->GetRootPane()->FindPaneByName(name, true);
            if (pane != NULL) {
                pane->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
            } else {
                u32 icon = 0;
                u32 color = -1;
                if (o->isKind(0x80000000)) {
                    icon = 17;
                    color = 0xFF8C1EFF;
                } else if (o->isKind(8)) {
                    switch (static_cast<cf::CfObjectNpc*>(o)->getIconType()) {
                    case 2:
                        icon = 18;
                        color = 0x3232C8FF;
                        break;
                    case 9:
                    case 13:
                        icon = 17;
                        color = 0xFF8C1EFF;
                        break;
                    }
                } else if (o->isKind(4)) {
                    icon = 20;
                    color = 0xEE1100FF;
                }
                nw4r::lyt::Pane* pic = MiniMapCreatePicture(icon, name, gx, gz, color);
                if (pic != NULL) {
                    mLayout0C->GetRootPane()->FindPaneByName("txt_obj", true)->AppendChild(pic);
                }
            }
        }
    }

    // Map jumps.
    reslist<cf::CfObject*>* jumps = prepareReslistC28();
    for (reslist<cf::CfObject*>::iterator it = jumps->begin(); it != jumps->end(); ++it) {
        cf::CfObject* o = *it;
        if (!MiniMapIsOnPlayerFloor(o->CfObject_getPosVector()->y)) continue;

        f32 range = 36.0f * mMarkerScale;
        ml::CVec3 diff = ml::CVec3::difference(*obj->CfObject_getPosVector(), static_cast<cf::CfObjectColl*>(o)->getCenterPos());
        if (diff.lenSq() > range * range) continue;

        char name[0x20];
        s32 gx = (s32)(diff.x / mMarkerScale);
        s32 gz = (s32)(diff.z / mMarkerScale);
        gx *= -1;
        sprintf(name, "pic_map_jump%d", o->field_0x74);
        nw4r::lyt::Pane* pane = mLayout0C->GetRootPane()->FindPaneByName(name, true);
        if (pane != NULL) {
            pane->SetTranslate(nw4r::math::VEC3(gx, gz, 0.0f));
        } else {
            nw4r::lyt::Pane* pic = MiniMapCreatePicture(3, name, gx, gz, -1);
            if (pic != NULL) {
                mLayout0C->GetRootPane()->FindPaneByName("txt_map_jump", true)->PrependChild(pic);
            }
        }
    }

    mMarkerTable.PlaceMarkers(gCurFldMapRow);
}

// Scroll the map image to the player, then turn the player arrow, the map and
// the icons to match the "rotate map" option.
void CMiniMap::UpdateMapView() {
    nw4r::lyt::Pane* map = mLayout0C->GetRootPane()->FindPaneByName("pic_map", true);
    nw4r::lyt::Material* material = map->GetMaterial();
    nw4r::lyt::TexSRT srt = material->GetTexSRT(0);
    nw4r::lyt::TexMap texture = material->GetTexture(0);
    nw4r::lyt::Size size = texture.GetSize();

    f32 heading = 0.0f;
    ml::CVec3 pos;
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player != NULL) {
        pos = *player->CfObject_getPosVector();
        heading = 180.0f * player->CfObject_getMoveHeadAngle() / ml::pi;
    } else {
        pos.set(0.0f, 0.0f, 0.0f);
    }

    // Offset of the player and of the map origin from the image centre.
    srt.translate.x = 1.0f / size.width * (0.5f * size.width + mMinimapX) - 0.5f;
    srt.translate.y = 1.0f / size.height * (0.5f * size.height + mMinimapY) - 0.5f;
    s32 x = (s32)(pos.x / mMarkerScale);
    s32 z = (s32)(pos.z / mMarkerScale);
    s32 width = (s32)size.width;
    s32 height = (s32)size.height;
    srt.translate.x += 1.0f / width * (0.5f * width + x) - 0.5f;
    srt.translate.y += 1.0f / height * (0.5f * height + z) - 0.5f;
    material->SetTexSRT(0, srt);

    nw4r::lyt::Pane* arrow = mLayout0C->GetRootPane()->FindPaneByName("pic_pc", true);
    nw4r::math::VEC3 rot(0.0f, 0.0f, heading);
    if (isMiniMapRotating() == 0) {
        rot.z += 180.0f;
        arrow->SetRotate(rot);
        map->SetRotate(nw4r::math::VEC3(0.0f, 0.0f, 0.0f));
        for (u8 i = 0; sMiniMapClockPaneNames[i] != NULL; i++) {
            nw4r::lyt::Pane* group = map->FindPaneByName(sMiniMapClockPaneNames[i], true);
            if (group == NULL) continue;
            nw4r::lyt::PaneList& icons = group->GetChildList();
            for (nw4r::lyt::PaneList::Iterator it = icons.GetBeginIter(); it != icons.GetEndIter(); ++it) {
                it->SetRotate(nw4r::math::VEC3(0.0f, 0.0f, 0.0f));
            }
        }
    } else {
        f32 angle = 180.0f * cf::CfGameManager::getInstance()->getCameraDataBlock()->getDir()->y / ml::pi;
        arrow->SetRotate(nw4r::math::VEC3(0.0f, 0.0f, rot.z - angle + 180.0f));
        rot.z = -angle;
        map->SetRotate(rot);
        rot.z *= -1.0f;
        for (u8 i = 0; sMiniMapClockPaneNames[i] != NULL; i++) {
            nw4r::lyt::Pane* group = map->FindPaneByName(sMiniMapClockPaneNames[i], true);
            if (group == NULL) continue;
            nw4r::lyt::PaneList& icons = group->GetChildList();
            for (nw4r::lyt::PaneList::Iterator it = icons.GetBeginIter(); it != icons.GetEndIter(); ++it) {
                it->SetRotate(rot);
            }
        }
    }

    // The camera marker keeps pointing where the camera looks.
    nw4r::lyt::Pane* camera = mLayout0C->GetRootPane()->FindPaneByName("txt_rot", true);
    if (camera != NULL && cf::CfGameManager::getInstance()->getCameraDataBlock() != NULL) {
        f32 angle = 180.0f * cf::CfGameManager::getInstance()->getCameraDataBlock()->getDir()->y / ml::pi;
        camera->SetRotate(nw4r::math::VEC3(0.0f, 0.0f, angle));
    }

    if (mSub.mReady != 0) {
        mFlag1B = 1;
    } else {
        mFlag1B = 0;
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

// Term: detach the render callback, wait for the VI draw to finish, cancel the
// clock's file request, free the clock layout/accessor/scratch region and the
// minimap subobject, then clear the singleton.
void CMenuMiniMap2::Term() {
    // `this` converts to the IScnRender secondary base at +0x5C.
    mScn->removeRenderCB(this);
    CDeviceVI::waitForDrawDone();

    mClock.mReady = 0;
    if (mClock.mFileHandle != 0) {
        CDeviceFile::cancel(mClock.mFileHandle);
        mClock.mFileHandle = 0;
    }
    if (mClock.mLayout != 0) {
        // `delete` emits its own null-check, so the single outer if gives the
        // retail two `beq`s (skip-all + skip-delete) around the vtable dtor.
        delete mClock.mLayout;
        mClock.mLayout = 0;
    }
    releaseArcResourceAccessor(mClock.mAccessor);
    mClock.mScratchHeap.deleteRegion();
    mMiniMap.TeardownMarkerPanes();
    spMiniMap2 = 0;
}

// Move: per-frame minimap process update. Early-exit gate chain, then a
// four-state machine on mDisplayState (0 off / 1 fade-in / 2 active / 3 fade-out)
// that arms the clock+minimap animations, followed by the clock layout state
// machine (mClock.mState) that advances the clock hand to the game time.
void CMenuMiniMap2::Move() {
    // Gate chain: game is rendering, no menu overlay, no cutscene - two
    // short-circuit OR guards so MWCC emits the retail branch alternation
    // (first test bne-exit, second test beq-continue / b-exit).
    if (CTaskGame::getInstance()->isFlag01Set() ||
        (gmPauseFlags & 0x200000)) return;
    if (CMenuMapSelect::isCreated() || CMenuMapSelectSC::isCreated()) return;

    switch (mDisplayState) {
    case 0: {
        // Idle -> fade in: no menu overlay, clock and minimap loaded, and the
        // clock-show flag (mField38) plus minimap ready bit both set.
        if (gmGameFlags & 0xBFE40000) break;
        if (mClock.mReady == 0) break;
        if ((mMiniMap.mSub.mReady != 0 ? mMiniMap.mReady : 0) == 0) break;
        // Load the cached resource first (retail hoists lwz r5,0xc4 above the
        // store sequence); the fresh GetResource result merges into it.
        TPLPalette* res = mMiniMap.mSub.mData;
        mDisplayState = 1;
        mClock.mState = 1;
        mClock.mTransDone = 0;
        mMiniMap.mState = CMiniMap::MINIMAP_STATE_FADE_IN;
        mMiniMap.mTransDone = 0;
        if (res == 0) {
            TPLPalette* fetched = static_cast<TPLPalette*>(mMiniMap.mAccessor->GetResource(0x74696D67,
                                                       "mf00_com00_dmy.tpl", 0));
            if (fetched == 0) break;
            res = fetched;
        }
        PaneSetTexPaletteByName(mMiniMap.mLayout0C, "pic_map", res);
        break;
    }
    case 1:
        // Fade-in done once both sub-layouts report finished.
        if (mClock.mTransDone != 0 && mMiniMap.mTransDone != 0) {
            mDisplayState = 2;
        }
        break;
    case 2:
        // Active -> fade out: camera is in the map mode and event flag 0x1000
        // is cleared, so restart both animations.
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x10000000) != 0) {
            mDisplayState = 3;
            mClock.mState = 3;
            mClock.mTransDone = 0;
            if (mClock.mLayout != 0) {
                mClock.mLayout->SetAnimationEnable(mClock.mAnimTrans1, 0);
                mClock.mLayout->SetAnimationEnable(mClock.mAnimTrans0, 1);
                mClock.mLayout->Animate(0);
            }
            mMiniMap.mState = CMiniMap::MINIMAP_STATE_FADE_OUT;
            mMiniMap.mTransDone = 0;
            if (mMiniMap.mLayout0C != 0) {
                mMiniMap.mLayout0C->SetAnimationEnable(mMiniMap.mAnimTrans1, 0);
                mMiniMap.mLayout0C->SetAnimationEnable(mMiniMap.mAnimTrans0, 1);
                mMiniMap.mLayout0C->Animate(0);
            }
        }
        break;
    case 3:
        // Fade-out done -> back to idle.
        if (mClock.mReady != 0) {
            if ((mMiniMap.mSub.mReady != 0 ? mMiniMap.mReady : 0) != 0) {
                mDisplayState = 0;
            }
        }
        break;
    }

    mClock.Move();
    mMiniMap.UpdateSubobject();
    if (gmGameFlags & 0xBFE40000) return;
    if (isVisionAnimating()) return;
    // Active state: Classic/Wiimote A dismisses the minimap.
    if (mDisplayState == 2) {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        int btn;
        // Pre-mangled form with an int arg: retail emits `li r3,-1` before the
        // call, which the cf::CfGameManager s16 inline wrapper would drop.
        if (cf::CfGameManager::isClassicController(-1) != 0) {
            btn = (pad->mPressedButtonFlags >> 10) & 1;
        } else {
            btn = (pad->mPressedButtonFlags >> 6) & 1;
        }
        if (btn) CUICfManager::queueMapSelectSCMenu();
    }
    RevealMinimapArea();
    if (mCloseRequest != 0) mRemoveRequest = 1;
}

// cbRenderBefore: draw the clock layout and the minimap's sub-layout under a
// fresh DrawInfo when the game is in a renderable state.
void CMenuMiniMap2::cbRenderBefore(CScn*) {
    // Single OR so MWCC emits the short-circuit branches: A -> bne exit,
    // B -> beq continue / b exit (same shape as CSystemWindow::Move).
    if (CTaskGame::getInstance()->isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (!isMenuEnabled()) return;
    if (!isMiniMapShown()) return;
    if (getUnk80664658()->mFlags & 0x100000) return;
    if (gmGameFlags & 0xAFA40000) return;
    if (isVisionAnimating()) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    if (mClock.mLayout != 0) {
        drawLayout(mClock.mLayout, &drawInfo, 0, 1);
    }
    if (mMiniMap.mLayout0C != 0 && mMiniMap.mFlag1B != 0) {
        drawLayout(mMiniMap.mLayout0C, &drawInfo, 0, 1);
    }
}

// Real constructor: base-class vptrs and member subobjects are constructed by
// MWCC; only the scene pointer and trailing flag byte are body assignments.
CMenuMiniMap2::CMenuMiniMap2(CScn* scn) : mScn(scn), mDisplayState(0) {}

// Singleton factory for the minimap process.
CMenuMiniMap2* CMenuMiniMap2::create(CProcess* parent, CScn* scene) {
    if (spMiniMap2 != 0) {
        return 0;
    }
    CMenuMiniMap2* obj = new (CWorkThreadSystem::getWorkMem()) CMenuMiniMap2(scene);
    spMiniMap2 = obj;
    obj->Regist(parent, false);
    return spMiniMap2;
}

s32 MiniMapHasGlobalData() {
    return spMiniMap2 != 0;
}

void MiniMapResetLayoutAnims(void) {
    // Fall-through `if (g != 0)` -- an early `return` on this s32 signature
    // keeps r3 live as the pending return and forces `li r4,3`.
    // First virtual call uses a block-local Layout*; later calls reload
    // from g so the pointer is not saved across bctrl (retail: r31 only).
    CMenuMiniMap2* g = spMiniMap2;
    if (g != 0) {
        g->mDisplayState = 3;
        g->mClock.mState = 3;
        g->mClock.mTransDone = 0;
        nw4r::lyt::Layout* lay = g->mClock.mLayout;
        if (lay != 0) {
            lay->SetAnimationEnable(
                g->mClock.mAnimTrans1, false);
            g->mClock.mLayout
                ->SetAnimationEnable(
                    g->mClock.mAnimTrans0, true);
            g->mClock.mLayout->Animate(0);
        }
        g->mMiniMap.mState = CMiniMap::MINIMAP_STATE_FADE_OUT;
        g->mMiniMap.mTransDone = 0;
        nw4r::lyt::Layout* lay2 = g->mMiniMap.mLayout0C;
        if (lay2 != 0) {
            lay2->SetAnimationEnable(
                g->mMiniMap.mAnimTrans1, false);
            g->mMiniMap.mLayout0C
                ->SetAnimationEnable(
                    g->mMiniMap.mAnimTrans0, true);
            g->mMiniMap.mLayout0C->Animate(0);
        }
    }
}

void MiniMapSetActiveFlag()
{
    if (spMiniMap2 != 0)
    {
        spMiniMap2->mRemoveRequest = 1;
    }
}
