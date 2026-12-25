#pragma once

#include "kyoshin/cf/CfBdat.hpp"

#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include <nw4r/lyt.h>
#include "monolib/lib/UnkClass_8045F564.hpp"
#include <revolution/gx/GXTypes.h>
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/CTagProcessorApi.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

class CFileHandle;  // monolib/device/CFileHandle.hpp
class CEventFile;    // monolib/work/CEventFile.hpp

// The four display sub-objects of the chart. Each is a small polymorphic class
// with only a virtual destructor (3-word vtables: RTTI, offset, dtor). Each
// ctor/dtor pair is defined early in CKizunagram.cpp, so the chart's own dtor and
// the build temporaries in OnFileEvent get the empty dtors auto-inlined.
class CKizunaRadar {
public:
    CKizunaRadar(nw4r::lyt::ArcResourceAccessor* arg);
    virtual ~CKizunaRadar();
    void releaseRadarChild();
    void buildRadarLayout();
    void layoutKizLinePanes();

    nw4r::lyt::ArcResourceAccessor* mArcResAcc;  // 0x04
    nw4r::lyt::Layout* mpLayout;                        // 0x08 "mf40_kiz_rdr"
    nw4r::lyt::Pane* mScrollPane;                       // 0x0C "nul_scroll" of the line layout
    nw4r::lyt::Pane* mAllPane;                          // 0x10 "nul_all" of the line layout, its scale is the zoom
    nw4r::lyt::Size mWindowSize;                        // 0x14 size of "win_rdr01" at scale 1
};

class CKizunaCur {
public:
    CKizunaCur(nw4r::lyt::ArcResourceAccessor* accessor);
    virtual ~CKizunaCur();
    void setCurPanePhase(u32 a);
    void releaseCurChild();
    void buildCurLayout();
    void tickCurAnim();

    nw4r::lyt::ArcResourceAccessor* mArcResAcc;  // 0x04
    nw4r::lyt::Layout* mpLayout;                        // 0x08 "mf00_reg00_curs04"
    nw4r::lyt::AnimTransform* mAnimLoop;                // 0x0C "_roop"
    u8 mField10;                                  // 0x10
    u8 mIdle;                                           // 0x11
    u8 mField12;                                  // 0x12
};


class CKizunaLine {
public:
    CKizunaLine(nw4r::lyt::ArcResourceAccessor* arg4, nw4r::lyt::ArcResourceAccessor* arg8, u8 arg3D);
    virtual ~CKizunaLine();
    void buildKizLineLayout();
    void tickLineState();
    void freeLinePanes();
    void lineEnterMode1();
    void lineEnterMode3();
    bool kizAnimAtEnd();
    nw4r::math::_VEC2 getLinePanePair();
    int tickKizMarker();
    void refreshKizEntryPanes();
    void resetKizPaneTags();
    void lineCountUp();
    void placeKizMarker(nw4r::math::VEC3 v);
    bool buildKizEntryPanes();
    u16 findKizByName(const char* name);
    void lineStartSelect();
    void lineTickSelIn();
    void lineTickSelOut();
    void lineClearSelect();
    void rewriteKizEntryText(u32 a);
    bool revealKizEntries();
    void lineCountDown();

    nw4r::lyt::ArcResourceAccessor* mArcResAcc;  // 0x04 line layout archive
    nw4r::lyt::ArcResourceAccessor* mFaceArcResAcc;  // 0x08 face texture archive
    nw4r::lyt::Layout* mpLayout;                        // 0x0C "mf40_kiz_line"
    nw4r::lyt::AnimTransform* mAnimScale;               // 0x10 "mf40_kiz_line_scale1", stepped by the zoom buttons
    u8 mState;                                          // 0x14 a State
    u8 mIdle;                                           // 0x15 no fade runs
    u8 mReady;                                          // 0x16 every face and line is in the layout
    u8 field17;         // 0x17
    nw4r::math::VEC3 mSnapOffset;                       // 0x18 name-guess: way from the cursor to the face it is close to
    u8 mOnPcBase;                                       // 0x24 name-guess: the cursor is over "pic_pcbs"
    u16 mNpcId;                                         // 0x26 row of FLD_NpcList under the cursor
    f32 field28;        // 0x28
    f32 field2C;        // 0x2C
    f32 field30;        // 0x30
    u8 mSelectState;                                    // 0x34 a SelectState
    u16 mSelectNpcId;                                   // 0x36 name-guess: the one whose relation texts are changed
    f32 mSelectFrame;                                   // 0x38
    u8 mSnapped;                                        // 0x3C name-guess: a face is close to the cursor; the sound is played once
    u8 mShowAll;                                        // 0x3D name-guess: also the face CtrlObjectParam_GetWorkTailValue names
    f32 mFadeFrame;                                     // 0x40 0..5

    // The states of mState. The names are name-guess.
    enum State {
        KIZUNA_LINE_STATE_WAITING = 0,
        KIZUNA_LINE_STATE_OPENING = 1,
        KIZUNA_LINE_STATE_OPEN = 2,
        KIZUNA_LINE_STATE_CLOSING = 3,
        KIZUNA_LINE_STATE_CLOSED = 4
    };

    // The relation lines of the selected character blink between two textures. The names are name-guess.
    enum SelectState {
        KIZUNA_SELECT_NONE = 0,
        KIZUNA_SELECT_DIM = 1,
        KIZUNA_SELECT_LIT = 2,
        KIZUNA_SELECT_END = 3
    };
};

class CKizunaInfo {
public:
    CKizunaInfo(nw4r::lyt::ArcResourceAccessor* accessor);
    virtual ~CKizunaInfo();
    void buildInfoLayout();
    void tickInfoMode();
    void releaseInfoChild();
    void infoEnterMode1();
    void infoEnterMode4();
    void infoAnimToMode2();
    void infoAnimToMode3();
    void infoAnimToMode5();
    void infoAnimToMode0();
    void refreshKizLineDisplay(u16 v);

    nw4r::lyt::ArcResourceAccessor* mArcResAcc;  // 0x04
    nw4r::lyt::Layout* mpLayout;                        // 0x08 "mf40_kiz_win"
    nw4r::lyt::AnimTransform* mAnimIn;                  // 0x0C "_in"
    nw4r::lyt::AnimTransform* mAnimInfoIn;              // 0x10 "_info_in"
    u8 mState;                                          // 0x14 a State
    u8 mIdle;                                           // 0x15 no animation runs
    u8 mHalfDone;                                       // 0x16 name-guess: the first of the two animations is over
    u16 mNpcId;                                         // 0x18 row of FLD_NpcList shown

    // The states of mState. The names are name-guess.
    enum State {
        KIZUNA_INFO_STATE_CLOSED = 0,
        KIZUNA_INFO_STATE_OPENING = 1,
        KIZUNA_INFO_STATE_OPENING_INFO = 2,
        KIZUNA_INFO_STATE_OPEN = 3,
        KIZUNA_INFO_STATE_CLOSING_INFO = 4,
        KIZUNA_INFO_STATE_CLOSING = 5
    };
};

class CKizunagram : public IWorkEvent {
public:
    CKizunagram(int arg);
    virtual ~CKizunagram();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    void tickKizMain();
    void drawKizLayouts(nw4r::lyt::DrawInfo* drawInfo);
    int kizChartReady();
    u8 kizChartStatus();
    void kizStartChart();
    int kizChartOpen();
    void kizOpenWinNop();
    int kizChartBusy();
    int kizHasSelFlag();
    void kizCloseChart(int arg4);
    void kizToggleHelp();
    void kizCursorHoldA();
    void kizCursorHoldB();
    void kizCursorDir1();
    void kizCursorDir2();
    void kizCursorDir3();
    void kizCursorDir4();
    void tickKizMove();
    void loadKizBindFiles();
    void teardownKizuna();
    void tryKizMode2();
    void tryKizMode3();
    void tryKizMode5();
    void tryKizIdle();
    void tickKizLine();
    void publishKizScaledVals();
    void slideKizDown();
    void rebuildKizLine();
    void tickCurByFlag();

    u32 mField04;                      // 0x04
    CLayoutRegion mMemRegion;                           // 0x08 layout objects
    CLayoutRegion mFaceMemRegion;                       // 0x18 objects of the face archive
    CFileHandle* mArcFile;              // 0x28 Kizunagram.arc
    CFileHandle* mFaceFile;              // 0x2C KizunaFaceData.arc
    nw4r::lyt::ArcResourceAccessor* mArcResAcc;  // 0x30
    nw4r::lyt::ArcResourceAccessor* mFaceArcResAcc;  // 0x34
    u8 mLoaded;                                         // 0x38
    u8 mState;                                          // 0x39 a State
    u8 mMoveState;                                      // 0x3A name-guess: a MoveState
    u8 mReady;                                          // 0x3B
    u8 mIdle;                                           // 0x3C no opening, closing or move runs
    f32 mMoveStepX;                                     // 0x40 name-guess
    f32 mMoveStepY;                                     // 0x44 name-guess
    f32 mMoveFrames;                                    // 0x48 name-guess: steps left of a move
    CKizunaInfo mInfo;                 // 0x4C
    CKizunaLine mLine;                 // 0x68
    CKizunaCur mCur;                   // 0xAC
    CKizunaRadar mRadar;               // 0xC0
    u8 fieldDC;                        // 0xDC
    u8 mShowInfo;                                       // 0xDD toggled by kizToggleHelp
    u8 mShowAll;                                        // 0xDE name-guess: passed to CKizunaLine

    // The states of mState. The names are name-guess.
    enum State {
        KIZUNAGRAM_STATE_CLOSED = 0,
        KIZUNAGRAM_STATE_OPENING_INFO = 1,
        KIZUNAGRAM_STATE_OPENING_LINE = 2,
        KIZUNAGRAM_STATE_OPEN = 3,
        KIZUNAGRAM_STATE_CLOSING_INFO = 4,
        KIZUNAGRAM_STATE_CLOSING_LINE = 5,
        KIZUNAGRAM_STATE_MOVING = 6
    };

    // The states of mMoveState: the cursor is drawn to a face close by. The names are name-guess.
    enum MoveState {
        KIZUNAGRAM_MOVE_FREE = 0,
        KIZUNAGRAM_MOVE_SNAPPING = 1,
        KIZUNAGRAM_MOVE_SNAPPED = 2
    };
};

// Copies a 3-character name tag and terminates it (4-byte buffers compared as words).
void copyKizTag3(char* dst, const char* src);

// __sinit_\CKizunagram_cpp color table (14 CColorS10 entries, 8-byte stride).
extern CColorS10 kizLineTevColorRank01First;
extern CColorS10 kizLineTevColorRank01Second;
extern CColorS10 kizLineTevColorRank2First;
extern CColorS10 kizLineTevColorRank2Second;
extern CColorS10 kizLineTevColorRank3First;
extern CColorS10 kizLineTevColorRank3Second;
extern CColorS10 kizLineTevColorRank4First;
extern CColorS10 kizLineTevColorRank4Second;
extern CColorS10 kizLineTevColorRank5First;
extern CColorS10 kizLineTevColorRank5Second;
extern CColorS10 kizLineTevColorRegion19First;
extern CColorS10 kizLineTevColorRegion19Second;
extern CColorS10 kizLineTevColorRegion1AFirst;
extern CColorS10 kizLineTevColorRegion1ASecond;

// BDAT/layout-manager helpers (unmangled retail symbols).
#include "kyoshin/cf/CtrlRemoteApi.hpp"               // game-progress getter
u32 CtrlObjectParam_GetWorkTailValue();                      // current kizuna id

// Per-frame kizuna-entry row cursors (buildKizEntryPanes / revealKizEntries).
extern u16 sKizRowCursor;
extern u16 sKizRevealCursor;
