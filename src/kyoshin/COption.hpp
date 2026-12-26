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
    void showLeftArrow();
    void showRightArrow();
    virtual void checkDeactivate();
};

// The list of settings in the option menu.
class COption : public IWorkEvent {
public:
    COption(u8 kind);
    virtual ~COption();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    void load();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void teardown();
    bool isReady();
    bool isIdle();
    bool isFinished();
    bool isMainMenuClosing();
    void cursorUp();
    void cursorDown();
    void cursorLeft();
    void cursorRight();
    void open();
    void close();
    void confirm();
    void cancel(int closeMainMenu);
    void openResetDialog();
    int getHelpRow();
    void stepIn();
    void stepInfoIn();
    void stepInfoOut();
    void stepOut();
    void stepSaveDialogIn();
    void stepSaveDialogOut();
    void stepResetDialogIn();
    void stepResetDialogOut();
    void loadConfig();
    void refreshRows();
    u16 getSetting(u8 row);
    u16 getCurrentSetting();
    void setCurrentSetting(u8 value);
    int getChoiceCount();
    void nextChoice();
    void previousChoice();
    void bindInAnim();
    void bindInfoAnim();
    void placeCursor();
    bool isConfigChanged();

    CLayoutRegion mMemRegion;                  // 0x04
    CFileHandle* mFileHandle;                      // 0x14
    nw4r::lyt::ArcResourceAccessor* mArcAccessor;  // 0x18
    nw4r::lyt::Layout* mLayout;                    // 0x1C
    nw4r::lyt::AnimTransform* mAnimIn;         // 0x20
    nw4r::lyt::AnimTransform* mAnimInfoIn;         // 0x24
    bool mIsLoaded;                                // 0x28 the layout is there
    u8 mState;                                     // 0x29
    bool mIsReady;                                 // 0x2A
    bool mIsIdle;                                  // 0x2B no animation runs, the menu may go on. name-guess
    s8 mCursorRow;                                 // 0x2C row of the list under the cursor, 0-6. name-guess
    s8 mTopRow;                                    // 0x2D first visible option, 0-14. name-guess
    bool mIsEditing;                               // 0x2E left and right change the setting under the cursor
    u8 mSavedSetting;                              // 0x2F the setting before it is changed; never read. name-guess
    bool mIsFinished;                              // 0x30 the player leaves the options. name-guess
    s8 mDialogChoice;                              // 0x31 answer in the dialog, 0 yes and 1 no
    bool mCloseMainMenu;                           // 0x32 the main menu closes with them. name-guess
    bool mDialogCancelled;                          // 0x33 - the question was closed with the cancel button
    u8 mKind;                                      // 0x34 passed to the constructor; the question whether to save has another text if not 0
    CScrollBar mScrollBar;                         // 0x38
    CCur18 mListCur;                               // 0x78 - on the options; name-guess
    CCur19 mEditCur;                               // 0x90 - on the option being changed; name-guess
    CSysWin mSysWin;                               // 0xA8
    CCur18 mDialogCur;                             // 0xE4 - in the dialog; name-guess
    s32 mSyncState;                                // 0xFC step of stepSaveDialogOut: 0 takes the settings, 1 waits for the voice files, 2 for the dialog. name-guess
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
        OPTION_STATE_CLOSED = 0,
        OPTION_STATE_IN = 1,
        OPTION_STATE_INFO_IN = 2,
        OPTION_STATE_OPEN = 3,
        OPTION_STATE_INFO_OUT = 4,
        OPTION_STATE_OUT = 5,
        OPTION_STATE_SAVE_DIALOG_IN = 6,
        OPTION_STATE_SAVE_DIALOG_OUT = 7,
        OPTION_STATE_RESET_DIALOG_IN = 8,
        OPTION_STATE_RESET_DIALOG = 9,
        OPTION_STATE_RESET_DIALOG_OUT = 10
    };
};
