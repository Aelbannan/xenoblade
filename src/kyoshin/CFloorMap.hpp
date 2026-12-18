#pragma once

#include <types.h>
#include <nw4r/lyt.h>

#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/CSysWin.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"

// Forward declarations for types used in CFloorMap
class CScrollBar;
class CSysWin;
class CFileHandle;
class CEventFile;
class UnkClass_8045F564;


// 0x18-byte map-marker record shared by the local entry table (built by
// CFloorMapCursor::RebuildMarkers) and the per-floor marker lists the entries are merged into.
struct CFloorMapMarkerEntry {
    CFloorMapMarkerEntry() {}
    u16 id;      // +0x00 row/map id
    u8 type;     // +0x02 marker type
    u8 _03;      // +0x03
    nw4r::math::VEC3 pos;  // +0x04 world position (Bdat posX/posY/posZ)
    char* name;  // +0x10 row label (Bdat "name" cell)
    u8 flag;     // +0x14
    u8 _15[0x18 - 0x15];
};

// 0x30C-byte floor entry of the floor-map cursor (16 of them at cursor
// +0x10): floor id, floor-name id/height, floor-name string, up to 32 row
// markers and the row count. The row records' empty ctor is what leaves
// retail's collapsed array-ctor range test in the cursor ctor.
// name-guess: CFloorMapFloorEntry (no retail name for this record)
struct CFloorMapFloorEntry {
    u8 mFloorId;                       // +0x000
    s16 mHeight;                       // +0x002 - floor height (Bdat "height")
    char* mName;                       // +0x004
    CFloorMapMarkerEntry mRows[32];    // +0x008
    u8 mRowCount;                      // +0x308
};

// Floor-map row cursors. Class names, vtables (__vt__9CFloorCur,
// __vt__12CFloorMarker, __vt__8CLandCur, __vt__10CTargetCur) and RTTI are
// retail (JP symbols); the single virtual slot is the layout loader.
// name-guess: initLayout and the member names (retail only names the classes).
class CFloorCur {
public:
    enum ActiveState {
        FLOOR_CUR_ANIM_PRIMARY = 0,
        FLOOR_CUR_ANIM_TRANSITION = 1
    };

    CFloorCur(nw4r::lyt::ArcResourceAccessor* acc = NULL)
        : mpLayout(NULL), mArcResAcc(acc), mpAnimTrans0(NULL), mpAnimTrans1(NULL),
          mActive(FLOOR_CUR_ANIM_PRIMARY), mVisible(1) {}
    virtual void initLayout();
    // Empty dtor: it is what keeps retail's dead stack temporaries in
    // CFloorMapCursor::Init's derived-cursor assignments.
    ~CFloorCur() {}
    void setFloorName(const char* name);

    nw4r::lyt::Layout* mpLayout;                 // +0x04
    nw4r::lyt::ArcResourceAccessor* mArcResAcc;  // +0x08
    nw4r::lyt::AnimTransform* mpAnimTrans0;      // +0x0C
    nw4r::lyt::AnimTransform* mpAnimTrans1;      // +0x10
    u8 mActive;                                  // +0x14
    u8 mVisible;                                 // +0x15
};

class CFloorMarker : public CFloorCur {
public:
    CFloorMarker(nw4r::lyt::ArcResourceAccessor* acc = NULL) : CFloorCur(acc) {}
    virtual void initLayout();
};

class CLandCur : public CFloorCur {
public:
    CLandCur(nw4r::lyt::ArcResourceAccessor* acc = NULL) : CFloorCur(acc) {}
    virtual void initLayout();
};

class CTargetCur : public CFloorCur {
public:
    CTargetCur(nw4r::lyt::ArcResourceAccessor* acc = NULL) : CFloorCur(acc) {}
    virtual void initLayout();
};

// Floor-map cursor (CFloorMap+0x1FC, 0x3138 bytes): floor list layout,
// current floor/page/row, 16 floor entries and the four row cursors.
// name-guess: CFloorMapCursor / Init (retail keeps no name for the class;
// its ctor is the unnamed __ct__80244F50).
class CScrollBar;
class CFloorMapCursor {
public:
    CFloorMapCursor(CScrollBar* scrollBar, nw4r::lyt::ArcResourceAccessor* acc, u8 floor);
    ~CFloorMapCursor();
    void Init();
    void UpdateFloorCur();
    void SetCurToFloorPane(CFloorCur& cur);
    // name-guess: GetCurFloorId (current floor entry's 1-based floor id)
    u8 GetCurFloorId() { return mEntries[field_09].mFloorId; }
    // name-guess: GetCurRowId. Row id under the cursor (0 when no page).
    u16 GetCurRowId() {
        if (field_0A < 0) return 0;
        return mEntries[field_09].mRows[field_0B + field_0A].id;
    }
    // name-guess: GetRowId. Row id of row `idx` on the current floor; 0xFF
    // means the row under the cursor.
    u16 GetRowId(u8 idx) {
        if (idx == 0xFF && field_0A < 0) return 0;
        if (idx != 0xFF) return mEntries[field_09].mRows[idx].id;
        return mEntries[field_09].mRows[field_0B + field_0A].id;
    }
    // name-guess: GetCurRowFlag. Scenario-range flag of the row under the cursor.
    u8 GetCurRowFlag() {
        if (field_0A < 0) return 0;
        return mEntries[field_09].mRows[field_0B + field_0A].flag;
    }
    // name-guess: GetCurFloorRowCount. Row count of the current floor.
    u8 GetCurFloorRowCount() { return mEntries[field_09].mRowCount; }
    void CursorUp();
    void CursorDown();
    void CursorPageDown();
    void CursorPageUp();
    void UpdateLandCur();
    void SetCursorState(u16 val);
    void RefreshFloorRows();
    void RebuildMarkers();
    void RefreshCursorRows();

    nw4r::lyt::Layout* mData;                    // +0x0000
    nw4r::lyt::ArcResourceAccessor* mArcResAcc;  // +0x0004
    u8 field_08;                                 // +0x0008 - current-floor flag
    s8 field_09;                                 // +0x0009 - floor index
    s8 field_0A;                                 // +0x000A - page index
    s8 field_0B;                                 // +0x000B - row index
    bool field_0C;                               // +0x000C
    CFloorMapFloorEntry mEntries[16];            // +0x0010
    u8 field_30D0;                               // +0x30D0 - floor count
    CFloorCur mFloorCur;                         // +0x30D4
    CFloorMarker mFloorMarker;                   // +0x30EC
    CLandCur mLandCur;                           // +0x3104
    CTargetCur mTargetCur;                       // +0x311C
    CScrollBar* field_3134;                      // +0x3134 - scrollbar widget
};

// Layout wrappers embedded in CFloorMap: each pairs a built layout with the
// arc resource accessor it is built from. They are four distinct classes,
// each with its own empty out-of-line destructor (retail's four unnamed
// 0x40 deleting dtors in this TU, each emitted right before the class's
// first method): retail's CFloorMap::operator= copies every one of them
// member by member (a trivially-copyable pair would be block-copied), and
// the -O4,s CMenuMapSelectSC TU still inlines each copy, which it only
// does for an operator= used exactly once.
// SetTranslate takes the position by value: every call site copies the
// shared VEC3 into a per-call stack temp (lwz/stw) before the null test.
// name-guess: class and method names (retail keeps none of them)

// CFloorMap+0x130: background map layout ("mf03_map01_bg.brlyt").
class CFloorMapBgLayout {
public:
    CFloorMapBgLayout() : mpLayout(NULL), mpArcResAcc(NULL) {}
    ~CFloorMapBgLayout();
    void BuildBgLayout();
    nw4r::lyt::Layout* GetLayout() {
        if (mpLayout) {
            return mpLayout;
        }
        return NULL;
    }
    void SetTranslate(nw4r::math::VEC3 trans) {
        if (mpLayout) {
            mpLayout->GetRootPane()->SetTranslate(trans);
        }
    }

    nw4r::lyt::Layout* mpLayout;                 // +0x00
    nw4r::lyt::ArcResourceAccessor* mpArcResAcc; // +0x04
};

// CFloorMap+0x138: per-floor row layout (CFloorMapRowLayout::SetRowTexPalette).
class CFloorMapRowLayout {
public:
    CFloorMapRowLayout() : mpLayout(NULL), mpArcResAcc(NULL) {}
    ~CFloorMapRowLayout();
    void SetRowTexPalette(void* texPalette, u32 arg3, u32 arg4, u32 arg5);
    void SetTranslate(nw4r::math::VEC3 trans) {
        if (mpLayout) {
            mpLayout->GetRootPane()->SetTranslate(trans);
        }
    }

    nw4r::lyt::Layout* mpLayout;                 // +0x00
    nw4r::lyt::ArcResourceAccessor* mpArcResAcc; // +0x04
};

// CFloorMap+0x140: marker layout ("mf03_map01_mask.brlyt"), the object
// CFloorMapMarkerLayout::PickMarkerRow and the marker placement work on: +0x08 is the
// pane whose FindPaneByName resolves the row-marker pane names, +0x0C the
// current map-row id.
class CFloorMapMarkerLayout {
public:
    CFloorMapMarkerLayout() : mpLayout(NULL), mpArcResAcc(NULL), pane(NULL), field_0C(0) {}
    ~CFloorMapMarkerLayout();
    nw4r::math::VEC3 ResolveMapPos();
    // name-guess: GetPaneTranslate. Sum of the translates of `pane` and its
    // parents up to (not including) the layout root. Recursive; MWCC unrolls
    // it a few levels into every caller.
    nw4r::math::VEC3 GetPaneTranslate(nw4r::lyt::Pane* pane);
    // name-guess: GetLandPos. Map position of the "pic_land%d" pane of a row id.
    nw4r::math::VEC3 GetLandPos(u16 id);
    void BuildMarkerLayout();
    void ReleaseGroup(const char* name);
    void PlaceFloorMarker(u32 idx, u8 type, const nw4r::math::VEC3& pos);
    void PlaceMarkersB();
    void PlaceMarkersC();
    void PlaceMarkersD();
    void PlaceNpcMarkers();
    void PlaceTypedMarkers();
    void ReleaseMarkers();
    void ReloadMarkerPanes(u8 arg2, u32 arg3, f32 arg4);
    u32 PickMarkerRow();
    void PlaceMarkers();
    void PlaceLandmarks();
    void PlaceWorldMarker();
    void PlacePlayerMarker();
    void PlacePlayerMarkerScaled();
    // SYS_iconlist icon picture named paneName, placed at (x, y), shown at
    // 0.8 scale. Retail passes this even though the body never reads it.
    nw4r::lyt::Pane* CreateMarkerPicture(u32 iconId, f32 x, f32 y, u32 color, const char* paneName);
    void SetTranslate(nw4r::math::VEC3 trans) {
        if (mpLayout) {
            mpLayout->GetRootPane()->SetTranslate(trans);
        }
    }

    nw4r::lyt::Layout* mpLayout;                 // +0x00
    nw4r::lyt::ArcResourceAccessor* mpArcResAcc; // +0x04
    nw4r::lyt::Pane* pane;                       // +0x08
    u8 field_0C;                                 // +0x0C - current map-row id
};

// CFloorMap+0x3334: base window layout ("mf03_map01_win01.brlyt",
// CFloorMapWinLayout::BuildLayoutBaseArc).
class CFloorMapWinLayout {
public:
    CFloorMapWinLayout() : mpLayout(NULL), mpArcResAcc(NULL) {}
    ~CFloorMapWinLayout();
    void BuildLayoutBaseArc();
    void SetAccessor(nw4r::lyt::ArcResourceAccessor* acc) {
        mpLayout = NULL;
        mpArcResAcc = acc;
    }

    nw4r::lyt::Layout* mpLayout;                 // +0x00
    nw4r::lyt::ArcResourceAccessor* mpArcResAcc; // +0x04
};

// One 8-byte slot of the 20-entry layout array at CFloorMap+0x150: the
// loaded layout plus the truncated world-y of the row marker written by
// CFloorMapLayoutBlock::RefreshLayoutBlock.
// name-guess: CFloorMapLayoutSlot / CFloorMapLayoutBlock
struct CFloorMapLayoutSlot {
    CFloorMapLayoutSlot() : layout(NULL), posY(0) {}
    nw4r::lyt::Layout* layout; // +0x00
    s32 posY;                  // +0x04
};

// Layout block at CFloorMap+0x150 (the object CFloorMapLayoutBlock::RefreshLayoutBlock
// works on): 20 layout slots, the populated-slot count, the shared arc
// resource accessor and the current-floor id.
class CFloorMapLayoutBlock {
public:
    CFloorMapLayoutBlock(nw4r::lyt::ArcResourceAccessor* acc = NULL)
        : count(0), accessor(acc), curFloor(0) {
        for (int i = 0; i < 0x14; i++) {
            slots[i].layout = NULL;
            slots[i].posY = 0;
        }
    }
    ~CFloorMapLayoutBlock();
    void RefreshLayoutBlock();
    void Release() {
        for (u8 i = 0; i < 0x14; i++) {
            if (slots[i].layout != 0) {
                delete slots[i].layout;
                slots[i].layout = 0;
            }
        }
    }
    void SetTranslate(nw4r::math::VEC3 trans) {
        if (slots[0].layout) {
            for (u8 i = 0; i < count; i++) {
                slots[i].layout->GetRootPane()->SetTranslate(trans);
            }
        }
    }
    CFloorMapLayoutSlot slots[20];            // +0x00..0x9F
    u8 count;                                 // +0xA0
    nw4r::lyt::ArcResourceAccessor* accessor; // +0xA4
    u8 curFloor;                              // +0xA8 - current-floor id
};

// Loaded map-image buffer plus its free countdown (CFloorMap+0x3340); the
// pair is assigned and copied as one 8-byte object.
// name-guess: CFloorMapBufTimer
struct CFloorMapBufTimer {
    CFloorMapBufTimer() {}
    CFloorMapBufTimer(u8* buf, f32 timer) : mpBuf(buf), mTimer(timer) {}
    u8* mpBuf;   // +0x00
    f32 mTimer;  // +0x04
};

// Full CFloorMap layout based on retail analysis.
// Total size: 0x3348 bytes. IWorkEvent-derived: the compiler-emitted
// __vt__9CFloorMap (.data 0x88: RTTI + 32 IWorkEvent slots) and the weak
// __RTTI__9CFloorMap (.sdata) come from this declaration.
class CFloorMap : public IWorkEvent {
public:
    CFloorMap();
    virtual ~CFloorMap();
    virtual bool OnFileEvent(CEventFile* event);
    int GetActiveFlag58();

    UnkClass_8045F564 mMemRegion04;          // 0x04-0x13
    UnkClass_8045F564 mMemRegion14;          // 0x14-0x23
    CFileHandle* field_24;                   // 0x24 floor-list layout archive file
    CFileHandle* field_28;                   // 0x28 current-map layout archive file
    CFileHandle* field_2C;                   // 0x2C per-floor map image file
    CFileHandle* field_30;                   // 0x30 auxiliary map BDAT file
    u32 field_34;                            // 0x34
    u32 field_38;                            // 0x38
    u32 allocated_buf_3C;                    // 0x3C
    u8 field_40;                             // 0x40
    u8 field_41;                             // 0x41
    u8 field_42;                             // 0x42
    u8 field_43;                             // 0x43 - ctor sets 1
    f32 pos_x_44;                            // 0x44
    f32 pos_y_48;                            // 0x48
    f32 field_4C;                            // 0x4C
    f32 field_50;                            // 0x50
    f32 field_54;                            // 0x54
    u8 cursor_active_58;                     // 0x58
    u16 field_5A;                            // 0x5A-0x5B
    s8 cursor_idx_5C;                        // 0x5C
    u8 field_5D;                             // 0x5D
    CScrollBar mScrollBar;                   // 0x60-0x9F
    CCur18 mCursorA0;                        // 0xA0-0xB7
    CSysWin mSysWinB8;                       // 0xB8-0xF3
    CSysWin mSysWinF4;                       // 0xF4-0x12F
    CFloorMapBgLayout mBgLayout;             // 0x130
    CFloorMapRowLayout mRowLayout;           // 0x138
    CFloorMapMarkerLayout mMarkerLayout;      // 0x140-0x14F
    CFloorMapLayoutBlock mLayoutBlock;       // 0x150-0x1FB
    CFloorMapCursor mCursor;                 // 0x1FC-0x3333
    CFloorMapWinLayout mBaseLayout;          // 0x3334
    bool field_333C;                         // 0x333C
    CFloorMapBufTimer mBufTimer;             // 0x3340
    void SetMapTable(u8 id);
    void UpdateMapView();

    // Push the current map position into every map layout's root pane.
    // name-guess: CFloorMap::SetLayoutTranslate
    void SetLayoutTranslate() {
        nw4r::math::VEC3 trans(pos_x_44, pos_y_48, 0.0f);
        mBgLayout.SetTranslate(trans);
        mRowLayout.SetTranslate(trans);
        mMarkerLayout.SetTranslate(trans);
        mLayoutBlock.SetTranslate(trans);
    }

    // name-guess: retail EU/US carry no names for these CFloorMap methods
    // (JP names only the ctor/dtor/OnFileEvent); called on the embedded
    // mFloorMap member by CMenuMapSelect / CMenuMapSelectSC.
    void LoadStageLayout();
    void LoadMapFiles();
    void UpdateFrame();
    void Draw(nw4r::lyt::DrawInfo* drawInfo);
    void Teardown();
    int GetField42Gated();
    int GetField40Flag();
    void UpdateRowPanePos();
    void CursorNextFloor();
    void UpdateCursorMove();
    // name-guess: SetCursorToSysWin. Map cursor onto the syswin row cursor_idx_5C.
    void SetCursorToSysWin();
    // name-guess: StartScroll. Scroll the map by `delta` over `frames` frames
    // (field_41 == 2 is the scrolling state; the per-frame step is 4C/50).
    void StartScroll(const nw4r::math::VEC3& delta, f32 frames) {
        field_54 = frames;
        field_41 = 2;
        field_4C = delta.x / field_54;
        field_50 = delta.y / field_54;
    }
    void UpdateWorldMap();
    void HandleMapDown();
    void NormalizeMapPos();
    void ScrollDown();
    void ScrollUp();
    void ScrollRight();
    void ScrollLeft();
    void OpenRowWindow();
    u32 ClassifyByte41();
    u16 GetU16Field5A();
    void ConfirmSelect();
    void SetPaneFlag(u32 arg2);
    u8 GetBdatMaxRow();
    void Log2Field208();
    int GetField208Gated();
    int GetField208Plain();
    u32 CheckRowVisited();
    void Log2Field333C();
    u32 IsSysWinBusy();
    void MoveToCursorRow();
    u8 FindFloorRow();
};

// ---- imports folded from the former CFloorMapImports.hpp ----
// Unit-private import declarations split out of CFloorMap.hpp so the class header
// stays includable next to other headers.
#include "kyoshin/CFloorMap.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"




// (Embedded sys-win sub-objects dispatch through CSysWin::loadSystemArc
// at +0x88; see kyoshin/CSysWin.hpp.)


// ============================================================================
// Sub-object layouts (from retail field analysis)
// ============================================================================


// Global gimmick settings container returned by getUnk80664658 (flag word at
// +0x214); used by the marker flag check in CFloorMapCursor::RebuildMarkers.
struct CFloorMapGimmickGlobal {
    u8 _00[0x214];
    u32 field_214;   // +0x214
};



// 0x18-byte map row inside a floor block: the row-id u16 sits at +0x00 of
// each row; the row array starts at floorBlock+0x214. The byte at +0x02 and
// the pointer at +0x04 are handed to CFloorMapMarkerLayout::PlaceFloorMarker by OnFileEvent.
struct CFloorMapRow {
    u16 field_00;             // +0x00 row id
    u8 field_02;              // +0x02
    u8 _03;                   // +0x03
    u8 field_04[0x18 - 0x04]; // +0x04
};

// 0x30C-byte floor-block view (blocks live at CFloorMap + fi*0x30C; the
// row array starts at +0x214, the count byte at +0x514).
struct CFloorMapFloorBlock {
    u8 _00[0x20C];
    u8 field_20C;             // +0x20C
    u8 _20D[0x210 - 0x20D];
    char* name_210;           // +0x210
    CFloorMapRow rows[32];    // +0x214, 32 x 0x18 = 0x300 -> ends at +0x514
    u8 field_514;             // +0x514 row count
};


// (CCur18 cursors dispatch through CBaseCur::initLayout/cleanup/
// setRootPaneTranslate at +0x08/+0x0C/+0x10; see kyoshin/CBaseCur.hpp.)


// Per-frame widget updates (retail-unmangled C-linkage names; declared in
// COption.hpp / CItemBoxGrid.hpp / CMapSel.hpp under the same extern "C").
// C++-mangled imports from code_80135FDC.cpp (unmangled identifiers mangle to
// the retail symbols, same scheme as CItemBoxInfo.hpp).

// (Layout/Pane teardown goes through `delete`: the deleting-dtor vcall
// at +0x08 matches retail.)

// Advance the attached anim-transform to a frame (returns nonzero when done);
// retail symbol keeps the C++ mangled name advanceAnimTransform__FPQ34nw4r3lyt13AnimTransformf.

// (Player/marker positions dispatch through cf::CfObject: UVF23 at +0xAC,
// zoom through UVF31 at +0xCC; see kyoshin/cf/object/CfObject.hpp.)

// 3-float position view for the marker objects' GetPos() (vtable+0xAC).
struct CFloorMapVec3 {
    f32 x;                                   // +0x00
    f32 y;                                   // +0x04
    f32 z;                                   // +0x08
};

// 0x4C-byte landmark entry walked by CFloorMapMarkerLayout::PlaceWorldMarker case 2 (CPartsChange_GetLandmarkTable
// array); the id sits at +0x1C.
struct CFloorMapCase2Elem {
    f32 x;                                   // +0x00
    f32 y;                                   // +0x04
    f32 z;                                   // +0x08
    u8 _0C[0x1C - 0x0C];
    u16 m1C;                                 // +0x1C - id
    u8 _1E[0x4C - 0x1E];                     // stride 0x4C
};

// C-linkage name/table lookups used by the marker placement (retail flat names).
// Retail masks the raw results (rlwinm 24/16) after every call, so these
// return wider ints; callers apply the (u8)/(u16) truncations explicitly.
// (BdatGetU16ByTableKey: only CFloorMap.cpp needs the wider view, so its u32 copy
// lives TU-local there; the shared decl is the canonical u16 one on
// code_80135FDC.hpp.)
void* CPartsChange_GetLandmarkTable();
extern "C" void bdatGetPosXYZ(ml::CVec3* out, int row);

// C-linkage UI helper imports. buildLayout/bindLayoutAnimTransform keep their retail
// mangled names through MWCC's natural C++ mangling; the flat-named helpers
// need extern "C" so MWCC does not append a parameter suffix.
// C-linkage name/label helpers from code_80135FDC.cpp. BdatTouchStringCell builds
// a pane name from a format string, a base string and an index (JP retail
// symbol BdatTouchStringCell__FPcPcUl = (char*, char*, u32); fixed args so MWCC
// does not emit the varargs CR1 clear); LayoutSetTextBoxFmtValue updates a pane.
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/ObjListAccess.hpp"

// playUISound keeps C++ linkage so MWCC emits the retail mangled name
// playUISound__FUl.
extern void playUISound(u32);

// C-ABI imports used by the floor-map update functions (retail plain names).
extern "C" u32 Bdat_GetMaxRow_B1EC(void* bdat);   // BDAT row count (canonical void* form)
extern "C" void* Bdat_GetTable_AA34();
extern "C" void TagProcMeasureText(f32* out, nw4r::lyt::Pane* pane, u16* str);
// getUnk80664658 is declared TU-locally in CFloorMap.cpp: the shared
// code_801F3BE0.hpp owner uses a different (C++-linkage) return type.


// CSysWin sub-object helpers used by the floor-map input handlers (retail
// flat names).
// (sysWinApplyKind comes from kyoshin/CSysWin.hpp: CSysWin* form.)

// .sbss globals for the floor-map update functions.
// .sbss color tables used by PaneMatSetTevColorsByName (init in sinit_80250CB4).
extern GXColorS10 sFloorRowColor0;
extern GXColorS10 sFloorRowColor1;
extern GXColorS10 sFoundRowColor0;
extern GXColorS10 sFoundRowColor1;
extern u32 gCurFldMapRow;   // current world/map id (full word)

// C-ABI helpers used by CFloorMapCursor::RefreshFloorRows (defined in code_80135FDC.cpp).
extern u32 spFloorDataTable;
extern u8 sCurrentMapId;

// MEM2 + device-file imports (retail mangled names, declared verbatim).


// Retail called nw4r::lyt::Pane::SetTranslate with a by-value VEC3, so each
// call site copies the argument to a per-call stack temp with lwz/stw.  The
// decomp SDK header models SetTranslate as const-ref, which skips the copy.
// These inline helpers restore the by-value copy at the call site.  The POD
// _VEC3 argument makes MWCC emit the retail word copy; the cast re-views the
// temp as VEC3 for the inlined const-ref SetTranslate body.
static inline void CFloorMapSetPanePos(nw4r::lyt::Pane* pane, nw4r::math::_VEC3 v) {
    pane->SetTranslate(*(nw4r::math::VEC3*)&v);
}

static inline void CFloorMapSetSlotPos(nw4r::lyt::Layout* slot, nw4r::math::_VEC3 v) {
    if (slot) {
        slot->GetRootPane()->SetTranslate(*(nw4r::math::VEC3*)&v);
    }
}
// Per-table BDAT entry pointers + flat-name helpers used by CFloorMapMarkerLayout::PlaceTypedMarkers
// (retail symbols are unmangled).
extern void* gQuestBdatTables[0x1C];
// GimFindPosByRow is declared TU-locally in CFloorMap.cpp (the shared owner
// code_801F3BE0.hpp uses a different C++-linkage signature).

// (Font handles dispatch through IDeviceFontInfo::getFont at +0x24;
// see monolib/device/CDeviceFont.hpp.)

// Landmark table owned by CPartsChange: 0x200 entries followed by the live
// entry count (the count word is read by the floor-map marker placement).
struct CFloorMapLandmarkTable {
    CFloorMapCase2Elem entries[0x200]; // +0x0000
    u32 mCount;                        // +0x9800
};

