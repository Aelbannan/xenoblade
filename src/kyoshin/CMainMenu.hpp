#pragma once

class CMainMenu;

#include <types.h>

#include "kyoshin/IUICf.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/lib/CLayoutRegion.hpp"

class CFileHandle;
class CProcess;

namespace nw4r { namespace lyt {
class Layout;
class ArcResourceAccessor;
class AnimTransform;
} }
namespace nw4r { namespace math { struct VEC3; } }

class CBaseCur;
class CSubCur;
class CEventFile;
class CFileHandle;

// The cursor on the seven icons; only its pane "txt_cursor" moves.
class CMainCur : public CBaseCur {
public:
    CMainCur(nw4r::lyt::ArcResourceAccessor* arcResAcc = nullptr) : CBaseCur(arcResAcc) {}
    ~CMainCur();
    virtual void initLayout();
    virtual void setRootPaneTranslate(const nw4r::math::VEC3* pos);
};

// The row of icons that opens the other menus.
class CMainMenu : public IUICf, public IWorkEvent, public IScnRender {
public:
    CMainMenu(CScn* scene);
    virtual ~CMainMenu();
    virtual void Init();
    virtual void Term();
    virtual void cbRenderBefore(CScn* scene);
    virtual bool OnFileEvent(CEventFile* pEventFile);

    static CMainMenu* create(CProcess* parent, CScn* scene);
    static CMainMenu* sInstance;

    void moveWaitLoad();
    void moveMain();
    static bool isAnyMenuOpen();
    // The menus call this when they close.
    void requestClose();

    CLayoutRegion mMemRegion;              // 0x60
    CScn* mScene; // 0x70
    CFileHandle* mArcFile; // 0x74 MainMenu.arc
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // 0x78
    nw4r::lyt::Layout* mpLayout; // 0x7C
    nw4r::lyt::AnimTransform* mAnimIn; // 0x80
    nw4r::lyt::AnimTransform* mAnimOut; // 0x84
    nw4r::lyt::AnimTransform* mAnimSubIn; // 0x88
    nw4r::lyt::AnimTransform* mAnimSubOut; // 0x8C
    CMainCur mMainCur;                         // 0x90
    CSubCur mSubCur;                           // 0xA8
    // mCursor (name-guess): MAP and PARTY open a screen, the others a page of entries
    enum Entry {
        MAIN_MENU_ENTRY_MAP = 0,
        MAIN_MENU_ENTRY_ITEM = 1,
        MAIN_MENU_ENTRY_ARTS = 2,
        MAIN_MENU_ENTRY_PARTY = 3,
        MAIN_MENU_ENTRY_RECORD = 4,
        MAIN_MENU_ENTRY_OTHER = 5,
        MAIN_MENU_ENTRY_SYSTEM = 6
    };

    // The entries of the pages, values of mSubCursor.
    enum ItemEntry { ITEM_ENTRY_ITEMS, ITEM_ENTRY_MAKE_CRYSTAL, ITEM_ENTRY_COLLEPEDIA }; // name-guess
    enum ArtsEntry { ARTS_ENTRY_ARTS, ARTS_ENTRY_PASSIVE_SKILLS }; // name-guess
    enum RecordEntry { RECORD_ENTRY_QUEST_LOG, RECORD_ENTRY_KIZUNAGRAM, RECORD_ENTRY_KIZUNA_TALKS, RECORD_ENTRY_PLAY_AWARDS }; // name-guess
    enum OtherEntry { OTHER_ENTRY_SKIP_TIMER, OTHER_ENTRY_TUTORIALS }; // name-guess
    enum SystemEntry { SYSTEM_ENTRY_SAVE, SYSTEM_ENTRY_LOAD, SYSTEM_ENTRY_OPTIONS }; // name-guess

    s32 mCursor; // 0xC0 an Entry
    s32 mSubCursor; // 0xC4 entry of the open page (ItemEntry and so on). name-guess
    u8 mItemLocked[7]; // 0xC8 - main entries that cannot be opened. name-guess
    u8 mSubItemLocked[14]; // 0xCF - sub entries, all pages in a row (3, 2, 4, 2, 3). name-guess
    s32 mState; // 0xE0 State
    // mState. name-guess
    enum State {
        MAIN_MENU_STATE_OPEN = 0,
        MAIN_MENU_STATE_IN = 1,
        MAIN_MENU_STATE_SELECT = 2,
        MAIN_MENU_STATE_OUT = 3,
        MAIN_MENU_STATE_OPEN_SCREEN = 4,
        MAIN_MENU_STATE_SUB_IN = 5,
        MAIN_MENU_STATE_SUB_SELECT = 6,
        MAIN_MENU_STATE_SUB_OUT = 7,
        MAIN_MENU_STATE_OPEN_SUB_SCREEN = 8
    };

    // name-guess: only inlined copies are left; the order of the strings and constants puts the bodies before moveMain
    // and before handleInput.
    void updateText(int id);
    void updateMainText();
    void updateMainCursor();
    void updateSubCursor();
    void handleInput();
    void stepSubIn();
    void handleSubInput();
    void openSubScreen();
    bool isMenuForbidden();
    void updateLocks();

    static CMainMenu* getInstance();
    static bool isOpen();
    static bool isAnyScreenOpen();
};
