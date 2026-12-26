#pragma once

#include <types.h>
#include <nw4r/lyt.h>
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/CSysWin.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CEventFile.hpp"

class CFileHandle;

// The cursor on a row.
class CCur19 : public CBaseCur {
public:
    CCur19(nw4r::lyt::ArcResourceAccessor* = nullptr);
    ~CCur19();
    virtual void initLayout();
    void showPaneA();
    void showPaneB();
    virtual void checkDeactivate();
};

// The list of settings in the option menu.
class COption : public IWorkEvent {
public:
    COption(u8 kind);
    virtual ~COption();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    void rebuildWidgets();
    void tickState();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void teardown();
    bool isWindowReady();
    int getLiveFlag();
    int getConfirmGate();
    int getSecondConfirm();
    void cursorUp();
    void cursorDown();
    void pageUp();
    void pageDown();
    void beginScrollSetup();
    void confirmSelection();
    void handleLeft();
    void handleRightAccept(int accept);
    void openConfigDialog();
    int getNavCode();
    void stepOpenA();
    void stepOpenB();
    void stepCloseA();
    void stepCloseB();
    void stepConfirmDirty();
    void tickConfigSync();
    void stepOpenConfigDialog();
    void stepApplyConfig();
    void syncConfigAndRefresh();
    void refreshRows();
    u16 readConfigCell(u8 row);
    u16 readCurrentConfigCell();
    void writeConfigCell(u8 value);
    int getCellMax();
    void configIncrement();
    void configDecrement();
    void bindOpenAnim();
    void bindInfoAnim();
    void refreshCursorPanes();
    bool isConfigDirty();

    CLayoutRegion mMemRegion;                  // 0x04
    CFileHandle* mFileHandle;                      // 0x14
    nw4r::lyt::ArcResourceAccessor* mArcAccessor;  // 0x18
    nw4r::lyt::Layout* mLayout;                    // 0x1C
    nw4r::lyt::AnimTransform* mAnimTransA;         // 0x20
    nw4r::lyt::AnimTransform* mAnimTransB;         // 0x24
    u8 mIsLoaded;                                  // 0x28 - layout loaded (gates tickState/draw)
    u8 mState;                                     // 0x29
    bool mIsReady;                                 // 0x2A - ready flag (isWindowReady)
    u8 mLiveFlag;                                  // 0x2B
    s8 mRowTop;                                    // 0x2C
    s8 mRow;                                       // 0x2D
    u8 mIsEditing;                                 // 0x2E - editing current cell (vs row navigation)
    u8 mSavedCellValue;                            // 0x2F - cell value saved on entering edit mode // name-guess
    u8 mConfirmGate;                               // 0x30
    s8 mDialogChoice;                              // 0x31 - dialog choice (0/1)
    u8 mSecondConfirm;                             // 0x32
    u8 mDialogAccepted;                            // 0x33 - dialog accepted via right/accept // name-guess
    u8 mKind;                                      // 0x34 - window kind (ctor arg)
    CScrollBar mScrollBar;                         // 0x38
    CCur18 mListCur;                               // 0x78 - on the options; name-guess
    CCur19 mEditCur;                               // 0x90 - on the option being changed; name-guess
    CSysWin mSysWin;                               // 0xA8
    CCur18 mDialogCur;                             // 0xE4 - in the dialog; name-guess
    s32 mSyncState;                                // 0xFC - config-sync sub-state (tickConfigSync)
    u32 field_0x100;                               // 0x100

    // Rows of the screen, each named after the setting it changes (name-guess)
    enum Row {
        OPTION_ROW_VOICE_LANGUAGE = 0,
        OPTION_ROW_BRIGHTNESS = 1,
        OPTION_ROW_SHOW_KEY_ASSIGN = 2,
        OPTION_ROW_SHOW_ARTS_HELP = 3,
        OPTION_ROW_SHOW_ENEMY_ICON = 4,
        OPTION_ROW_BUFF_HELP_ONCE = 5,
        OPTION_ROW_SHOW_BATTLE_TELOP = 6,
        OPTION_ROW_SHOW_SYMBOL_MARK = 7,
        OPTION_ROW_CAMERA_DIR_Y = 8,
        OPTION_ROW_CAMERA_DIR_X = 9,
        OPTION_ROW_CAMERA_SPEED_Y = 10,
        OPTION_ROW_CAMERA_SPEED_X = 11,
        OPTION_ROW_CAMERA_ZOOM_SPEED = 12,
        OPTION_ROW_CAMERA_HEIGHT = 13,
        OPTION_ROW_CAMERA_SLOPE = 14,
        OPTION_ROW_CAMERA_TARGET = 15,
        OPTION_ROW_SHOW_MINI_MAP = 16,
        OPTION_ROW_ROTATE_MINI_MAP = 17,
        OPTION_ROW_TALK_VOICE_WAIT = 18,
        OPTION_ROW_SHOW_SUBTITLE = 19,
        OPTION_ROW_INSTANT_TALK_TEXT = 20
    };

    enum State {
        OPTION_STATE_IDLE = 0,
        OPTION_STATE_OPEN_A = 1,
        OPTION_STATE_OPEN_B = 2,
        OPTION_STATE_ACTIVE = 3,
        OPTION_STATE_CLOSE_A = 4,
        OPTION_STATE_CLOSE_B = 5,
        OPTION_STATE_CONFIRM_DIRTY = 6,
        OPTION_STATE_SYNC_CONFIG = 7,
        OPTION_STATE_OPEN_CONFIG_DIALOG = 8,
        OPTION_STATE_CONFIG_DIALOG = 9,
        OPTION_STATE_APPLY_CONFIG = 10
    };
};
