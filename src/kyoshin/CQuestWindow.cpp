// Auto-scaffolded catalog TU for kyoshin/CQuestWindow
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/CQuestWindow.hpp"
#include "kyoshin/CCol6SystemApi.hpp"
#include "kyoshin/CUIWindowManagerApi.hpp"
#include "kyoshin/code_80135FDC.hpp"              // advanceAnimTransform (anim frame wait)
#include "kyoshin/cf/CfPadTask.hpp"               // cf::CfPadTask::setInputDisableTime
#include "kyoshin/CTagProcessor.hpp"              // CTagProcessor (tag alloc)
#include "kyoshin/code_80135FDC_State.hpp"
#include <nw4r/ut/ut_PackedFont.h>
// Implicit-r3 form: retail call sites that do NOT set r3 (the def in
// ocBdat.cpp takes no args); header decl is the 1-arg caller-tuned form.
#include "monolib/device/CDeviceFile.hpp"         // readFile / readCommonArchiveFile
#include "monolib/device/CDeviceFont.hpp"         // CDeviceFont::getFontInfo
#include "monolib/device/CDeviceVI.hpp"          // waitForDrawDone
#include "monolib/util/MemManager.hpp"            // mtl::MemManager::allocate / getHandleMEM2
#include "monolib/work/CWorkThreadSystem.hpp"     // CWorkThreadSystem::getWorkMem
#include <new>
#include <revolution/gx/GXPixel.h>                 // GXSetZMode
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/menu/CMenuPTChangeNotice.hpp"
#include "kyoshin/menu/CMenuPTState.hpp"

const char* gQuestWindowArcPath = "menu/jp/QstWin.arc";

// Quest-text archives, one per quest-journal table.
const char* gQuestCommonArcNames[] = {
    "/common/jp/bdat_qs0000.bin",
    "/common/jp/bdat_qs0101.bin",
    "/common/jp/bdat_qs0201.bin",
    "/common/jp/bdat_qs0301.bin",
    "/common/jp/bdat_qs0401.bin",
    "/common/jp/bdat_qs0402.bin",
    "/common/jp/bdat_qs0501.bin",
    "/common/jp/bdat_qs0601.bin",
    "/common/jp/bdat_qs0701.bin",
    "/common/jp/bdat_qs0801.bin",
    "/common/jp/bdat_qs0901.bin",
    "/common/jp/bdat_qs1001.bin",
    "/common/jp/bdat_qs1101.bin",
    "/common/jp/bdat_qs1201.bin",
    "/common/jp/bdat_qs1202.bin",
    "/common/jp/bdat_qs1301.bin",
    "/common/jp/bdat_qs1401.bin",
    "/common/jp/bdat_qs1501.bin",
    "/common/jp/bdat_qs1601.bin",
    "/common/jp/bdat_qs1601.bin",
    "/common/jp/bdat_qs1701.bin",
    "/common/jp/bdat_qs1801.bin",
    "/common/jp/bdat_qs1901.bin",
    "/common/jp/bdat_qs2001.bin",
    "/common/jp/bdat_qs2101.bin",
    "/common/jp/bdat_qs2201.bin",
    "/common/jp/bdat_qs2301.bin",
    "/common/jp/bdat_qs2401.bin",
    NULL,
};

// Table name inside each quest-text archive.
const char* gQuestBdatTableNames[] = {
    "MNU_qt0000",
    "MNU_qt0101",
    "MNU_qt0201",
    "MNU_qt0301",
    "MNU_qt0401",
    "MNU_qt0402",
    "MNU_qt0501",
    "MNU_qt0601",
    "MNU_qt0701",
    "MNU_qt0801",
    "MNU_qt0901",
    "MNU_qt1001",
    "MNU_qt1101",
    "MNU_qt1201",
    "MNU_qt1202",
    "MNU_qt1301",
    "MNU_qt1401",
    "MNU_qt1501",
    "MNU_qt1601",
    "MNU_qt1601",
    "MNU_qt1701",
    "MNU_qt1801",
    "MNU_qt1901",
    "MNU_qt2001",
    "MNU_qt2101",
    "MNU_qt2201",
    "MNU_qt2301",
    "MNU_qt2401",
    NULL,
};

u32 gQuestWindowRefCount;
CQuestWindow* spQuestWindow;

// ---------------------------------------------------------------------------
// CQuestWindow ctor (us-80122c40): the CProcess base constructor runs first
// (out of line - CProcess.hpp is novtable and its ctor lives in monolib), then
// the inlined CTTask<IUIWindow> / IUIWindow constructors write the
// __vt__18CTTask<9IUIWindow> vptr and the window state, and the compiler
// installs the composite table (with the +0x24 IWorkEvent and +0xAC IScnRender
// sub-vptrs) once the body starts. The body constructs the embedded
// UnkClass_8045F564 / CCur18, initialises the scalar fields, bumps the window
// counter and finishes with the initial Move hook (gQuestWindowInitialMoveFunc).
// ---------------------------------------------------------------------------
CQuestWindow::CQuestWindow(CScn* scn, u32 id, u32 flag)
    : mpScn(scn), mMemRegion(), mpWindowArcFile(NULL), mpCommonArcFile(NULL), mpTagProcessor(NULL),
      mpArcAccessor(NULL), mAnimA(NULL), mAnimB(NULL), mCursor() {
    u32 padFlags;
    s32 isClassic;

    mQuestId = id;
    mWindowState = QUEST_WINDOW_STATE_INIT;
    mCursorIndex = 0;
    mForce = 0;
    mReportOnly = (u8)flag;
    mCloseEffectIndex = 0;
    mQuestFileDataPtr = 0;
    mRewardExp = 0;
    mRewardMoney = 0;
    mRewardMesKind = 0;
    mSavedPadFlags = 0;
    mRewardItemIds[0] = 0;
    mRewardItemIds[1] = 0;
    mRewardItemIds[2] = 0;
    mRewardItemCount = 0;

    gQuestWindowRefCount = gQuestWindowRefCount + 1;
    cf::CfGameManager::setPresentationFlag(true);
    code80135FDC_postIncByte_64080();
    mSavedPadFlags = cf::CfGameManager::getEnabledInputFlags();

    // Classic-pad pad-flag mask when the detected pad type is CLASSIC.
    isClassic = cf::CfGameManager::isClassicController(-1);
    padFlags = isClassic != 0 ? 0x61800C : 0x1803C;
    cf::CfGameManager::enablePadFlags(-1, 0);
    cf::CfGameManager::enablePadFlags(padFlags, 1);

    mMoveFunc = static_cast<MoveFunc>(&CQuestWindow::installMoveHook);
}

// ---------------------------------------------------------------------------
// ~CQuestWindow (us-80122e8c): the compiler emits the composite vptr re-stores
// (primary plus the +0x24 IWorkEvent and +0xAC IScnRender sub-vptrs), the
// member destruction (mCursor, mMemRegion), the ~IUIWindow base call and the
// conditional operator delete; the body only restores the input-disable time.
// ---------------------------------------------------------------------------
CQuestWindow::~CQuestWindow() {
    cf::CfPadTask::setInputDisableTime(2.0f);
}

// completeWindowOpen calls enableAnimB, which is defined later in this TU.
// extern "C": the retail symbol is unmangled, so both the definition and the
// call reloc must carry C linkage (CCur.cpp precedent).

u32 getQuestWindow(void) {
    return gQuestWindowRefCount;
}

// (gQuestWindowRefCount != 0) - retail lwz sda21; subic; subfe
bool hasQuestWindow() { return gQuestWindowRefCount != 0; }

extern u32 gQuestWindowRefCount;
void resetQuestWindow(){ gQuestWindowRefCount = 0; }

// Retail: lwz spQuestWindow@sda21; null-check; lbz +0xDA; addic/subfe
// setnz (byte != 0). Returns 1 while the quest-window state byte is non-zero.
bool isQuestWindowOpen() {
    CQuestWindow* p = spQuestWindow;
    if (p != 0) {
        return p->mRewardItemCount != 0;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// CQuestWindow::Init (us-80122f6c): request the common-archive quest-name arc
// (name chosen by mQuestId through gQuestCommonArcNames) and the window arc file,
// feeding the IWorkEvent subobject at +0x6C to both loaders.
// ---------------------------------------------------------------------------
void CQuestWindow::Init() {
    IWorkEvent* evt = this;
    mpCommonArcFile = CDeviceFile::readCommonArchiveFile(
        KyoshinHeap::getMenuBdatBuffer(),
        gQuestCommonArcNames[SearchThresholdIdx(mQuestId)], evt, 0, 0);
    IWorkEvent* evt2 = this;
    mpWindowArcFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), gQuestWindowArcPath, evt2, 0, 0);
}

// ---------------------------------------------------------------------------
// CQuestWindow::Term (us-80123000): wait for the VI draw to complete, drop the
// render callback and both file handles, release the layout / +0x90 object and
// arc accessor, clear the singleton, then re-enable pad flags and run the
// cf-side close bookkeeping.
// ---------------------------------------------------------------------------
void CQuestWindow::Term() {
    CDeviceVI::waitForDrawDone();
    IScnRender* render = this;
    mpScn->removeRenderCB(render);
    closeFileHandle(&mpWindowArcFile);
    closeFileHandle(&mpCommonArcFile);
    CBdat::getEntry(2);
    mCursor.cleanup();
    if (mLayout != 0) {
        delete mLayout;
        mLayout = 0;
    }
    if (mpTagProcessor != 0) {
        delete mpTagProcessor;
        mpTagProcessor = 0;
    }
    releaseArcResourceAccessor(mpArcAccessor);
    mpArcAccessor = 0;
    spQuestWindow = 0;
    mMemRegion.deleteRegion();
    cf::CfGameManager::enablePadFlags(-1, 0);
    cf::CfGameManager::enablePadFlags(mSavedPadFlags, 1);
    DecMenuCounter64080();
    if (GetItemMulti_IsActiveFlag() == 0) {
        if (code80135FDC_getByte_64080() == 0) {
            cf::CfGameManager::setPresentationFlag(false);
        }
        CUICfManager_setTimeout30();
    }
    gQuestWindowRefCount = gQuestWindowRefCount - 1;
}

// Install the retail Move-hook ptmf (+0x3C) only while no party / other menu
// is active (CMenuPTChangeNotice::isCreated, CMenuPTState::isCreated) and the window's own idle gates
// (0x88/0x8C) are both clear.
void CQuestWindow::installMoveHook() {
    if (CMenuPTChangeNotice::isCreated() == 0 && CMenuPTState::isCreated() == 0 &&
        mpWindowArcFile == 0 && mpCommonArcFile == 0) {
        mMoveFunc = static_cast<MoveFunc>(&CQuestWindow::updateWindow);
    }
}

// ---------------------------------------------------------------------------
// updateWindow (us-801231a4): quest-window state driver. Gate on the scene
// being active, dispatch the window state byte (0..3), then always advance the
// layout animation and run the cursor update.
// ---------------------------------------------------------------------------
void CQuestWindow::updateWindow() {
    if (IsMenuState621F0() == 0) return;
    switch (mWindowState) {
    case QUEST_WINDOW_STATE_INIT:
        cf::CfGameManager::setPresentationFlag(true);
        mWindowState = QUEST_WINDOW_STATE_OPEN_ANIM;
        mCursor.SetVisible(0);
        placeQuestCursor();
        break;
    case QUEST_WINDOW_STATE_OPEN_ANIM:
        completeWindowOpen();
        break;
    case QUEST_WINDOW_STATE_RUNNING:
        handleQuestInput();
        break;
    case QUEST_WINDOW_STATE_CLOSING:
        closeQuestWindow();
        break;
    }
    mLayout->Animate(0);
    mCursor.Update();
}

// ---------------------------------------------------------------------------
// OnFileEvent (us-80123268): quest-window file-event handler, dispatched by
// CQuestWindow::OnFileEvent with this - 0x6C. The event's file handle picks
// the branch: the window arc (mpWindowArcFile) builds the whole layout - scratch
// region (RAII Class_8045F858 guard), tag processor, resource accessor,
// layout + both anim transforms, font bind, tag-processor pane links, cursor
// rebuild - then refreshes the content (refreshQuestContent). The common archive
// (mpCommonArcFile) attaches the quest-name file pointer to +0xD0 and refreshes
// too. Both branches clear the consumed handle; unmatched events return false.
// ---------------------------------------------------------------------------
// C linkage comes from the header's extern "C" block (retail name unmangled).
bool CQuestWindow::OnFileEvent(CEventFile* event) {
    CFileHandle* evt = event->mFileHandle;
    if (mpWindowArcFile == evt) {
        // Scratch heap region (RAII Class_8045F858 guard), then detach the
        // file buffer for the arc resource accessor (CQstLogList idiom).
        // Scratch guard is constructed once the region exists.
        u32 mem2 = mtl::MemManager::getHandleMEM2();
        mMemRegion.createRegion(mem2, 0x10000, "CQuestWindow", 0);
        Class_8045F858 guard(&mMemRegion);

        u8* fileData = (u8*)mpWindowArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mpTagProcessor = new (CLibLayout::getAllocHandle()) CTagProcessor();
        mpArcAccessor = CLibLayout::createArcResourceAccessor();
        mpArcAccessor->Attach(fileData, "arc");
        buildLayout(&mLayout, mpArcAccessor, "mf70_cf60_qst_acp.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimA, mpArcAccessor,
                      "mf70_cf60_qst_acp_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimB, mpArcAccessor,
                      "mf70_cf60_qst_acp_roop.brlan");

        // Bind the font handle into the layout's root pane.
        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        IDeviceFontInfo* fontInfo =
            static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(1));
        ApplyFontToTxtPanes(rootPane, fontInfo->getFont());

        nw4r::ut::PackedFont* font9C = CUICfManager_getPackedFont9C();
        if (font9C != 0) {
            setLayoutTextBoxFont(mLayout, "txt_gold00", font9C);
            setLayoutTextBoxFont(mLayout, "txt_gold01", font9C);
            setLayoutTextBoxFont(mLayout, "txt_exp", font9C);
        }
        char* s =
            BdatTouchStringCell("MNU_item", "name", 3);
        LayoutSetTextBoxFmtValue(mLayout, "txt_gold01", s, 0);

        nw4r::lyt::TextBox* nextText =
            static_cast<nw4r::lyt::TextBox*>(mLayout->GetRootPane()->FindPaneByName("txt_next", true));
        nextText->SetTagProcessor(mpTagProcessor);
        nw4r::lyt::TextBox* purposeText =
            static_cast<nw4r::lyt::TextBox*>(mLayout->GetRootPane()->FindPaneByName("txt_purpose", true));
        purposeText->SetTagProcessor(mpTagProcessor);

        enableAnimA();
        mAnimA->SetFrame(0.0f);
        mLayout->Animate(0);

        mCursor = CCur18(CUICfManager_getArcResourceAccessor());
        mCursor.initLayout();

        refreshQuestContent();
        mpWindowArcFile = 0;
        mMemRegion.validateHeap();
        // The guard's scoped destructor restores the heap before returning.
        return true;
    }
    if (mpCommonArcFile == evt) {
        u8* fileData = (u8*)mpCommonArcFile->getData();
        CBdat::setBdatEntry(2, fileData);
        Bdat_GetTable_AA34();
        mQuestFileDataPtr =
            (u32)getFP(gQuestBdatTableNames[SearchThresholdIdx(mQuestId)]);
        refreshQuestContent();
        mpCommonArcFile = 0;
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// CQuestWindow::cbRenderBefore (us-8012355c): gate on the task flags / scene
// activity, then draw the layout through a stack DrawInfo, plus the cursor
// when the +0xC0 gate is non-negative.
// ---------------------------------------------------------------------------
void CQuestWindow::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000)) return;
    if (IsMenuState621F0() == 0) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
    if (mCursorIndex >= 0) {
        mCursor.DrawLayout(&drawInfo);
    }
}

// ---------------------------------------------------------------------------
// createQuestWindow (us-80123608): quest-window factory. The singleton guard
// (spQuestWindow) returns 0 when the window already exists; otherwise the
// 0xEC-byte object is allocated on the work heap, constructed and registered
// under `parent`.
// ---------------------------------------------------------------------------
CQuestWindow* createQuestWindow(CProcess* parent, CScn* scene, u32 id, u32 flag) {
    if (spQuestWindow != 0) {
        return 0;
    }
    mtl::ALLOC_HANDLE mem = CWorkThreadSystem::getWorkMem();
    spQuestWindow = new (mem)
        CQuestWindow(scene, id, flag);
    spQuestWindow->Regist(parent, 0);
    return spQuestWindow;
}

// Window open animation: wait until anim A (+0x98) reaches the completion
// frame, then run the layout's anim switch (enableAnimB), show the cursor
// at +0xA0 and mark the window running (state byte +0xBC = 2).
void CQuestWindow::completeWindowOpen() {
    if (advanceAnimTransform(mAnimA, 1.0f) != 0) {
        enableAnimB();
        mCursor.SetVisible(1);
        mWindowState = QUEST_WINDOW_STATE_RUNNING;
    }
}

// Empty stubs are real calls in retail: their bodies are visible in this TU
// but updateWindow's switch keeps the case-2/3 dispatch and the
// placeQuestCursor call out of line.
// ---------------------------------------------------------------------------
// handleQuestInput (us-801236e4): quest-window input handling for the open
// window. Confirm button closes it; the turbo/edge flags on the cf pad move
// the cursor selection (mCursorIndex, clamped per state byte). Always advances
// anim B at the tail.
// ---------------------------------------------------------------------------
void CQuestWindow::handleQuestInput() {
    if (mReportOnly != 0) {
        // Report-only window: the back button closes it.
        const CPad* pad = cf::CfGameManager::getCurrentPad();
        u32 back;
        if (cf::CfGameManager::isClassicController(-1) != 0) {
            back = (pad->mPressedButtonFlags >> 21) & 1;
        } else {
            back = (pad->mPressedButtonFlags >> 4) & 1;
        }
        if (back) {
            enableAnimA();
            playUISound(3);
            mWindowState = QUEST_WINDOW_STATE_CLOSING;
            mCursor.SetVisible(0);
        }
    } else if (mForce == 0) {
        // Two-choice window: the cursor wraps between rows 0 and 1.
        const cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
        u32 back;
        u32 up;
        u32 down;
        if (cf::CfGameManager::isClassicController(-1) != 0) {
            up = (pad->mTurboPressButtonFlags & 0x8004) != 0;
            down = (pad->mTurboPressButtonFlags & 0x10008) != 0;
            back = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        } else {
            up = (pad->mTurboPressButtonFlags & 0x8004) != 0;
            down = (pad->mTurboPressButtonFlags & 0x10008) != 0;
            back = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        }
        if (back) {
            if (mCursorIndex >= 0) {
                mField60 = mCursorIndex + 1;
                if (mCursorIndex != 0) {
                    code80135FDC_setByte_6405B();
                }
                playUISound(3);
                mWindowState = QUEST_WINDOW_STATE_CLOSING;
                mCursor.SetVisible(0);
                enableAnimA();
            }
        } else if (up) {
            mCursorIndex--;
            if (mCursorIndex < 0) {
                mCursorIndex = 1;
            }
            placeQuestCursor();
            playUISound(1);
        } else if (down) {
            mCursorIndex++;
            if (mCursorIndex > 1) {
                mCursorIndex = 0;
            }
            placeQuestCursor();
            playUISound(1);
        }
    } else {
        // Single-choice window: the cursor stays on row 0.
        const cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
        u32 back;
        u32 up;
        u32 down;
        if (cf::CfGameManager::isClassicController(-1) != 0) {
            up = (pad->mTurboPressButtonFlags & 0x8004) != 0;
            down = (pad->mTurboPressButtonFlags & 0x10008) != 0;
            back = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        } else {
            up = (pad->mTurboPressButtonFlags & 0x8004) != 0;
            down = (pad->mTurboPressButtonFlags & 0x10008) != 0;
            back = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        }
        if (back) {
            if (mCursorIndex >= 0) {
                mCursorIndex = 0;
                mField60 = 1;
                playUISound(3);
                mWindowState = QUEST_WINDOW_STATE_CLOSING;
                mCursor.SetVisible(0);
                enableAnimA();
            }
        } else if (up) {
            mCursorIndex--;
            if (mCursorIndex < 0) {
                mCursorIndex = 0;
            }
            placeQuestCursor();
            playUISound(1);
        } else if (down) {
            mCursorIndex++;
            if (mCursorIndex > 0) {
                mCursorIndex = 0;
            }
            placeQuestCursor();
            playUISound(1);
        }
    }
    advanceAnimTransform(mAnimB, 1.0f);
}

// ---------------------------------------------------------------------------
// closeQuestWindow (us-801239d4): quest-window close transition. Waits for the
// open animation, releases the party member slot, runs the per-member sound
// loop (indexed by mRewardExp), then plays the quest-complete jingle and the
// close-sequence sounds for the window's quest id.
// ---------------------------------------------------------------------------
void CQuestWindow::closeQuestWindow() {
    if (AnimRewindFrame(mAnimA, 1.0f) == 0) return;
    if ((s32)mCloseEffectIndex > 0) {
        bindIndexedEffect(mCloseEffectIndex, cf::CfGameManager::getPlayer(0));
    }
    mField64 = 1;
    if (mReportOnly == 0) return;
    if (mRewardExp != 0) {
        for (int i = 1; i <= 8; i++) {
            cf::CtrlObjectParamEntry* obj = CtrlObjectParam_GetCharEntry((u16)i);
            if (cf::CfGameManager::isResourceFlagSet(i) != 0 ||
                (i == 4 && obj->getCurrentRowKey() != 0)) {
                int v = 0x64;
                obj->mStatusTable.ApplyBonusPercent(0x89, v);
                obj->applyArtsRankUp(ml::math::round((f32)(mRewardExp * v) * 0.01f), 0, 0);
            }
        }
    }
    u32 money = CItemBlock_getMoney();
    CItemBlock_setMoney(money + mRewardMoney);
    if (mRewardMesKind != 1 && mRewardItemIds[0] != 0) {
        UIWin_CreateItemMulti(mRewardItemIds[0], mRewardItemIds[1], mRewardItemIds[2],
                      0, 1, 1, 0, 1, 0);
    }
    int qIdx = SearchThresholdIdx(mQuestId);
    u8 r = BdatGetU8Direct(gQuestBdatTables[qIdx],
                         "qst_genre", mQuestId);
    if (r == 0 || r == 3) {
        incrementEventCounter(0xb4);
        incrementEventCounter(0xb5);
        incrementEventCounter(0xb6);
        incrementEventCounter(0xb7);
        incrementEventCounter(0xb8);
    }
    if (mQuestId - 0x100 <= 4) {
        CtrlRemote_SetSharedBit(mQuestId + 0x704, 2);
        char* msg = BdatTouchStringCell("MNU_col6", "name",
                                  0x81);
        UIWin_CreateSysWin0(msg, 0, 0);
        const s8 data[5] = { 3, 6, 9, 12, 15 };
        s16 s = (s16)CtrlRemote_TouchBitByArg(0x7fc);
        u32 idx = mQuestId - 0x100;
        s += data[idx];
        CtrlRemote_SetSharedBit(0x7fc, s);
        if (Col6_ScanItemSlots_D310() != 0) {
            Col6_ReserveBoxSlot_D3A0();
            UIWin_CreateCol6Check();
        }
    }
}

// Rows of the MNU_quest text table (names are guesses).
enum { QUEST_TEXT_REPORT = 0x2f, QUEST_TEXT_YES = 0x30 };

// ---------------------------------------------------------------------------
// refreshQuestContent (us-80123ca0): quest-window content refresh. Reads the quest
// row (gQuestBdatTables) for the pane values, toggles pane visibility from the
// quest-type byte, binds the shared 'timg' resource to the cursor panes, runs
// the per-slot name loops (C8==0 / C8!=0 variants with jump-table switches on
// the slot type) and finally re-registers the render callback.
// ---------------------------------------------------------------------------
void CQuestWindow::refreshQuestContent() {
    if (mpArcAccessor == 0 || mQuestFileDataPtr == 0) return;
    const void* questRow;
    u8 routeB;
    char* cur;
    u32 questId;
    int table;
    questId = mQuestId;
    table = SearchThresholdIdx(questId);
    questRow = gQuestBdatTables[table];

    mRewardExp =
        (BdatGetU16Direct(questRow, "reward_exp", questId) & 0xFFFF) * 10;
    mRewardMoney =
        (BdatGetU16Direct(questRow, "reward_money", questId) & 0xFFFF) * 10;
    mRewardMesKind = BdatGetU8Direct(questRow, "reward_mes", questId);
    u8 v = BdatGetU8Direct(gQuestBdatTables[table], "qst_genre", questId);
    if (v == 1) {
        mLayout->GetRootPane()->FindPaneByName("win_main", true)->SetVisible(false);
        mLayout->GetRootPane()->FindPaneByName("pic_head", true)->SetVisible(false);
        mLayout->GetRootPane()->FindPaneByName("win_main01", true)->SetVisible(true);
        mLayout->GetRootPane()->FindPaneByName("pic_head01", true)->SetVisible(true);
    } else {
        mLayout->GetRootPane()->FindPaneByName("win_main", true)->SetVisible(true);
        mLayout->GetRootPane()->FindPaneByName("pic_head", true)->SetVisible(true);
        mLayout->GetRootPane()->FindPaneByName("win_main01", true)->SetVisible(false);
        mLayout->GetRootPane()->FindPaneByName("pic_head01", true)->SetVisible(false);
    }
    TPLPalette* res = 0;
    switch (v) {
    case 0:
        res = static_cast<TPLPalette*>(mpArcAccessor->GetResource(0x74696D67, "mf00_reg00_qt01.tpl", 0));
        break;
    case 1:
        res = static_cast<TPLPalette*>(mpArcAccessor->GetResource(0x74696D67, "mf00_reg00_qt02.tpl", 0));
        break;
    case 3:
        res = static_cast<TPLPalette*>(mpArcAccessor->GetResource(0x74696D67, "mf00_reg00_qt03.tpl", 0));
        break;
    }
    if (res != 0) {
        PaneSetTexPaletteByName(mLayout, "pic_tit", res);
    }
    if (mQuestId - 0x100 <= 4) {
        if ((CtrlRemote_TouchBitByArg(mQuestId + 0x220) & 0xFF) == 0) {
            CtrlRemote_SetSharedBit(mQuestId + 0x220, 1);
        }
    }
    mForce = BdatGetU8Direct(questRow, "force", questId);
    char* s;
    if (mReportOnly != 0) {
        s = BdatTouchStringCell("MNU_quest", "name", 0x38);
    } else {
        s = BdatTouchStringCell("MNU_quest", "name", 0x2e);
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_head", s, 0);
    s = BdatGetPtrDirect(questRow, "title", questId);
    LayoutSetTextBoxFmtValue(mLayout, "txt_questtitle", s, 0);
    u16 npcId = BdatGetU16Direct(questRow, "npc_id", questId);
    s = GetBdatNameByNumId(BdatGetPtrDirect(cf::CfBdat::spFldNpcListFileData, "name", npcId));
    LayoutSetTextBoxFmtValue(mLayout, "txt_irai", s, 0);
    s = BdatGetPtrDirect((const void*)mQuestFileDataPtr, "purpose", questId);
    LayoutSetTextBoxFmtValue(mLayout, "txt_purpose", s, mpTagProcessor);
    if (mReportOnly != 0) {
        if ((CtrlRemote_TouchBitByArg(mQuestId + 0x220) & 1) != 0) {
            cur = BdatGetPtrDirect((const void*)mQuestFileDataPtr, "info_end_B", questId);
        } else {
            cur = BdatGetPtrDirect((const void*)mQuestFileDataPtr, "info_end_A", questId);
        }
    } else {
        u8 accepted = BdatGetU8Direct(questRow, "order_succ_A", questId);
        if (accepted != 0) {
            cur = BdatGetPtrDirect((const void*)mQuestFileDataPtr, "info_prog", questId);
        } else {
            cur = BdatTouchStringCell("MNU_quest", "name", 0x34);
        }
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_next", cur, mpTagProcessor);
    LayoutSetTextBoxFmtValue(mLayout, "txt_reward01", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_reward02", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_reward03", "", 0);
    if (mReportOnly != 0) {
        if (mQuestId == CtrlObjectParam_GetWorkField50()) {
            CtrlObjectParam_SetWorkField50(0);
        }
        u8 message = BdatGetU8Direct(questRow, "reward_mes", questId);
        if (message == 1) {
            s = BdatTouchStringCell("MNU_quest", "name", 0x33);
            LayoutSetTextBoxFmtValue(mLayout, "txt_reward01", s, 0);
            setLayoutTextBoxNumber(mLayout, "txt_gold00", 0);
            setLayoutTextBoxNumber(mLayout, "txt_exp", 0);
        } else {
            setLayoutTextBoxNumber(mLayout, "txt_gold00", mRewardMoney);
            setLayoutTextBoxNumber(mLayout, "txt_exp", mRewardExp);
            ml::FixStr<32> text(false);
            text.clear();
            routeB = CtrlRemote_TouchBitByArg(mQuestId + 0x220) & 1;
            char buf[0x20];
            for (u8 i = 0; i < 3; i++) {
                // Retail formats once per branch.
                if (routeB) {
                    sprintf(buf, "reward_B%d", i + 1);
                } else {
                    sprintf(buf, "reward_A%d", i + 1);
                }
                u16 item = BdatGetU16Direct(questRow, buf, questId);
                if (item != 0) {
                    u16 type = BdatGetItemType(item);
                    u16 id = BdatGetItemId(item);
                    switch (type) {
                    case 2:
                        cur = BdatGetPtrDirect(cf::CfBdat::spItmWpnListFileData, "name", id);
                        break;
                    case 3:
                        cur = BdatGetPtrDirect(cf::CfBdat::spBtlSkillListFileData, "name", id);
                        break;
                    case 4:
                    case 5:
                    case 6:
                    case 7:
                    case 8:
                        cur = BdatGetPtrDirect(cf::CfBdat::spItmEquipListFileData, "name", id);
                        break;
                    case 9:
                        cur = BdatGetPtrDirect(cf::CfBdat::spItmCrystalListFileData, "name", id);
                        break;
                    case 10:
                        cur = BdatGetPtrDirect(cf::CfBdat::spItmCollectListFileData, "name", id);
                        break;
                    case 11:
                        cur = BdatGetPtrDirect(cf::CfBdat::spItmMaterialListFileData, "name", id);
                        break;
                    case 12:
                        cur = BdatGetPtrDirect(cf::CfBdat::spItmValuableListFileData, "name", id);
                        break;
                    case 13:
                        cur = BdatGetPtrDirect(cf::CfBdat::spItmArtsListFileData, "name", id);
                        break;
                    }
                    sprintf(buf, "txt_reward%02d", i + 1);
                    if (type == 3) {
                        u8 rank = BdatGetU8Direct(cf::CfBdat::spItmItemListFileData, "rankType", item);
                        text.format("%s%s", cur, BdatTouchStringCell("MNU_item", "name", 0x1e - (rank - 1)));
                    } else {
                        text.format("%s", cur);
                    }
                    LayoutSetTextBoxFmtValue(mLayout, buf, text.mString, 0);
                    mRewardItemIds[mRewardItemCount++] = item;
                } else if (i == 0) {
                    cur = BdatTouchStringCell("MNU_quest", "name", 0x33);
                    LayoutSetTextBoxFmtValue(mLayout, "txt_reward01", cur, 0);
                }
            }
        }
    } else {
        u8 message = BdatGetU8Direct(questRow, "reward_mes", questId);
        if (message == 3) {
            s = BdatTouchStringCell("MNU_quest", "name", 0x32);
            LayoutSetTextBoxFmtValue(mLayout, "txt_reward01", s, 0);
            setLayoutTextBoxNumber(mLayout, "txt_gold00", mRewardMoney);
            setLayoutTextBoxNumber(mLayout, "txt_exp", mRewardExp);
        } else if (message == 1) {
            s = BdatTouchStringCell("MNU_quest", "name", 0x33);
            LayoutSetTextBoxFmtValue(mLayout, "txt_reward01", s, 0);
            setLayoutTextBoxNumber(mLayout, "txt_gold00", 0);
            setLayoutTextBoxNumber(mLayout, "txt_exp", 0);
        } else {
            setLayoutTextBoxNumber(mLayout, "txt_gold00", mRewardMoney);
            setLayoutTextBoxNumber(mLayout, "txt_exp", mRewardExp);
            ml::FixStr<32> text(false);
            text.clear();
            // Retail reads the route bit here too, but always shows the A rewards.
            CtrlRemote_TouchBitByArg(mQuestId + 0x220);
            char buf[0x20];
            for (u8 i = 0; i < 3; i++) {
                sprintf(buf, "reward_A%d", i + 1);
                u16 item = BdatGetU16Direct(questRow, buf, questId);
                if (item != 0) {
                    u16 type = BdatGetItemType(item);
                    u16 id = BdatGetItemId(item);
                    switch (type) {
                    case 2:
                        cur = BdatGetPtrDirect(cf::CfBdat::spItmWpnListFileData, "name", id);
                        break;
                    case 3:
                        cur = BdatGetPtrDirect(cf::CfBdat::spBtlSkillListFileData, "name", id);
                        break;
                    case 4:
                    case 5:
                    case 6:
                    case 7:
                    case 8:
                        cur = BdatGetPtrDirect(cf::CfBdat::spItmEquipListFileData, "name", id);
                        break;
                    case 9:
                        cur = BdatGetPtrDirect(cf::CfBdat::spItmCrystalListFileData, "name", id);
                        break;
                    case 10:
                        cur = BdatGetPtrDirect(cf::CfBdat::spItmCollectListFileData, "name", id);
                        break;
                    case 11:
                        cur = BdatGetPtrDirect(cf::CfBdat::spItmMaterialListFileData, "name", id);
                        break;
                    case 12:
                        cur = BdatGetPtrDirect(cf::CfBdat::spItmValuableListFileData, "name", id);
                        break;
                    case 13:
                        cur = BdatGetPtrDirect(cf::CfBdat::spItmArtsListFileData, "name", id);
                        break;
                    }
                    sprintf(buf, "txt_reward%02d", i + 1);
                    if (type == 3) {
                        u8 rank = BdatGetU8Direct(cf::CfBdat::spItmItemListFileData, "rankType", item);
                        text.format("%s%s", cur, BdatTouchStringCell("MNU_item", "name", 0x1e - (rank - 1)));
                    } else {
                        text.format("%s", cur);
                    }
                    LayoutSetTextBoxFmtValue(mLayout, buf, text.mString, 0);
                } else if (i == 0) {
                    cur = BdatTouchStringCell("MNU_quest", "name", 0x33);
                    LayoutSetTextBoxFmtValue(mLayout, "txt_reward01", cur, 0);
                }
            }
        }
    }
    // Common tail: button labels, classic-pad hint, timg resource panes.
    s = BdatTouchStringCell("MNU_quest", "name", 0x30);
    LayoutSetTextBoxFmtValue(mLayout, "txt_yes", s, 0);
    s = BdatTouchStringCell("MNU_quest", "name", 0x31);
    LayoutSetTextBoxFmtValue(mLayout, "txt_no", s, 0);
    s = BdatTouchStringCell("MNU_quest", "name", mReportOnly != 0 ? QUEST_TEXT_REPORT : QUEST_TEXT_YES);
    LayoutSetTextBoxFmtValue(mLayout, "txt_yes2", s, 0);
    s = BdatTouchStringCell("MNU_kyeassign", "help", 0x2b);
    LayoutSetTextBoxFmtValue(mLayout, "txt_close1", s, 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_close2", s, 0);
    const char* column = cf::CfGameManager::isClassicController(-1) != 0 ? "fileID_2" : "fileID_1";
    char* texName = MakeTplNameSysFile(BdatGetU16ByTableKey("MNU_kyeassign", column, 0x2b));
    TPLPalette* tex = static_cast<TPLPalette*>(
        CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, texName, 0));
    if (tex != 0) {
        PaneSetTexPaletteByName(mLayout, "pic_btn1", tex);
        PaneSetTexPaletteByName(mLayout, "pic_btn2", tex);
        u16 width = tex->descriptorArray->textureHeader->width;
        u16 height = tex->descriptorArray->textureHeader->height;
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("pic_btn1", true);
        if (pane != 0) {
            pane->SetSize(nw4r::lyt::Size(width, height));
        }
        pane = mLayout->GetRootPane()->FindPaneByName("pic_btn2", true);
        if (pane != 0) {
            pane->SetSize(nw4r::lyt::Size(width, height));
        }
    }
    if (mReportOnly != 0) {
        routeB = CtrlRemote_TouchBitByArg(mQuestId + 0x220) & 1;
        char buf[0x20];
        for (u8 i = 0; i < 4; i++) {
            if (routeB) {
                sprintf(buf, "flg_relate_B%d", i + 1);
            } else {
                sprintf(buf, "flg_relate_A%d", i + 1);
            }
            u16 relation = BdatGetU16Direct(questRow, buf, questId);
            if (routeB) {
                sprintf(buf, "up_relate_B%d", i + 1);
            } else {
                sprintf(buf, "up_relate_A%d", i + 1);
            }
            u8 step = BdatGetU8Direct(questRow, buf, questId);
            if (relation != 0) {
                CtrlRemote_SetSharedBit(relation + 0x608, step);
            }
            if (i == 0) {
                if (routeB) {
                    sprintf(buf, "up_famous_B");
                } else {
                    sprintf(buf, "up_famous_A");
                }
                u16 fame = BdatGetU16Direct(questRow, buf, questId);
                u32 town = BdatGetRankByName(BdatGetU16Direct(questRow, "npc_id", questId));
                if (fame != 0) {
                    int bit = (u8)town + 0x21;
                    int total = CtrlRemote_TouchBitByArg(bit);
                    total += fame;
                    if (total < 0) total = 0;
                    if (total > 10000) total = 10000;
                    CtrlRemote_SetSharedBit(bit, total);
                    UIWin_CreateMenuUpdate(4, cf::CfGameManager::getPlayer(0)->unk8C_3, (u8)town, fame);
                    if (fame != 0) {
                        mCloseEffectIndex = 0xc6;
                        playUISound(0x34);
                    }
                }
            }
        }
    }
    mLayout->GetRootPane()->FindPaneByName("nul_select", true)->SetVisible(false);
    mLayout->GetRootPane()->FindPaneByName("nul_select2", true)->SetVisible(false);
    mLayout->GetRootPane()->FindPaneByName("pic_comp", true)->SetVisible(false);
    mLayout->GetRootPane()->FindPaneByName("pic_chbx01", true)->SetVisible(false);
    if (mReportOnly == 0) {
        if (mForce == 0) {
            mLayout->GetRootPane()->FindPaneByName("nul_select", true)->SetVisible(true);
        } else {
            mLayout->GetRootPane()->FindPaneByName("nul_select2", true)->SetVisible(true);
        }
        mLayout->GetRootPane()->FindPaneByName("pic_chbx01", true)->SetVisible(true);
        playUISound(0x19);
    } else {
        mLayout->GetRootPane()->FindPaneByName("nul_select2", true)->SetVisible(true);
        mLayout->GetRootPane()->FindPaneByName("pic_comp", true)->SetVisible(true);
        playUISound(0x1c);
        mCursorIndex = 0;
    }
    IScnRender* render = this;
    mpScn->addRenderCB(render, 0x10, 0);
}

// Bind anim B (+0x9C) disabled then anim A (+0x98) enabled onto the layout
// (enableAnimA; mirror image of enableAnimB).
void CQuestWindow::enableAnimA() {
    mLayout->SetAnimationEnable(mAnimB, false);
    mLayout->SetAnimationEnable(mAnimA, true);
}

// Bind anim A (+0x98) disabled then anim B (+0x9C) enabled onto the layout
// (enableAnimB; mirror image of enableAnimA). extern "C" keeps the
// unmangled retail symbol name (see the forward declaration above).
void CQuestWindow::enableAnimB() {
    mLayout->SetAnimationEnable(mAnimA, false);
    mLayout->SetAnimationEnable(mAnimB, true);
}

// ---------------------------------------------------------------------------
// placeQuestCursor (us-80124e38): position the quest-window cursor over the
// selected pane. Reads two pane names per cursor slot from the float tables
// (their 4 bytes spell the name), resolves them via FindPaneByName, derives a
// point with ScalePaneWorldPos and moves the cursor there.
// ---------------------------------------------------------------------------
void CQuestWindow::placeQuestCursor() {
    if (mCursorIndex < 0) return;
    if (mReportOnly == 0) {
        if (mForce == 0) {
            const char* names[2] = {"nul_yes", "nul_no"};
            nw4r::lyt::Pane* p1 = mLayout->GetRootPane()->FindPaneByName(names[mCursorIndex], true);
            nw4r::lyt::Pane* p2 = mLayout->GetRootPane()->FindPaneByName(
                "nul_proportion", true);
            nw4r::math::VEC3 pos = ScalePaneWorldPos(p1, p2, mLayout->GetRootPane());
            mCursor.setRootPaneTranslate(&pos);
        } else {
            nw4r::lyt::Pane* p1 = mLayout->GetRootPane()->FindPaneByName(
                "nul_yes2", true);
            nw4r::lyt::Pane* p2 = mLayout->GetRootPane()->FindPaneByName(
                "nul_proportion", true);
            nw4r::math::VEC3 pos = ScalePaneWorldPos(p1, p2, mLayout->GetRootPane());
            mCursor.setRootPaneTranslate(&pos);
        }
    } else {
        nw4r::lyt::Pane* p1 = mLayout->GetRootPane()->FindPaneByName(
            "nul_yes2", true);
        nw4r::lyt::Pane* p2 = mLayout->GetRootPane()->FindPaneByName(
            "nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(p1, p2, mLayout->GetRootPane());
        mCursor.setRootPaneTranslate(&pos);
    }
}

