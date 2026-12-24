#pragma once

#include "kyoshin/cf/IFlagEvent.hpp"
#include "kyoshin/menu/CMenuArtsSelectApi.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/work.hpp"
#include "monolib/util/reslist.hpp"

#include <nw4r/lyt.h>
#include <nw4r/ut/ut_PackedFont.h>
#include <types.h>
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/cf/CItem.hpp"



int CMainMenu_IsOpen();  // matches CTaskGame.hpp
u32 GetItemMulti_IsActiveFlag();  // canonical u32 form (per CMenuGetItemMulti.cpp def / CVision.hpp)
class CSysWinBuff;
#include "kyoshin/cf/CtrlRemoteApi.hpp"      // resource getter (CMiniMap.cpp)
bool hasQuestWindow();                    // close-quest-menu gate (CQuestWindow.cpp)
extern const char lbl_8066DCF8[4];  // empty glyph-group string (CDeviceFontInfoExt.cpp)
// C-library delete operators (flat retail symbols; shared runtime helpers).
// Canonical void-return form - MUST match the ~100 other __dl__FPv decls
// (mixed void*/void spellings trip MWCC 10505 when headers co-occur).
#include <stdio.h>
// Memory-handle getter for the ctor's node-pool allocation (CUIWindowManager.hpp).
class CScn;

// One UI request that has to wait until no other window is open.
struct CUICfRequest {
    // The kinds are sorted in this order, so a lower one is shown first.
    enum Kind {
        KIND_PT_CHANGE_NOTICE = 0,
        KIND_TUTORIAL = 1,  // mTutorialId
        KIND_ITEM_IDS = 2,  // mItemIds
        KIND_ITEMS = 3,     // mItems
        KIND_QUEST = 4,     // mQuest
        KIND_MESSAGE = 5,   // mText
        KIND_MESSAGE_2 = 6, // mText and mText2
        KIND_NONE = 7
    };

    // Arguments of the quest window; copied as one 4-byte block.
    struct Quest {
        u16 id;
        u8 state;
    };
    struct Text {
        char mString[0x40];
    };

    CUICfRequest() {
        mKind = KIND_NONE;
        mTutorialId = 0;
        mItems.mCount = 0;
        mItemIds[0] = 0;
        mItemIds[1] = 0;
        mItemIds[2] = 0;
        mItemIds[3] = 0;
        mItemIds[4] = 0;
        mQuest.id = 0;
        mQuest.state = 0;
        mText.mString[0] = 0;
        mText2.mString[0] = 0;
    }
    CUICfRequest(const CUICfRequest& other);

    u8 mKind;          // 0x000
    u8 mTutorialId;    // 0x001
    CItemFour mItems;  // 0x004
    u16 mItemIds[5];   // 0x0D8
    Quest mQuest;      // 0x0E2
    Text mText;        // 0x0E6
    Text mText2;       // 0x126
}; // size: 0x168

// name-guess: the waiting UI requests of the manager. The script command
// isPrioReq asks whether there is one.
struct CUICfRequestList {
    ~CUICfRequestList();
    void Reset() {
        for (u8 i = 0; i < 8; i++) {
            CUICfRequest& request = mRequests[i];
            request = CUICfRequest();
        }
    }
    bool hasQuest() const;
    int isBusy();

    void openNext();
    // Each returns 1 when the window has to wait, and 0 when it can open now.
    int addPTChangeNotice();
    int addTutorial(u8 id);
    int addItems(CItemFour* items);
    int addItemIds(u16 id1, u16 id2, u16 id3, u16 id4, u16 id5);
    int addQuest(u16 id, u32 state);
    int addMessage(const char* text);
    int addMessage(const char* text, const char* text2);
    void sortByKind();
    void moveFreeToEnd();

    CUICfRequest mRequests[8]; // 0x000
    u8 mKeepOrder;             // 0xB40 - new requests are not sorted by kind
}; // size: 0xB44

class IUICf;

class CMainMenu;
class CMenuArtsSet;
class CMenuBattleMode;
class CMenuCollepedia;
class CMenuEnemyState;
class CMenuFade;
class CMenuGCItem;
class CMenuGameClear;
class CMenuGetItem;
class CMenuItem;
class CMenuKeyAssign;
class CMenuKizunaTalkList;
class CMenuKizunagram;
class CMenuLvUp;
class CMenuMakeCrystal;
class CMenuMapSelect;
class CMenuMapSelectSC;
class CMenuMiniMap2;
class CMenuOption;
class CMenuPTState;
class CMenuPassiveSkill;
class CMenuPause;
class CMenuPlayAward;
class CMenuQuestLog;
class CMenuSave;
class CMenuShopBuy;
class CMenuShopSell;
class CMenuSkipTimer;
class CMenuSymbolMark;
class CMenuTutorial;
class CMenuTutorialList;
class CMenuZeal;

class CUICfManager : public CTTask<CUICfManager>, public IWorkEvent, public cf::IFlagEvent {
public:
    // Retail instantiates CTTask<CUICfManager::CTest> too (Move/Draw/dtor
    // at the 30-char mangling); the bodies match CTTask<CUICfManager>.
    class CTest : public CTTask<CTest> {
    public:
        virtual void Init() {}
        virtual void Term() {}
        virtual void Move() {}
        virtual void Draw() {}
    };

    static CUICfManager* spInstance;

    static CUICfManager* getInstance() {
        return spInstance;
    }
    static CUICfManager* create(CProcess* pParent, CScnNw4r* pScene, mtl::ALLOC_HANDLE mHandle);

    virtual void Init();
    virtual void Term();
    virtual void Move();
    // Overrides of the secondary bases; retail appends their primary slots
    // after the sub-vtables in this order.
    virtual bool OnFileEvent(CEventFile* pEventFile);
    virtual void FlagEvent1(int id, int a1, int a2);

    void MoveWaitFile();
    void MoveIdle();
    int checkMenuOpenGate();
    int isWorldMapBusy();

    u16 getFlags() const { return mFlags; }

    // Each creates its menu and puts it in the menu list. All of them do
    // nothing while there is no manager or the menu cannot open.
    static CMenuKeyAssign* queueKeyAssignMenu();
    static CMenuSymbolMark* queueSymbolMarkMenu();
    static CMenuBattleMode* queueBattleModeMenu();
    static CMenuLvUp* queueLvUpMenu();
    static CMainMenu* queueMainMenu();
    static CMenuMiniMap2* queueMiniMap();
    static CMenuQuestLog* queueQuestLogMenu(u32 arg);
    static int requestHudMenus();
    static CMenuEnemyState* queueEnemyStateMenu();
    static CMenuSkipTimer* queueSkipTimerMenu();
    static CMenuItem* queueItemMenu();
    static CMenuItem* queueItemMenu(u32 category, CScn* scene, u32 loadBdatFiles);
    static CMenuZeal* queueZealMenu(u32 param, f32 value);
    static CMenuShopBuy* queueShopBuyMenu(u32 param);
    static CMenuShopSell* queueShopSellMenu();
    static CMenuPTState* queuePTStateMenu();
    static CMenuMakeCrystal* queueMakeCrystalMenu();
    static CMenuArtsSet* queueArtsSetMenu();
    static CMenuMapSelect* queueMapSelectMenu();
    static CMenuMapSelectSC* queueMapSelectSCMenu();
    static CMenuPause* queuePauseMenu();
    static CMenuCollepedia* queueCollepediaMenu();
    static CMenuKizunagram* queueKizunagramMenu(u32 arg);
    static CMenuPassiveSkill* queuePassiveSkillMenu();
    static CMenuPlayAward* queuePlayAwardMenu();
    static CMenuKizunaTalkList* queueKizunaTalkListMenu();
    static CMenuSave* queueSaveMenu(bool arg0, bool arg1);
    static CMenuSave* openSaveMenu();
    static CMenuTutorial* queueTutorialMenu(u32 id, CScn* scene, u32 keepSlot);
    static CMenuOption* queueOptionMenu(u32 arg);
    static CMenuTutorialList* queueTutorialListMenu(u32 arg);
    static CMenuGameClear* queueGameClearMenu();
    static CMenuGCItem* queueGCItemMenu(u32 arg);
    static CMenuGetItem* queueGetItemMenu(u32 arg);
    static CMenuGetItem* queueGetItemTextMenu(const char* text);
    static CMenuGetItem* queueGetItemMultiMenu(u32 arg);
    static CMenuFade* queueFadeMenu(s32 state, s32 dir, f32 wait, f32 fadeIn, f32 fadeOut);
    static void startMapSelectWait();
    static void closeAll(int value);
    static int requestPTChangeNotice();
    static int requestItems(CItemFour* src);
    static int requestItemIds(u16 a1, u16 a2, u16 a3, u16 a4, u16 a5);
    static int requestQuest(u16 id, u32 state);
    static int requestMessage(const char* str);
    static int requestMessage(const char* str1, const char* str2);
    static int isPrioReq();
    static bool hasQuestRequest();
    static void setKeepRequestOrder(u8 value);

    // What to create once the layout archive is there.
    enum Flags {
        FLAG_MAIN_MENU = 0x1,
        FLAG_MINI_MAP = 0x2,
        FLAG_HUD = 0x4, // all of the following
        FLAG_KEY_ASSIGN = 0x8,
        FLAG_ENEMY_STATE = 0x10,
        FLAG_SYMBOL_MARK = 0x20,
        FLAG_BATTLE_MODE = 0x40,
        FLAG_LV_UP = 0x80
    };

    // 0x054-0x058 IWorkEvent
    // 0x058-0x05C cf::IFlagEvent
    nw4r::lyt::ArcResourceAccessor* mArcResourceAccessor; // 0x05C
    nw4r::ut::PackedFont mBattleFont01;                  // 0x060
    nw4r::ut::PackedFont mBattleFont02;                  // 0x09C
    nw4r::ut::PackedFont mBattleFont03;                  // 0x0D8
    CFileHandle* mFileHandle;                            // 0x114
    mtl::ALLOC_HANDLE mAllocHandle;                      // 0x118
    CScn* mScene;                                        // 0x11C
    u32 mMapSelectWait;                                  // 0x120 - frames until the map menu may open
    reslist<IUICf*> mMenuList;                           // 0x124
    CProcess* mMenuParent;                               // 0x144 - parent task of the menus
    u8 mRemoveAll;                                       // 0x148 - remove every menu
    u8 mCloseAll;                                        // 0x149 - ask every menu to close
    CUICfRequestList mRequestList;                       // 0x14C
    u16 mFlags;                                          // 0xC90 - Flags

    CUICfManager(CScnNw4r* pScene, mtl::ALLOC_HANDLE mHandle);
    virtual ~CUICfManager();
}; // size = 0xC94
