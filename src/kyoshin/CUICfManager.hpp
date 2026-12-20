#pragma once

#include "kyoshin/cf/IFlagEvent.hpp"
#include "kyoshin/menu/CMenuArtsSelectApi.hpp"
#include "kyoshin/CUIWindowManagerApi.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/work.hpp"
#include "monolib/util/reslist.hpp"

#include <nw4r/lyt.h>
#include <types.h>
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/cf/CItem.hpp"

namespace nw4r {
namespace ut {

// Stub: retail size 0x3C; Destroy returns buffer for MemManager::deallocate.
// ~PackedFont is declared (defined in nw4r's ut_PackedFont TU) so the
// CUICfManager dtor emits the retail member-destruction calls.
class PackedFont {
public:
    // Declared-only: the retail CUICfManager ctor emits the member
    // destruction... construction calls to __ct__Q34nw4r2ut10PackedFontFv;
    // the body lives in nw4r's ut_PackedFont TU.
    PackedFont();
    void* Destroy();
    ~PackedFont();
    bool Construct(void* pBuffer, u32 bufferSize, const void* pArchive,
                   const char* pName);
    static u32 GetRequireBufferSize(const void* pResource, const char* pName,
                                    f32 scale);

private:
    u8 unk[0x3C];
};

} // namespace ut
} // namespace nw4r


// --- imports for the free menu-create / probe helpers (CUICfManager.cpp) ---
// Signature choices match co-included headers (CTaskGame.hpp, CMenuQstCnt.hpp,
// CMainMenu.hpp) so TUs that include several of these headers stay legal.
class IUIWindow;

int CMainMenu_IsOpen();  // matches CTaskGame.hpp
u32 GetItemMulti_IsActiveFlag();  // canonical u32 form (per CMenuGetItemMulti.cpp def / CVision.hpp)
u32 PTNotice_IsActive_3C10();  // definition: CMenuPTChangeNotice.cpp
u32 MenuTutorialIsCreated();  // definition: CMenuTutorial.cpp (u32)
class CSysWinBuff;
// (getInstance__11CSysWinBuffFv replaced by CSysWinBuff::getInstance)
#include "kyoshin/cf/CtrlRemoteApi.hpp"      // resource getter (CMiniMap.cpp)
bool hasQuestWindow();                    // close-quest-menu gate (CQuestWindow.cpp)
extern char lbl_8066DCF8[4];     // .sbss2 font-name blob (address used as pName)
// C-library delete operators (flat retail symbols; shared runtime helpers).
// Canonical void-return form - MUST match the ~100 other __dl__FPv decls
// (mixed void*/void spellings trip MWCC 10505 when headers co-occur).
// C-library vararg formatter (flat retail symbol; used by the slot sprintf
// fills). Matches the per-TU declaration used by CMapSel.hpp etc.
extern "C" int sprintf(char* str, const char* fmt, ...);
// Memory-handle getter for the ctor's node-pool allocation (CUIWindowManager.hpp).
class CScn;

struct CUICfSlotList;
// This unit's own slot helpers (flat retail names; bodies live in the .cpp).
extern "C" int CUICfManager_claimFreeSlotByIndex(CUICfSlotList* list, u8 index);
extern "C" void CUICfManager_sortSlotsByFlag(CUICfSlotList* list);          // slot-rebuild helper (this unit)
extern "C" void CUICfManager_sortSlotList(CUICfSlotList* list);          // slot re-sort helper (this unit)
extern "C" void CUICfManager_dispatchFreeSlot(CUICfSlotList* list);          // slot dispatch + rebuild (this unit)
extern "C" int CUICfManager_prepareMenus(); // flat helper using the real manager fields
// --- flat imports for the free-menu helpers (CUICfManager_dispatchFreeSlot family) ---
// Caller-shape CTaskGame imports (the full CTaskGame.hpp conflicts with this
// TU's local flat decls for gmScene; declared with
// the verbatim retail names per the CLibCri caller-shape scheme in CTaskGame.hpp).
class CTaskGame;
// Sound/battle-state gates (member-shaped C-ABI imports; CfSoundMan.hpp and
// CMainMenu.hpp declare the same flat names but pull nw4r/snd.h / CMainMenu
// classes into this TU).
// (dead isSceneActive__Q22cf13CfGameManagerFv removed)
extern "C" int isQuestLogMenuActive();
// Window/IUI helpers (flat retail names; defining TU is CUIWindowManager.cpp).
IUIWindow* UIWin_CreatePTChange(u32 flag);
// Enum-list holder helpers for CUICfManager_checkMenuOpenGate (defining TU: code_80043E08 TU).
// __ct__16CfEnumListHolderFUlUl takes the holder itself (declared in the .cpp next to the
// CUICfEnumListHolder type).
// .sdata slot-list format strings (4-byte entries, sda21 li loads).
extern char sSlotFmtStrE6[4];
extern char sUICfSlotFmtB[4];

// 0x40-byte string buffer inside a swap record (struct assignment makes

struct CUICfSwapStr {
    char b[0x40];
};

// CUICfManager_checkMenuOpenGate now reaches both actors through real
// classes. The player's embedded CfObjectMove is at actor +0x3E9C; the
// static_cast<cf::CfObjectActor*> from that CfObjectMove* emits the subi.
// CfObjectMove::mTargetC4 is the +0x3F60 battle-object pointer, and the
// pointee is a real cf::CActParamAnimGame (declared in CActParamAnimGame.hpp):
//   field530 (+0x530) bit 0, field4EC (+0x4EC) bits 1/8/15.
// The two former overlay structs duplicated exactly those three offsets
// and were removed without changing any call-site instruction.
// The vtable slot-0x128 call still takes the actor-base pointer, which
// the layout cast recovers from getPlayer(0)'s CfObjectMove*.
// Keeping these declarations as comments preserves -ipa-file line numbers
// for the other matched functions in this TU.
// No data members were lost: the overlays carried no objects of their own.
// (CfObjectActor = CActorParam + CAIAction + CfObjectMove, size 0x45C0.)
// The flag meanings are documented on CActParamAnimGame's fields.



// Quest-window request argument; copied as one 4-byte block.
struct CUICfQuestArg {
    u16 id;
    u8 state;
};

// One queued UI request (0x168 bytes, 8 of them at manager +0x14C). The
// request kind sits in field_0 (7 = free) with a small argument in field_1;
// mItems carries up to four item records (claimFreeSlotByCopy), and the
// trailing ids / strings carry the other request kinds' arguments.
// The user default constructor (kind 7, everything else cleared) is what
// the manager's slot array and Init's per-slot template run; the user copy
// constructor re-prints the two strings with "%s" (the two sdata format
// strings), while assignment stays implicit (member-wise: the four
// CItemExt::operator= calls, then a plain copy of the trailing words).
struct CUICfSwapSlot {
    CUICfSwapSlot() {
        field_0 = 7;
        field_1 = 0;
        mItems.mCount = 0;
        mItemIds[0] = 0;
        mItemIds[1] = 0;
        mItemIds[2] = 0;
        mItemIds[3] = 0;
        mItemIds[4] = 0;
        mQuest.id = 0;
        mQuest.state = 0;
        strE6.b[0] = 0;
        str126.b[0] = 0;
    }
    CUICfSwapSlot(const CUICfSwapSlot& other);

    u8 field_0;                  // +0x00 request kind (7 = free)
    u8 field_1;                  // +0x01 argument / state
    CItemFour mItems;            // +0x04 four item records, count at +0xD4
    u16 mItemIds[5];             // +0xD8 item-window ids
    CUICfQuestArg mQuest;        // +0xE2 quest-window id and state
    CUICfSwapStr strE6;          // +0xE6
    CUICfSwapStr str126;         // +0x126
}; // size 0x168

// The manager's request list (+0x14C): eight slots, then the byte that
// suppresses the re-sort after a claim (+0xB40, manager +0xC8C).
struct CUICfSlotList {
    ~CUICfSlotList();
    CUICfSwapSlot mSlots[8];     // +0x000
    u8 mNoSort;                  // +0xB40
}; // size 0xB44

class IUICf;

// Pool node of the menu queue (reslist<IUICf*>, manager +0x124).
typedef _reslist_node<IUICf*> CUICfListNode;

// 27-entry, 0-terminated id table copied onto the stack by eventDispatch
// (retail: sp+0x28..0x5D, matches lbl_eu_804FFFDC minus its trailing entry).
struct CUICfIdTable {
    u16 ids[27];
};

class CUICfManager;

// Flat retail helper that fills the CTTask move-function words; it needs
// member access to the protected CTTask base storage.

class CUICfManager : public CTTask<CUICfManager>, public IWorkEvent, public cf::IFlagEvent {
public:
    // Retail instantiates CTTask<CUICfManager::CTest> too (Move/Draw/dtor
    // at the 30-char mangling); the bodies match CTTask<CUICfManager>.
    class CTest : public CTTask<CTest> {
    public:
        virtual ~CTest() {}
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

    void setTimeout30() { unk120 = 30; }
    u16 getFlags() const { return mFlags; }
    void setFlagState(bool value) {
        if (value) {
            mMarkFlag = 1;
        } else {
            mClearFlag = 1;
        }
        mFlags = 0;
    }
    void* getArcResourceAccessor() const {
        return mArcResourceAccessor;
    }
    void setFieldC8C(u8 value) {
        mSlotList.mNoSort = value;
    }
    nw4r::ut::PackedFont* getPackedFont60() { return &mPackedFont60; }
    nw4r::ut::PackedFont* getPackedFont9C() { return &mPackedFont9C; }
    nw4r::ut::PackedFont* getPackedFontD8() { return &mPackedFontD8; }

private:
    friend int CUICfManager_prepareMenus();

    // 0x054-0x058 IWorkEvent
    // 0x058-0x05C cf::IFlagEvent
public:
    nw4r::lyt::ArcResourceAccessor* mArcResourceAccessor; // 0x05C
    nw4r::ut::PackedFont mPackedFont60;                  // 0x060
    nw4r::ut::PackedFont mPackedFont9C;                  // 0x09C
    nw4r::ut::PackedFont mPackedFontD8;                  // 0x0D8
    CFileHandle* mFileHandle;                            // 0x114
    int unk118;                                          // 0x118
    CScn* unk11C;                                        // 0x11C owning scene
    u32 unk120;                                          // 0x120 - Move countdown
    reslist<IUICf*> mEventQueue;                         // 0x124 - queued menus
    CProcess* unk144;                                    // 0x144
    u8 mClearFlag;                                       // 0x148
    u8 mMarkFlag;                                        // 0x149
    CUICfSlotList mSlotList;                             // 0x14C
    u16 mFlags;                                          // 0xC90 - Move bitflags
    u8 unkC92[2];                                        // 0xC92

    CUICfManager(CScnNw4r* pScene, mtl::ALLOC_HANDLE mHandle);
    virtual ~CUICfManager();
}; // size = 0xC94

// Canonical C++ declarations for this unit's exported free functions.
class CMenuArtsSet;
class CMenuCollepedia;
class CMenuGCItem;
class CMenuGameClear;
class CMenuFade;
class CMenuGetItem;
class CMenuItem;
class CMenuKizunaTalkList;
class CMenuKizunagram;
class CMenuMakeCrystal;
class CMenuMapSelect;
class CMenuMapSelectSC;
class CMenuOption;
class CMenuPTState;
class CMenuPassiveSkill;
class CMenuPause;
class CMenuPlayAward;
class CMenuQuestLog;
class CMenuSave;
class CMenuShopBuy;
class CMenuShopSell;
class CMenuTutorialList;
class CMenuZeal;
CMenuQuestLog* CUICfManager_queueQuestLogMenu(u32 arg);
CMenuItem* CUICfManager_queueBaseMenuItem();
extern "C" CMenuItem* CUICfManager_queuePauseItemMenu(u32 category, CScn* scene, u32 loadBdatFiles);
CMenuZeal* CUICfManager_queueFactoryMenu(u32 param, f32 value);
CMenuShopBuy* CUICfManager_queueShopBuyMenu(u32 param);
CMenuShopSell* CUICfManager_queueShopSellMenu();
CMenuPTState* CUICfManager_queuePTStateMenu();
extern "C" void CUICfManager_setTimeout30();
CMenuMakeCrystal* CUICfManager_queueMakeCrystalMenu();
CMenuArtsSet* CUICfManager_queueArtsSetMenu();
CMenuMapSelect* CUICfManager_queueMapSelectMenu();
CMenuMapSelectSC* CUICfManager_queueWorldMapMenu();
CMenuPause* CUICfManager_queuePauseMenu();
CMenuCollepedia* CUICfManager_queueCollepediaMenu();
CMenuKizunagram* CUICfManager_queueKizunagramMenu(u32 arg);
CMenuPassiveSkill* CUICfManager_queuePassiveSkillMenu();
CMenuPlayAward* CUICfManager_queuePlayAwardMenu();
CMenuKizunaTalkList* CUICfManager_queueKizunaTalkMenu();
CMenuSave* CUICfManager_queueSaveMenu(u32 arg0, u32 arg1);
CMenuGCItem* CUICfManager_queueGCItemMenu(u32 arg);
CMenuOption* CUICfManager_queueOptionMenu(u32 arg);
CMenuTutorialList* CUICfManager_queueTutorialListMenu(u32 arg);
CMenuGameClear* CUICfManager_queueGameClearMenu();
CMenuFade* CUICfManager_queueFadeMenu(s32 state, s32 dir, f32 wait, f32 fadeIn, f32 fadeOut);
CMenuGetItem* CUICfManager_queueGetItemMenuNarrowed(u32 arg);
CMenuGetItem* CUICfManager_queueGetItemMenuById(u32 arg);
CMenuGetItem* CUICfManager_queueMultiGetItemMenu(u32 arg);
int CUICfManager_tryResetSlots();
int CUICfManager_claimSlotByTemplate(CItemFour* src);
int CUICfManager_claimSlotByIds(u16 a1, u16 a2, u16 a3, u16 a4, u16 a5);
int CUICfManager_claimSlotByIdState(u16 id, u32 state);
int CUICfManager_claimSlotFormatted(const char* str);
int CUICfManager_claimSlotByTwoIds(const char* str1, const char* str2);
