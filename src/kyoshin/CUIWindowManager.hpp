#pragma once
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/IFlagEvent.hpp"
#include "monolib/util/reslist.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include <new>
#include <string.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/CUICfManager.hpp"

class IUIWindow;
class IUIWindowSubView; // timer view behind IUIWindow::unk5C (defined in CUIWindowManager.cpp)
class CTalkWindow;
class CCol6Invite;
class CProcess;
class CScn;
class CSimpleEveTalkWin;
class CMenuKizunaTalk;
class CSysWinScenarioLog;
class CSysWinSave;

// Item-availability query row (0x2A bytes), indexed by arg1 in UIWin_QueryItemAvail.
struct CItemQueryRow {
    CItemQueryRow() { memset(this, 0, sizeof(CItemQueryRow)); }

    u8  mPopulated;           //+0x00 - nonzero: row is populated
    u8  mFlagTableEnabled;    //+0x01 - nonzero enables the flag-table lookup
    u16 mEntryTypes[4];   //+0x02 - per-arg2 entry type
    u16 mEntryValues[4];   //+0x0A - per-arg2 value
    u8  mEntryLimits[24];     //+0x12 - per-entry required count/limit (first 4 used)
}; //size 0x2A

// 0xC8-byte flag buffer (retail BSS at sWindowFlagBuffer): a build/active flag,
// per-table byte flags, and the quest/mission slot ids consumed by the
// flag-buffer helpers UIWin_FlagBufCanShow / UIWin_BuildFlagBufBySlot in this unit.
struct CFlagBuffer {
    CFlagBuffer() : mActiveFlag(0), field_0x0C(0), field_0x4C(0) { clear(); }
    void clear() {
        memset(this, 0, sizeof(CFlagBuffer));
        mActiveFlag |= 1;
    }

    u8  mActiveFlag;              //0x00 - bit0: active/build flag
    u8  field_0x01[3];           //0x01-0x03
    u32 mFlagMemoryState;       //0x04 - accepted flag-memory result
    u8  mQuestLogMode;              //0x08 - quest-log factory selector (0/3: Log0, !=2: Log1)
    u8  mWindowOpenGuard;              //0x09 - window-open guard
    u8  field_0x0A[2];           //0x0A-0x0B
    u8  field_0x0C;              //0x0C
    u8  field_0x0D[0x4C - 0x0D]; //0x0D-0x4B
    u32 field_0x4C;              //0x4C
    u16 mCategoryId;              //0x50 - category id matched against arg2/arg4
    u16 mQuestId;              //0x52 - quest id
    u16 field_0x54;              //0x54
    u16 field_0x56;              //0x56
    u16 mSlot1Threshold;            //0x58 - slot 1 minimum flag-0x20 value
    u16 mSlot2FlagId;              //0x5A - slot 2 id
    u16 mSlot3FlagId;              //0x5C - slot 3 id
    u16 mSlot3MinFlagValue;              //0x5E - slot 3 gate value
    u16 mSlot4BdatRow;              //0x60 - slot 4 bdat row index
    u16 mSlot5BdatRow;              //0x62 - slot 5 bdat row index
    u16 mSlot6FlagId;              //0x64 - slot 6 id
    u8  mSlot6ExpectedFlag;              //0x66 - slot 6 expected flag-memory byte
    u8  field_0x67[0x68 - 0x67]; //0x67
    u16 mExtraFlagId1;              //0x68 - extra flag id released by UIWin_FlagBufReset
    u16 mExtraFlagId2;              //0x6A - extra flag id released by UIWin_FlagBufReset
    u8  field_0x6C[0x6E - 0x6C]; //0x6C-0x6D
    CItemQueryRow mItemRows[2]; //0x6E,0x98 - per-item rows
    u8  field_0xC2[2];           //0xC2-0xC3
    u8* mItemByteTable;              //0xC4 - per-item byte table
};

// Item-availability query table (retail UIWin_QueryItemAvail): two per-item rows at
// 0x6E/0x98 and a signed byte table behind mItemByteTable.
struct CItemQuery {
    u8  mActiveFlag;               //0x00 - bit0: active flag
    u8  field_0x01[3];            //0x01-0x03
    int mItemId;               //0x04 - item id (0xFC-0xFF always available; matched against lbl_804FC260)
    u8  field_0x08[0x6E - 0x08];  //0x08-0x6D
    CItemQueryRow mItemRows[2];  //0x6E,0x98 - per-item rows
    u8  field_0xC2[2];            //0xC2-0xC3
    u8* mItemByteTable;               //0xC4 - per-item byte table
};

// Retail-unmangled window-factory imports (owning TUs: CCol6System /
// CSysWinSave / CMenuItemExchange / CMenuKizunaTalk / CSysWinBuff). Each
// creates a window under the manager's parent/scene and returns it (or 0).
// C linkage so call relocs bind to the literal retail names - a C++
// declaration would mangle them (e.g. col6HintAllocFP8CProcessP4CScn) and
// drift at the reloc gate.
IUIWindow* col6HintAlloc(CProcess* pParent, CScn* pScene);
IUIWindow* col6SysCreate(CProcess* pParent, CScn* pScene);
// Defined in CSysWinSave.cpp with C++ linkage (name-guess, see CSysWinSave.hpp).
CSysWinSave* SysWinSave_Create(CProcess* pParent, CScn* pScene);
IUIWindow* ItemEx_Create(CProcess* pParent, CScn* pScene, u32 id);
// Defined in CMenuKizunaTalk.cpp with C++ linkage.
CMenuKizunaTalk* createKizunaTalkSingleton(CProcess* pParent, CScn* pScene, u32 charId);
extern "C" IUIWindow* create__11CSysWinBuffFv(CProcess* pParent, CScn* pScene, u16 id);
extern "C" IUIWindow* createBattleEndMenu(CProcess* pParent, CScn* pScene, u32 type, u32 id);
IUIWindow* createBattleChainMenu(CProcess* pParent, CScn* pScene, u8 id);
extern "C" IUIWindow* SysWinSelectCreate(CProcess* pParent, CScn* pScene, u32 a2, u32 a3, u32 a4);
extern "C" IUIWindow* createLandTelop(CProcess* pParent, CScn* pScene, u16 a3, u8 a4);

// C-ABI factory/guard imports used by the remaining window creators in this
// TU (retail unmangled symbols; owning TUs: CQuestWindow / CSystemWindow /
// CSimpleEveTalkWin / code_80135FDC). C linkage so call relocs bind to the
// literal retail names.
extern "C" {
IUIWindow* createQuestWindow(CProcess* pParent, CScn* pScene, u32 a2, u32 a3);
} // these two factories are C++ (retail mangled names in symbols.txt).
CSimpleEveTalkWin* eveTalkWinCreateRegister(CProcess* pParent, CScn* pScene, u32 text, const u8* msgSrc, u8 flag);
extern "C" IUIWindow* SysWinCreateSingleton(CProcess* pParent, void* pSceneOrWin, u32 flag, u32 a3, u32 a4);
CSysWinScenarioLog* SysWinLog_Create(CProcess* pParent, u8* param);
extern "C" { // C-ABI guard imports resume here.
int CUICfManager_claimSlotByIdState(u16 arg);
int CUICfManager_claimSlotFormatted();
int CUICfManager_claimSlotByTwoIds();
namespace nw4r { namespace lyt { class ArcResourceAccessor; } }
void* Bdat_GetTable_AA34();
u32 Bdat_GetMaxRow_B1EC(void* fp);

// Quest-entry index lookup (owning TU: CUICfManager). Full-width arg/result
// (retail passes/returns the register unmasked).

// Multi-item entry guard (owning TU: CUICfManager): 5 u16 args, nonzero
// blocks the window creation.
int CUICfManager_claimSlotByIds(u16 a, u16 b, u16 c, u16 d, u16 e);

// Entry guard (owning TU: code_80135FDC family): nonzero blocks creation.
int CUICfManager_claimSlotByTemplate();

// Party-change-notice factory (owning TU: CMenuPTChangeNotice).
IUIWindow* PTNotice_Create_3B9C(CProcess* pParent, CScn* pScene);

// Quest-log menu factory (owning TU: CMenuQstCnt). The trailing entry bytes
// come from the caller's (masked) args plus a literal.
IUIWindow* QstCnt_GetOrCreate(CProcess* pParent, CScn* pScene, u16 a3, u16 a4,
                          u8 a5, u8 a6, u8 a7);

// Quest-menu open guard (owning TU: CMenuQstCnt): nonzero blocks creation.
int QstCnt_HasInstance_6B94();

// Shop window factory (owning TU: CMenuSelectShop).
IUIWindow* ShopSel_CreateSingleton(CProcess* pParent, CScn* pScene, u32 a4);

// CCol6Invite constructor (owning TU: CCol6System; unmangled retail symbol).
CCol6Invite* __ct__CCol6Invite(CCol6Invite* self, u16 arg2, u8 arg3, u8 arg4);


// Talk-window factory (owning TU: CTalkWindow) - creates the window under
// the caller's parent and registers it.



// CMenuUpdate window factory (owning TU: kyoshin/menu/CMenuUpdate).
IUIWindow* MenuUpdate_SpawnProcessForMode(CProcess* self, CScn* pScene, int r5, int r6, int r7,
                          int r8);

// Quest text lookup: returns a byte value for the entry/text/row.

// Flag-buffer helpers (owning TU: this unit).
CFlagBuffer* UIWin_BuildFlagBufBySlot(u32 target);
void UIWin_SweepQueue(int mode);
int UIWin_QueryItemAvail(CItemQuery* self, u32 arg1, u32 arg2);
int UIWin_FlagBufCanShow(CFlagBuffer* flagBuf);


// C-ABI imports used by the window-manager ctor and the flag-buffer helpers
// (owning TUs: CScn / CCol6System / CQuestWindow / CMenuGetItemMulti /
// CTalkWindow / code_8003B148 family). C linkage so call relocs bind to the
// literal retail names.
void Col6_ClearGlobals_D0B8();
void resetQuestWindow();



u32 CItem_sumFamilyByte6(u16 value);

// Flag-memory setter (owning TU outside this unit): writes `val` into the
// flag-memory slot for page id `idx`.
void CtrlRemote_SetSharedBit(u32 idx, u32 val); // (u32,u32) form: must match CfGameManager.hpp:767 (10197)

// Consumable-count absorb helper (owning TU: kyoshin/cf/CItem; retail
// unmangled symbol).
void CItem_consumeFamilyCnt(unsigned int family, int count);

// array delete (C-ABI import).
}
void GetItemMulti_ClearDoneLatch();
void UIWin_SetTableFlag(void* flagBuf, void* entry, u32 value);
CTalkWindow* TalkWin_Create_CC78(CProcess* parent, u32 arg1, u32 arg2,
const u8* msgSrc, u32 arg3, u32 arg4, u32 arg5);
void TalkWin_ClearFlag_BDD0();

// Item-multi factories (owning TU: CMenuGetItemMulti); real C++ linkage.
IUIWindow* GetItemMulti_CreateInstance(CProcess* pParent, CScn* pScene, u32 a, u32 b, u32 c,
                          u32 d, u32 e, u32 f, u8 g);
u8* GetItemMulti_CreateSimple(CProcess* pParent, u32 arg2, u32 arg3);
// Retail forwards the last byte unmasked (u32 in r11); keep that call shape.
typedef IUIWindow* (*GetItemMultiCreateInstanceFn)(CProcess*, CScn*, u32, u32,  // DEBT(callcast): retail passes unmasked u32 for the Uc last param of GetItemMulti_CreateInstance (CALLCAST census)
                                                   u32, u32, u32, u32, u32);


// the 0x608 window path of UIWin_OpenWindow.

// Actor id -> actor object lookup (plain decl so the call reloc binds to the
// C++-mangled retail symbol findObjectById__Fi).
void* findObjectById(int id);

// C-ABI imports used by UIWin_OpenWindow.
extern "C" {
void CtrlObjectParam_SetWorkTailValue(u32 id);
}

// findObjectById result view used by the 0x608 window path: +0x64 flags word
// (bit 28 = show-talk-target) and +0x8C id handed to CtrlObjectParam_SetWorkTailValue.
struct CActorFlagsView {
    u8 _00[0x64];
    u32 mFlags64;              //+0x64
    u8 _68[0x8C - 0x68];
    u16 mId8C;                 //+0x8C
};

// Global data used by UIWin_BuildFlagBuf (retail BSS/rodata in other splits).
extern CFlagBuffer sWindowFlagBuffer;  // flag buffer (0xC8 bytes, byte flags)
extern void* gQuestBdatTables[0x1C];  // per-table entry pointers (filled at runtime)
extern const u8 lbl_804FC1D0[0x70];  // per-table base offsets (rodata)

// Flag-buffer builder (defined in this TU): zeroes the 0xC8-byte flag
// buffer, marks it active, refreshes per-table entry pointers, scans every
// table's rows for `row + baseOffset[i] == target`.
extern "C" CFlagBuffer* UIWin_BuildFlagBuf(u32 target);
// Record-building sibling that callers reach through the retail C name.
extern "C" void UIWin_BuildFlagBufRec(u32 a, u32 b, u32 c);

// Pair of consecutive per-table base offsets; the flag-buffer builders copy
// the 28-entry offset table as 14 x 8-byte chunks.
struct CFlagOffsetPair {
    u32 field_0x00;
    u32 field_0x04;
};

// The full 28-entry per-table base-offset block (112 bytes, rodata at
// lbl_804FC1D0); copied wholesale by the flag-buffer builders.
struct CFlagOffsets {
    u32 v[28];
};

// Shared rodata string blobs (other splits).
extern char sQuestWindowText[];  // quest window text (BdatGetU8Direct source)
extern char sBdatColumnNames[];  // bdat column-name blob (getBdatStringColumnValue)

// bdat pointer used by the flag-buffer column reads (.sdata, other split).
// rodata flag table (other split), byte-offset indexed by UIWin_QueryItemAvail.
extern const int lbl_804FC260[4][2];

// Per-entry time thresholds (rodata lbl_804FC240): two slots per entry,
// selected by the query slot id. Values gate per-entry updates in
// UIWin_UpdateItemAvail and double as blocked flag-memory states.
struct CQuestTimeEntry {
    u32 v[2];
};
extern CQuestTimeEntry lbl_804FC240[4];

// bdat item/enum table handle (.sbss, other split); source of the column
// reads UIWin_UpdateItemAvail issues after absorbing an entry.

class CUIWindowManager : public CTTask<CUIWindowManager>, public cf::IFlagEvent{
public:
    // Retail instantiates CTTask<CUIWindowManager::CTest> too (34-char
    // mangling, same bodies as the 26-char one).
    class CTest : public CTTask<CTest> {
    public:
        ~CTest();
        virtual void Init();
        virtual void Term();
        virtual void Move();
        virtual void Draw();
    };

    static CUIWindowManager* getInstance();
    static CUIWindowManager* create(CProcess* pParent, CScnNw4r* pScene, mtl::ALLOC_HANDLE mHandle);

    // Retail creator UIWin_CreateManager is an unmangled free function, so the ctor
    // must be reachable from it.
    CUIWindowManager(CScn* pScene, mtl::ALLOC_HANDLE mHandle);

    void Term();
    void Move();

public:
    //0x00-0x54 CTTask
    //0x54-0x58 cf::IFlagEvent
    CScn* mScene; //0x58 - scene stored from pScene and passed to the window factories
    reslist<IUIWindow*> mWindowList1; //0x5C - primary window queue
    reslist<IUIWindow*> mWindowList2; //0x7C - secondary window queue
    CProcess* mChildCTestProcess; //0x9C - child CTest process flagged for removal on Term
    bool mRequestRemoveAllWindows; //0xA0 - request: remove flagged/all windows in both queues
    bool mForceUpdateMarkRequest; //0xA1 - request: force update-mark on all windows in both queues
    char unkA2[0xA4 - 0xA2]; //0xA2

    // The retail window creators UIWin_Create5DCD0Win / UIWin_CreateSaveWin / UIWin_CreateBEDE0Win
    // / UIWin_CreateKizunaTalk / UIWin_CreateSysWinBuff are free functions (unmangled retail
    // symbols) that push newly created windows onto mWindowList1, so the data
    // members above are public for them. The singleton ctor/dtor stay private.

public:
    static CUIWindowManager* spInstance;

private:
    virtual ~CUIWindowManager();
    void Init();

}; //size = 0xA4

class CTTask_CUIWindowManager {
public:
    virtual ~CTTask_CUIWindowManager();

    // TODO: add fields
};

int UIWin_CreateExtraWin();
int UIWin_CreateCol6Check();
void UIWin_FlagBufCommit(CFlagBuffer* flagBuf);

