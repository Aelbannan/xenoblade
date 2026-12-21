#pragma once

#include "kyoshin/cf/CfBdat.hpp"

#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include <nw4r/lyt.h>
#include "monolib/lib/UnkClass_8045F564.hpp"
#include <revolution/gx/GXTypes.h>
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CQuestWindow_Pane.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/CTagProcessorApi.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/math/CVec3.hpp"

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

    nw4r::lyt::ArcResourceAccessor* mArg;  // 0x04
    nw4r::lyt::Layout* mField08;   // 0x08
    nw4r::lyt::Pane* mField0C;     // 0x0C marker pane (translate scaled into the radar window)
    nw4r::lyt::Pane* mField10;     // 0x10 scale source pane
    nw4r::lyt::Size mField14;      // 0x14 radar window base size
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
    nw4r::lyt::Layout* mField08;                 // 0x08
    nw4r::lyt::AnimTransform* mField0C;          // 0x0C
    u8 mField10;                                  // 0x10
    u8 mField11;                                  // 0x11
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

    nw4r::lyt::ArcResourceAccessor* field4;  // 0x04 line layout archive
    nw4r::lyt::ArcResourceAccessor* field8;  // 0x08 face texture archive
    nw4r::lyt::Layout* field0C;          // 0x0C
    nw4r::lyt::AnimTransform* field10;   // 0x10
    u8 field14;         // 0x14
    u8 field15;         // 0x15
    u8 field16;         // 0x16
    u8 field17;         // 0x17
    nw4r::math::VEC3 field18;  // 0x18 (left unset by the ctor; the line's scaled position)
    u8 field24;         // 0x24
    u16 field26;        // 0x26
    f32 field28;        // 0x28
    f32 field2C;        // 0x2C
    f32 field30;        // 0x30
    u8 field34;         // 0x34
    u16 field36;        // 0x36
    f32 field38;        // 0x38
    u8 field3C;         // 0x3C
    u8 field3D;         // 0x3D
    f32 field40;        // 0x40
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
    nw4r::lyt::Layout* mField08;                 // 0x08
    nw4r::lyt::AnimTransform* mField0C;          // 0x0C
    nw4r::lyt::AnimTransform* mField10;          // 0x10
    u8 mField14;                                  // 0x14
    u8 mField15;                                  // 0x15
    u8 mField16;                                  // 0x16
    u16 mField18;                                 // 0x18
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
    UnkClass_8045F564 mMemRegionA;      // 0x08
    UnkClass_8045F564 mMemRegionB;      // 0x18
    CFileHandle* field28;              // 0x28 Kizunagram.arc
    CFileHandle* field2C;              // 0x2C KizunaFaceData.arc
    nw4r::lyt::ArcResourceAccessor* field30;  // 0x30
    nw4r::lyt::ArcResourceAccessor* field34;  // 0x34
    u8 field38;                        // 0x38
    u8 field39;                        // 0x39
    u8 field3A;                        // 0x3A
    u8 field3B;                        // 0x3B
    u8 field3C;                        // 0x3C
    f32 field40;                       // 0x40
    f32 field44;                       // 0x44
    f32 field48;                       // 0x48
    CKizunaInfo mInfo;                 // 0x4C
    CKizunaLine mLine;                 // 0x68
    CKizunaCur mCur;                   // 0xAC
    CKizunaRadar mRadar;               // 0xC0
    u8 fieldDC;                        // 0xDC
    u8 fieldDD;                        // 0xDD
    u8 fieldDE;                        // 0xDE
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
extern "C" u32 Bdat_GetMaxRow_B1EC(void* fp);              // BDAT row count
#include "kyoshin/cf/CtrlRemoteApi.hpp"               // game-progress getter
u32 CtrlObjectParam_GetWorkTailValue();                      // current kizuna id

// Per-frame kizuna-entry row cursors (buildKizEntryPanes / revealKizEntries).
extern u16 sKizRowCursor;
extern u16 sKizRevealCursor;
