// CSysWin - system message window widget (kyoshin/CSysWin unit).

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CTagProcessor.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

#include "kyoshin/code_80135FDC.hpp"

#include "monolib/device.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <new>
#include "kyoshin/code_80135FDC_State.hpp"

#include "kyoshin/cf/CfGameManager.hpp"

// The row of MNU_kyeassign with the button help of every window kind.
struct SysWinLabelKeys {
    u8 key[5];
};

CSysWin::CSysWin(u8 kind)
    : mFileHandle(nullptr),
      mTagProcessor(nullptr),
      mArcAccessor(nullptr),
      mLayout(nullptr),
      mAnimTrans(nullptr),
      mReady(1),
      mClosePane(nullptr),
      mSelectPane(nullptr),
      mOpened(0),
      mPhase(0),
      mActive(1),
      mKind(kind),
      mAppliedKind(5),
      mClassicController(0) {}

CSysWin::~CSysWin() {}


// Load the System.arc file (IWorkEvent callback = this)
// into the window's file-handle slot, mark the handle, and clear the ready flag.
void CSysWin::loadSystemArc() {
    u32 allocHandle = mtl::MemManager::getHandleMEM2();
    mFileHandle = CDeviceFile::readFile(allocHandle, "menu/jp/SysWin.arc", this, 0, 0);
    CDeviceFile::setHandleTailAlloc(mFileHandle);
    mReady = 0;
}

// Runs the handler of the current phase and advances the layout animation.
void CSysWin::dispatchPhase() {
    if (mOpened != 0) {
        switch (mPhase) {
        case SYS_WIN_PHASE_OPENING:
            phase1To2Advance();
            break;
        case SYS_WIN_PHASE_OPEN:
            syncKindAdvance();
            break;
        case SYS_WIN_PHASE_CLOSING:
            rewindToPhase0();
            break;
        }
        mLayout->Animate(0);
    }
}

// Draw the system-window layout when it is open and
// animated (mOpened/mPhase guards), passing through the caller's DrawInfo.
void CSysWin::drawLayout(nw4r::lyt::DrawInfo* drawInfo) {
    if (mOpened == 0) return;
    if (mPhase == 0) return;
    return ::drawLayout(mLayout, drawInfo, 0, 1);
}

// Frees the layout and its resources.
void CSysWin::termLayout() {
    closeFileHandle(&mFileHandle);
    nw4r::lyt::Layout* layout = mLayout;
    mOpened = 0;
    mAnimTrans = 0;
    if (layout != 0) {
        delete layout;
        mLayout = 0;
    }
    releaseArcResourceAccessor(mArcAccessor);
    mArcAccessor = 0;
    if (mTagProcessor != 0) {
        delete mTagProcessor;
        mTagProcessor = 0;
    }
    mMemRegion.deleteRegion();
}

int CSysWin::isReady() { return mReady; }

int CSysWin::isOpened() { return mOpened; }

int CSysWin::isActive() { return mActive; }

// Open the window (only when idle): mark phase 1 and
// play the opening UI sound.
void CSysWin::openPhase1() {
    if (mPhase != 0) return;
    mPhase = 1;
    mActive = 0;
    mOpened = 1;
    return playUISound(0xd);
}

// Starts the closing animation.
void CSysWin::advancePhase3() {
    if (mPhase == 2) {
        mPhase = 3;
        mActive = 0;
        playUISound(0xE);
    }
}

// Shows the pane that belongs to a window kind.
void CSysWin::switchKindPane(int kind) {
    mClosePane->SetVisible(false);
    mSelectPane->SetVisible(false);
    mKind = (u8)kind;
    switch (kind) {
    case CSysWin::SYS_WIN_KIND_CLOSE_SINGLE:
        mClosePane->SetVisible(true);
        break;
    case CSysWin::SYS_WIN_KIND_CLOSE_DOUBLE:
        mClosePane->SetVisible(true);
        break;
    case CSysWin::SYS_WIN_KIND_SELECT_SINGLE:
        mSelectPane->SetVisible(true);
        break;
    case CSysWin::SYS_WIN_KIND_SELECT_DOUBLE:
        mSelectPane->SetVisible(true);
        break;
    }
}

// Set the system-window content for one of the four
// window kinds. Finds the shared label pane once, then per kind: writes the
// label texts (cases 0/2/3 use the incoming strings), binds the tag processor
// into the label pane(s), sizes the icon pane from the label pane's height
// (threshold ladder), and repositions the icon pane.
void CSysWin::setKindContent(char* textA, char* textB) {
    nw4r::lyt::Pane* pane0 =
        mLayout->GetRootPane()->FindPaneByName("win_main", true);
    switch (mKind) {
    case SYS_WIN_KIND_CLOSE_SINGLE: {
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes01", textA,
                                 mTagProcessor);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_00", "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_01", "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes03", "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_00", "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_01", "", 0);
        nw4r::lyt::Pane* pane =
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes01", true);
        TagProcCalcPageLayout(mTagProcessor, static_cast<nw4r::lyt::TextBox*>(pane),
                              pane0);
        nw4r::lyt::Size size = pane0->GetSize();
        f32 h = size.height;
        if (h >= 170.0f) {
            mClosePane->SetTranslate(nw4r::math::VEC3(0.0f, -23.0f, 0.0f));
        } else if (h >= 150.0f) {
            mClosePane->SetTranslate(nw4r::math::VEC3(0.0f, -14.0f, 0.0f));
        } else if (h >= 130.0f) {
            mClosePane->SetTranslate(nw4r::math::VEC3(0.0f, -5.0f, 0.0f));
        } else if (h >= 110.0f) {
            mClosePane->SetTranslate(nw4r::math::VEC3(0.0f, 4.0f, 0.0f));
        } else if (h >= 90.0f) {
            mClosePane->SetTranslate(nw4r::math::VEC3(0.0f, 13.0f, 0.0f));
        } else {
            mClosePane->SetTranslate(nw4r::math::VEC3(0.0f, 22.0f, 0.0f));
        }
        break;
    }
    case SYS_WIN_KIND_CLOSE_DOUBLE: {
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_00", textA,
                                 mTagProcessor);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_01", textB,
                                 mTagProcessor);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes01", "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes03", "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_00", "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_01", "", 0);
        nw4r::lyt::Pane* paneA =
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes02_01", true);
        TagProcCalcPageLayout(mTagProcessor, static_cast<nw4r::lyt::TextBox*>(paneA),
                              pane0);
        nw4r::lyt::Size posA = pane0->GetSize();
        nw4r::lyt::Pane* paneB =
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes02_00", true);
        TagProcCalcPageLayout(mTagProcessor, static_cast<nw4r::lyt::TextBox*>(paneB),
                              pane0);
        nw4r::lyt::Size posB = pane0->GetSize();
        nw4r::lyt::Size pick = posA.width > posB.width ? posA : posB;
        pick.height = 90.0f;
        pane0->SetSize(pick);
        mClosePane->SetTranslate(nw4r::math::VEC3(0.0f, 13.0f, 0.0f));
        break;
    }
    case SYS_WIN_KIND_SELECT_SINGLE: {
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes03", textA,
                                 mTagProcessor);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes01", "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_00", "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_01", "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_00", "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_01", "", 0);
        nw4r::lyt::Pane* pane =
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes03", true);
        TagProcCalcPageLayout(mTagProcessor, static_cast<nw4r::lyt::TextBox*>(pane),
                              pane0);
        nw4r::lyt::Size size = pane0->GetSize();
        f32 h = size.height;
        if (h >= 130.0f) {
            mSelectPane->SetTranslate(nw4r::math::VEC3(0.0f, -82.0f, 0.0f));
        } else if (h >= 110.0f) {
            mSelectPane->SetTranslate(nw4r::math::VEC3(0.0f, -70.0f, 0.0f));
        } else if (h >= 90.0f) {
            mSelectPane->SetTranslate(nw4r::math::VEC3(0.0f, -58.0f, 0.0f));
        } else {
            mSelectPane->SetTranslate(nw4r::math::VEC3(0.0f, -46.0f, 0.0f));
        }
        break;
    }
    case SYS_WIN_KIND_SELECT_DOUBLE: {
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_00", textA,
                                 mTagProcessor);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_01", textB,
                                 mTagProcessor);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes01", "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_00", "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_01", "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes03", "", 0);
        nw4r::lyt::Pane* paneA =
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes04_01", true);
        TagProcCalcPageLayout(mTagProcessor, static_cast<nw4r::lyt::TextBox*>(paneA),
                              pane0);
        nw4r::lyt::Size posA = pane0->GetSize();
        nw4r::lyt::Pane* paneB =
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes04_00", true);
        TagProcCalcPageLayout(mTagProcessor, static_cast<nw4r::lyt::TextBox*>(paneB),
                              pane0);
        nw4r::lyt::Size posB = pane0->GetSize();
        nw4r::lyt::Size pick = posA.width > posB.width ? posA : posB;
        pick.height = 70.0f;
        pane0->SetSize(pick);
        mSelectPane->SetTranslate(nw4r::math::VEC3(0.0f, -46.0f, 0.0f));
        break;
    }
    }
}

// Sets the two button labels.
void CSysWin::setTwoTextValues(char* textA, char* textB) {
    LayoutSetTextBoxFmtValue(mLayout, "txt_slct01", textA, 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_slct02", textB, 0);
}

// Sets the button help (text and button picture) for a window kind. The picture
// depends on the controller in use.
void CSysWin::applyKind(u8 kind) {
    if (kind >= 5) return;
    static const SysWinLabelKeys sLabelKeys = {{0x2b, 0x2c, 0x2d, 0x30, 0x31}};
    SysWinLabelKeys table = sLabelKeys;
    u8 idx = table.key[kind];
    mAppliedKind = kind;
    char* str = BdatTouchStringCell("MNU_kyeassign", "help", idx);
    LayoutSetTextBoxFmtValue(mLayout, "txt_close00", str, 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_close01", str, 0);
    u32 gm = cf::CfGameManager::isClassicController(-1);
    mClassicController = (u8)gm;
    u16 keyVal = BdatGetU16ByTableKey(
        "MNU_kyeassign",
        ((u8)gm != 0) ? "fileID_2" : "fileID_1", idx);
    char* texName = MakeTplNameSysFile(keyVal);
    TPLPalette* pal = static_cast<TPLPalette*>(mArcAccessor->GetResource(
        'timg', texName, 0));
    if (pal != 0) {
        PaneSetTexPaletteByName(mLayout, "pic_btn00", pal);
        PaneSetTexPaletteByName(mLayout, "pic_btn01", pal);
        TPLHeader* hdr = pal->descriptorArray->textureHeader;
        u16 texW = hdr->width;
        u16 texH = hdr->height;
        nw4r::lyt::Pane* pane1 =
            mLayout->GetRootPane()->FindPaneByName("pic_btn00", true);
        if (pane1 != 0) {
            nw4r::lyt::Size sz(texW, texH);
            pane1->SetSize(sz);
        }
        nw4r::lyt::Pane* pane2 =
            mLayout->GetRootPane()->FindPaneByName("pic_btn01", true);
        if (pane2 != 0) {
            nw4r::lyt::Size sz(texW, texH);
            pane2->SetSize(sz);
        }
    }
}

// The screen position of the "txt_slct" pane with number idx + 1.
nw4r::math::VEC3 CSysWin::getPaneScreenPos(CSysWin* window, u8 idx) {
    char buf[0x28];
    sprintf(buf, "txt_slct%02d", idx + 1);
    nw4r::lyt::Pane* pane1 = window->mLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::lyt::Pane* pane2 =
        window->mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    return ScalePaneWorldPos(pane1, pane2, window->mLayout->GetRootPane());
}

// Advance the window animation; mark it active (phase 2)
// when the anim transform consumed the step.
void CSysWin::phase1To2Advance() {
    if (advanceAnimTransform(mAnimTrans, 1.0f) != 0) {
        mPhase = 2;
        mActive = 1;
    }
}

// Advance the window when the game-manager's active
// kind differs from the window's current kind (window kind must be < 5).
void CSysWin::syncKindAdvance() {
    if (mAppliedKind >= 5) return;
    if (mClassicController == (u32)cf::CfGameManager::isClassicController(-1)) return;
    applyKind(mAppliedKind);
}

// Rewind the window animation; clear the open flag
// (phase 0) once the reverse anim finishes.
void CSysWin::rewindToPhase0() {
    if (AnimRewindFrame(mAnimTrans, 1.0f) != 0) {
        mPhase = 0;
        mActive = 1;
        mOpened = 0;
    }
}

// Layout/kind setup after a file load (called by
// OnFileEvent once the System window layout is built): find the two label
// panes, write all six label texts, bind the tag processor into each label
// pane, then re-apply the current kind's pane visibility via switchKindPane.
void CSysWin::setupAfterLoad() {
    if (mLayout == 0) return;
    mReady = 1;
    mClosePane = mLayout->GetRootPane()->FindPaneByName("nul_close00", true);
    mSelectPane = mLayout->GetRootPane()->FindPaneByName("nul_slct", true);
    LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes01", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_00", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_01", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes03", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_00", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_01", "", 0);
    {
        nw4r::lyt::TextBox* t = static_cast<nw4r::lyt::TextBox*>(
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes01", true));
        t->SetTagProcessor(mTagProcessor);
    }
    {
        nw4r::lyt::TextBox* t = static_cast<nw4r::lyt::TextBox*>(
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes02_00", true));
        t->SetTagProcessor(mTagProcessor);
    }
    {
        nw4r::lyt::TextBox* t = static_cast<nw4r::lyt::TextBox*>(
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes02_01", true));
        t->SetTagProcessor(mTagProcessor);
    }
    {
        nw4r::lyt::TextBox* t = static_cast<nw4r::lyt::TextBox*>(
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes03", true));
        t->SetTagProcessor(mTagProcessor);
    }
    {
        nw4r::lyt::TextBox* t = static_cast<nw4r::lyt::TextBox*>(
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes04_00", true));
        t->SetTagProcessor(mTagProcessor);
    }
    {
        nw4r::lyt::TextBox* t = static_cast<nw4r::lyt::TextBox*>(
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes04_01", true));
        t->SetTagProcessor(mTagProcessor);
    }
    switchKindPane(mKind);
}

// Build the System window layout from the loaded arc
// file (the mFileHandle match gate). Mirrors the CSelShopWin load path: mem
// region, tag processor, resource accessor, layout + anim transform, font
// binding, then hand off to setupAfterLoad and release the handle/region. The
// CLayoutRegionScope stack guard destructs at scope end (after validateHeap).
bool CSysWin::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        u32 handle = mtl::MemManager::getHandleMEM2();
        mMemRegion.createRegion(handle, 0x3000, "CSysWin", 1);
        CLayoutRegionScope regionGuard(&mMemRegion);
        void* archive = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mTagProcessor = new (CLibLayout::getAllocHandle()) CTagProcessor();
        mArcAccessor = CLibLayout::createArcResourceAccessor();
        mArcAccessor->Attach(archive, "arc");
        buildLayout(&mLayout, mArcAccessor, "mf70_cf60_syswin01.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTrans, mArcAccessor, "mf70_cf60_syswin01_in.brlan");
        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        IDeviceFontInfo* font = CDeviceFont::getFontInfo(1);
        ApplyFontToTxtPanes(rootPane, font->getFont());
        mLayout->SetAnimationEnable(mAnimTrans, true);
        mLayout->Animate(0);
        setupAfterLoad();
        mFileHandle = 0;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}

// Dead-stripped in retail: no code of it is left. The class name, the archive and the two
// layout files stand in this unit's string pool right after CSysWin's, in the order these two
// overrides use them; the bodies are guessed after CSysWin's.
CSysWin2::CSysWin2(u8 kind) : CSysWin(kind) {}

CSysWin2::~CSysWin2() {}

void CSysWin2::loadSystemArc() {
    u32 allocHandle = mtl::MemManager::getHandleMEM2();
    mFileHandle = CDeviceFile::readFile(allocHandle, "menu/jp/SysWin2.arc", this, 0, 0);
    CDeviceFile::setHandleTailAlloc(mFileHandle);
    mReady = 0;
}

bool CSysWin2::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        u32 handle = mtl::MemManager::getHandleMEM2();
        mMemRegion.createRegion(handle, 0x3000, "CSysWin2", 1);
        CLayoutRegionScope regionGuard(&mMemRegion);
        mtl::MemManager::setMemInitFlag(false);
        mTagProcessor = new (CLibLayout::getAllocHandle()) CTagProcessor();
        mArcAccessor = CLibLayout::createArcResourceAccessor();
        mArcAccessor->Attach(mFileHandle->getData(), "arc");
        buildLayout(&mLayout, mArcAccessor, "mf70_cf60_syswin00.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTrans, mArcAccessor, "mf70_cf60_syswin00_in.brlan");
        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        IDeviceFontInfo* font = CDeviceFont::getFontInfo(1);
        ApplyFontToTxtPanes(rootPane, font->getFont());
        mLayout->SetAnimationEnable(mAnimTrans, true);
        mLayout->Animate(0);
        setupAfterLoad();
        mFileHandle = 0;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
