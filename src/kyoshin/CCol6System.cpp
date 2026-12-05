#define IWORK_EVENT_INLINE_DTOR
#define IUIWINDOW_INLINE_DTOR
#define CTTASK_INLINE_DTOR
// Auto-scaffolded catalog TU for kyoshin/CCol6System
// Cleaned-up C++ for CCol6CheckBat; other stubs pending decomp.

#include "kyoshin/cf/CfBdat.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/core/CPadManager.hpp"  // CPad (getCurrentPad result)
#include "kyoshin/cf/CfPadData.hpp"  // cf::CfPadData layout (getCfPadData result)
#include "kyoshin/cf/CItem.hpp"  // canonical CItemImpl instances accessor
#include "kyoshin/CCol6CheckBat.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
// Forward-declare cf::CfGameManager before the include chain pulls in
// CfGameManager.hpp (its UnkClass_8007DAE0::init declaration references the
// type before the namespace block that declares it).
namespace cf {
class CfGameManager;
}
#include "kyoshin/CCol6System.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/device/CDeviceFile.hpp"

#include <string.h>
#include "monolib/scn/code_804BC9EC.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

// CItem_initItemImplInstances uses its canonical typed decl from
// include/kyoshin/cf/CItem.hpp; the item pointer is cast at the call site.

// Resolve ml::FixStr<128>::format calls to the explicit specialization that
// CfScript.cpp defines (retail symbol format__Q22ml10FixStr<128>FPCce); a
// plain generic-template call would mangle to ...11FixStr... instead (reloc
// name drift at the call site).
template <> void ml::FixStr<128>::format(const char* fmt, ...);

// (No CProcess/CScrollBar destructor imports here: the destroyers below are
// real class destructors, so their base and sub-object dtor calls are
// compiler-emitted.)

// Forward decls for the layout-build helpers defined below (extern "C" so the
// call sites in Col6_HintOnFile_DB08 / Col6_SysOnFile_0118 bind to the unmangled retail
// symbols). Col6_HintOnFile_DB08 is the CCol6Hint file-load completion handler (its
// layout build col6HintBuild operates on hint offsets 0x9C/0x11C/0x124).
void col6HintBuild(CCol6Hint* self);
void col6SysLayout(CCol6System* self);
void col6FillSlots(CCol6System* self, s32 playerIdx);
// Item-box input handlers defined later in this TU (called by Move).
extern "C" void col6PadHandle(CCol6System* self);
extern "C" void col6SwitchBox(CCol6System* self);
extern "C" void col6WinScroll(CCol6System* self);
extern "C" void Col6_SyncBoxSlot_0EE4(CCol6System* self, s32 idx);
void col6DoOpenBox(CCol6System* self);
extern "C" void Col6Win2_2C40(CCol6System* self);
extern "C" void Col6_OpenBox_2DB4(CCol6System* self);
void col6Win2Count(CCol6System* self);
extern "C" void Col6_Win2CountLadder_3614(CCol6System* self);
extern "C" void Col6_Win2Interact_378C(CCol6System* self);
extern "C" void col6Win2PerPl(CCol6System* self);
extern "C" void col6JoinCheck(CCol6System* self);
void col6HintInput(CCol6Hint* self);

// Singleton instance (retail: sCol6CheckBatInstance).
CCol6CheckBat* gCol6CheckBat;

int sCol6CheckBatInstance;
int sCol6SystemInstance;
int sCol6InviteInstance;
int sCol6QueuedWindowId = -1;

char* sCol6ArcPath = "menu/jp/Col6Sys.arc"; // .sdata arc-path pointer

void Col6_ClearGlobals_D0B8() {
    sCol6CheckBatInstance = 0;
    sCol6SystemInstance = 0;
    sCol6InviteInstance = 0;
    sCol6QueuedWindowId = -1;
}

// CCol6CheckBat::~CCol6CheckBat() - real member destructor; the null-check
// chain and the flags-based operator delete are the compiler's own in-charge
// destructor form, and the inlined IUIWindow/CTTask<IUIWindow> dtor bodies
// supply the CProcess base dtor call.
CCol6CheckBat::~CCol6CheckBat() {}

// CCol6CheckBat::Init() - no-op; override satisfies CProcess pure-virtual.
void CCol6CheckBat::Init() {}

// CCol6CheckBat::Term() - clears singleton pointer.
void CCol6CheckBat::Term() {
    *(CCol6CheckBat**)&sCol6CheckBatInstance = nullptr;
}

// CCol6CheckBat::Move() - once the game is running, shows the two check-bat
// messages (indices 0x7f/0x80 of the shared string pool) and opens the queued
// window (sCol6QueuedWindowId + 0x100) when a window id is queued; either way the
// bat ends up flagged done at +0x64.
void CCol6CheckBat::Move() {
    if (IsMenuState621F0() == 0) {
        return;
    }

    if (sCol6QueuedWindowId >= 0) {
        CUICfManager_setMessageWindowVisible(1);
        char* msg = BdatTouchStringCell("MNU_col6", "name", 0x7f);
        UIWin_CreateSysWin0(msg, 0, 0);
        msg = BdatTouchStringCell("MNU_col6", "name", 0x80);
        UIWin_CreateSysWin0(msg, 0, 0);

        UIWin_CreateQuestWin(sCol6QueuedWindowId + 0x100, 0, 0);
        sCol6QueuedWindowId = -1;
        CUICfManager_setMessageWindowVisible(0);

        // Retail keeps a copy of this store in BOTH arms (the b-over-else
        // emits the extra branch); do not hoist it out of the if/else.
        mField64 = 1;
    } else {
        mField64 = 1;
    }
}


// CCol6CheckBat ctor - self-allocating factory (retail symbol
// __ct__CCol6CheckBat). Returns NULL if the singleton already exists;
// otherwise allocates 0x74 bytes from work memory, constructs the CProcess
// base, fills the callback/field block, stores itself as the singleton and
// registers as a child of `parent`. Mirrors retail control flow: the
// singleton store + Regist run even when the allocation failed (obj stays
// NULL) and the (possibly NULL) object is returned.
extern "C" CCol6CheckBat* __ct__CCol6CheckBat(CProcess* parent) {
    if (sCol6CheckBatInstance != 0) {
        return 0;
    }

    CCol6CheckBat* obj = new (CWorkThreadSystem::getWorkMem()) CCol6CheckBat(parent);

    sCol6CheckBatInstance = (int)(uintptr_t)obj;
    ((CProcess*)obj)->Regist(parent, false);
    return (CCol6CheckBat*)(uintptr_t)sCol6CheckBatInstance;
}

CCol6CheckBat::CCol6CheckBat(CProcess* parent) {
    mFlag70 = 0;
}

int Col6_ScanItemSlots_D310() {
    u8 need[5] = {15, 35, 55, 75, 95};

    u8 count = CtrlRemote_TouchBitByArg(0x7fc);

    for (u32 i = 0; i < 5; i++) {
        u8 idx = (u8)i;
        if (count >= need[idx] && CtrlRemote_TouchBitByArg(idx + 0x804) == 0) {
            return 1;
        }
    }
    return 0;
}

// Col6_ReserveBoxSlot_D3A0 - reserve every free item-box slot whose owned-count
// threshold is met: for each of 5 slots, if the shared counter (id 0x7fc)
// covers the slot's threshold and the slot flag (id 0x804+i) is clear, queue
// the window index, set the slot flag and charge the slot's cost.
void Col6_ReserveBoxSlot_D3A0() {
    u8 need[5] = {15, 35, 55, 75, 95};
    s8 cost[5] = {-3, -6, -9, -12, -15};

    s16 total = CtrlRemote_TouchBitByArg(0x7fc);
    for (s32 i = 0; i < 5; i++) {
        if (total >= need[i] && CtrlRemote_TouchBitByArg(i + 0x804) == 0) {
            sCol6QueuedWindowId = i;
            CtrlRemote_SetSharedBit(i + 0x804, 1);
            total += cost[i];
            CtrlRemote_SetSharedBit(0x7fc, total);
        }
    }
}


// CCol6Hint::CCol6Hint - real member ctor. The IUIWindow/CTTask/IWorkEvent/
// IScnRender base ctors emit the primary, +0x6C and +0x70 vptr stores and the
// null PTMF slots; the body only initializes this class's own members.
CCol6Hint::CCol6Hint(CProcess* parent)
    : mParentPtr(parent), mField88(0), mField90(0), mField94(0), mFlag98(0),
      mState(0), mHintCount(0), mCursorRow(0), mTopRow(0), mCur18(0),
      mScrollBar(0) {
    memset(mHintIds, 0, 0x80);
}

// CCol6Hint::~CCol6Hint() - real member destructor; MWCC emits the member
// sub-dtors in reverse declaration order (mScrollBar 0x13C, mCur18 0x124,
// mMemRegion 0x74) and the base + in-charge delete forms itself.
CCol6Hint::~CCol6Hint() {}

// CCol6Hint::Init() - load the hint arc file through the embedded IWorkEvent
// interface (the +0x6C subobject; null-this-safe), then install the scroll bar
// by constructing a temp (direction 3), memberwise-copying everything except
// the vptr into the embedded bar, and kicking off the arc read.
void CCol6Hint::Init() {
    // Null-this guard: MWCC keeps r31 = this and conditionally adds the
    // subobject offset, so mirror that single-branch shape here.
    IWorkEvent* evt = reinterpret_cast<IWorkEvent*>(this);
    if (this != 0) {
        evt = &static_cast<IWorkEvent&>(*this);
    }
    mField88 = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), sCol6ArcPath, evt, 0, 0);

    mScrollBar = CScrollBar(3);

    mScrollBar.loadLayoutArc();
}

void CCol6Hint::Term() {
    closeFileHandle(&mField88);

    // The `if (this)` is the MWCC idiom that splits mr r4 / beq / addi +0x70
    // for the IScnRender subobject passed to removeRenderCB.
    IScnRender* render = reinterpret_cast<IScnRender*>(this);
    if (this != 0) {
        render = &static_cast<IScnRender&>(*this);
    }
    reinterpret_cast<CScn*>(mParentPtr)->removeRenderCB(render);

    mFlag98 = 0;
    mScrollBar.Teardown();
    mCur18.cleanup();

    // Release the anim host through its virtual deleting destructor; MWCC's
    // delete expansion supplies the second null check retail shows here.
    if (mLayout != 0) {
        delete mLayout;
        mLayout = 0;
    }

    releaseArcResourceAccessor(reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(mField8C));
    mMemRegion.deleteRegion();
    sCol6SystemInstance = 0;
}

// CCol6Hint::Move() - hint-bubble state machine (states 0-5) driving the
// layout anim host (mField54), the scroll bar and the cursor:
//   0 start, 1 slide-in, 2 show label, 3 handoff, 4 slide-out, 5 pick target.
// Every state falls through to the common tail (anim-host update, cursor
// update, scroll-bar update).
void CCol6Hint::Move() {
    // Three-term short-circuit gate: retail emits beq/beq for the first two
    // conditions and an inverted bne-body / b-over-exit pair for the last.
    if (IsMenuState621F0() == 0 || mFlag98 == 0 ||
        mScrollBar.isVisible() == 0) {
        return;
    }
    switch (mState) {
        case 0:
            mState = 1;
            playUISound(0x6d);
            break;

        case 1:
            // Wait for the out anim to finish, then swap both anims and
            // kick the scroll bar in (open sound).
            if (advanceAnimTransform(mField90, 1.0f) == 0) break;
            mLayout->SetAnimationEnable(mField90, 0);
            mLayout->SetAnimationEnable(mField94, 1);
            mState = 2;
            {
                ml::CVec3 vec3(-118.0f, 108.0f, 0.0f);
                mScrollBar.InitRootPane(reinterpret_cast<const nw4r::math::VEC3*>(&vec3));
            }
            mScrollBar.UpdateThumb(5, (u16)mHintCount);
            // Retail issues requestScrollIn twice in a row (two consecutive
            // bls at +0x0124/+0x012c); not a cleanup candidate.
            mScrollBar.requestScrollIn();
            mScrollBar.requestScrollIn();
            break;

        case 2:
            // Scroll bar fully in: label the pane with the player index and
            // position the cursor between the label panes.
            if (advanceAnimTransform(mField94, 1.0f) == 0) break;
            if (mScrollBar.isActive() == 0) break;
            mState = 3;
            mCur18.SetVisible(1);
            {
                char buf[0x20];
                sprintf(buf, "txt_%02d", mCursorRow + 1);
                nw4r::lyt::Pane* pane1 =
                    mLayout->GetRootPane()->FindPaneByName(buf, true);
                nw4r::lyt::Pane* pane2 =
                    mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
                nw4r::math::VEC3 vec;
                ScalePaneWorldPos(&vec, pane1, pane2, mLayout->GetRootPane());
                mCur18.setRootPaneTranslate(&vec);
            }
            break;

        case 3:
            col6HintInput(this);
            break;

        case 4:
            // Scroll bar sliding out: swap the anims back and wait for done.
            if (AnimRewindFrame(mField94, 1.0f) == 0) break;
            if (mScrollBar.isActive() == 0) break;
            mLayout->SetAnimationEnable(mField94, 0);
            mLayout->SetAnimationEnable(mField90, 1);
            mState = 5;
            break;

        case 5:
            // Out anim done: resolve the hint target for the current player
            // pair (mCursorRow + mTopRow) and post the index.
            if (AnimRewindFrame(mField90, 1.0f) == 0) break;
            {
                s32 idx = mCursorRow + mTopRow;
                u32 entry = mHintIds[idx];
                if (entry != 0) {
                    mField60 = (u8)BdatGetU8ByTableKey(
                        "CL6_hintlist", "U_ID", entry);
                } else {
                    mField60 = 0xff;
                }
            }
            mField64 = 1;
            break;

        default:
            break;
        }

        // Common tail: per-frame updates.
        mLayout->Animate(0);
        mCur18.Update();
        mScrollBar.UpdateDispatch();
}

// Col6_HintOnFile_DB08 - CCol6Hint file-load completion handler: create the scratch
// region + host, detach the arc buffer into a fresh accessor, build the hint
// layout (col6HintBuild), flag it ready and register the render callback with
// the parent scene (the +0x84 slot holds the stored parent pointer).
int Col6_HintOnFile_DB08(CCol6Hint* self, CEventFile* event) {
    // Retail branches to a late failure label (bne) rather than skipping the
    // body with a forward beq.
    if (self->mField88 != event->mFileHandle) goto fail;

    // Host's scope ends before the failure label so the fail path skips the
    // Class_8045F858 destructor (retail has no dtor call on that path).
    {
        // Retail holds three values in callee-saved regs across the body
        // (self r29, detached buffer r30, string-pool base r31); name them
        // as locals. The pool base is materialized after getHandleMEM2.
        u8* data;

        mtl::ALLOC_HANDLE mem = mtl::MemManager::getHandleMEM2();
        self->mMemRegion.createRegion(mem, 0x20000, "CCol6Hint", 0);
        Class_8045F858 host(&self->mMemRegion);

        CFileHandle* handle = self->mField88;
        data = handle->mData;
        handle->mData = 0;
        mtl::MemManager::setMemInitFlag(false);

        self->mField8C =
            (u32)(uintptr_t)CLibLayout::createArcResourceAccessor();
        reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(self->mField8C)
            ->Attach(data, "arc");
        col6HintBuild(self);
        self->mFlag98 = 1;

        IScnRender* render = reinterpret_cast<IScnRender*>(self);
        if (self != 0) {
            render = &static_cast<IScnRender&>(*self);
        }
        reinterpret_cast<CScn*>(self->mParentPtr)->addRenderCB(render, 0xd, 0);

        self->mField88 = 0;
        self->mMemRegion.validateHeap();
    }
    return 1;
fail:
    return 0;
}

// CCol6Hint::cbRenderBefore() - draw the hint layout, scroll bar and cursor
// through a stack DrawInfo. The gate chain mirrors retail: task-game ready /
// mode bit 0x400000 / game running / arc loaded / bar visible; the goto-body
// form emits the bne-end + beq-body/b-end pair (CSysWinSelect precedent).
void CCol6Hint::cbRenderBefore(CScn*) {
    // First two gates use the if-&&-goto-body / goto-end chain (bne end +
    // beq body/b end); the running/loaded checks are early returns; the
    // visibility check positively wraps the draw block.
    if (CTaskGame::getInstance()->isFlag01Set() == 0 &&
        (gmPauseFlags & 0x200000) == 0) {
        goto body;
    }
    goto end;
end:
    return;
body:
    // Splitting running/loaded checks from the visibility check keeps the
    // visibility branch as bne-draw / b-over-return (a flat ||-chain would
    // collapse it to a single beq like the other gates).
    if (IsMenuState621F0() != 0 && mFlag98 != 0) {
        if (mScrollBar.isVisible() != 0) {
            goto draw;
        }
    }
    return;
draw:
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);

    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(reinterpret_cast<nw4r::lyt::Layout*>(mLayout),
                  &drawInfo, 0, 1);
    mScrollBar.draw(&drawInfo);
    mCur18.DrawLayout(&drawInfo);
}

// IUIWindow return type for the window factories below (declared extern "C"
// in CUIWindowManager.hpp).
class IUIWindow;

// col6HintAlloc - hint-window factory: allocate 0x17c bytes of work memory,
// construct the CCol6Hint into it and register it under pParent. The store
// to the singleton global and Regist run even when allocation failed (obj
// stays NULL); returns the (possibly NULL) singleton.
IUIWindow* col6HintAlloc(CProcess* pParent, CScn* pScene) {
    if (sCol6SystemInstance != 0) {
        return 0;
    }

    CCol6Hint* obj =
        new (CWorkThreadSystem::getWorkMem()) CCol6Hint(reinterpret_cast<CProcess*>(pScene));
    sCol6SystemInstance = (int)(uintptr_t)obj;
    reinterpret_cast<CProcess*>((uintptr_t)sCol6SystemInstance)->Regist(pParent, false);
    return reinterpret_cast<IUIWindow*>((uintptr_t)sCol6SystemInstance);
}

// col6HintBuild - builds the CCol6Hint layout: attaches the arc, loads the two
// anim transforms, binds the device font into the root pane, rebuilds the
// embedded cursor from a stack temp, labels the count panes, then scans the
// item-box threshold tables to fill the per-slot entries (mHintIds) and label
// the six slots with the resolved strings.
void col6HintBuild(CCol6Hint* self) {
    s32 i;
    // Build the layout into the +0x54 slot and load the two anim transforms
    // (the +0x54 anim host IS the layout object).
    buildLayout(reinterpret_cast<nw4r::lyt::Layout**>(&self->mLayout), reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(self->mField8C), "mf35_rv00.brlyt");
    bindLayoutAnimTransform(self->mLayout, &self->mField90, reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(self->mField8C), "mf35_rv00_in.brlan");
    bindLayoutAnimTransform(self->mLayout, &self->mField94, reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(self->mField8C), "mf35_rv00_info_in.brlan");

    // Bind the device font into the layout's root pane.
    nw4r::lyt::Pane* rootPane = self->mLayout->GetRootPane();
    IDeviceFontInfo* fontObj = static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(
        1, self->mLayout));
    ApplyFontToTxtPanes(rootPane,
                  fontObj->getFont());

    // Start the two anims (setAnim at +0x2C) and tick once (+0x38).
    self->mLayout->SetAnimationEnable(self->mField94, 0);
    self->mLayout->SetAnimationEnable(self->mField90, 1);
    self->mLayout->Animate(0);

    // Rebuild the embedded cursor from a stack temp (data fields only).
    {
        CCur18 cur(CUICfManager_getArcResourceAccessor());
        self->mCur18 = cur;
    }
    self->mCur18.initLayout();

    // Label the two count panes.
    char* s1 = BdatTouchStringCell("MNU_col6", "name", 0x1c);
    LayoutSetTextBoxFmtValue(self->mLayout,
                  "txt_title", s1, 0);
    char* s2 = BdatTouchStringCell("MNU_col6", "name", 0xb);
    LayoutSetTextBoxFmtValue(self->mLayout,
                  "txt_help", s2, 0);

    // Label the item pane and clear its visibility flag.
    nw4r::lyt::Pane* pane = self->mLayout->GetRootPane()->FindPaneByName("nul_inf01", true);
    pane->SetVisible(false);

    Bdat_GetTable_AA34();
    void* fp = getFP("CL6_hintlist");
    Bdat_GetMaxRow_B1EC(fp);

    // Per-bucket hint-row ranges: scan from hi[i] down to lo[i].
    u8 lo[7] = {1, 10, 16, 22, 28, 34, 40};
    u8 hi[7] = {9, 15, 21, 27, 33, 39, 45};

    self->mHintCount = 0;

    // For each of the 7 count buckets, find the largest value whose owned
    // count fits the bucket, storing it into the entry table.
    for (u32 j = 0; j < 7; j++) {
        u32 rid = (u8)j + 0x7fc;
        u8 val2 = lo[(u8)j];
        u8 val1 = hi[(u8)j];
        while (val1 >= val2) {
            u8 c = BdatGetU8Direct(fp, "flag", val1);
            if (c <= CtrlRemote_TouchBitByArg(rid)) {
                self->mHintIds[self->mHintCount++] = val1;
                break;
            }
            val1--;
        }
    }

    // Reserved-slot entries (0x804 count == 1).
    for (u32 k = 0; k < 5; k++) {
        if (CtrlRemote_TouchBitByArg((u8)k + 0x804) == 1) {
            self->mHintIds[self->mHintCount++] = (u8)k + 0x2e;
        }
    }

    self->mHintCount++;

    // Label the six slots: entry table row = i + mTopRow; an empty row uses
    // the fallback string when the previous row is populated, else no text.
    for (i = 0; i < 6; i++) {
        char buf[0x20];
        sprintf(buf, "txt_%02d", i + 1);
        char* str = 0;
        u32 idx = i + self->mTopRow;
        s32 entry = (s32)self->mHintIds[idx];
        if (entry == 0) {
            if (self->mHintIds[idx - 1] != 0) {
                str = BdatTouchStringCell("MNU_col6", "name", 5);
            }
        } else {
            str = BdatTouchStringCell("CL6_hintlist", "title", entry);
        }
        LayoutSetTextBoxFmtValue(self->mLayout,
                      buf, str, 0);
    }
}

// col6HintInput - CCol6Hint::Move state-3 pad handler: held up/down switch the
// state and reposition the scroll position; the four short-press buttons
// scroll the hint selection with wrap (single row down/up via the row pair,
// page down/up via the page pair), re-labelling the six slot panes and
// repositioning the cursor each time.
void col6HintInput(CCol6Hint* self) {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int up, down, sels, confirm, up2, down2;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        up      = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        down    = (pad->mPad.mPressedButtonFlags >> 22) & 1;
        sels    = (pad->mTurboPressButtonFlags & 0x8004) != 0;
        down2   = ((pad->mTurboPressButtonFlags & 0x10000) | (pad->mTurboPressButtonFlags & 0x8)) != 0;
        confirm = (pad->mTurboPressButtonFlags & 0x2001) != 0;
        up2     = (pad->mTurboPressButtonFlags & 0x4002) != 0;
    } else {
        up      = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        down    = (pad->mPad.mPressedButtonFlags >> 5) & 1;
        sels    = (pad->mTurboPressButtonFlags & 0x8004) != 0;
        down2   = ((pad->mTurboPressButtonFlags & 0x10000) | (pad->mTurboPressButtonFlags & 0x8)) != 0;
        confirm = (pad->mTurboPressButtonFlags & 0x2001) != 0;
        up2     = (pad->mTurboPressButtonFlags & 0x4002) != 0;
    }

    if (up) {
        self->mState = 4;
        self->mCur18.SetVisible(0);
        self->mScrollBar.requestScrollOut();
        playUISound(3);
    } else if (down) {
        self->mState = 4;
        self->mCur18.SetVisible(0);
        self->mScrollBar.requestScrollOut();
        if (self->mHintCount >= 5) {
            self->mCursorRow = 4;
            self->mTopRow = (u8)(self->mHintCount - 5);
        } else {
            self->mCursorRow = (u8)(self->mHintCount - 1);
            self->mTopRow = 0;
        }
        playUISound(6);
    } else if (sels) {
        // Row down with wrap: decrement the row pair, wrapping to the
        // (mHintCount-based) page end when both go negative.
        self->mCursorRow = (u8)(self->mCursorRow - 1);
        if (self->mCursorRow < 0) {
            self->mCursorRow = 0;
            self->mTopRow = (u8)(self->mTopRow - 1);
            if (self->mTopRow < 0) {
                if (self->mHintCount >= 5) {
                    self->mCursorRow = 4;
                    self->mTopRow = (u8)(self->mHintCount - 5);
                } else {
                    self->mCursorRow = (u8)(self->mHintCount - 1);
                    self->mTopRow = 0;
                }
            }
        }
        // Label the six slots and reposition the cursor.
        for (s32 i = 0; i < 6; i++) {
            char buf[0x20];
            sprintf(buf, "txt_%02d", i + 1);
            char* str = 0;
            s32 idx = i + self->mTopRow;
            s32 entry = (s32)self->mHintIds[idx];
            // Nested form: retail tests entry==0 on the fall-through path.
            if (entry == 0) {
                if (self->mHintIds[idx - 1] != 0) {
                    str = BdatTouchStringCell("MNU_col6",
                                        "name", 5);
                }
            } else {
                str = BdatTouchStringCell("CL6_hintlist",
                                    "title", entry);
            }
            LayoutSetTextBoxFmtValue(self->mLayout,
                          buf, str, 0);
        }
        char buf2[0x20];
        sprintf(buf2, "txt_%02d", self->mCursorRow + 1);
        // Root pane re-derived for every use - keeping it in a named local
        // across the virtual calls costs an extra callee-saved register.
        nw4r::lyt::Pane* pane1 = self->mLayout->GetRootPane()->FindPaneByName(buf2, true);
        nw4r::lyt::Pane* pane2 = self->mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 vec;
        ScalePaneWorldPos(&vec, pane1, pane2,
                      self->mLayout->GetRootPane());
        self->mCur18.setRootPaneTranslate(&vec);
        self->mScrollBar.PlaceThumb((u16)self->mTopRow);
        playUISound(1);
    } else if (down2) {
        // Row up with wrap: increment the row pair, resetting to 0/0 when the
        // page end is reached.
        if (self->mHintCount >= 5) {
            self->mCursorRow = (u8)(self->mCursorRow + 1);
            if (self->mCursorRow >= 5) {
                self->mCursorRow = 4;
                self->mTopRow = (u8)(self->mTopRow + 1);
                if (self->mTopRow >= (s32)self->mHintCount - 4) {
                    self->mCursorRow = 0;
                    self->mTopRow = 0;
                }
            }
        } else {
            self->mCursorRow = (u8)(self->mCursorRow + 1);
            if (self->mCursorRow >= (s32)self->mHintCount) {
                self->mCursorRow = 0;
            }
        }
        for (s32 i = 0; i < 6; i++) {
            char buf[0x20];
            sprintf(buf, "txt_%02d", i + 1);
            char* str = 0;
            s32 idx = i + self->mTopRow;
            s32 entry = (s32)self->mHintIds[idx];
            if (entry == 0) {
                if (self->mHintIds[idx - 1] != 0) {
                    str = BdatTouchStringCell("MNU_col6",
                                        "name", 5);
                }
            } else {
                str = BdatTouchStringCell("CL6_hintlist",
                                    "title", entry);
            }
            LayoutSetTextBoxFmtValue(self->mLayout,
                          buf, str, 0);
        }
        char buf2[0x20];
        sprintf(buf2, "txt_%02d", self->mCursorRow + 1);
        nw4r::lyt::Pane* pane1 = self->mLayout->GetRootPane()->FindPaneByName(buf2, true);
        nw4r::lyt::Pane* pane2 = self->mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 vec;
        ScalePaneWorldPos(&vec, pane1, pane2,
                      self->mLayout->GetRootPane());
        self->mCur18.setRootPaneTranslate(&vec);
        self->mScrollBar.PlaceThumb((u16)self->mTopRow);
        playUISound(1);
    } else if (confirm) {
        // Page down: jump one page back with wrap.
        if (self->mHintCount >= 5) {
            self->mTopRow = (u8)(self->mTopRow - 5);
            if (self->mTopRow < 0) {
                self->mCursorRow = (u8)((u8)self->mTopRow + 4);
                self->mTopRow = 0;
                if (self->mCursorRow < 0) {
                    self->mCursorRow = 0;
                }
            }
        } else {
            self->mCursorRow = 0;
            self->mTopRow = 0;
        }
        for (s32 i = 0; i < 6; i++) {
            char buf[0x20];
            sprintf(buf, "txt_%02d", i + 1);
            char* str = 0;
            s32 idx = i + self->mTopRow;
            s32 entry = (s32)self->mHintIds[idx];
            if (entry == 0) {
                if (self->mHintIds[idx - 1] != 0) {
                    str = BdatTouchStringCell("MNU_col6",
                                        "name", 5);
                }
            } else {
                str = BdatTouchStringCell("CL6_hintlist",
                                    "title", entry);
            }
            LayoutSetTextBoxFmtValue(self->mLayout,
                          buf, str, 0);
        }
        char buf2[0x20];
        sprintf(buf2, "txt_%02d", self->mCursorRow + 1);
        nw4r::lyt::Pane* pane1 = self->mLayout->GetRootPane()->FindPaneByName(buf2, true);
        nw4r::lyt::Pane* pane2 = self->mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 vec;
        ScalePaneWorldPos(&vec, pane1, pane2,
                      self->mLayout->GetRootPane());
        self->mCur18.setRootPaneTranslate(&vec);
        self->mScrollBar.PlaceThumb((u16)self->mTopRow);
        playUISound(1);
    } else if (up2) {
        // Page up: jump one page forward with wrap.
        if (self->mHintCount >= 5) {
            self->mTopRow = (u8)(self->mTopRow + 5);
            if (self->mTopRow > (s32)self->mHintCount - 5) {
                self->mCursorRow = (u8)((u8)self->mTopRow -
                                      ((s32)self->mHintCount - 5));
                self->mTopRow = (u8)(self->mHintCount - 5);
                if (self->mCursorRow >= 5) {
                    self->mCursorRow = 4;
                }
            }
        } else {
            self->mCursorRow = (u8)(self->mHintCount - 1);
            self->mTopRow = 0;
            if (self->mCursorRow < 0) {
                self->mCursorRow = 0;
            }
        }
        for (s32 i = 0; i < 6; i++) {
            char buf[0x20];
            sprintf(buf, "txt_%02d", i + 1);
            char* str = 0;
            s32 idx = i + self->mTopRow;
            s32 entry = (s32)self->mHintIds[idx];
            if (entry == 0) {
                if (self->mHintIds[idx - 1] != 0) {
                    str = BdatTouchStringCell("MNU_col6",
                                        "name", 5);
                }
            } else {
                str = BdatTouchStringCell("CL6_hintlist",
                                    "title", entry);
            }
            LayoutSetTextBoxFmtValue(self->mLayout,
                          buf, str, 0);
        }
        char buf2[0x20];
        sprintf(buf2, "txt_%02d", self->mCursorRow + 1);
        nw4r::lyt::Pane* pane1 = self->mLayout->GetRootPane()->FindPaneByName(buf2, true);
        nw4r::lyt::Pane* pane2 = self->mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 vec;
        ScalePaneWorldPos(&vec, pane1, pane2,
                      self->mLayout->GetRootPane());
        self->mCur18.setRootPaneTranslate(&vec);
        self->mScrollBar.PlaceThumb((u16)self->mTopRow);
        playUISound(1);
    }
}


// CCol6System::CCol6System - real member ctor; base ctors emit all three vptrs
// and the PTMF slots. The body initializes only this class's own members.
CCol6System::CCol6System(CProcess* parent)
    : mScn(reinterpret_cast<CScn*>(parent)), mFileHandle(0), mAnim90(0),
      mAnim94(0), mAnim98(0), mAnim9C(0), mFlagA0(0), mFlagA1(0),
      mFieldA2(0), mFieldA4(0), mCurPlayer(0), mPadA5_1(0), mCur1(0), mCur2(0),
      mSysWin1(0), mSysWin2(0) {

    // Camera/vector block: every CVec3 is built from a stack temp
    // CVec3(f,f,f) and copied memberwise (MWCC routes the bits through GPRs,
    // lfs/stfs-to-stack + lwz/stw), while the trailing float/byte pairs are
    // stored directly.
    f32 f = 0.0f;
    // Camera/vector block: every CVec3 is built from a stack temp
    // CVec3(f,f,f) and copied memberwise (MWCC routes the bits through GPRs,
    // lfs/stfs-to-stack + lwz/stw), while the trailing float/byte pairs are
    // stored directly.
    // NOTE (open item): retail assigns the eight anon-temp slots non-
    // monotonically (sp+20,2c,08,14 then +50,5c,38,44 - two passes of
    // [e2,e3,e0,e1] over one contiguous 0x60 block); every source form tried
    // (statement reorder, named locals both decl orders, local CVec3[8],
    // placement-new element ctors, record-pointer loop) yields descending
    // slots or extra out-of-line/round-trip code instead.
    mCamPos = ml::CVec3(f, f, f);
    mCamLookAt = ml::CVec3(f, f, f);
    mVec168 = ml::CVec3(f, f, f);
    mVec174 = ml::CVec3(f, f, f);
    mField180 = f;
    mField184 = 0;
    mVec188 = ml::CVec3(f, f, f);
    mVec194 = ml::CVec3(f, f, f);
    mVec1A0 = ml::CVec3(f, f, f);
    mVec1AC = ml::CVec3(f, f, f);
    mField1B8 = f;
    mField1BC = 0;
}

// CCol6System::~CCol6System() - real member destructor; MWCC emits the member
// sub-dtors in reverse declaration order (mSysWin2/mSysWin1/mCur2/mCur1/
// mMemRegion) and the base + in-charge delete forms itself.
CCol6System::~CCol6System() {}

// CCol6System::Init() - load the System.arc file through the embedded IWorkEvent
// interface (the +0x6C subobject; null-this-safe), then rebuild both embedded
// CSysWin bodies: construct a stack temp, memberwise-copy the non-vtable fields,
// destroy the temp, and dispatch the layout-build virtual at vtable +0x88.
void CCol6System::Init() {
    // Null-this-safe IWorkEvent subobject: default to `this` (0 when null) and
    // conditionally add +0x6C (retail: mr r30,r31 / beq / addi r30,r3,0x6c).
    IWorkEvent* evt = reinterpret_cast<IWorkEvent*>(this);
    if (this != 0) {
        evt = &static_cast<IWorkEvent&>(*this);
    }
    mFileHandle = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), sCol6ArcPath, evt, 0, 0);

    // Rebuild both windows from fresh temporaries (window 1 kind 2, window 2
    // kind 0), then load their System.arc layouts.
    mSysWin1 = CSysWin(2);
    mSysWin1.loadSystemArc();
    mSysWin2 = CSysWin(0);
    mSysWin2.loadSystemArc();
}

// CCol6System::Term() - wait for the VI draw to finish, detach the render
// callback, release both embedded windows/cursors and the layout/accessor/
// scratch region, then clear the CCol6System singleton global.
void CCol6System::Term() {
    CDeviceVI::waitForDrawDone();
    closeFileHandle(&mFileHandle);

    // The `if (this)` is the MWCC idiom that splits mr r4 / beq / addi +0x70
    // for the IScnRender subobject passed to removeRenderCB.
    IScnRender* render = reinterpret_cast<IScnRender*>(this);
    if (this != 0) {
        render = &static_cast<IScnRender&>(*this);
    }
    mScn->removeRenderCB(render);

    mFlagA0 = 0;
    mCur1.cleanup();
    mCur2.cleanup();
    mSysWin1.termLayout();
    mSysWin2.termLayout();

    // The outer guard plus delete's own null-check reproduce retail's two beq's
    // on the same CR0 test (MWCC D2-inlined-into-D1 artifact).
    if (mLayout != 0) {
        delete mLayout;
        mLayout = 0;
    }

    releaseArcResourceAccessor(mArcAccessor);
    mArcAccessor = 0;
    mMemRegion.deleteRegion();
    sCol6InviteInstance = 0;
}

// CCol6System::Move() - main state machine (mFieldA4 switch, states 0..0x27):
// anim-wait states drive the four layout anims and reposition the cursors,
// input states dispatch to the item-box handlers, and the camera/fade states
// post the camera moves through the CfGameManager API. All states fall
// through to the common tail (anim-host tick, cursor/window updates).
void CCol6System::Move() {
    if (IsMenuState621F0() == 0 || mFlagA0 == 0 || mSysWin1.isReady() == 0 ||
        mSysWin2.isReady() == 0) {
        return;
    }

    switch (mFieldA4) {
    case 0:
        mFieldA4 = 1;
        playUISound(0x6d);
        break;

    case 1:
        // Out anim finished: swap the pair and open the box.
        if (advanceAnimTransform(mAnim90, 1.0f) == 0) break;
        mFieldA4 = 2;
        mLayout->SetAnimationEnable(mAnim98, 0);
        mLayout->SetAnimationEnable(mAnim9C, 0);
        mLayout->SetAnimationEnable(mAnim90, 0);
        mLayout->SetAnimationEnable(mAnim94, 1);
        break;

    case 2:
        // In anim finished: position the player-selection cursor.
        if (advanceAnimTransform(mAnim94, 1.0f) == 0) break;
        mFieldA4 = 3;
        mCur1.SetVisible(1);
        if (mSysWin1.isOpened() != 0) {
            nw4r::math::VEC3 pos;
            CSysWin::getPaneScreenPos(&pos, &mSysWin1, mPadA5_1);
            mCur2.setRootPaneTranslate(&pos);
        } else {
            char buf[0x20];
            if (mFieldA4 >= 6) {
                sprintf(buf, "nul_sel%02d", mCurPlayer + 1);
            } else {
                sprintf(buf, "txt_%02d", mCurPlayer + 1);
            }
            nw4r::lyt::Pane* pane1 = mLayout->GetRootPane()->FindPaneByName(buf, true);
            nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
            nw4r::math::VEC3 vec;
            ScalePaneWorldPos(&vec, pane1, pane2, mLayout->GetRootPane());
            mCur1.setRootPaneTranslate(&vec);
        }
        break;

    case 3:
        col6PadHandle(this);
        break;

    case 4:
        // In anim done: swap back and close.
        if (AnimRewindFrame(mAnim94, 1.0f) == 0) break;
        mFieldA4 = 5;
        mLayout->SetAnimationEnable(mAnim94, 0);
        mLayout->SetAnimationEnable(mAnim98, 0);
        mLayout->SetAnimationEnable(mAnim9C, 0);
        mLayout->SetAnimationEnable(mAnim90, 1);
        break;

    case 5:
        // Out anim done: resolve the target index from the player slot.
        if (AnimRewindFrame(mAnim90, 1.0f) == 0) break;
        mField60 = 0xff;
        if (mCurPlayer == 2) mField60 = 1;
        else if (mCurPlayer == 1) mField60 = 2;
        mCurPlayer = 0;
        mField64 = 1;
        break;

    case 6:
        // Second-layer out anim: switch to the box anim and reset the cursor.
        if (advanceAnimTransform(mAnim98, 1.0f) == 0) break;
        mFieldA4 = 7;
        mLayout->SetAnimationEnable(mAnim90, 0);
        mLayout->SetAnimationEnable(mAnim94, 0);
        mLayout->SetAnimationEnable(mAnim98, 0);
        mLayout->SetAnimationEnable(mAnim9C, 1);
        mCurPlayer = 0;
        mCur1.SetVisible(1);
        if (mSysWin1.isOpened() != 0) {
            nw4r::math::VEC3 pos;
            CSysWin::getPaneScreenPos(&pos, &mSysWin1, mPadA5_1);
            mCur2.setRootPaneTranslate(&pos);
        } else {
            char buf[0x20];
            if (mFieldA4 >= 6) {
                sprintf(buf, "nul_sel%02d", mCurPlayer + 1);
            } else {
                sprintf(buf, "txt_%02d", mCurPlayer + 1);
            }
            nw4r::lyt::Pane* pane1 = mLayout->GetRootPane()->FindPaneByName(buf, true);
            nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
            nw4r::math::VEC3 vec;
            ScalePaneWorldPos(&vec, pane1, pane2, mLayout->GetRootPane());
            mCur1.setRootPaneTranslate(&vec);
        }
        break;

    case 7:
        col6SwitchBox(this);
        break;

    case 8:
        // Box anim done: resolve target.
        if (advanceAnimTransform(mAnim9C, 1.0f) == 0) break;
        mField60 = 0xff;
        mField64 = 1;
        break;

    case 9:
        // Close the box: reset the player and position the cursor.
        if (AnimRewindFrame(mAnim98, 1.0f) == 0) break;
        mFieldA4 = 3;
        mCurPlayer = 0;
        mCur1.SetVisible(1);
        if (mSysWin1.isOpened() != 0) {
            nw4r::math::VEC3 pos;
            CSysWin::getPaneScreenPos(&pos, &mSysWin1, mPadA5_1);
            mCur2.setRootPaneTranslate(&pos);
        } else {
            char buf[0x20];
            if (mFieldA4 >= 6) {
                sprintf(buf, "nul_sel%02d", mCurPlayer + 1);
            } else {
                sprintf(buf, "txt_%02d", mCurPlayer + 1);
            }
            nw4r::lyt::Pane* pane1 = mLayout->GetRootPane()->FindPaneByName(buf, true);
            nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
            nw4r::math::VEC3 vec;
            ScalePaneWorldPos(&vec, pane1, pane2, mLayout->GetRootPane());
            mCur1.setRootPaneTranslate(&vec);
        }
        break;

    case 0xa:
        // Window 1 active: switch to the slot-selection state.
        if (mSysWin1.isActive() == 0) break;
        mFieldA4 = 0xb;
        mPadA5_1 = 0;
        mCur2.SetVisible(1);
        if (mSysWin1.isOpened() != 0) {
            nw4r::math::VEC3 pos;
            CSysWin::getPaneScreenPos(&pos, &mSysWin1, mPadA5_1);
            mCur2.setRootPaneTranslate(&pos);
        } else {
            char buf[0x20];
            if (mFieldA4 >= 6) {
                sprintf(buf, "nul_sel%02d", mCurPlayer + 1);
            } else {
                sprintf(buf, "txt_%02d", mCurPlayer + 1);
            }
            nw4r::lyt::Pane* pane1 = mLayout->GetRootPane()->FindPaneByName(buf, true);
            nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
            nw4r::math::VEC3 vec;
            ScalePaneWorldPos(&vec, pane1, pane2, mLayout->GetRootPane());
            mCur1.setRootPaneTranslate(&vec);
        }
        break;

    case 0xb:
        col6WinScroll(this);
        break;

    case 0xc:
        // Window 1 active: confirm posts the item-box sync, up re-opens.
        if (mSysWin1.isActive() == 0) break;
        if ((s8)mPadA5_1 == 0) {
            mFieldA4 = 0xd;
            CUICfManager_queueFadeMenu(0, 0, -1.0f, -1.0f,
                          -1.0f);
            Col6_SyncBoxSlot_0EE4(this, mCurPlayer);
        } else {
            mFieldA4 = 7;
            mCur1.SetVisible(1);
            if (mSysWin1.isOpened() != 0) {
                nw4r::math::VEC3 pos;
                CSysWin::getPaneScreenPos(&pos, &mSysWin1, mPadA5_1);
                mCur2.setRootPaneTranslate(&pos);
            } else {
                char buf[0x20];
                if (mFieldA4 >= 6) {
                    sprintf(buf, "nul_sel%02d", mCurPlayer + 1);
                } else {
                    sprintf(buf, "txt_%02d", mCurPlayer + 1);
                }
                nw4r::lyt::Pane* pane1 = mLayout->GetRootPane()->FindPaneByName(buf, true);
                nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
                nw4r::math::VEC3 vec;
                ScalePaneWorldPos(&vec, pane1, pane2, mLayout->GetRootPane());
                mCur1.setRootPaneTranslate(&vec);
            }
        }
        break;

    case 0xd:
        col6DoOpenBox(this);
        break;

    case 0xe:
        // Fade idle: resolve target and flag.
        if (getFadeMenu() != 0) break;
        mField60 = 0xff;
        mField64 = 1;
        break;

    case 0xf:
        // Sound done: fade out and move the camera to the stored position.
        if (CfSoundMan_TouchSlotById(mFieldA2) != 0) break;
        mFieldA4 = 0x10;
        CUICfManager_queueFadeMenu(2, 0, -1.0f, -1.0f,
                      -1.0f);
        cf::CfGameManager::notifyBattleSystem(9, 0, 0, 0, 0);
        cf::CfGameManager::isEffectReady(
            0, &mCamPos, &mCamLookAt, 0, 0.0f);
        cf::CfGameManager::notifyCameraManager();
        break;

    case 0x10:
        mFieldA4 = 0x11;
        cf::CfGameManager::notifyBattleSystem(
            9, 0, (s32)mField180, mField184, 0);
        cf::CfGameManager::isEffectReady(
            (u16)mField180, &mVec168, &mVec174, mField184,
            0.0f);
        cf::CfGameManager::notifyCameraManager();
        break;

    case 0x11:
        if (getFadeMenu() != 0) break;
        mFieldA4 = 0x12;
        break;

    case 0x12:
        if (cf::CfGameManager::isCameraReady() != 0) break;
        mFieldA4 = 0x13;
        cf::CfGameManager::notifyBattleSystem(9, 0, 0, 0, 0);
        cf::CfGameManager::isEffectReady(
            0, &mVec188, &mVec194, 0, 0.0f);
        cf::CfGameManager::notifyCameraManager();
        break;

    case 0x13:
        if (cf::CfGameManager::isCameraReady() != 0) break;
        mFieldA4 = 0x14;
        cf::CfGameManager::notifyBattleSystem(
            9, 0, (s32)mField1B8, mField1BC, 0);
        cf::CfGameManager::isEffectReady(
            (u16)mField1B8, &mVec1A0, &mVec1AC, mField1BC,
            0.0f);
        cf::CfGameManager::notifyCameraManager();
        break;

    case 0x14:
        Col6Win2_2C40(this);
        break;

    case 0x15:
        // Fade idle: fade out and clear the block flags.
        {
            CCol6Fade* fade = getFadeMenu();
            if (fade == 0) break;
            if (isFadeActive(fade) != 0) break;
        }
        mFieldA4 = 0xe;
        CUICfManager_queueFadeMenu(2, 0, -1.0f, -1.0f,
                      -1.0f);
        cf::CfGameManager::lookupEffectForResource(0, 0, 0);
        break;

    case 0x16:
        Col6_OpenBox_2DB4(this);
        break;

    case 0x17:
        mFieldA4 = 0x18;
        cf::CfGameManager::notifyBattleSystem(
            9, 0, (s32)mField180, mField184, 0);
        cf::CfGameManager::isEffectReady(
            (u16)mField180, &mVec168, &mVec174, mField184,
            0.0f);
        cf::CfGameManager::notifyCameraManager();
        break;

    case 0x18:
        if (getFadeMenu() != 0) break;
        mFieldA4 = 0x19;
        break;

    case 0x19:
        if (cf::CfGameManager::isCameraReady() != 0) break;
        mFieldA4 = 0x1a;
        cf::CfGameManager::notifyBattleSystem(9, 0, 0, 0, 0);
        cf::CfGameManager::isEffectReady(
            0, &mVec188, &mVec194, 0, 0.0f);
        cf::CfGameManager::notifyCameraManager();
        break;

    case 0x1a:
        if (cf::CfGameManager::isCameraReady() != 0) break;
        mFieldA4 = 0x1b;
        cf::CfGameManager::notifyBattleSystem(
            9, 0, (s32)mField1B8, mField1BC, 0);
        cf::CfGameManager::isEffectReady(
            (u16)mField1B8, &mVec1A0, &mVec1AC, mField1BC,
            0.0f);
        cf::CfGameManager::notifyCameraManager();
        break;

    case 0x1b:
        // Window-2 join banner for the current player count.
        if (cf::CfGameManager::isCameraReady() != 0) break;
        mFieldA4 = 0x20;
        {
            u8 cnt = (u8)CtrlRemote_TouchBitByArg(0x802);
            char* s1 = BdatTouchStringCell("MNU_col6", "name",
                                     cnt + 0x67);
            char* s2 = BdatTouchStringCell("MNU_col6", "name",
                                     cnt + 0x6c);
            ml::FixStr<128> buf;
            buf.format("%s<n>%s", s1, s2);
            mSysWin2.setKindContent(reinterpret_cast<char*>(buf.mString), 0);
            mSysWin2.openPhase1();
            cf::CfSoundMan::playActorSound(1, 0x134, 0, 0, 1.0f);
        }
        break;

    case 0x1c:
        col6Win2Count(this);
        break;

    case 0x1d:
        // Window 2 active: pad-confirm closes it; otherwise reopen.
        if (mSysWin2.isOpened() != 0) {
            if (mSysWin2.isActive() != 0) {
                CPad* pad = cf::CfGameManager::getCurrentPad();
                u32 cond;
                if (cf::CfGameManager::isClassicController(-1) != 0) {
                    cond = (pad->mPressedButtonFlags & 0x200000) != 0;
                } else {
                    cond = (pad->mPressedButtonFlags & 0x10) != 0;
                }
                if (cond != 0) mSysWin2.advancePhase3();
            }
        } else {
            mFieldA4 = 7;
        }
        break;

    case 0x20:
        Col6_Win2CountLadder_3614(this);
        break;

    case 0x21:
        Col6_Win2Interact_378C(this);
        break;

    case 0x22:
        col6Win2PerPl(this);
        break;

    case 0x23:
        if (mSysWin2.isOpened() != 0) {
            if (mSysWin2.isActive() != 0) {
                CPad* pad = cf::CfGameManager::getCurrentPad();
                u32 cond;
                if (cf::CfGameManager::isClassicController(-1) != 0) {
                    cond = (pad->mPressedButtonFlags & 0x200000) != 0;
                } else {
                    cond = (pad->mPressedButtonFlags & 0x10) != 0;
                }
                if (cond != 0) mSysWin2.advancePhase3();
            }
        } else {
            mFieldA4 = 0x24;
            char* s = BdatTouchStringCell("MNU_col6", "name",
                                     0x7c);
            u16 id = BdatGetU16ByTableKey("CL6_rwdlist",
                                   "itemID",
                                   mCurPlayer + 1);
            UIWin_CreateItemMulti(id, 0, 0, 0, 0, 1, 0, 1, 0);
        }
        break;

    case 0x24:
        col6JoinCheck(this);
        break;

    case 0x25:
        if (mSysWin2.isOpened() != 0) {
            if (mSysWin2.isActive() != 0) {
                CPad* pad = cf::CfGameManager::getCurrentPad();
                u32 cond;
                if (cf::CfGameManager::isClassicController(-1) != 0) {
                    cond = (pad->mPressedButtonFlags & 0x200000) != 0;
                } else {
                    cond = (pad->mPressedButtonFlags & 0x10) != 0;
                }
                if (cond != 0) mSysWin2.advancePhase3();
            }
        } else {
            mFieldA4 = 0x26;
            char* s = BdatTouchStringCell("MNU_col6", "name",
                                     0x7c);
            u16 id = BdatGetU16ByTableKey("CL6_rwdlist",
                                   "itemID", 5);
            UIWin_CreateItemMulti(id, 0, 0, 0, 0, 1, 0, 1, 0);
        }
        break;

    case 0x26:
        if (GetItemMulti_IsActiveFlag() != 0) break;
        if (Col6_ScanItemSlots_D310()) {
            Col6_ReserveBoxSlot_D3A0();
            mFieldA4 = 0x15;
            CUICfManager_queueFadeMenu(0, 0, -1.0f, -1.0f, -1.0f);
            break;
        }
        mFieldA4 = 0x15;
        CUICfManager_queueFadeMenu(0, 0, -1.0f, -1.0f, -1.0f);
        break;

    case 0x27:
        if (mSysWin2.isOpened() != 0) {
            if (mSysWin2.isActive() != 0) {
                CPad* pad = cf::CfGameManager::getCurrentPad();
                u32 cond;
                if (cf::CfGameManager::isClassicController(-1) != 0) {
                    cond = (pad->mPressedButtonFlags & 0x200000) != 0;
                } else {
                    cond = (pad->mPressedButtonFlags & 0x10) != 0;
                }
                if (cond != 0) mSysWin2.advancePhase3();
            }
        } else {
            mFieldA4 = 0x28;
            char* s = BdatTouchStringCell("MNU_col6", "name",
                                     0x80);
            mSysWin2.setKindContent(s, 0);
            mSysWin2.openPhase1();
        }
        break;

    case 0x28:
        // Window 2 active: pad-confirm closes it; otherwise fade out.
        if (mSysWin2.isOpened() != 0) {
            if (mSysWin2.isActive() != 0) {
                CPad* pad = cf::CfGameManager::getCurrentPad();
                u32 cond;
                if (cf::CfGameManager::isClassicController(-1) != 0) {
                    cond = (pad->mPressedButtonFlags & 0x200000) != 0;
                } else {
                    cond = (pad->mPressedButtonFlags & 0x10) != 0;
                }
                if (cond != 0) mSysWin2.advancePhase3();
            }
        } else {
            mFieldA4 = 0x15;
            CUICfManager_queueFadeMenu(0, 0, -1.0f, -1.0f,
                          -1.0f);
        }
        break;

    default:
        break;
    }

    // Common tail: per-frame updates.
    mLayout->Animate(0);
    mCur1.Update();
    mCur2.Update();
    mSysWin1.dispatchPhase();
    mSysWin2.dispatchPhase();
}

// Col6_SysOnFile_0118 - second layout file-load completion handler: create the
// scratch region + host, detach the arc buffer into a fresh accessor, build
// the layout (col6SysLayout), flag it ready and register the render callback.
int Col6_SysOnFile_0118(CCol6System* self, CEventFile* event) {
    // Same shape as Col6_HintOnFile_DB08: late failure label (no dtor on that
    // path), host scoped to the success block, pool base materialized after
    // getHandleMEM2.
    if (self->mFileHandle != event->mFileHandle) goto fail;

    {
        u8* data;

        mtl::ALLOC_HANDLE mem = mtl::MemManager::getHandleMEM2();
        self->mMemRegion.createRegion(mem, 0x20000, "CCol6System", 0);
        Class_8045F858 host(&self->mMemRegion);

        CFileHandle* handle = self->mFileHandle;
        data = handle->mData;
        handle->mData = 0;
        mtl::MemManager::setMemInitFlag(false);

        self->mArcAccessor = CLibLayout::createArcResourceAccessor();
        self->mArcAccessor->Attach(data, "arc");
        col6SysLayout(self);
        self->mFlagA0 = 1;

        IScnRender* render = reinterpret_cast<IScnRender*>(self);
        if (self != 0) {
            render = &static_cast<IScnRender&>(*self);
        }
        self->mScn->addRenderCB(render, 0xd, 0);

        self->mFileHandle = 0;
        self->mMemRegion.validateHeap();
    }
    return 1;
fail:
    return 0;
}

// cbRenderBefore - draw both embedded windows through a stack DrawInfo.
// Gates 1-3 are single beq-to-exit branches; gate 4 must stay as the
// two-instruction bne-body / b-exit pair, so use the goto-body/goto-end
// split (CCol6Hint::cbRenderBefore precedent).
void CCol6System::cbRenderBefore(CScn*) {
    if (IsMenuState621F0() == 0) goto end;
    if (mFlagA0 == 0) goto end;
    if (mSysWin1.isReady() == 0) goto end;
    if (mSysWin2.isReady() != 0) goto draw;
    goto end;
end:
    return;
draw:
    GXSetZMode((GXBool)0, GX_NEVER, (GXBool)0);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    if (mFlagA1 == 0) {
        drawLayout(mLayout, &drawInfo, 0, 1);
        mCur1.DrawLayout(&drawInfo);
        mSysWin1.drawLayout(reinterpret_cast<nw4r::lyt::DrawInfo*>(&drawInfo));
        mCur2.DrawLayout(&drawInfo);
    }
    mSysWin2.drawLayout(reinterpret_cast<nw4r::lyt::DrawInfo*>(&drawInfo));
}

// col6SysCreate - item-box system-window factory (same shape as
// col6HintAlloc, but constructs a 0x240-byte CCol6System and uses its own
// singleton global sCol6InviteInstance).
IUIWindow* col6SysCreate(CProcess* pParent, CScn* pScene) {
    if (sCol6InviteInstance != 0) {
        return 0;
    }

    CCol6System* obj =
        new (CWorkThreadSystem::getWorkMem()) CCol6System(reinterpret_cast<CProcess*>(pScene));
    sCol6InviteInstance = (int)(uintptr_t)obj;
    reinterpret_cast<CProcess*>((uintptr_t)sCol6InviteInstance)->Regist(pParent, false);
    return reinterpret_cast<IUIWindow*>((uintptr_t)sCol6InviteInstance);
}

// col6SysLayout - builds the second CCol6System layout: attaches the arc
// ("out" + four anims), binds the device font, labels the 21 count panes when
// the font value is present, rebuilds both embedded cursors, labels the
// player-count rows and summary panes, then refreshes the per-player item box
// (col6FillSlots) and writes the reserved-slot count string.
void col6SysLayout(CCol6System* self) {
    s32 cnt; u32 i;
    self->mCurPlayer = 0;

    buildLayout(&self->mLayout, self->mArcAccessor, "mf35_rv00.brlyt");
    bindLayoutAnimTransform(self->mLayout, &self->mAnim90, self->mArcAccessor, "mf35_rv00_in.brlan");
    bindLayoutAnimTransform(self->mLayout, &self->mAnim94, self->mArcAccessor, "mf35_rv00_info_in.brlan");
    bindLayoutAnimTransform(self->mLayout, &self->mAnim98, self->mArcAccessor, "mf35_rv00_next.brlan");
    bindLayoutAnimTransform(self->mLayout, &self->mAnim9C, self->mArcAccessor, "mf35_rv00_out.brlan");

    // Bind the device font into the layout's root pane.
    nw4r::lyt::Pane* rootPane =
        self->mLayout->GetRootPane();
    IDeviceFontInfo* fontObj = static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(
        1, self->mLayout));
    ApplyFontToTxtPanes(rootPane, fontObj->getFont());

    // If the font value is present, label all 21 count panes with it.
    u32 fontVal = (u32)CUICfManager_getPackedFont9C();
    if (fontVal != 0) {
        setLayoutTextBoxFont(self->mLayout, "txt_now02", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_now_val01", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_now_val02", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_num01", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_num02", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_num03", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_num04", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_mat_val01", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_mat_val02", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_mat_val03", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_mat_val04", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_mat_val05", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_gold00", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_gold01", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_mat_val01_01", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_mat_val02_01", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_mat_val03_01", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_mat_val04_01", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_mat_val05_01", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_gold00_01", fontVal);
        setLayoutTextBoxFont(self->mLayout, "txt_gold01_01", fontVal);
    }

    // Start the four anims (setAnim at +0x2C) and tick once (+0x38).
    self->mLayout->SetAnimationEnable(self->mAnim94, 0);
    self->mLayout->SetAnimationEnable(self->mAnim98, 0);
    self->mLayout->SetAnimationEnable(self->mAnim9C, 0);
    self->mLayout->SetAnimationEnable(self->mAnim90, 1);
    self->mLayout->Animate(0);

    // Rebuild cursor 1 (mCur1 at +0xA8) from a stack temp (data fields only).
    self->mCur1 = CCur18(CUICfManager_getArcResourceAccessor());
    self->mCur1.initLayout();

    // Rebuild cursor 2 (mCur2 at +0xC0) from a stack temp (data fields only).
    self->mCur2 = CCur18(CUICfManager_getArcResourceAccessor());
    self->mCur2.initLayout();

    // Label the two count panes.
    LayoutSetTextBoxFmtValue(self->mLayout, "txt_title",
                  BdatTouchStringCell("MNU_col6", "name", 0x1c),
                  0);
    LayoutSetTextBoxFmtValue(self->mLayout, "txt_help",
                  BdatTouchStringCell("MNU_col6", "name", 0x1),
                  0);

    // Three slot labels: formatted pane name, then the per-slot name char.
    for (s32 i = 0; i < 3; i++) {
        char buf[0x20];
        sprintf(buf, "txt_%02d", i + 1);
        LayoutSetTextBoxFmtValue(self->mLayout, buf,
                      BdatTouchStringCell("MNU_col6", "name",
                                    i + 2),
                      0);
    }

    // Blank rows and static summary labels.
    LayoutSetTextBoxFmtValue(self->mLayout, "txt_04",
                  "", 0);
    LayoutSetTextBoxFmtValue(self->mLayout, "txt_05",
                  "", 0);
    char* s1e = BdatTouchStringCell("MNU_col6", "name", 0x1e);
    LayoutSetTextBoxFmtValue(self->mLayout, "txt_mes", s1e, 0);
    LayoutSetTextBoxFmtValue(self->mLayout, "txt_sel05",
                  BdatTouchStringCell("MNU_col6", "name", 5), 0);
    LayoutSetTextBoxFmtValue(self->mLayout, "txt_material",
                  BdatTouchStringCell("MNU_col6", "name", 0x43),
                  0);
    LayoutSetTextBoxFmtValue(self->mLayout, "txt_material_01",
                  BdatTouchStringCell("MNU_col6", "name", 0x47),
                  0);

    char* s46 = BdatTouchStringCell("MNU_col6", "name", 0x46);

    // Four player-count rows: count pane + two sub-labels per row.
    for (s32 i = 0; i < 4; i++) {
        u8 idx = (u8)(i + 1);
        u32 c = CtrlRemote_TouchBitByArg(i + 0x7fe);
        char buf[0x20];
        sprintf(buf, "txt_num%02d", idx);
        setLayoutTextBoxNumber(self->mLayout, buf, c);
        sprintf(buf, "txt_lv%02d", idx);
        LayoutSetTextBoxFmtValue(self->mLayout, buf, s46, 0);
        sprintf(buf, "txt_sel%02d", idx);
        LayoutSetTextBoxFmtValue(self->mLayout, buf,
                      BdatTouchStringCell("MNU_col6", "name",
                                    i + 0x3d),
                      0);
    }

    col6FillSlots(self, self->mCurPlayer);

    // Remaining summary rows.
    LayoutSetTextBoxFmtValue(self->mLayout, "txt_now",
                  BdatTouchStringCell("MNU_col6", "name", 0x15),
                  0);
    LayoutSetTextBoxFmtValue(self->mLayout, "txt_now01",
                  BdatTouchStringCell("MNU_col6", "name", 0x16),
                  0);
    LayoutSetTextBoxFmtValue(self->mLayout, "txt_now02",
                  BdatTouchStringCell("MNU_col6", "help", 0x16),
                  0);
    LayoutSetTextBoxFmtValue(self->mLayout, "txt_now03",
                  BdatTouchStringCell("MNU_col6", "name", 0x17),
                  0);
    LayoutSetTextBoxFmtValue(self->mLayout, "txt_now04",
                  BdatTouchStringCell("MNU_col6", "help", 0x17),
                  0);
    LayoutSetTextBoxFmtValue(self->mLayout, "txt_now05",
                  BdatTouchStringCell("MNU_col6", "name", 0x18),
                  0);

    // Player counts on the two slots.
    setLayoutTextBoxNumber(self->mLayout,
                                            "txt_now_val01",
                                            CtrlRemote_TouchBitByArg(0x7fc));
    setLayoutTextBoxNumber(self->mLayout,
                                            "txt_now_val02",
                                            CtrlRemote_TouchBitByArg(0x7fd));

    // Reserved-slot count string: 0x19 if any reserved slot is populated.
    cnt = 0x1a;
    for (i = 0; i < 5; i++) {
        u8 idx = (u8)i;
        if ((s32)CtrlRemote_TouchBitByArg(idx + 0x804) == 1) {
            cnt = 0x19;
            break;
        }
    }
    char* s2b6 = BdatTouchStringCell("MNU_col6", "name", cnt);
    LayoutSetTextBoxFmtValue(self->mLayout, "txt_now06", s2b6, 0);
}

// col6FillSlots - refresh the item-box layout for a player slot: write the
// four player-count labels, then either (count < 5) fill the per-slot item
// panes from the item table, or blank them; an out-of-range slot blanks
// everything.
void col6FillSlots(CCol6System* self, s32 playerIdx) {
    char* name;
    // Four player-count labels (0x7fe + 0..3).
    for (s32 i = 0; i < 4; i++) {
        u32 num = CtrlRemote_TouchBitByArg(i + 0x7fe);
        char buf[0x20];
        sprintf(buf, "txt_num%02d", i + 1);
        setLayoutTextBoxNumber(self->mLayout, buf, num);
    }

    if (playerIdx < 4) {
        s32 f = (s32)CtrlRemote_TouchBitByArg((u32)(playerIdx + 0x7fe));
        char* str = BdatTouchStringCell("MNU_col6", "help",
                                  f + playerIdx * 6 + 0x1f);
        LayoutSetTextBoxFmtValue(self->mLayout, "txt_comment", str, 0);

        if (f < 5) {
            f = f + playerIdx * 5 + 1;
            setLayoutTextBoxNumber(self->mLayout, "txt_gold01",
                                   BdatGetU16ByTableKey("CL6_materiallist", "money", f) * 100);
            char* s3 = BdatTouchStringCell("MNU_item",
                                     "name", 3);
            LayoutSetTextBoxFmtValue(self->mLayout, "txt_gold00", s3, 0);
            setLayoutTextBoxNumber(
                self->mLayout, "txt_gold01_01", CItemBlock_getPtr20E8());
            char* s4 = BdatTouchStringCell("MNU_item",
                                     "name", 3);
            LayoutSetTextBoxFmtValue(self->mLayout, "txt_gold00_01", s4, 0);

            // Per-slot rows: 4 format strings + a lookup for the count value.
            for (s32 i = 0; i < 5; i++) {
                u8 idx = (u8)(i + 1);
                char buf148[0x20];
                sprintf(buf148, "txt_material%02d", idx);
                char buf128[0x20];
                sprintf(buf128, "txt_mat_val%02d", idx);
                char buf108[0x20];
                sprintf(buf108, "txt_mat_val%02d_01", idx);
                char bufE8[0x20];
                sprintf(bufE8, "material%d", idx);
                u32 id2 = BdatGetU16ByTableKey("CL6_materiallist", bufE8, f);
                if (id2 != 0) {
                    BdatGetItemType(id2);
                    BdatGetItemId(id2);
                    name = BuildItemNameStr(id2);
                    char bufC8[0x20];
                    sprintf(bufC8, "number%d", idx);
                    u8 v = (u8)BdatGetU8ByTableKey("CL6_materiallist", bufC8, f);
                    LayoutSetTextBoxFmtValue(self->mLayout, buf148, name, 0);
                    setLayoutTextBoxNumber(self->mLayout,
                                                            buf128, v);
                    u32 cnt = CItem_sumFamilyByte6(id2);
                    setLayoutTextBoxNumber(self->mLayout,
                                                            buf108, cnt);
                } else {
                    LayoutSetTextBoxFmtValue(self->mLayout, buf148,
                                  "", 0);
                    LayoutSetTextBoxFmtValue(self->mLayout, buf128,
                                  "", 0);
                    LayoutSetTextBoxFmtValue(self->mLayout, buf108,
                                  "", 0);
                }
            }
        } else {
            LayoutSetTextBoxFmtValue(self->mLayout, "txt_gold00",
                          "", 0);
            LayoutSetTextBoxFmtValue(self->mLayout, "txt_gold01",
                          "", 0);
            LayoutSetTextBoxFmtValue(self->mLayout, "txt_gold00_01",
                          "", 0);
            LayoutSetTextBoxFmtValue(self->mLayout, "txt_gold01_01",
                          "", 0);
            for (s32 i = 0; i < 5; i++) {
                u8 idx = (u8)(i + 1);
                char bufA8[0x20];
                sprintf(bufA8, "txt_material%02d", idx);
                char buf88[0x20];
                sprintf(buf88, "txt_mat_val%02d", idx);
                char buf68[0x20];
                sprintf(buf68, "txt_mat_val%02d_01", idx);
                LayoutSetTextBoxFmtValue(self->mLayout, bufA8,
                              "", 0);
                LayoutSetTextBoxFmtValue(self->mLayout, buf88,
                              "", 0);
                LayoutSetTextBoxFmtValue(self->mLayout, buf68,
                              "", 0);
            }
        }
    } else {
        LayoutSetTextBoxFmtValue(self->mLayout, "txt_comment",
                      "", 0);
        LayoutSetTextBoxFmtValue(self->mLayout, "txt_gold00",
                      "", 0);
        LayoutSetTextBoxFmtValue(self->mLayout, "txt_gold01",
                      "", 0);
        LayoutSetTextBoxFmtValue(self->mLayout, "txt_gold00_01",
                      "", 0);
        LayoutSetTextBoxFmtValue(self->mLayout, "txt_gold01_01",
                      "", 0);
        for (s32 i = 0; i < 5; i++) {
            u8 idx = (u8)(i + 1);
            char buf48[0x20];
            sprintf(buf48, "txt_material%02d", idx);
            char buf28[0x20];
            sprintf(buf28, "txt_mat_val%02d", idx);
            char buf8[0x20];
            sprintf(buf8, "txt_mat_val%02d_01", idx);
            LayoutSetTextBoxFmtValue(self->mLayout, buf48, "", 0);
            LayoutSetTextBoxFmtValue(self->mLayout, buf28, "", 0);
            LayoutSetTextBoxFmtValue(self->mLayout, buf8, "", 0);
        }
    }
}

// Col6_SyncBoxSlot_0EE4 - item-box sync ladder: for a given item slot (<4) with a
// populated table row, format per-slot sub-ids, resolve the item instances and
// reconcile counts, calling the instance-sync virtual or the delta adjuster
// when the counted stack differs from the table value. The first parameter
// (r3) is unused by the retail body - the slot index arrives in r4.
void Col6_SyncBoxSlot_0EE4(CCol6System* self, s32 arg) {
    if (arg >= 4) return;
    s32 f = (s32)CtrlRemote_TouchBitByArg((u32)(arg + 0x7fe));
    if (f >= 5) return;
    // Retail accumulates arg*4 into a temp (compound +=), then forms
    // n = f + temp + 1 so the adds land in n's callee-saved home register.
    s32 tmp = arg * 4;
    tmp += arg;
    s32 n = f + tmp + 1;
    u16 id = (u16)BdatGetU16ByTableKey(
        "CL6_materiallist", "money",
        (u32)n);
    CItemBlock_setCount((s32)CItemBlock_getPtr20E8() - (s32)id * 100);

    char buf1[0x20];
    char buf2[0x20];
    for (s32 i = 0; i < 5; i++) {
        u8 idx = (u8)(i + 1);
        sprintf(buf1, "material%d", idx);
        u16 id2 = (u16)BdatGetU16ByTableKey(
            "CL6_materiallist", buf1, (u32)n);
        if (id2 == 0) continue;
        sprintf(buf2, "number%d", idx);
        u8 v = (u8)BdatGetU8ByTableKey(
            "CL6_materiallist", buf2, (u32)n);
        void* item = CItem_findRecByFamily(id2);
        if (item == 0) continue;
        s32 count = (s32)CItem_sumFamilyByte6(id2);
        if (count == (s32)v) {
            CItemImpl* inst =
                CItem_initItemImplInstances((CItemData*)item);
            inst->vf10((CItemData*)item);
        } else {
            CItemData_initFromFamily(item, id2, (u32)(count - v));
        }
    }
}

// Col6_ValidateBox_1024 - validate the item box for the player index at +0xA5: the
// total owned count must cover the needed quantity (table id * 100), and each
// of the five sub-slots must have its item present with a sufficient count.
int Col6_ValidateBox_1024(CCol6System* self) {
    u8 f = (u8)CtrlRemote_TouchBitByArg((u32)(self->mCurPlayer + 0x7fe));
    u16 id = BdatGetU16ByTableKey(
        "CL6_materiallist", "money",
        (u32)((s32)f + self->mCurPlayer * 5 + 1));
    if ((u32)CItemBlock_getPtr20E8() < (u32)id * 100) {
        return 0;
    }

    char buf1[0x20];
    char buf2[0x20];
    for (s32 i = 0; i < 5; i++) {
        u8 sub = (u8)(i + 1);
        sprintf(buf1, "material%d", sub);
        u16 id2 = (u16)BdatGetU16ByTableKey(
            "CL6_materiallist", buf1,
            (u32)((s32)f + self->mCurPlayer * 5 + 1));
        if (id2 == 0) continue;
        sprintf(buf2, "number%d", sub);
        u8 v = BdatGetU8ByTableKey(
            "CL6_materiallist", buf2,
            (u32)((s32)f + self->mCurPlayer * 5 + 1));
        void* item = CItem_findRecByFamily(id2);
        if (item == 0) return 0;
        if ((s32)CItem_sumFamilyByte6(id2) < (s32)v) return 0;
    }
    return 1;
}

// col6PadHandle - item-box input handling: up opens the box for player 1 (or
// flips the anim pair for other players), down flips the anim pair, and the
// select/confirm pad bits scroll the player index with wrap.
void col6PadHandle(CCol6System* self) {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int up, down, sels, confirm;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        sels    = (pad->mTurboPressButtonFlags & 0x8004) != 0;
        confirm = ((pad->mTurboPressButtonFlags & 0x10000) | (pad->mTurboPressButtonFlags & 0x8)) != 0;
        up      = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        down    = (pad->mPad.mPressedButtonFlags >> 22) & 1;
    } else {
        sels    = (pad->mTurboPressButtonFlags & 0x8004) != 0;
        confirm = ((pad->mTurboPressButtonFlags & 0x10000) | (pad->mTurboPressButtonFlags & 0x8)) != 0;
        up      = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        down    = (pad->mPad.mPressedButtonFlags >> 5) & 1;
    }

    if (up) {
        if (self->mCurPlayer == 0) {
            // Player 1: open the box (all four anims on) and refresh it.
            self->mFieldA4 = 6;
            self->mLayout->SetAnimationEnable(self->mAnim9C, 0);
            self->mLayout->SetAnimationEnable(self->mAnim90, 0);
            self->mLayout->SetAnimationEnable(self->mAnim94, 0);
            self->mLayout->SetAnimationEnable(self->mAnim98, 1);
            col6FillSlots(self, 0);
            playUISound(0x6d);
        } else {
            // Other players: switch the anim pair.
            self->mFieldA4 = 4;
            self->mLayout->SetAnimationEnable(self->mAnim98, 0);
            self->mLayout->SetAnimationEnable(self->mAnim9C, 0);
            self->mLayout->SetAnimationEnable(self->mAnim90, 0);
            self->mLayout->SetAnimationEnable(self->mAnim94, 1);
        }
        self->mCur1.SetVisible(0);
        if (self->mCurPlayer == 2) self->mCurPlayer = 3;
        playUISound(3);
    } else if (down) {
        self->mFieldA4 = 4;
        self->mLayout->SetAnimationEnable(self->mAnim98, 0);
        self->mLayout->SetAnimationEnable(self->mAnim9C, 0);
        self->mLayout->SetAnimationEnable(self->mAnim90, 0);
        self->mLayout->SetAnimationEnable(self->mAnim94, 1);
        self->mCur1.SetVisible(0);
        self->mCurPlayer = 3;
        playUISound(6);
    } else if (sels) {
        // Player index down (wrap to 2).
        self->mCurPlayer = self->mCurPlayer - 1;
        if (self->mCurPlayer < 0) self->mCurPlayer = 2;
        nw4r::math::VEC3 vec;
        if (self->mSysWin1.isOpened() != 0) {
            nw4r::math::VEC3 pos;
            CSysWin::getPaneScreenPos(&pos, &self->mSysWin1, self->mPadA5_1);
            self->mCur2.setRootPaneTranslate(
                &pos);
        } else {
            char buf[0x20];
            if (self->mFieldA4 >= 6) {
                sprintf(buf, "nul_sel%02d",
                        self->mCurPlayer + 1);
            } else {
                sprintf(buf, "txt_%02d", self->mCurPlayer + 1);
            }
            nw4r::lyt::Pane* pane1 = self->mLayout->GetRootPane()->FindPaneByName(buf, true);
            nw4r::lyt::Pane* pane2 = self->mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
            ScalePaneWorldPos(
                &vec, pane1, pane2,
                self->mLayout->GetRootPane());
            self->mCur1.setRootPaneTranslate(&vec);
        }
        playUISound(1);
    } else if (confirm != 0) {
        // Player index up (wrap to 0).
        self->mCurPlayer = self->mCurPlayer + 1;
        if (self->mCurPlayer > 2) self->mCurPlayer = 0;
        nw4r::math::VEC3 vec;
        if (self->mSysWin1.isOpened() != 0) {
            nw4r::math::VEC3 pos;
            CSysWin::getPaneScreenPos(&pos, &self->mSysWin1, self->mPadA5_1);
            self->mCur2.setRootPaneTranslate(
                &pos);
        } else {
            char buf[0x20];
            if (self->mFieldA4 >= 6) {
                sprintf(buf, "nul_sel%02d",
                        self->mCurPlayer + 1);
            } else {
                sprintf(buf, "txt_%02d", self->mCurPlayer + 1);
            }
            nw4r::lyt::Pane* pane1 = self->mLayout->GetRootPane()->FindPaneByName(buf, true);
            nw4r::lyt::Pane* pane2 = self->mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
            ScalePaneWorldPos(
                &vec, pane1, pane2,
                self->mLayout->GetRootPane());
            self->mCur1.setRootPaneTranslate(&vec);
        }
        playUISound(1);
    }
}

// col6SwitchBox - item-box input handling (5-player): up on player 5 opens
// the box; other up/down inputs switch players or open the per-player box;
// select/confirm scroll the player index with wrap.
void col6SwitchBox(CCol6System* self) {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int up, down, sels, confirm;
    nw4r::lyt::Pane* pane1;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        sels    = (pad->mTurboPressButtonFlags & 0x8004) != 0;
        confirm = ((pad->mTurboPressButtonFlags & 0x10000) | (pad->mTurboPressButtonFlags & 0x8)) != 0;
        up      = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        down    = (pad->mPad.mPressedButtonFlags >> 22) & 1;
    } else {
        sels    = (pad->mTurboPressButtonFlags & 0x8004) != 0;
        confirm = ((pad->mTurboPressButtonFlags & 0x10000) | (pad->mTurboPressButtonFlags & 0x8)) != 0;
        up      = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        down    = (pad->mPad.mPressedButtonFlags >> 5) & 1;
    }

    if (up) {
        if (self->mCurPlayer == 4) {
            // Player 5: open the box (all four anims on).
            self->mFieldA4 = 9;
            self->mLayout->SetAnimationEnable(self->mAnim90, 0);
            self->mLayout->SetAnimationEnable(self->mAnim94, 0);
            self->mLayout->SetAnimationEnable(self->mAnim9C, 0);
            self->mLayout->SetAnimationEnable(self->mAnim98, 1);
            self->mCur1.SetVisible(0);
            playUISound(3);
        } else if (CtrlRemote_TouchBitByArg(self->mCurPlayer + 0x7fe) < 5) {
            if (Col6_ValidateBox_1024(self) != 0) {
                // Fill window 1 with the player's box name and open it.
                char* str1 = BdatTouchStringCell("MNU_col6",
                                           "name",
                                           self->mCurPlayer + 0x48);
                char* str2 = BdatTouchStringCell("MNU_col6",
                                           "name", 7);
                char* str3 = BdatTouchStringCell("MNU_col6",
                                           "name", 8);
                self->mSysWin1.setKindContent(str1, 0);
                self->mSysWin1.setTwoTextValues(str2, str3);
                self->mSysWin1.applyKind(0);
                self->mSysWin1.openPhase1();
                self->mCur1.SetVisible(1);
                self->mFieldA4 = 0xa;
                playUISound(3);
            } else {
                playUISound(5);
            }
        } else {
            // Box full: show the window-2 message.
            char* str = BdatTouchStringCell("MNU_col6", "name",
                                      0xc);
            self->mSysWin2.setKindContent(str, 0);
            self->mSysWin2.applyKind(1);
            self->mSysWin2.openPhase1();
            self->mFieldA4 = 0x1d;
            playUISound(5);
        }
    } else if (down) {
        self->mFieldA4 = 9;
        self->mLayout->SetAnimationEnable(self->mAnim90, 0);
        self->mLayout->SetAnimationEnable(self->mAnim94, 0);
        self->mLayout->SetAnimationEnable(self->mAnim9C, 0);
        self->mLayout->SetAnimationEnable(self->mAnim98, 1);
        self->mCur1.SetVisible(0);
        playUISound(6);
    } else if (sels) {
        // Player index down (wrap to 4) and refresh the box.
        self->mCurPlayer = self->mCurPlayer - 1;
        if (self->mCurPlayer < 0) self->mCurPlayer = 4;
        col6FillSlots(self, self->mCurPlayer);
        nw4r::math::VEC3 vec;
        if (self->mSysWin1.isOpened() != 0) {
            nw4r::math::VEC3 pos;
            CSysWin::getPaneScreenPos(&pos, &self->mSysWin1, self->mPadA5_1);
            self->mCur2.setRootPaneTranslate(
                &pos);
        } else {
            char buf[0x20];
            if (self->mFieldA4 >= 6) {
                sprintf(buf, "nul_sel%02d",
                        self->mCurPlayer + 1);
            } else {
                sprintf(buf, "txt_%02d", self->mCurPlayer + 1);
            }
            pane1 = self->mLayout->GetRootPane()->FindPaneByName(buf, true);
            nw4r::lyt::Pane* pane2 = self->mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
            ScalePaneWorldPos(
                &vec, pane1, pane2,
                self->mLayout->GetRootPane());
            self->mCur1.setRootPaneTranslate(&vec);
        }
        playUISound(1);
    } else if (confirm != 0) {
        // Player index up (wrap to 0) and refresh the box.
        self->mCurPlayer = self->mCurPlayer + 1;
        if (self->mCurPlayer > 4) self->mCurPlayer = 0;
        col6FillSlots(self, self->mCurPlayer);
        nw4r::math::VEC3 vec;
        if (self->mSysWin1.isOpened() != 0) {
            nw4r::math::VEC3 pos;
            CSysWin::getPaneScreenPos(&pos, &self->mSysWin1, self->mPadA5_1);
            self->mCur2.setRootPaneTranslate(
                &pos);
        } else {
            char buf[0x20];
            if (self->mFieldA4 >= 6) {
                sprintf(buf, "nul_sel%02d",
                        self->mCurPlayer + 1);
            } else {
                sprintf(buf, "txt_%02d", self->mCurPlayer + 1);
            }
            pane1 = self->mLayout->GetRootPane()->FindPaneByName(buf, true);
            nw4r::lyt::Pane* pane2 = self->mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
            ScalePaneWorldPos(
                &vec, pane1, pane2,
                self->mLayout->GetRootPane());
            self->mCur1.setRootPaneTranslate(&vec);
        }
        playUISound(1);
    }
}

// col6WinScroll - item-box window interaction: the select/confirm pad bits
// scroll the slot counter (with wrap), the up/down buttons open the box for
// the current player; window-open updates reposition the cursor.
void col6WinScroll(CCol6System* self) {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int up, down, sels, confirm;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        sels    = (pad->mTurboPressButtonFlags & 0x8004) != 0;
        confirm = ((pad->mTurboPressButtonFlags & 0x10000) | (pad->mTurboPressButtonFlags & 0x8)) != 0;
        up      = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        down    = (pad->mPad.mPressedButtonFlags >> 22) & 1;
    } else {
        sels    = (pad->mTurboPressButtonFlags & 0x8004) != 0;
        confirm = ((pad->mTurboPressButtonFlags & 0x10000) | (pad->mTurboPressButtonFlags & 0x8)) != 0;
        up      = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        down    = (pad->mPad.mPressedButtonFlags >> 5) & 1;
    }

    if (sels) {
        // Scroll the slot counter down (wrap to 1), reposition the cursor.
        self->mPadA5_1 = self->mPadA5_1 - 1;
        if ((s8)self->mPadA5_1 < 0) self->mPadA5_1 = 1;
        nw4r::math::VEC3 vec;
        if (self->mSysWin1.isOpened() != 0) {
            nw4r::math::VEC3 pos;
            CSysWin::getPaneScreenPos(&pos, &self->mSysWin1, self->mPadA5_1);
            self->mCur2.setRootPaneTranslate(
                &pos);
        } else {
            char buf[0x20];
            if (self->mFieldA4 >= 6) {
                sprintf(buf, "nul_sel%02d",
                        self->mCurPlayer + 1);
            } else {
                sprintf(buf, "txt_%02d", self->mCurPlayer + 1);
            }
            nw4r::lyt::Pane* pane1 = self->mLayout->GetRootPane()->FindPaneByName(buf, true);
            nw4r::lyt::Pane* pane2 = self->mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
            ScalePaneWorldPos(
                &vec, pane1, pane2,
                self->mLayout->GetRootPane());
            self->mCur1.setRootPaneTranslate(&vec);
        }
        playUISound(1);
    } else if (confirm != 0) {
        // Scroll the slot counter up (wrap to 0).
        self->mPadA5_1 = self->mPadA5_1 + 1;
        if ((s8)self->mPadA5_1 > 1) self->mPadA5_1 = 0;
        nw4r::math::VEC3 vec;
        if (self->mSysWin1.isOpened() != 0) {
            nw4r::math::VEC3 pos;
            CSysWin::getPaneScreenPos(&pos, &self->mSysWin1, self->mPadA5_1);
            self->mCur2.setRootPaneTranslate(
                &pos);
        } else {
            char buf[0x20];
            if (self->mFieldA4 >= 6) {
                sprintf(buf, "nul_sel%02d",
                        self->mCurPlayer + 1);
            } else {
                sprintf(buf, "txt_%02d", self->mCurPlayer + 1);
            }
            nw4r::lyt::Pane* pane1 = self->mLayout->GetRootPane()->FindPaneByName(buf, true);
            nw4r::lyt::Pane* pane2 = self->mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
            ScalePaneWorldPos(
                &vec, pane1, pane2,
                self->mLayout->GetRootPane());
            self->mCur1.setRootPaneTranslate(&vec);
        }
        playUISound(1);
    } else if (up) {
        // Open the box for the current player (reset cursor 2).
        self->mFieldA4 = 0xc;
        self->mCur2.SetVisible(0);
        self->mSysWin1.advancePhase3();
        playUISound(3);
    } else if (down) {
        self->mFieldA4 = 0xc;
        self->mPadA5_1 = 1;
        self->mCur2.SetVisible(0);
        self->mSysWin1.advancePhase3();
        playUISound(6);
    }
}

// col6DoOpenBox - open the item box: bump the player count and the two
// summary counters from the per-player table, seed the TaskLOD/audio slots
// (v1/v2/v3 chains identical to initMpfSystem's own seeding), write the camera
/// vector block from the s16-keyed lookup, then refresh the layout labels
// (0x10f/0x11d/0x2b6) and the item box for the current player.
void col6DoOpenBox(CCol6System* self) {
    u32 i;
    s32 cnt;
    u8 b;
    CCol6Fade* fade = getFadeMenu();
    if (fade == 0) return;
    if (isFadeActive(fade) != 0) return;

    // Bump this player's count and the two summary counters.
    u32 f = CtrlRemote_TouchBitByArg((u32)(self->mCurPlayer + 0x7fe));
    CtrlRemote_SetSharedBit((u32)(self->mCurPlayer + 0x7fe), f + 1);
    u32 n = f + self->mCurPlayer * 5 + 1;
    u8 a = (u8)BdatGetU8ByTableKey("CL6_uplist", "rev_LV", n);
    u32 lv = CtrlRemote_TouchBitByArg(0x7fc);
    lv += a;
    CtrlRemote_SetSharedBit(0x7fc, lv);
    b = (u8)BdatGetU8ByTableKey("CL6_uplist", "rev_people", n);
    u32 pp = CtrlRemote_TouchBitByArg(0x7fd);
    pp += b;
    CtrlRemote_SetSharedBit(0x7fd, pp);

    // Seed the TaskLOD/audio slots for this player's three id ranges.
    UnkClass_80083298* gm = cf::CfGameManager::getGameSubManager();
    if (gm != 0) {
        u8 v1 = (u8)(f + ((u8)self->mCurPlayer + 1) * 10 + 1);
        CTaskLOD::activateLOD(v1);
        ScnData_FwdB7D9C(getScnHandle(), v1);
        forwardMpfCallB__17UnkClass_8047BB54Fv(&gm->field_0xF0, v1);

        u8 v2 = (u8)(f + 0x3d);
        CTaskLOD::activateLOD(v2);
        ScnData_FwdB7D9C(getScnHandle(), v2);
        forwardMpfCallB__17UnkClass_8047BB54Fv(&gm->field_0xF0, v2);

        u8 v3 = (u8)(f + 0x47);
        CTaskLOD::deactivateLOD(v3);
        ScnData_FwdB7DD4(getScnHandle(), v3);
        forwardMpfCallC__17UnkClass_8047BB54Fv(&gm->field_0xF0, v3);

        if (v2 == 0x3d) {
            CTaskLOD::activateLOD(0x55);
            ScnData_FwdB7D9C(getScnHandle(), 0x55);
            forwardMpfCallB__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x55);
        }
        if (v2 == 0x3e) {
            CTaskLOD::activateLOD(0x56);
            ScnData_FwdB7D9C(getScnHandle(), 0x56);
            forwardMpfCallB__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x56);
        }
        if (v2 == 0x3d) {
            CTaskLOD::activateLOD(0x57);
            ScnData_FwdB7D9C(getScnHandle(), 0x57);
            forwardMpfCallB__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x57);
        }
        if (v2 == 0x3d) {
            CTaskLOD::activateLOD(0x58);
            ScnData_FwdB7D9C(getScnHandle(), 0x58);
            forwardMpfCallB__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x58);
        }
        if (CtrlRemote_TouchBitByArg(0x20) >= 0x16e) {
            CTaskLOD::activateLOD(0x59);
            ScnData_FwdB7D9C(getScnHandle(), 0x59);
            forwardMpfCallB__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x59);
            if (v1 == 0xe) {
                CTaskLOD::activateLOD(0x5a);
                ScnData_FwdB7D9C(getScnHandle(), 0x5a);
                forwardMpfCallB__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x5a);
            }
        }
        if (v2 == 0x3d) {
            CTaskLOD::activateLOD(0x5b);
            ScnData_FwdB7D9C(getScnHandle(), 0x5b);
            forwardMpfCallB__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x5b);
        }
        if (v2 == 0x3d) {
            CTaskLOD::activateLOD(0x5c);
            ScnData_FwdB7D9C(getScnHandle(), 0x5c);
            forwardMpfCallB__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x5c);
        }
        if (v2 == 0x3e) {
            CTaskLOD::activateLOD(0x5d);
            ScnData_FwdB7D9C(getScnHandle(), 0x5d);
            forwardMpfCallB__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x5d);
        }
        if (v2 == 0x3f) {
            CTaskLOD::activateLOD(0x5e);
            ScnData_FwdB7D9C(getScnHandle(), 0x5e);
            forwardMpfCallB__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x5e);
        }
        if (v2 == 0x40) {
            CTaskLOD::activateLOD(0x5f);
            ScnData_FwdB7D9C(getScnHandle(), 0x5f);
            forwardMpfCallB__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x5f);
        }
        if (v2 == 0x40) {
            CTaskLOD::activateLOD(0x60);
            ScnData_FwdB7D9C(getScnHandle(), 0x60);
            forwardMpfCallB__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x60);
        }
        if (v2 == 0x41) {
            CTaskLOD::activateLOD(0x61);
            ScnData_FwdB7D9C(getScnHandle(), 0x61);
            forwardMpfCallB__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x61);
        }
        if (v2 == 0x41) {
            CTaskLOD::activateLOD(0x62);
            ScnData_FwdB7D9C(getScnHandle(), 0x62);
            forwardMpfCallB__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x62);
        }

        if (CTaskLOD::getLODData(0x2d)) {
            CTaskLOD::deactivateLOD(0x50);
            ScnData_FwdB7DD4(getScnHandle(), 0x50);
            forwardMpfCallC__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x50);
        }
        if (CTaskLOD::getLODData(0xe)) {
            CTaskLOD::deactivateLOD(0x51);
            ScnData_FwdB7DD4(getScnHandle(), 0x51);
            forwardMpfCallC__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x51);
        }
        if (CTaskLOD::getLODData(0x2a)) {
            CTaskLOD::deactivateLOD(0x52);
            ScnData_FwdB7DD4(getScnHandle(), 0x52);
            forwardMpfCallC__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x52);
        }
        if (CTaskLOD::getLODData(0x22)) {
            CTaskLOD::deactivateLOD(0x53);
            ScnData_FwdB7DD4(getScnHandle(), 0x53);
            forwardMpfCallC__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x53);
        }
        if (CTaskLOD::getLODData(0x23)) {
            CTaskLOD::deactivateLOD(0x54);
            ScnData_FwdB7DD4(getScnHandle(), 0x54);
            forwardMpfCallC__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x54);
        }
        if (CTaskLOD::getLODData(0x3e)) {
            CTaskLOD::deactivateLOD(0x55);
            ScnData_FwdB7DD4(getScnHandle(), 0x55);
            forwardMpfCallC__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x55);
        }
        if (CTaskLOD::getLODData(0x2d)) {
            CTaskLOD::deactivateLOD(0x57);
            ScnData_FwdB7DD4(getScnHandle(), 0x57);
            forwardMpfCallC__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x57);
        }
        if (CTaskLOD::getLODData(0x2d)) {
            CTaskLOD::deactivateLOD(0x58);
            ScnData_FwdB7DD4(getScnHandle(), 0x58);
            forwardMpfCallC__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x58);
        }
        if (CTaskLOD::getLODData(0xe)) {
            CTaskLOD::deactivateLOD(0x59);
            ScnData_FwdB7DD4(getScnHandle(), 0x59);
            forwardMpfCallC__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x59);
        }
        if (CTaskLOD::getLODData(0xb)) {
            CTaskLOD::deactivateLOD(0x5b);
            ScnData_FwdB7DD4(getScnHandle(), 0x5b);
            forwardMpfCallC__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x5b);
        }
        if (CTaskLOD::getLODData(0x15)) {
            CTaskLOD::deactivateLOD(0x5c);
            ScnData_FwdB7DD4(getScnHandle(), 0x5c);
            forwardMpfCallC__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x5c);
        }
        if (CTaskLOD::getLODData(0xc)) {
            CTaskLOD::deactivateLOD(0x5d);
            ScnData_FwdB7DD4(getScnHandle(), 0x5d);
            forwardMpfCallC__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x5d);
        }
        if (CTaskLOD::getLODData(0xd)) {
            CTaskLOD::deactivateLOD(0x5e);
            ScnData_FwdB7DD4(getScnHandle(), 0x5e);
            forwardMpfCallC__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x5e);
        }
        if (CTaskLOD::getLODData(0xe)) {
            CTaskLOD::deactivateLOD(0x5f);
            ScnData_FwdB7DD4(getScnHandle(), 0x5f);
            forwardMpfCallC__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x5f);
        }
        if (CTaskLOD::getLODData(0x2c)) {
            CTaskLOD::deactivateLOD(0x60);
            ScnData_FwdB7DD4(getScnHandle(), 0x60);
            forwardMpfCallC__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x60);
        }
        if (CTaskLOD::getLODData(0xf)) {
            CTaskLOD::deactivateLOD(0x61);
            ScnData_FwdB7DD4(getScnHandle(), 0x61);
            forwardMpfCallC__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x61);
        }
        if (CTaskLOD::getLODData(0x19)) {
            CTaskLOD::deactivateLOD(0x62);
            ScnData_FwdB7DD4(getScnHandle(), 0x62);
            forwardMpfCallC__17UnkClass_8047BB54Fv(&gm->field_0xF0, 0x62);
        }
    }

    // Remaining audio/quest seeds from the per-player table.
    u8 c1 = BdatGetU8ByTableKey("CL6_uplist", "rev_effflag1", n);
    u8 c2 = BdatGetU8ByTableKey("CL6_uplist", "rev_selflag", n);
    if (c1 != 0) CtrlRemote_SetSharedBit(c1 + 0x278a, 1);
    if (c2 != 0) CtrlRemote_SetSharedBit(c2 + 0x798, 1);
    u16 d = BdatGetU16ByTableKey("CL6_uplist", "rev_qstflag", n);
    if (d != 0) CtrlRemote_SetSharedBit(d + 0x220, 0xc8);
    u16 e = BdatGetU16ByTableKey("CL6_uplist", "rev_sound", n);
    self->mFieldA2 = cf::CfSoundMan::playActorSound(1, e, 0, 0, 1.0f);

    // Camera/vector block: every value is the s16 lookup result cast to float
    // (MWCC emits the 2^52 int->double conversion for (f32)(s16)); two slots
    // are byte-sized lookups via BdatGetU8ByTableKey.
    self->mCamPos.x = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam1x", n);
    self->mCamPos.y = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam1y", n);
    self->mCamPos.z = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam1z", n);
    self->mCamLookAt.x = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam1rx", n);
    self->mCamLookAt.y = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam1ry", n);
    self->mVec168.x = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam2x", n);
    self->mVec168.y = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam2y", n);
    self->mVec168.z = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam2z", n);
    self->mVec174.x = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam2rx", n);
    self->mVec174.y = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam2ry", n);
    self->mField180 = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam2flm", n);
    self->mField184 = (u8)BdatGetU8ByTableKey(
        "CL6_uplist", "rev_cam2key", n);
    self->mVec188.x = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam3x", n);
    self->mVec188.y = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam3y", n);
    self->mVec188.z = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam3z", n);
    self->mVec194.x = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam3rx", n);
    self->mVec194.y = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam3ry", n);
    self->mVec1A0.x = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam4x", n);
    self->mVec1A0.y = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam4y", n);
    self->mVec1A0.z = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam4z", n);
    self->mVec1AC.x = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam4rx", n);
    self->mVec1AC.y = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam4ry", n);
    self->mField1B8 = (f32)(s16)BdatGetS16ByTableKey(
        "CL6_uplist", "rev_cam4flm", n);
    self->mField1BC = (u8)BdatGetU8ByTableKey(
        "CL6_uplist", "rev_cam4key", n);

    // Player counts on the two slots.
    setLayoutTextBoxNumber(self->mLayout,
                                            "txt_now_val01",
                                            CtrlRemote_TouchBitByArg(0x7fc));
    setLayoutTextBoxNumber(self->mLayout,
                                            "txt_now_val02",
                                            CtrlRemote_TouchBitByArg(0x7fd));

    // Reserved-slot count string: 0x19 if any reserved slot is populated.
    cnt = 0x1a;
    for (i = 0; i < 5; i++) {
        u8 idx = (u8)i;
        if ((s32)CtrlRemote_TouchBitByArg(idx + 0x804) == 1) {
            cnt = 0x19;
            break;
        }
    }
    char* s2b6 = BdatTouchStringCell("MNU_col6", "name", cnt);
    LayoutSetTextBoxFmtValue(self->mLayout, "txt_now06", s2b6, 0);

    col6FillSlots(self, self->mCurPlayer);
    self->mFlagA1 = 1;
    self->mFieldA4 = 0xf;
}

// Col6Win2_2C40 - fill and open window 2 for the current player: resolve the
// count/name strings for the player index at +0xA5, format the banner, set
// the window text, activate it and play the open sound.
void Col6Win2_2C40(CCol6System* self) {
    if (cf::CfGameManager::isCameraReady() != 0) {
        return;
    }

    self->mFieldA4 = 0x1c;
    u32 playerCount = CtrlRemote_TouchBitByArg((u32)(self->mCurPlayer + 0x7fe));
    u32 countKey = self->mCurPlayer * 5;
    u32 n = countKey + playerCount;
    u8 a = (u8)BdatGetU8ByTableKey("CL6_uplist", "rev_LV", n);
    u8 b = (u8)BdatGetU8ByTableKey("CL6_uplist", "rev_people", n);

    char* str0 = BdatTouchStringCell("MNU_col6", "name", self->mCurPlayer + 0x4e);
    u32 nameKey = self->mCurPlayer * 5 + 0x53;
    char* str1 =
        BdatTouchStringCell("MNU_col6", "name", nameKey + playerCount);
    char* str2 = BdatTouchStringCell("MNU_col6", "name", 0x78);
    char* str3 = BdatTouchStringCell("MNU_col6", "name", 0x79);

    ml::FixStr<256> buf;
    Col6FormatBufferString(buf.mString, "%s<n>%s<n>%s +%d<n>%s +%d", str0, str1, str2, a, str3, b);
    self->mSysWin2.setKindContent(reinterpret_cast<char*>(buf.mString), 0);
    self->mSysWin2.applyKind(1);
    self->mSysWin2.openPhase1();
    cf::CfSoundMan::playActorSound(1, 0x134, 0, 0, 1.0f);
}

// Col6_OpenBox_2DB4 - "open item box" transition: when the fade is idle, set the
// window-2 state byte, play the open sound, move the camera to the stored
// position/look-at, then post the item-box entry messages for the current
// player-count bucket (0x802), optionally re-seeding the task/LOD audio.
void Col6_OpenBox_2DB4(CCol6System* self) {
    CCol6Fade* fade = getFadeMenu();
    if (fade == 0) {
        return;
    }
    if (isFadeActive(fade) != 0) {
        return;
    }

    self->mFieldA4 = 0x17;
    f32 vol = -1.0f;
    CUICfManager_queueFadeMenu(2, 0, vol, vol, vol);
    cf::CfGameManager::notifyBattleSystem(9, 0, 0, 0, 0);
    cf::CfGameManager::isEffectReady(
        0, &self->mCamPos, &self->mCamLookAt, 0, 0.0f);
    cf::CfGameManager::notifyCameraManager();

    UnkClass_80083298* gm;
    u8 count = (u8)CtrlRemote_TouchBitByArg(0x802);
    s32 n = (s32)count + 0x14;
    gm = cf::CfGameManager::getGameSubManager();
    if (gm != 0) {
        u8 v = (u8)(count + 0x32);
        CTaskLOD::activateLOD(v);
        ScnData_FwdB7D9C(getScnHandle(), v);
        forwardMpfCallB__17UnkClass_8047BB54Fv(&gm->field_0xF0, v);
    }

    u8 a = BdatGetU8ByTableKey(
        "CL6_uplist", "rev_effflag1", (u32)n);
    u8 b = BdatGetU8ByTableKey(
        "CL6_uplist", "rev_selflag", (u32)n);
    if (a != 0) {
        CtrlRemote_SetSharedBit((u32)a + 0x278a, 1);
    }
    if (b != 0) {
        CtrlRemote_SetSharedBit((u32)b + 0x798, 1);
    }
}

// col6Win2Count - window-2 player-count ladder: while window 2 is active,
// respond to the pad-confirm button; otherwise scan the player-count buckets
// (0x7fe..0x801 must all reach the 0x802 total), write the per-bucket camera/
// vector block from the s16-keyed lookup table, then post the 0x16 fade, the
// "player N joined" banner (count >= 5) or the per-slot threshold scan.
void col6Win2Count(CCol6System* self) {
    if (self->mSysWin2.isOpened() != 0) {
        if (self->mSysWin2.isActive() != 0) {
            CPad* pad = cf::CfGameManager::getCurrentPad();
            u32 cond;
            if (cf::CfGameManager::isClassicController(-1) != 0) {
                cond = (pad->mPressedButtonFlags & 0x200000) != 0;
            } else {
                cond = (pad->mPressedButtonFlags & 0x10) != 0;
            }
            if (cond != 0) {
                self->mSysWin2.advancePhase3();
            }
        }
    } else {
        // Player count for the current slot and the total bucket (0x802).
        s32 f = (s32)CtrlRemote_TouchBitByArg((u32)(self->mCurPlayer + 0x7fe));
        s32 ok = 1;
        s32 big = 0;
        u8 total = CtrlRemote_TouchBitByArg(0x802);
        total++;

        // All four player slots must reach the total, else ok = 0.
        for (u32 i = 0; i < 4; i++) {
            if (CtrlRemote_TouchBitByArg((u8)i + 0x7fe) < total) {
                ok = 0;
                break;
            }
        }

        if (ok != 0) {
            CtrlRemote_SetSharedBit(0x802, total);
            u32 n = total + 0x14;

            // Camera/vector block: every value is the s16 lookup result cast to
            // float (MWCC emits the 2^52 int->double conversion for (f32)(s16));
            // two slots are byte-sized lookups via BdatGetU8ByTableKey.
            self->mCamPos.x = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam1x", n);
            self->mCamPos.y = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam1y", n);
            self->mCamPos.z = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam1z", n);
            self->mCamLookAt.x = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam1rx", n);
            self->mCamLookAt.y = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam1ry", n);
            self->mVec168.x = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam2x", n);
            self->mVec168.y = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam2y", n);
            self->mVec168.z = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam2z", n);
            self->mVec174.x = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam2rx", n);
            self->mVec174.y = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam2ry", n);
            self->mField180 = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam2flm", n);
            self->mField184 = (u8)BdatGetU8ByTableKey(
                "CL6_uplist", "rev_cam2key", n);
            self->mVec188.x = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam3x", n);
            self->mVec188.y = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam3y", n);
            self->mVec188.z = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam3z", n);
            self->mVec194.x = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam3rx", n);
            self->mVec194.y = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam3ry", n);
            self->mVec1A0.x = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam4x", n);
            self->mVec1A0.y = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam4y", n);
            self->mVec1A0.z = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam4z", n);
            self->mVec1AC.x = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam4rx", n);
            self->mVec1AC.y = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam4ry", n);
            self->mField1B8 = (f32)(s16)BdatGetS16ByTableKey(
                "CL6_uplist", "rev_cam4flm", n);
            self->mField1BC = (u8)BdatGetU8ByTableKey(
                "CL6_uplist", "rev_cam4key", n);
        }

        // Banner if this player's count clears the 5-player threshold.
        if (f >= 5) big = 1;

        if (ok != 0) {
            self->mFieldA4 = 0x16;
            CUICfManager_queueFadeMenu(0, 0, -1.0f, -1.0f,
                          -1.0f);
        } else if (big != 0) {
            // "player N joined" banner in window 2.
            self->mFieldA4 = 0x23;
            char* s1 = BdatTouchStringCell("MNU_col6", "name",
                                     self->mCurPlayer + 0x72);
            char* s2 = BdatTouchStringCell("MNU_col6", "name",
                                     0x77);
            ml::FixStr<128> buf;
            buf.format("%s<n>%s", s1, s2);
            self->mSysWin2.setKindContent(reinterpret_cast<char*>(buf.mString), 0);
            self->mSysWin2.openPhase1();
            cf::CfSoundMan::playActorSound(1, 0x134, 0, 0, 1.0f);
        } else {
            if (Col6_ScanItemSlots_D310()) {
                Col6_ReserveBoxSlot_D3A0();
                self->mFieldA4 = 0x15;
                CUICfManager_queueFadeMenu(0, 0, -1.0f, -1.0f, -1.0f);
                return;
            }
            self->mFieldA4 = 0x15;
            CUICfManager_queueFadeMenu(0, 0, -1.0f, -1.0f, -1.0f);
        }
    }
}

// Col6_Win2CountLadder_3614 - window-2 interaction / player-count ladder: while window 2
// is active, respond to the pad-confirm button (mode-dependent bit), posting
// the window's close action; otherwise scan the player-count buckets and show
// the invite banner for the first fully-populated bucket.
void Col6_Win2CountLadder_3614(CCol6System* self) {
    if (self->mSysWin2.isOpened() != 0) {
        if (self->mSysWin2.isActive() != 0) {
            CPad* pad = cf::CfGameManager::getCurrentPad();
            u32 cond;
            if (cf::CfGameManager::isClassicController(-1) != 0) {
                cond = (pad->mPressedButtonFlags & 0x200000) != 0;
            } else {
                cond = (pad->mPressedButtonFlags & 0x10) != 0;
            }
            if (cond != 0) {
                self->mSysWin2.advancePhase3();
            }
        }
    } else {
        self->mFieldA4 = 0x21;
        // Find the highest bucket i in 5..1 whose four player slots
        // (0x7fe + 0..3) are all populated; default 0 (none).
        u32 sel = 0;
        s32 i = 5;
        while (i >= 1) {
            s32 cand = (s8)i;
            s32 ok = 1;
            for (u32 j = 0; j < 4; j++) {
                if ((u32)CtrlRemote_TouchBitByArg((u8)j + 0x7fe) < (u32)cand) {
                    ok = 0;
                    break;
                }
            }
            if (ok != 0) {
                sel = (u8)i;
                break;
            }
            i--;
        }
        if (sel != 5) {
            // Banner: "player N joined" (chars 0x76/0x77 are the slot names).
            char* s76 = BdatTouchStringCell("MNU_col6", "name", 0x76);
            char* s77 = BdatTouchStringCell("MNU_col6", "name", 0x77);
            ml::FixStr<128> buf;
            buf.format("%s<n>%s", s76, s77);
            self->mSysWin2.setKindContent(reinterpret_cast<char*>(buf.mString), 0);
            self->mSysWin2.openPhase1();
            cf::CfSoundMan::playActorSound(1, 0x134, 0, 0, 1.0f);
        }
    }
}

// Col6_Win2Interact_378C - window 2 interaction: while the second system window is
// active, respond to the pad-confirm button (mode-dependent bit), posting the
// window's close action; otherwise run the player-count ladder scan and post
// the join message for the first count bucket that is fully populated.
void Col6_Win2Interact_378C(CCol6System* self) {
    if (self->mSysWin2.isOpened() != 0) {
        if (self->mSysWin2.isActive() != 0) {
            CPad* pad = cf::CfGameManager::getCurrentPad();
            u32 cond;
            if (cf::CfGameManager::isClassicController(-1) != 0) {
                cond = (pad->mPressedButtonFlags & 0x200000) != 0;
            } else {
                cond = (pad->mPressedButtonFlags & 0x10) != 0;
            }
            if (cond != 0) {
                self->mSysWin2.advancePhase3();
            }
        }
    } else {
        self->mFieldA4 = 0x22;
        // Find the highest bucket i in 5..1 whose four player slots
        // (0x7fe + 0..3) are all populated; default 0 (none).
        u32 sel = 0;
        s32 i = 5;
        while (i >= 1) {
            s32 cand = (s8)i;
            s32 ok = 1;
            for (u32 j = 0; j < 4; j++) {
                if ((u32)CtrlRemote_TouchBitByArg((u8)j + 0x7fe) < (u32)cand) {
                    ok = 0;
                    break;
                }
            }
            if (ok != 0) {
                sel = (u8)i;
                break;
            }
            i--;
        }
        if (sel != 5) {
            u16 id = BdatGetU16ByTableKey("CL6_rwdlist",
                                   "itemID", sel + 5);
            UIWin_CreateItemMulti((u32)id, 0, 0, 0, 0, 1, 0, 1, 0);
        }
    }
}

// col6Win2PerPl - per-player window-2 ladder: when the task is idle and the
// current player's count clears the 5-player threshold, post the join banner
// (player-specific string char); otherwise scan the per-slot threshold tables
// and (re)assign the join-slot global, then fade the screen.
void col6Win2PerPl(CCol6System* self) {
    if (GetItemMulti_IsActiveFlag() != 0) {
        return;
    }

    s32 cnt = CtrlRemote_TouchBitByArg(self->mCurPlayer + 0x7fe);
    s32 big = 0;
    if (cnt >= 5) big = 1;

    if (big != 0) {
        // Banner: "player N joined" (char 0x72+N is the player name).
        self->mFieldA4 = 0x23;
        char* s1 = BdatTouchStringCell("MNU_col6", "name",
                                 self->mCurPlayer + 0x72);
        char* s2 = BdatTouchStringCell("MNU_col6", "name", 0x77);
        ml::FixStr<128> buf;
        buf.format("%s<n>%s", s1, s2);
        self->mSysWin2.setKindContent(reinterpret_cast<char*>(buf.mString), 0);
        self->mSysWin2.openPhase1();
        cf::CfSoundMan::playActorSound(1, 0x134, 0, 0, 1.0f);
        return;
    }

    if (Col6_ScanItemSlots_D310()) {
        Col6_ReserveBoxSlot_D3A0();
        self->mFieldA4 = 0x15;
        CUICfManager_queueFadeMenu(0, 0, -1.0f, -1.0f, -1.0f);
        return;
    }
    self->mFieldA4 = 0x15;
    CUICfManager_queueFadeMenu(0, 0, -1.0f, -1.0f, -1.0f);
}

// col6JoinCheck - window-2 player-count ladder: when the task is idle and the
// player count (0x802) clears the 5-player threshold, post the join banner;
// otherwise scan the per-slot threshold tables and (re)assign the join-slot
// global, then fade the screen (same scan shape as CCol6Invite::Move).
void col6JoinCheck(CCol6System* self) {
    if (GetItemMulti_IsActiveFlag() != 0) {
        return;
    }

    if ((s32)CtrlRemote_TouchBitByArg(0x802) >= 5) {
        // Banner: "player N joined" (chars 0x76/0x77 are the slot names).
        self->mFieldA4 = 0x25;
        char* s76 = BdatTouchStringCell("MNU_col6", "name", 0x76);
        char* s77 = BdatTouchStringCell("MNU_col6", "name", 0x77);
        ml::FixStr<128> buf;
        buf.format("%s<n>%s", s76, s77);
        self->mSysWin2.setKindContent(reinterpret_cast<char*>(buf.mString), 0);
        self->mSysWin2.openPhase1();
        cf::CfSoundMan::playActorSound(1, 0x134, 0, 0, 1.0f);
        return;
    }

    if (Col6_ScanItemSlots_D310()) {
        Col6_ReserveBoxSlot_D3A0();
        self->mFieldA4 = 0x15;
        CUICfManager_queueFadeMenu(0, 0, -1.0f, -1.0f, -1.0f);
        return;
    }
    self->mFieldA4 = 0x15;
    CUICfManager_queueFadeMenu(0, 0, -1.0f, -1.0f, -1.0f);
}

// CCol6Invite::~CCol6Invite() - real member destructor; the base subobject
// dtors come from the inlined IUIWindow/CTTask<IUIWindow> dtor bodies and the
// flags-based operator delete is the compiler's own in-charge form.
CCol6Invite::~CCol6Invite() {}

// CCol6Invite::Init() - set up the invite banner: resolve the three banner
// strings, bump the two invite counters in the global flag memory by the
// instance's byte args, then format the banner message and post it.
void CCol6Invite::Init() {
    char* str0 = BdatGetPtrDirect((const void*)::cf::CfBdat::spFldNpcListFileData,
                               "name", mArg2);

    // Compound assignment keeps the running value in one register: mask,
    // add the byte flag in place, then mask for the store.
    u32 val = CtrlRemote_TouchBitByArg(0x7fc);
    val &= 0xFF;
    val += mArg3;
    CtrlRemote_SetSharedBit(0x7fc, (u8)val);
    val = CtrlRemote_TouchBitByArg(0x7fd);
    val &= 0xFF;
    val += mArg4;
    CtrlRemote_SetSharedBit(0x7fd, (u8)val);

    char* str1 = BdatTouchStringCell("MNU_col6", "name", 0x7e);
    char* str2 = BdatTouchStringCell("MNU_col6", "name", 0x78);
    char* str3 = BdatTouchStringCell("MNU_col6", "name", 0x79);

    ml::FixStr<128> buf;
    buf.format("%s<n>%s<n>%s +%d<n>%s +%d", str0, str1, str2, mArg3, str3, mArg4);
    UIWin_CreateSysWin0(buf.mString, 0, 0);
}

// CCol6Invite::Term() - clear the pending flag and the singleton pointer.
void CCol6Invite::Term() {
    mField67 = 0;
    sInstance = 0;
}

// CCol6Invite::Move() - while no system menu is closing, re-run the invite
// slot scan: if the current player count (0x7fc) clears the table threshold
// and the matching slot is populated, walk the per-slot table to (re)assign
// the join-slot global (0x8066235C) and adjust the count by the signed
// per-slot delta; the 0x64 flag always ends set.
void CCol6Invite::Move() {
    if (SysWinGetSingleton() != 0) {
        return;
    }

    if (Col6_ScanItemSlots_D310()) {
        Col6_ReserveBoxSlot_D3A0();
        mField64 = 1;
        return;
    }
    mField64 = 1;
}
