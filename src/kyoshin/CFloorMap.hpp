#pragma once

#include <types.h>
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include <nw4r/lyt.h>
#include <revolution/TPL.h>
#include "kyoshin/CTagProcessorApi.hpp"

#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/CSysWin.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

class CSysWin;
class CFileHandle;
class CEventFile;
class CLayoutRegion;

// A landmark of a floor.
struct CFloorMapMarkerEntry {
    CFloorMapMarkerEntry() {}
    u16 id; // +0x00 row of landmarklist
    u8 type; // +0x02 category of the landmark
    u8 pad_03; // +0x03
    nw4r::math::VEC3 pos; // +0x04
    char* name; // +0x10
    u8 flag; // +0x14 the landmark is out of the scenario's range
    u8 pad_15[0x18 - 0x15];
};

// One floor of the map with its landmarks.
// name-guess: CFloorMapFloorEntry
struct CFloorMapFloorEntry {
    u8 mFloorId;                       // +0x000
    s16 mHeight;                       // +0x002 - floor height (Bdat "height")
    char* mName;                       // +0x004
    CFloorMapMarkerEntry mRows[32];    // +0x008
    u8 mRowCount;                      // +0x308
};

// Cursors of the floor map. The class names come from the RTTI of the Japanese version.
// name-guess: initLayout and the member names.
class CFloorCur {
public:
    enum ActiveState {
        FLOOR_CUR_ANIM_PRIMARY = 0,
        FLOOR_CUR_ANIM_TRANSITION = 1
    };

    CFloorCur(nw4r::lyt::ArcResourceAccessor* acc = nullptr)
        : mpLayout(nullptr), mArcResAcc(acc), mAnimLoop(nullptr), mAnimOn(nullptr),
          mActive(FLOOR_CUR_ANIM_PRIMARY), mVisible(1) {}
    virtual void initLayout();
    ~CFloorCur() {}
    void setFloorName(const char* name);
    void Animate();
    // name-guess: StartTransition. Runs the "_on" animation once.
    void StartTransition() {
        mpLayout->SetAnimationEnable(mAnimLoop, false);
        mpLayout->SetAnimationEnable(mAnimOn, true);
        mActive = FLOOR_CUR_ANIM_TRANSITION;
    }

    nw4r::lyt::Layout* mpLayout;                 // +0x04
    nw4r::lyt::ArcResourceAccessor* mArcResAcc;  // +0x08
    nw4r::lyt::AnimTransform* mAnimLoop;      // +0x0C
    nw4r::lyt::AnimTransform* mAnimOn;      // +0x10
    u8 mActive;                                  // +0x14
    u8 mVisible;                                 // +0x15
};

class CFloorMarker : public CFloorCur {
public:
    CFloorMarker(nw4r::lyt::ArcResourceAccessor* acc = nullptr) : CFloorCur(acc) {}
    virtual void initLayout();
};

class CLandCur : public CFloorCur {
public:
    CLandCur(nw4r::lyt::ArcResourceAccessor* acc = nullptr) : CFloorCur(acc) {}
    virtual void initLayout();
};

class CTargetCur : public CFloorCur {
public:
    CTargetCur(nw4r::lyt::ArcResourceAccessor* acc = nullptr) : CFloorCur(acc) {}
    virtual void initLayout();
};

// The list of floors and landmarks, with its cursors.
// name-guess: CFloorMapCursor / Init
class CFloorMapCursor {
public:
    CFloorMapCursor(CScrollBar* scrollBar, nw4r::lyt::ArcResourceAccessor* acc, u8 floor);
    ~CFloorMapCursor();
    void Init();
    void UpdateFloorCur();
    void SetCurToFloorPane(CFloorCur& cur);
    // name-guess: GetCurFloor (entry of the floor being shown)
    CFloorMapFloorEntry& GetCurFloor() { return mEntries[mFloorIndex]; }
    // name-guess: GetCurFloorId (current floor entry's 1-based floor id)
    u8 GetCurFloorId() { return mEntries[mFloorIndex].mFloorId; }
    // name-guess: GetCurRowId. Landmark under the cursor, 0 when there is none.
    u16 GetCurRowId() {
        if (mCursorRow < 0) return 0;
        return mEntries[mFloorIndex].mRows[mTopRow + mCursorRow].id;
    }
    // name-guess: GetRowId. 0xFF means the row under the cursor.
    u16 GetRowId(u8 idx) {
        if (idx == 0xFF && mCursorRow < 0) return 0;
        if (idx != 0xFF) return mEntries[mFloorIndex].mRows[idx].id;
        return mEntries[mFloorIndex].mRows[mTopRow + mCursorRow].id;
    }
    // name-guess: GetCurRowFlag. Scenario-range flag of the row under the cursor.
    u8 GetCurRowFlag() {
        if (mCursorRow < 0) return 0;
        return mEntries[mFloorIndex].mRows[mTopRow + mCursorRow].flag;
    }
    // name-guess: GetCurFloorRowCount. Row count of the current floor.
    u8 GetCurFloorRowCount() { return mEntries[mFloorIndex].mRowCount; }
    void CursorUp();
    void CursorDown();
    void CursorPageDown();
    void CursorPageUp();
    void UpdateLandCur();
    // name-guess: ResetScrollBar. Puts the scroll bar in place for the rows of the current floor.
    void ResetScrollBar() {
        if (mpScrollBar) {
            nw4r::math::VEC3 pos(-120.0f, -50.0f, 0.0f);
            mpScrollBar->setRootPaneTranslate(&pos);
            mpScrollBar->UpdateThumb(5, mEntries[mFloorIndex].mRowCount);
            mpScrollBar->PlaceThumb(0);
        }
    }
    void SetCursorState(u16 val);
    void RefreshFloorRows();
    void RebuildMarkers();
    void RefreshCursorRows();

    nw4r::lyt::Layout* mpLayout;                    // +0x0000
    nw4r::lyt::ArcResourceAccessor* mArcResAcc;  // +0x0004
    u8 mPlayerFloorId; // +0x0008 floor of the player, or of the first landmark of another map; 0 none. name-guess
    s8 mFloorIndex; // +0x0009 the floor shown. name-guess
    s8 mCursorRow; // +0x000A visible row under the cursor, 0-4; -1 none
    s8 mTopRow; // +0x000B first visible row
    bool mListVisible; // +0x000C name-guess
    CFloorMapFloorEntry mEntries[16];            // +0x0010
    u8 mFloorCount; // +0x30D0 name-guess
    CFloorCur mFloorCur; // +0x30D4
    CFloorMarker mFloorMarker; // +0x30EC marks the player's floor
    CLandCur mLandCur;                           // +0x3104
    CTargetCur mTargetCur;                       // +0x311C
    CScrollBar* mpScrollBar; // +0x3134
};

// Layouts of the floor map. Four classes, each with its own destructor and its own copy.
// name-guess: class and method names

// +0x130: the background ("mf03_map01_bg.brlyt").
class CFloorMapBgLayout {
public:
    CFloorMapBgLayout() : mpLayout(nullptr), mpArcResAcc(nullptr) {}
    ~CFloorMapBgLayout();
    void BuildBgLayout();
    nw4r::lyt::Layout* GetLayout() {
        if (mpLayout) {
            return mpLayout;
        }
        return nullptr;
    }
    void SetTranslate(nw4r::math::VEC3 trans) {
        if (mpLayout) {
            mpLayout->GetRootPane()->SetTranslate(trans);
        }
    }

    nw4r::lyt::Layout* mpLayout;                 // +0x00
    nw4r::lyt::ArcResourceAccessor* mpArcResAcc; // +0x04
};

// +0x138: the picture of a floor.
class CFloorMapRowLayout {
public:
    CFloorMapRowLayout() : mpLayout(nullptr), mpArcResAcc(nullptr) {}
    ~CFloorMapRowLayout();
    void SetRowTexPalette(TPLPalette* texPalette, u32 index, u32 count, u32 iconType);
    void SetTranslate(nw4r::math::VEC3 trans) {
        if (mpLayout) {
            mpLayout->GetRootPane()->SetTranslate(trans);
        }
    }

    nw4r::lyt::Layout* mpLayout;                 // +0x00
    nw4r::lyt::ArcResourceAccessor* mpArcResAcc; // +0x04
};

// +0x140: the markers ("mf03_map01_mask.brlyt").
class CFloorMapMarkerLayout {
public:
    CFloorMapMarkerLayout() : mpLayout(nullptr), mpArcResAcc(nullptr), pane(nullptr), mFloorId(0) {}
    ~CFloorMapMarkerLayout();
    nw4r::math::VEC3 ResolveMapPos();
    // name-guess: GetPaneTranslate. Position of a pane in the layout.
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
    void ReloadMarkerPanes(u8 floorId);
    u32 PickMarkerRow();
    void PlaceMarkers();
    void PlaceLandmarks();
    void PlaceWorldMarker();
    void PlaceCameraMarker();
    void PlacePlayerMarker();
    // Marker picture from SYS_iconlist, shown at 0.8 of its size. The name is passed and not used.
    nw4r::lyt::Pane* CreateMarkerPicture(u32 iconId, f32 x, f32 y, u32 color, const char* paneName);
    bool isOnFloor(f32 y);
    void SetTranslate(nw4r::math::VEC3 trans) {
        if (mpLayout) {
            mpLayout->GetRootPane()->SetTranslate(trans);
        }
    }

    nw4r::lyt::Layout* mpLayout;                 // +0x00
    nw4r::lyt::ArcResourceAccessor* mpArcResAcc; // +0x04
    nw4r::lyt::Pane* pane;                       // +0x08
    u8 mFloorId; // +0x0C - current map-row id. name-guess
};

// +0x3334: the window that explains the icons ("mf03_map01_win01.brlyt").
class CFloorMapWinLayout {
public:
    CFloorMapWinLayout() : mpLayout(nullptr), mpArcResAcc(nullptr) {}
    ~CFloorMapWinLayout();
    void BuildLayoutBaseArc();
    void SetAccessor(nw4r::lyt::ArcResourceAccessor* acc) {
        mpLayout = nullptr;
        mpArcResAcc = acc;
    }

    nw4r::lyt::Layout* mpLayout;                 // +0x00
    nw4r::lyt::ArcResourceAccessor* mpArcResAcc; // +0x04
};

// The label of an area, with its height in the world.
// name-guess: CFloorMapLayoutSlot / CFloorMapLayoutBlock
struct CFloorMapLayoutSlot {
    CFloorMapLayoutSlot() : layout(nullptr), posY(0) {}
    nw4r::lyt::Layout* layout; // +0x00
    s32 posY;                  // +0x04
};

// +0x150: the labels of up to twenty areas.
class CFloorMapLayoutBlock {
public:
    CFloorMapLayoutBlock(nw4r::lyt::ArcResourceAccessor* acc = nullptr)
        : count(0), accessor(acc), curFloor(0) {
        for (int i = 0; i < 0x14; i++) {
            slots[i].layout = nullptr;
            slots[i].posY = 0;
        }
    }
    ~CFloorMapLayoutBlock();
    void RefreshLayoutBlock();
    void Release() {
        for (u8 i = 0; i < 0x14; i++) {
            if (slots[i].layout != nullptr) {
                delete slots[i].layout;
                slots[i].layout = nullptr;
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

// A map picture and the time until it is freed (+0x3340).
// name-guess: CFloorMapBufTimer
struct CFloorMapBufTimer {
    CFloorMapBufTimer() {}
    CFloorMapBufTimer(TPLPalette* buf, f32 timer) : mpBuf(buf), mTimer(timer) {}
    TPLPalette* mpBuf;  // +0x00
    f32 mTimer;  // +0x04
};

// The map of one area: its picture, the marks on it and the list of floors and landmarks. 0x3348 bytes.
class CFloorMap : public IWorkEvent {
public:
    CFloorMap();
    virtual ~CFloorMap();
    virtual bool OnFileEvent(CEventFile* event);
    bool IsAskActive(); // name-guess

    CLayoutRegion mMemRegion; // 0x04-0x13
    CLayoutRegion mMapMemRegion; // 0x14-0x23
    CFileHandle* mArcFile; // 0x24 floor-list layout archive file
    CFileHandle* mMapArcFile; // 0x28 current-map layout archive file
    CFileHandle* mMapImageFile; // 0x2C per-floor map image file
    CFileHandle* mBdatFile; // 0x30 auxiliary map BDAT file
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // 0x34 floor-list layout archive
    nw4r::lyt::ArcResourceAccessor* mMapArcResAcc; // 0x38 current-map layout archive
    TPLPalette* mMapImage; // 0x3C current floor map image (mMapImageFile data)
    bool mLoaded; // 0x40
    u8 mState; // 0x41 State
    bool mReady; // 0x42
    u8 field_43; // 0x43
    f32 mPosX; // 0x44 position of the map picture
    f32 mPosY; // 0x48
    f32 mScrollStepX; // 0x4C movement a frame while scrolling. name-guess
    f32 mScrollStepY; // 0x50 name-guess
    f32 mScrollFrames; // 0x54 frames left. name-guess
    bool mAskActive; // 0x58 the question whether to go to the landmark is open. name-guess
    u16 mSelectedLandmark; // 0x5A-0x5B the landmark to go to. name-guess
    s8 mAskCursor; // 0x5C 0 yes, 1 no. name-guess
    u8 mSnapPending; // 0x5D the map was moved by hand: put it on the row under the cursor. name-guess
    CScrollBar mScrollBar; // 0x60-0x9F
    CCur18 mAskCur; // 0xA0-0xB7. name-guess
    CSysWin mAskWin; // 0xB8-0xF3. name-guess
    CSysWin mMessageWin; // 0xF4-0x12F. name-guess
    CFloorMapBgLayout mBgLayout; // 0x130
    CFloorMapRowLayout mRowLayout; // 0x138
    CFloorMapMarkerLayout mMarkerLayout; // 0x140-0x14F
    CFloorMapLayoutBlock mLayoutBlock; // 0x150-0x1FB
    CFloorMapCursor mCursor; // 0x1FC-0x3333
    CFloorMapWinLayout mBaseLayout; // 0x3334
    bool mLegendVisible; // 0x333C the window that explains the icons. name-guess
    CFloorMapBufTimer mBufTimer; // 0x3340
    // mState. name-guess
    enum State {
        FLOOR_MAP_STATE_NONE = 0,
        FLOOR_MAP_STATE_IDLE = 1,
        FLOOR_MAP_STATE_SCROLLING = 2
    };
    void SetMapTable(u8 id);
    void UpdateMapView();

    // Push the current map position into every map layout's root pane.
    // name-guess: CFloorMap::SetLayoutTranslate
    void SetLayoutTranslate() {
        nw4r::math::VEC3 trans(mPosX, mPosY, 0.0f);
        mBgLayout.SetTranslate(trans);
        mRowLayout.SetTranslate(trans);
        mMarkerLayout.SetTranslate(trans);
        mLayoutBlock.SetTranslate(trans);
    }

    // name-guess: the names of these methods; the Japanese version names only constructor, destructor and OnFileEvent.
    void LoadStageLayout();
    void LoadMapFiles();
    void UpdateFrame();
    void Draw(nw4r::lyt::DrawInfo* drawInfo);
    void Teardown();
    bool IsReady();
    bool IsLoaded();
    void ShowPrevFloor();
    void ShowNextFloor();
    void CursorUp();
    // name-guess: MoveAskCursor. Map cursor onto the syswin row mAskCursor.
    void MoveAskCursor();
    // name-guess: StartScroll. Scroll the map by `delta` over `frames` frames.
    void StartScroll(const nw4r::math::VEC3& delta, f32 frames) {
        mScrollFrames = frames;
        mState = FLOOR_MAP_STATE_SCROLLING;
        mScrollStepX = delta.x / mScrollFrames;
        mScrollStepY = delta.y / mScrollFrames;
    }
    void CursorDown();
    void CursorPageUp();
    void CursorPageDown();
    void MoveViewUp();
    void MoveViewDown();
    void MoveViewLeft();
    void MoveViewRight();
    void OpenRowWindow();
    bool IsScrolling();
    u16 GetSelectedLandmark();
    void CancelAsk();
    void SetFloorArrowVisible(bool visible);
    u8 GetBdatMaxRow();
    void ToggleList();
    bool IsListActive();
    bool IsListVisible();
    bool HasCursorRow();
    void ToggleLegend();
    bool IsSysWinBusy();
    void MoveToCursorRow();
    u8 FindFloorRow();
};

#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/ObjListAccess.hpp"

// TEV colours of the floor rows; found: a part of that floor is uncovered. name-guess
extern CColorS10 sFloorRowBlack;
extern CColorS10 sFloorRowWhite;
extern CColorS10 sFoundRowBlack;
extern CColorS10 sFoundRowWhite;

// Current floor BDAT table (CBdat::getFP("minimaplistNNNN")), set per map id.
extern BdatHeader* spFloorDataTable;
// Map id -> first row of that map in the floor BDAT tables.
extern const u16 sMapIdToBdatRow[0x1E];
extern u8 sCurrentMapId;

// These take the position by value, as the original does.
static inline void CFloorMapSetPanePos(nw4r::lyt::Pane* pane, nw4r::math::VEC3 v) {
    pane->SetTranslate(v);
}

static inline void CFloorMapSetSlotPos(nw4r::lyt::Layout* slot, nw4r::math::VEC3 v) {
    if (slot) {
        slot->GetRootPane()->SetTranslate(v);
    }
}
