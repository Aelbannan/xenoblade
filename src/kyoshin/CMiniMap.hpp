#pragma once
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/work/CProcess.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/IUICf.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

// Minimap process singleton probe (defined in CMiniMap.cpp).
s32 MiniMapHasGlobalData();

// Forward declarations (full definitions live in the monolib/nw4r headers,
// included by the TU that needs them).
namespace nw4r {
namespace lyt {
class ArcResourceAccessor;
class AnimTransform;
class DrawInfo;
class Layout;
class Pane;
}
}

// IScnRender without a virtual destructor (CMiniMap.cpp defines
// ISCN_RENDER_NO_DTOR): retail fills the dtor slot of the +0x5C sub-vtable
// (composite block lbl_eu_8052C858+0xAC) with the manual adjuster
// MiniMap2DtorThunk5C, and a virtual dtor would make MWCC emit an extra @88@
// thunk that retail does not have.
#include "monolib/scn/IScnRender.hpp"

#include "monolib/scn/CScn.hpp"

// Clock frame step/base (defined in CMiniMap.cpp).
extern float sClockFrameStep;
extern float sClockFrameBase;
// Conversion-magic doubles for Move() are DEFINED in CMiniMap.cpp as extern
// const .sdata2 symbols so MWCC's constant pool reuses the retail names for
// the (f32) casts instead of emitting TU-local @N labels.
// Panic file/format strings used by MiniMapUpdateMapView (u8 pools).
extern const char sMiniMapFileName[];
extern const char sMiniMapPanicFuncName[];
extern const char sMiniMapPanicFileB[];
extern const char sCMiniMapAssertField3C28Msg[];
extern const char sMiniMapPanicFileA[];
extern const char sCMiniMapAssertField3C4Msg[];

// Global data imports (MWCC does not mangle global-scope data names).
extern u32 __ptmf_null[3];      // null pointer-to-member-function constant
// Presentation/mode flag words (.sbss) tested by cbRenderBefore.
extern u32 gmPauseFlags;
// Minimap process singleton instance pointer (.sbss).
class CMenuMiniMap2;
extern CMenuMiniMap2* spMiniMap2;
// CMiniMap vtable + the +0x2C subobject vtable (ctor stores).
// Current BDAT table pointer / per-row name-pointer table used by the ctor.
extern const char* sMiniMapLayoutNames[];

#include "kyoshin/CTaskGame.hpp"

#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/CUICfManager.hpp"

// Cross-TU layout/BDAT helpers. Plain C++ declarations so MWCC re-derives the
// retail mangled names (buildLayout__FPP... / drawLayout__FPP... / ...).
#include "kyoshin/code_801862C0.hpp"  // Bdat_GetTable_AA34
// Gimmick-row helpers used by CMiniMapGimmickData::RebuildGimmickPanes (unmangled retail symbols;
// same declaration scheme as CFloorMap.hpp).
unsigned long CtrlObjectParam_GetWorkField50();
int isVisionAnimating();
// Move() gate/state helpers.
u32 isMapSelectActive();
bool MapSelectSCIsCreated();

class CMMClock : public IWorkEvent {
public:
    CMMClock();
    virtual ~CMMClock();
    bool OnFileEvent(CEventFile* pEventFile);

    // +0x00: vtable (virtual dtor)
    CFileHandle* mFileHandle;                   // 0x04 - requested file handle
    nw4r::lyt::ArcResourceAccessor* mAccessor;  // 0x08 - arc resource accessor
    nw4r::lyt::Layout* mLayout;                 // 0x0C - loaded layout
    nw4r::lyt::AnimTransform* mAnimTrans0;      // 0x10 - animation transform 0
    nw4r::lyt::AnimTransform* mAnimTrans1;      // 0x14 - animation transform 1
    u8 mState;                                  // 0x18 - layout animation state
    u8 mTransDone;                              // 0x19 - animation transition finished
    u8 mReady;                                  // 0x1A - load-complete flag
    u8 pad_0x1B;                                // 0x1B
    UnkClass_8045F564 mScratchHeap;   // 0x1C..0x2C - MEM2 scratch heap for the layout load
};

// Minimap map-image loader (CMiniMap+0x2C). The inline ctor also resolves the
// current map's "minimaplist%04d" BDAT table into spMiniMapBdat (retail runs
// it between this member's field stores and the marker-table ctor).
// RequestMapImage requests the current map's image arc into MEM2 and records
// the selected BDAT row / resource variant.
class CMMTex : public IWorkEvent {
public:
    CMMTex();
    virtual ~CMMTex();
    bool OnFileEvent(CEventFile* pEventFile);
    void RequestMapImage();

    CFileHandle* mFileHandle; // 0x4 - requested file handle
    TPLPalette* mData;        // 0x8 - loaded map-image TPL file
    u8 mReady;                // 0xC - load-complete flag
    u8 mRow;                  // 0xD - selected BDAT row (forced min 1)
    u8 mMode;                 // 0xE - selected unlock-gated resource variant
};

// Gimmick/marker view tables used by FillMarkerEntry / UpdateGimmickRows (subobject of the minimap object at +0x17C).

// name-guess: embedded gimmick table at CMiniMap+0x17C; retail name not recovered.
struct CMiniMapGimmickData {
    CMiniMapGimmickData();
    const char* mBdatTable;            // 0x00 - gimmick BDAT table pointer
    nw4r::lyt::Layout* mLayout;     // 0x04 - minimap layout
    f32 mScale;                    // 0x08 - marker grid scale
    s32 mRowCount;                    // 0x0C - BDAT row count (signed)
    s32 mFillCursor;                    // 0x10 - FillMarkerEntry cursor (signed)
    nw4r::lyt::Pane* mMarkerParentPane;       // 0x14 - 'txt_qst3' marker parent pane
    u8 mRowTypes[0xE0 - 0x18];        // 0x18..0xE0 - per-row BDAT "type" values
    s16 mMarkerIds[25];                 // 0xE0..0x112 - per-row BDAT "marker" display ids
    u8 field_0x112[0x270 - 0x112];      // 0x112..0x270
    u8 mQuestValidFlags[25];                 // 0x270..0x289 - per-row quest-valid flags
    u8 field_0x289[0x338 - 0x289];      // 0x289..0x338
    u8 mEnableTableA[25 * 8];             // 0x338..0x400 - per-row enable table A
    u8 mEnableTableB[25 * 8];             // 0x400..0x4C8 - per-row enable table B
    u8 field_0x4C8[0x590 - 0x4C8];     // 0x4C8..0x590
    u32 mEnableTableIndex;                   // 0x590 - selects the active enable table
    // Per-row working set (0x594..0x6A4). Three interleaved views over the
    // same storage: pane-entry pointers stride 4 from 0x594, marker world
    // positions stride 0xC from 0x5D4, and per-row flags stride 1 from 0x694.
    union {
        u8 field_0x594[0x110];                 // 0x594..0x6A4 raw view
        struct {
            u8 pad_0x594[0x40];
            ml::CVec3 mRowPositions[17];         // 0x5D4.. per-row world positions
        };
        struct {
            nw4r::lyt::Pane* field_0x594_entries[64]; // 0x594.. per-row pane records
            u8 mUpdateFlags[16];                // 0x694.. per-live-row update flags
        };
    };
    u32 mLiveRowCount;                   // 0x6A4 - live row count
    u32 FillMarkerEntry();
    void InitGimmickTables(const char* table, nw4r::lyt::Layout* layout, f32 scale);
    void UpdateGimmickRows();
    void RebuildGimmickPanes();
};


// Marker table (out-of-line ctor): BDAT table pointer plus 3x5
// element columns (row strides 0xA/0x5/0x5/0x14).
struct MiniMapTable {
    MiniMapTable();
    u32 field_00;                 // 0x00
    void* mBdatTable;             // 0x04 - name-guess: getFP() BDAT table pointer ("landmarklist"; BuildMarkerPanes table arg)
    nw4r::lyt::Layout* mLayout;   // 0x08 - name-guess: minimap layout (nonzero = live; BuildMarkerPanes layout arg)
    f32 mScale;                   // 0x0C - name-guess: grid scale divisor (BuildMarkerPanes scale arg)
    u16 mMarkerIds[3][5];         // 0x10..0x2E - name-guess: per-marker BDAT row ids (0 = end)
    u8 field_2E[15];              // 0x2E..0x3D
    u8 mPaneAttached[15];         // 0x3D..0x4C - name-guess: per-marker pane-attached flag
    ml::CVec3 mMarkerPositions[3][5]; // 0x4C..0x100 - name-guess: per-marker world position
    nw4r::lyt::Pane* mMarkerPanes[3][5]; // 0x100..0x13C - name-guess: per-marker pane
    nw4r::lyt::Pane* mMarkerParentPane; // 0x13C - name-guess: marker parent pane ("txt_land" via layout root)
    void BuildMarkerPanes(void* table, nw4r::lyt::Layout* layout, f32 scale);
    void PlaceMarkers(u32 row);
};

class CMiniMap : public IWorkEvent {
public:
    CMiniMap();
    virtual ~CMiniMap();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    void UpdateSubobject();
    void TeardownMarkerPanes();
    void UpdateMapIcons();
    void UpdateMapView();

    CFileHandle* mFileHandle;              // 0x04 - requested file handle
    nw4r::lyt::ArcResourceAccessor* mAccessor; // 0x08 - arc resource accessor
    nw4r::lyt::Layout* mLayout0C;          // 0x0C..0x10 (drawn by cbRenderBefore)
    nw4r::lyt::AnimTransform* mAnimTrans0; // 0x10 - animation transform 0
    nw4r::lyt::AnimTransform* mAnimTrans1; // 0x14 - animation transform 1
    u8 mState;                         // 0x18 - layout animation state
    u8 mTransDone;                         // 0x19 - animation transition finished
    u8 mReady;                             // 0x1A - load-complete flag
    u8 mFlag1B;                            // 0x1B
    s16 mMinimapX;                        // 0x1C - BDAT "minimap_x" value
    s16 mMinimapY;                        // 0x1E - BDAT "minimap_y" value
    f32 mMarkerScale;                          // 0x20 - marker grid scale ("minimap_rate" * 0.1)
    char* mMarkerListTable;                        // 0x24 - getFP("scmarkerlist") BDAT table
    const char* mGimmickTable;                  // 0x28 - getFP-resolved gimmick BDAT table
    CMMTex mSub;                           // 0x2C..0x3C (real loader subobject)
    MiniMapTable mMarkerTable;             // 0x3C..0x17C (marker table)
    CMiniMapGimmickData mGimmickData;      // 0x17C..0x824 (gimmick view)
    // Raw UnkClass_8045F564 storage: retail constructs these mid-ctor body
    // (after the table init calls), so they are placement-new'd there instead
    // of being auto-constructed at ctor entry.
    UnkClass_8045F564 m824;                // 0x824..0x834 (destroyed last)
    UnkClass_8045F564 m834;                // 0x834..0x844 (destroyed first)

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
    virtual void cbRenderBefore(CScn* scene);  // IScnRender override (+0x5C subobject)

    // name-guess: create (singleton factory; JP names sibling CMenu* factories
    // CMenuSymbolMark::create / CMenuKeyAssign::create(CProcess*, CScn*)).
    static CMenuMiniMap2* create(CProcess* parent, CScn* scene);

    CScn* mScn;                   // 0x60 - owning scene (removeRenderCB receiver)
    CMMClock mClock;              // 0x64..0x90 (declared first -> destroyed last)
    CMiniMap mMiniMap;            // 0x90..0x8D4 (declared second -> destroyed first)
    u8 mDisplayState;             // 0x8D4 - name-guess: display state machine (0 off / 1 fade-in / 2 active / 3 fade-out)
};


