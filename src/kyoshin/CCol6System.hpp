#pragma once

#include <stdio.h>
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CUIWindowManager.hpp"

#include "kyoshin/IUIWindow.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include <types.h>
#include "kyoshin/CSysWin.hpp"
#include "monolib/work/CProcess.hpp"
#include "kyoshin/CCol6CheckBat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/CBaseCur.hpp"

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/math/CVec3.hpp"

#include <nw4r/lyt.h>
#include "monolib/device/CDeviceFont.hpp"
#include <revolution/GX.h>

#include "monolib/scn/CScn.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

// Hints for the reconstruction of Colony 6: a list of the rows of CL6_hintlist that
// the current state of the colony has unlocked.
class CCol6Hint : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    static CCol6Hint* sInstance;

    CCol6Hint(CScn* scene);
    static CCol6Hint* Create(CProcess* parent, CScn* scene);
    void Init();
    void Term();
    void Move();
    virtual void cbRenderBefore(CScn* scene);
    virtual bool OnFileEvent(CEventFile* event);
    virtual ~CCol6Hint();

    void setupLayout();
    void input();
    void selectLast();
    void updateList();
    void updateCursor();

    enum State {
        STATE_START,
        STATE_OPENING,
        STATE_LIST_OPENING,
        STATE_LIST,
        STATE_LIST_CLOSING,
        STATE_CLOSING
    };

    static const int ROWS_PER_PAGE = 5;

    /* 0x74 */ CLayoutRegion mMemRegion;
    /* 0x84 */ CScn* mScene;
    /* 0x88 */ CFileHandle* mFileHandle;
    /* 0x8C */ nw4r::lyt::ArcResourceAccessor* mArcAccessor;
    /* 0x90 */ nw4r::lyt::AnimTransform* mAnimIn;
    /* 0x94 */ nw4r::lyt::AnimTransform* mAnimInfoIn;
    /* 0x98 */ u8 mIsLoaded;
    /* 0x99 */ u8 mState;
    /* 0x9C */ s32 mHintIds[0x20];  // rows of CL6_hintlist, 0 at the end
    /* 0x11C */ s32 mHintCount;     // with the closing entry at the end of the list
    /* 0x120 */ s8 mCursorRow;      // row of the cursor on the page
    /* 0x121 */ s8 mTopRow;         // entry shown in the first row
    /* 0x124 */ CCur18 mCursor;
    /* 0x13C */ CScrollBar mScrollBar;
};

struct CCol6CameraPoint {
    CCol6CameraPoint();

    /* 0x00 */ ml::CVec3 mPos;
    /* 0x0C */ ml::CVec3 mRot;
};

// One camera move of the scene that shows what was rebuilt (name-guess): from the
// start to the end in the given number of frames.
struct CCol6CameraMove {
    CCol6CameraMove();

    /* 0x00 */ CCol6CameraPoint mStart;
    /* 0x18 */ CCol6CameraPoint mEnd;
    /* 0x30 */ f32 mFrames;
    /* 0x34 */ u8 mKey;
};

struct CCol6Scene {
    CCol6Scene() {}
    void load(u32 row);
    void loadMove1(u32 row);
    void loadMove2(u32 row);

    /* 0x00 */ CCol6CameraMove mMove1;
    /* 0x38 */ CCol6CameraMove mMove2;
};

// Reconstruction of Colony 6. The player gives money and materials to raise one of four
// categories by a level. The colony gains development points and room for people, a
// scene shows the change, and rewards and battles follow.
class CCol6System : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    static CCol6System* sInstance;

    CCol6System(CScn* scene);
    static CCol6System* Create(CProcess* parent, CScn* scene);
    void Init();
    void Term();
    void Move();
    virtual void cbRenderBefore(CScn* scene);
    virtual bool OnFileEvent(CEventFile* event);
    virtual ~CCol6System();

    void setupLayout();
    void updateSummary();
    void updateCategory(s32 category);
    void clearMoney();
    void payMaterials(s32 category);
    bool canPayMaterials();

    void placeCursor();
    void showCursor(CCur18& cursor);
    void inputMenu();
    void inputCategory();
    void inputConfirm();

    void rebuild();
    void startLevelScene();
    void playMoveStart(CCol6CameraMove& move);
    void playMoveEnd(CCol6CameraMove& move);

    void openMessage(char* text);
    void closeMessageOnButton();
    void fadeOut();
    void showResult();
    void checkLevel();
    void showLevelMessage();
    void checkLevelReward();
    void giveLevelReward();
    void checkCategoryReward();
    void checkFinalReward();
    void finishRewards();

    static void clearInstances();
    // the development points reach the next battle
    static bool isBattleDue();
    // marks the battle as fought, CCol6CheckBat announces it
    static void reserveBattle();

    enum State {
        STATE_START = 0,
        STATE_OPENING = 1,
        STATE_MENU_OPENING = 2,
        STATE_MENU = 3,
        STATE_MENU_CLOSING = 4,
        STATE_CLOSING = 5,
        STATE_CATEGORY_OPENING = 6,
        STATE_CATEGORY = 7,
        STATE_CATEGORY_END = 8,
        STATE_CATEGORY_CLOSING = 9,
        STATE_CONFIRM_OPENING = 10,
        STATE_CONFIRM = 11,
        STATE_CONFIRM_CLOSING = 12,
        STATE_REBUILD = 13,
        STATE_END = 14,
        STATE_REBUILD_SOUND = 15,
        STATE_REBUILD_MOVE1 = 16,
        STATE_REBUILD_FADE = 17,
        STATE_REBUILD_MOVE2 = 18,
        STATE_REBUILD_MOVE2_END = 19,
        STATE_REBUILD_RESULT = 20,
        STATE_FADE_OUT = 21,
        STATE_LEVEL_START = 22,
        STATE_LEVEL_MOVE1 = 23,
        STATE_LEVEL_FADE = 24,
        STATE_LEVEL_MOVE2 = 25,
        STATE_LEVEL_MOVE2_END = 26,
        STATE_LEVEL_RESULT = 27,
        STATE_REBUILD_MESSAGE = 28,
        STATE_FULL_MESSAGE = 29,
        STATE_LEVEL_MESSAGE = 32,
        STATE_LEVEL_REWARD_MESSAGE = 33,
        STATE_LEVEL_REWARD = 34,
        STATE_CATEGORY_REWARD_MESSAGE = 35,
        STATE_CATEGORY_REWARD = 36,
        STATE_FINAL_REWARD_MESSAGE = 37,
        STATE_FINAL_REWARD = 38,
        // name-guess: two messages, one after the other, before the screen closes. Nothing enters the first.
        STATE_END_MESSAGE1 = 39,
        STATE_END_MESSAGE2 = 40
    };

    // The rows of the category list
    static const int CATEGORY_COUNT = 4;
    static const int MAX_LEVEL = 5;
    static const int MATERIAL_COUNT = 5;

    /* 0x74 */ CLayoutRegion mMemRegion;
    /* 0x84 */ CScn* mScn;
    /* 0x88 */ CFileHandle* mFileHandle;
    /* 0x8C */ nw4r::lyt::ArcResourceAccessor* mArcAccessor;
    /* 0x90 */ nw4r::lyt::AnimTransform* mAnimIn;
    /* 0x94 */ nw4r::lyt::AnimTransform* mAnimInfoIn;
    /* 0x98 */ nw4r::lyt::AnimTransform* mAnimNext;
    /* 0x9C */ nw4r::lyt::AnimTransform* mAnimOut;
    /* 0xA0 */ u8 mIsLoaded;
    /* 0xA1 */ u8 mIsScene;         // only the message window is drawn
    /* 0xA2 */ u16 mSoundId;        // sound of the rebuilding, the scene starts after it
    /* 0xA4 */ u8 mState;
    /* 0xA5 */ s8 mCursorRow;       // row of the menu or category under the cursor
    /* 0xA6 */ s8 mConfirmRow;      // answer in the confirm window: 0 is yes
    /* 0xA8 */ CCur18 mCursor;
    /* 0xC0 */ CCur18 mConfirmCursor;
    /* 0xD8 */ CSysWin mConfirmWin;
    /* 0x114 */ CSysWin mMessageWin;
    /* 0x150 */ CCol6Scene mScene;
    /* 0x1C0 */ u8 pad_1C0[0x80];
};

#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
