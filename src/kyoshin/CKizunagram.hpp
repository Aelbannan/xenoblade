#pragma once

#include "kyoshin/cf/CfBdat.hpp"

#include <types.h>
#include "kyoshin/MenuUtil.hpp"
#include <nw4r/lyt.h>
#include "monolib/lib/CLayoutRegion.hpp"
#include <revolution/gx/GXTypes.h>
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

class CFileHandle;  // monolib/device/CFileHandle.hpp
class CEventFile;    // monolib/work/CEventFile.hpp

// The radar, the cursor, the lines and the information window of the chart.
class CKizunaRadar {
public:
    CKizunaRadar(nw4r::lyt::ArcResourceAccessor* arcResAcc);
    virtual ~CKizunaRadar();
    void termLayout();
    void initLayout();
    void update();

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
    void showPicture(u32 index);
    void termLayout();
    void initLayout();
    void update();

    nw4r::lyt::ArcResourceAccessor* mArcResAcc;  // 0x04
    nw4r::lyt::Layout* mpLayout;                        // 0x08 "mf00_reg00_curs04"
    nw4r::lyt::AnimTransform* mAnimLoop;                // 0x0C "_roop"
    u8 mState;                                    // 0x10 0 = the loop animation runs (name-guess)
    bool mIdle;                                         // 0x11
    u8 mField12;                                  // 0x12
};

class CKizunaLine {
public:
    CKizunaLine(nw4r::lyt::ArcResourceAccessor* arcResAcc, nw4r::lyt::ArcResourceAccessor* faceArcResAcc, u8 showAll);
    virtual ~CKizunaLine();
    void initLayout();
    void update();
    void termLayout();
    void startFadeIn();
    void startFadeOut();
    bool isScaleAtEnd();
    nw4r::math::_VEC2 getScale();
    bool findSnap();
    void refreshCaptions();
    void clearCaptions();
    void stepFadeIn();
    void scroll(nw4r::math::VEC3 offset);
    bool addFaces();
    u16 findNpcByFace(const char* name);
    void startBlink();
    void stepBlinkDim();
    void stepBlinkLit();
    void endBlink();
    void setLinePictures(u32 frame);
    bool addLines();
    void stepFadeOut();

    nw4r::lyt::ArcResourceAccessor* mArcResAcc;  // 0x04 line layout archive
    nw4r::lyt::ArcResourceAccessor* mFaceArcResAcc;  // 0x08 face texture archive
    nw4r::lyt::Layout* mpLayout;                        // 0x0C "mf40_kiz_line"
    nw4r::lyt::AnimTransform* mAnimScale;               // 0x10 "mf40_kiz_line_scale1", stepped by the zoom buttons
    u8 mState;                                          // 0x14 a State
    bool mIdle;                                         // 0x15 no fade runs
    bool mReady;                                        // 0x16 every face and line is in the layout
    u8 field17;         // 0x17
    nw4r::math::VEC3 mSnapOffset;                       // 0x18 name-guess: way from the cursor to the face it is close to
    bool mOnPcBase;                                     // 0x24 name-guess: the cursor is over "pic_pcbs"
    u16 mNpcId;                                         // 0x26 row of FLD_NpcList under the cursor
    f32 field28;        // 0x28
    f32 field2C;        // 0x2C
    f32 field30;        // 0x30
    u8 mBlinkState;                                     // 0x34 a BlinkState
    u16 mBlinkNpcId;                                    // 0x36 name-guess: the one whose lines blink
    f32 mBlinkFrame;                                    // 0x38
    bool mSnapped;                                      // 0x3C name-guess: a face is close to the cursor; the sound is played once
    u8 mShowAll;                                        // 0x3D name-guess: also the face CtrlObjectParamWork::getLastTalkNpc names
    f32 mFadeFrame;                                     // 0x40 0..5

    // The states of mState. The names are name-guess.
    enum State {
        KIZUNA_LINE_STATE_WAITING = 0,
        KIZUNA_LINE_STATE_OPENING = 1,
        KIZUNA_LINE_STATE_OPEN = 2,
        KIZUNA_LINE_STATE_CLOSING = 3,
        KIZUNA_LINE_STATE_CLOSED = 4
    };

    // The lines of the selected character blink between two pictures. The names are name-guess.
    enum BlinkState {
        KIZUNA_BLINK_NONE = 0,
        KIZUNA_BLINK_DIM = 1,
        KIZUNA_BLINK_LIT = 2,
        KIZUNA_BLINK_END = 3
    };
};

class CKizunaInfo {
public:
    CKizunaInfo(nw4r::lyt::ArcResourceAccessor* accessor);
    virtual ~CKizunaInfo();
    void initLayout();
    void update();
    void termLayout();
    void startOpen();
    void startClose();
    void stepOpening();
    void stepOpeningInfo();
    void stepClosingInfo();
    void stepClosing();
    void showNpc(u16 npcId);

    nw4r::lyt::ArcResourceAccessor* mArcResAcc;  // 0x04
    nw4r::lyt::Layout* mpLayout;                        // 0x08 "mf40_kiz_win"
    nw4r::lyt::AnimTransform* mAnimIn;                  // 0x0C "_in"
    nw4r::lyt::AnimTransform* mAnimInfoIn;              // 0x10 "_info_in"
    u8 mState;                                          // 0x14 a State
    bool mIdle;                                         // 0x15 no animation runs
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
    CKizunagram(int showAll);
    virtual ~CKizunagram();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    bool isReady();
    u8 getHelpRow();
    void open();
    bool isIdle();
    void onConfirm();
    bool isBusy();
    bool isOnParty();
    void close(int playSound);
    void toggleInfo();
    void scaleOn();
    void scaleBack();
    void moveUp();
    void moveDown();
    void moveLeft();
    void moveRight();
    void updateSnap();
    void load();
    void unload();
    void stateOpeningInfo();
    void stateOpeningLine();
    void stateClosingInfo();
    void stateClosingLine();
    void stateMoving();
    void startSnap();
    void stepSnap();
    void buildLine();
    void refreshCursor();

    u32 pad_04;                        // 0x04
    CLayoutRegion mMemRegion;                           // 0x08 layout objects
    CLayoutRegion mFaceMemRegion;                       // 0x18 objects of the face archive
    CFileHandle* mArcFile;              // 0x28 Kizunagram.arc
    CFileHandle* mFaceFile;              // 0x2C KizunaFaceData.arc
    nw4r::lyt::ArcResourceAccessor* mArcResAcc;  // 0x30
    nw4r::lyt::ArcResourceAccessor* mFaceArcResAcc;  // 0x34
    bool mLoaded;                                       // 0x38
    u8 mState;                                          // 0x39 a State
    u8 mMoveState;                                      // 0x3A name-guess: a MoveState
    bool mReady;                                        // 0x3B
    bool mIdle;                                         // 0x3C no opening, closing or move runs
    f32 mMoveStepX;                                     // 0x40 name-guess
    f32 mMoveStepY;                                     // 0x44 name-guess
    f32 mMoveFrames;                                    // 0x48 name-guess: steps left of a move
    CKizunaInfo mInfo;                 // 0x4C
    CKizunaLine mLine;                 // 0x68
    CKizunaCur mCur;                   // 0xAC
    CKizunaRadar mRadar;               // 0xC0
    u8 fieldDC;                        // 0xDC
    bool mShowInfo;                                     // 0xDD toggled by toggleInfo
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

// Colours of the background by town; two maps have their own.
extern CColorS10 kizunaBgColorTown1Black;
extern CColorS10 kizunaBgColorTown1White;
extern CColorS10 kizunaBgColorTown2Black;
extern CColorS10 kizunaBgColorTown2White;
extern CColorS10 kizunaBgColorTown3Black;
extern CColorS10 kizunaBgColorTown3White;
extern CColorS10 kizunaBgColorTown4Black;
extern CColorS10 kizunaBgColorTown4White;
extern CColorS10 kizunaBgColorTown5Black;
extern CColorS10 kizunaBgColorTown5White;
extern CColorS10 kizunaBgColorMap25Black;
extern CColorS10 kizunaBgColorMap25White;
extern CColorS10 kizunaBgColorMap26Black;
extern CColorS10 kizunaBgColorMap26White;


// Rows that addFaces and addLines have reached; they go on in the next frame.
extern u16 sKizunaFaceRow;
extern u16 sKizunaLineRow;
