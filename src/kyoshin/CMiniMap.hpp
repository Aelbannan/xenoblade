#pragma once
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/work/CProcess.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/IUICf.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

namespace nw4r {
namespace lyt {
class ArcResourceAccessor;
class AnimTransform;
class DrawInfo;
class Layout;
class Pane;
}
}

#include "monolib/scn/IScnRender.hpp"

#include "monolib/scn/CScn.hpp"

// Clock frame step/base (defined in CMiniMap.cpp).
extern float sClockFrameStep;
extern float sClockFrameBase;

class CMenuMiniMap2;
extern CMenuMiniMap2* spMiniMap2;
struct BdatHeader;
extern BdatHeader* spMiniMapBdat;   // current map's floor table ("minimaplist%04d")
// Per-map marker list names.
extern const char* sMiniMapLayoutNames[];

#include "kyoshin/CTaskGame.hpp"

#include "kyoshin/CGimmickGlobal.hpp"
#include "kyoshin/CUICfManager.hpp"

#include "kyoshin/CArtsSelectContainer.hpp"

namespace cf {
class CfObjectColl;
}

class CMMClock : public IWorkEvent {
public:
    CMMClock();
    virtual ~CMMClock();
    bool OnFileEvent(CEventFile* pEventFile);
    void Load();
    void SyncHand();
    void FadeOut();
    void Move();

    // 0x00 vtable
    CFileHandle* mFileHandle;                   // 0x04 - requested file handle
    nw4r::lyt::ArcResourceAccessor* mAccessor;  // 0x08 - arc resource accessor
    nw4r::lyt::Layout* mLayout;                 // 0x0C - loaded layout
    nw4r::lyt::AnimTransform* mAnimTrans0;      // 0x10 - animation transform 0
    nw4r::lyt::AnimTransform* mAnimTrans1;      // 0x14 - animation transform 1
    // name-guess
    enum ClockState {
        CLOCK_STATE_HIDDEN = 0,
        CLOCK_STATE_FADE_IN = 1,
        CLOCK_STATE_VISIBLE = 2,
        CLOCK_STATE_FADE_OUT = 3
    };

    u8 mState;                                  // 0x18 - a ClockState
    u8 mTransDone;                              // 0x19 - animation transition finished
    u8 mReady;                                  // 0x1A - load-complete flag
    CLayoutRegion mScratchHeap;   // 0x1C
};

// The picture of the map. The constructor also looks up the table "minimaplist%04d" of the current map.
class CMMTex : public IWorkEvent {
public:
    CMMTex();
    virtual ~CMMTex();
    bool OnFileEvent(CEventFile* pEventFile);
    void RequestMapImage();

    // Drop the pending request and the loaded image.
    void Release() {
        closeFileHandle(&mFileHandle);
        if (mData != nullptr) {
            mtl::MemManager::deallocate(mData);
            mData = nullptr;
        }
    }

    bool IsOutdated() const;

    CFileHandle* mFileHandle; // 0x4 - requested file handle
    TPLPalette* mData;        // 0x8 - loaded map-image TPL file
    u8 mReady;                // 0xC - load-complete flag
    u8 mRow;                  // 0xD - selected BDAT row (forced min 1)
    u8 mMode;                 // 0xE - selected unlock-gated resource variant
};

// name-guess: the marks of the gimmicks, at +0x17C.
struct CMiniMapGimmickData {
    CMiniMapGimmickData();
    BdatHeader* mBdatTable;                  // 0x00 - gimmick BDAT table pointer
    nw4r::lyt::Layout* mLayout;     // 0x04 - minimap layout
    f32 mScale;                    // 0x08 - marker grid scale
    s32 mRowCount;                    // 0x0C - BDAT row count (signed)
    s32 mFillCursor;                    // 0x10 - FillMarkerEntry cursor (signed)
    nw4r::lyt::Pane* mMarkerParentPane;       // 0x14 - 'txt_qst3' marker parent pane
    u8 mRowTypes[0xE0 - 0x18];        // 0x18..0xE0 - per-row BDAT "type" values
    u16 mMarkerIds[25];                 // 0xE0..0x112 - per-row BDAT "marker" display ids
    u8 pad_112[0x270 - 0x112];          // 0x112..0x270
    bool mQuestValidFlags[25];               // 0x270..0x289 - per-row quest-valid flags
    u8 pad_289[0x338 - 0x289];          // 0x289..0x338
    u8 mEnableTableA[25 * 8];             // 0x338..0x400 - per-row enable table A
    u8 mEnableTableB[25 * 8];             // 0x400..0x4C8 - per-row enable table B
    u8 mIsActiveQuest[0x590 - 0x4C8];  // 0x4C8 per live row: 1 = the active quest
    u32 mEnableTableIndex;                   // 0x590 - selects the active enable table
    nw4r::lyt::Pane* mMarkerPanes[16];   // 0x594 - marker pane per live row
    ml::CVec3 mRowPositions[16];         // 0x5D4 - world position per live row
    u8 mUpdateFlags[16];                 // 0x694 - per-live-row quest flag
    s32 mLiveRowCount;                   // 0x6A4 - live row count
    void Clear() {
        mBdatTable = nullptr;
        mLayout = nullptr;
        mScale = 0.0f;
        mMarkerParentPane = nullptr;
        mRowCount = 0;
        mFillCursor = 0;
        mEnableTableIndex = 0;
        mLiveRowCount = 0;
    }
    u32 FillMarkerEntry();
    void InitGimmickTables(BdatHeader* table, nw4r::lyt::Layout* layout, f32 scale);
    void UpdateGimmickRows();
    void ClampToRadius(ml::CVec3& v, f32 radius);
    void RebuildGimmickPanes();

    // Quest table holding a quest id.
    static BdatHeader* GetQuestTable(u16 id) {
        return gQuestBdatTables[(u8)getQuestMapId(id)];
    }
};

// The landmarks.
struct MiniMapTable {
    MiniMapTable();
    BdatHeader* mTable;                    // 0x00 - BuildMarkerPanes table arg (the floor table)
    BdatHeader* mLandmarkTable;         // 0x04 - "landmarklist" BDAT table
    nw4r::lyt::Layout* mLayout;   // 0x08 - name-guess: minimap layout (nonzero = live; BuildMarkerPanes layout arg)
    f32 mScale;                   // 0x0C - name-guess: grid scale divisor (BuildMarkerPanes scale arg)
    u16 mMarkerIds[3][5];         // 0x10..0x2E - name-guess: per-marker BDAT row ids (0 = end)
    u8 field_2E[15];              // 0x2E..0x3D
    u8 mPaneAttached[15];         // 0x3D..0x4C - name-guess: per-marker pane-attached flag
    ml::CVec3 mMarkerPositions[3][5]; // 0x4C..0x100 - name-guess: per-marker world position
    nw4r::lyt::Pane* mMarkerPanes[3][5]; // 0x100..0x13C - name-guess: per-marker pane
    nw4r::lyt::Pane* mMarkerParentPane; // 0x13C - name-guess: marker parent pane ("txt_land" via layout root)
    void Clear() {
        mTable = nullptr;
        mMarkerParentPane = nullptr;
        mLayout = nullptr;
        mScale = 0.0f;
    }
    void BuildMarkerPanes(BdatHeader* table, nw4r::lyt::Layout* layout, f32 scale);
    void PlaceMarkers(u32 row);
};

class CMiniMap : public IWorkEvent {
public:
    CMiniMap();
    virtual ~CMiniMap();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    void Load();
    void UpdateSubobject();
    void DeleteChildren(nw4r::lyt::Pane* parent);
    void TeardownMarkerPanes();
    void UpdateMapIcons();
    void createClockPanes();
    void UpdateMapView();

    CFileHandle* mFileHandle;              // 0x04 - requested file handle
    nw4r::lyt::ArcResourceAccessor* mAccessor; // 0x08 - arc resource accessor
    nw4r::lyt::Layout* mLayout;            // 0x0C..0x10 (drawn by cbRenderBefore)
    nw4r::lyt::AnimTransform* mAnimTrans0; // 0x10 - animation transform 0
    nw4r::lyt::AnimTransform* mAnimTrans1; // 0x14 - animation transform 1
    u8 mState;                         // 0x18 - layout animation state
    u8 mTransDone;                         // 0x19 - animation transition finished
    u8 mReady;                             // 0x1A - load-complete flag
    u8 mIsMapVisible;                      // 0x1B mSub is ready to be drawn
    s16 mMinimapX;                        // 0x1C - BDAT "minimap_x" value
    s16 mMinimapY;                        // 0x1E - BDAT "minimap_y" value
    f32 mMarkerScale;                          // 0x20 - marker grid scale ("minimap_rate" * 0.1)
    BdatHeader* mMarkerListTable;                        // 0x24 - CBdat::getFP("scmarkerlist") BDAT table
    BdatHeader* mGimmickTable;                        // 0x28 - getFP-resolved gimmick BDAT table
    CMMTex mSub;                           // 0x2C
    MiniMapTable mMarkerTable;             // 0x3C..0x17C (marker table)
    CMiniMapGimmickData mGimmickData;      // 0x17C..0x824 (gimmick view)
    CLayoutRegion mMemRegion;          // name-guess, 0x824..0x834 (destroyed last)
    CLayoutRegion mObjMemRegion;       // name-guess, 0x834..0x844 (destroyed first)

    enum MiniMapState {
        MINIMAP_STATE_IDLE = 0,
        MINIMAP_STATE_FADE_IN = 1,
        MINIMAP_STATE_VISIBLE = 2,
        MINIMAP_STATE_FADE_OUT = 3,
        MINIMAP_STATE_REFRESH_IN = 4,
        MINIMAP_STATE_REFRESH_OUT = 5,
        MINIMAP_STATE_LOAD_IMAGE = 6,
        MINIMAP_STATE_WAIT_IMAGE = 7
    };
};

class CMenuMiniMap2 : public IUICf, public IWorkEvent, public IScnRender {
public:
    CMenuMiniMap2(CScn* scn);
    virtual ~CMenuMiniMap2();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);  // +0x5C

    // name-guess
    static CMenuMiniMap2* create(CProcess* parent, CScn* scene);

    static bool isCreated();
    static void resetLayoutAnims();
    static void requestClose();

    CScn* mScn;                   // 0x60 - owning scene (removeRenderCB receiver)
    CMMClock mClock;              // 0x64
    CMiniMap mMiniMap;            // 0x90
    // name-guess
    enum DisplayState {
        DISPLAY_STATE_HIDDEN = 0,
        DISPLAY_STATE_FADE_IN = 1,
        DISPLAY_STATE_VISIBLE = 2,
        DISPLAY_STATE_FADE_OUT = 3
    };

    u8 mDisplayState;             // 0x8D4 - name-guess: a DisplayState
};

