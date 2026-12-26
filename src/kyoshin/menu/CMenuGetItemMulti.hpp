#pragma once

#include <types.h>
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include <revolution/gx/GXTypes.h>

#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

namespace nw4r {
namespace lyt {
class AnimTransform;
class Layout;
class DrawInfo;
}
}

// name-guess
struct CMenuGetItemColor : GXColorS10 {
    CMenuGetItemColor(s16 _r, s16 _g, s16 _b, s16 _a) {
        a = _a;
        b = _b;
        g = _g;
        r = _r;
    }
    CMenuGetItemColor& operator=(const GXColorS10& rhs) {
        GXColorS10::operator=(rhs);
        return *this;
    }
};

class CFileHandle;
class CScn;

class CEventFile;

class CMenuGetItemMulti : public IUIWindow,
                          public IWorkEvent,
                          public IScnRender {
public:
    CMenuGetItemMulti(CScn* scn, u32 item0, u32 item1, u32 item2, u32 item3,
                      bool hasItemData, bool pauseItemMenu, bool hasSpecialItem);
    CMenuGetItemMulti(CScn* scn, const CItemFour& items);
    virtual ~CMenuGetItemMulti();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    virtual bool OnFileEvent(CEventFile* pEvent);

    void SetCursorToSelection();
    void SetCursorToWindowPane();
    void FitPanes();
    void RefreshList();
    void ShowDetail(u16 itemId, CItemData* data);
    void ClearRanks();
    void ShowEquipped(u16 itemId, CItemData* data);
    void ShowEntryDetailPanes(u16 itemId, CItemData* data);
    void ShowItemRank(u16 itemId, CItemData* data);
    void ShowIdCategoryPanes(u16 itemId);
    void FillEntryRankPane(CItemData* data);
    void ShowCat13(u16 itemId);
    void FillRankSlots(u16 itemId, CItemData* data);
    void HandlePad();
    void PruneEntries();
    void HandleWindowPadAuto();
    void HandleWindowPadOnce();
    void SetPicture(const char* paneName, const char* textureName);
    void SelectNextAnswer();
    void SelectPrevAnswer();
    void OpenQuestion(char* text, char* yes, char* no);
    void OpenNotice(char* text);
    void UpdateAfterTake();
    void ShowSelectedDetail();

    static void clearSkillBdat();
    static CMenuGetItemMulti* create(CProcess* pParent, CScn* pScene, u32 a, u32 b, u32 c, u32 d, bool e,
                                     bool f, bool g);
    static CMenuGetItemMulti* createSimple(CProcess* parent, CScn* pScene, CItemFour* pItems);
    static unsigned long isActive();

    CScn* mScn;                              // +0x74
    CLayoutRegion mRegion;               // +0x78
    nw4r::lyt::AnimTransform* mAnim;         // +0x88
    u32 mInitialItem0;                       // +0x8C
    u32 mInitialItem1;                       // +0x90
    u32 mInitialItem2;                       // +0x94
    u32 mInitialItem3;                       // +0x98
    int mVisibleItemCount;                   // +0x9C
    CItemFour mItems;                        // +0xA0 (count at +0x170)
    CCur18 mCursor;                          // +0x174
    CSysWin mSystemWindow;                   // +0x18C
    s8 mMaxVisibleItems;                     // +0x1C8
    u8 mHasSpecialItem;                      // +0x1C9
    bool mPaneVisible[6];                    // +0x1CA
    CItemData* mVisibleEntries[6]; // +0x1D0
    u16 mVisibleItemIds[6];                  // +0x1E8
    s8 mWindowPaneIndex;  // name-guess: +0x1F4 chosen answer of the window, 0 or 1
    u8 mConfirmPending;   // name-guess: +0x1F5 the item menu shall open
    u8 mHasItemData;      // name-guess: +0x1F6
    u8 pad_1F7;
    // mMoveState (name-guess). FULL: there is no room, the window offers the item menu. LEAVE: the window asks
    // whether to leave the rest.
    enum MoveState {
        MOVE_STATE_LOADING = 0,
        MOVE_STATE_OPENING = 1,
        MOVE_STATE_SELECT = 2,
        MOVE_STATE_CLOSING = 3,
        MOVE_STATE_TAKE_ITEM = 4,
        MOVE_STATE_OPENING_FULL = 5,
        MOVE_STATE_ASK_FULL = 6,
        MOVE_STATE_CLOSING_FULL = 7,
        MOVE_STATE_OPENING_LEAVE = 8,
        MOVE_STATE_ASK_LEAVE = 9,
        MOVE_STATE_CLOSING_LEAVE = 10,
        MOVE_STATE_ITEM_MENU = 11
    };

    u32 mMoveState;       // +0x1F8 a MoveState
    u32 field_1FC;
    u8 mPadInputLockout;  // name-guess: +0x200 no input until the buttons held at the start are let go
    u8 mPauseItemMenuFlag;// name-guess: +0x201 passed on to the item menu
    u8 pad_202[2];
    CFileHandle* mFileHandle;
    u8* mLoadedFileData;  // name-guess: +0x208 the loaded file, freed in Term
    u8 mSlotCursorActive; // name-guess: +0x20C the cursor is on the gem slots
    s8 mSlotCursorRow;    // name-guess: +0x20D row of the slot cursor
    s8 mSlotCursorCol;    // name-guess: +0x20E column of the slot cursor
    u8 mInitialSpecialItem;// name-guess: +0x20F first value of mHasSpecialItem
    CItemBoxPage mPage;               // +0x210
};

extern CMenuGetItemMulti* gpItemMultiInstance;

// Skill table of the loaded item file, nullptr while it is not there (Term clears it).
extern BdatHeader* gpItemMultiSkillBdat;

extern CMenuGetItemColor gItemMultiLabelBlack;
extern CMenuGetItemColor gItemMultiLabelWhite;
extern CMenuGetItemColor gItemMultiLabelMutedBlack;
extern CMenuGetItemColor gItemMultiLabelMutedWhite;
extern CMenuGetItemColor gItemMultiValueBlack;
extern CMenuGetItemColor gItemMultiValueWhite;
extern CMenuGetItemColor gItemMultiValueMutedBlack;
extern CMenuGetItemColor gItemMultiValueMutedWhite;
extern CMenuGetItemColor gItemMultiNumberBlack;
extern CMenuGetItemColor gItemMultiNumberWhite;
extern CMenuGetItemColor gItemMultiGemSlotMarkBlack;
extern CMenuGetItemColor gItemMultiGemSlotMarkWhite;
extern CMenuGetItemColor gItemMultiFixedGemMarkBlack;
extern CMenuGetItemColor gItemMultiFixedGemMarkWhite;

#include "kyoshin/cf/CfGameManagerData.hpp"

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

namespace cf { class CfObject; }

class CProcess;

