// The message window of the menus.

#include "kyoshin/CBaseCur.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CTagProcessor.hpp"

#include "kyoshin/MenuUtil.hpp"

#include "monolib/device.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <new>

#include "kyoshin/cf/CfGameManager.hpp"

// The rows of MNU_kyeassign with the button helps.
struct SysWinLabelKeys {
    u8 key[5];
};

CSysWin::CSysWin(u8 kind)
    : mFileHandle(nullptr),
      mTagProcessor(nullptr),
      mArcAccessor(nullptr),
      mLayout(nullptr),
      mAnimTrans(nullptr),
      mReady(true),
      mClosePane(nullptr),
      mSelectPane(nullptr),
      mOpened(false),
      mPhase(SYS_WIN_PHASE_CLOSED),
      mIdle(true),
      mKind(kind),
      mButtonHelp(5),
      mClassicController(0) {}

CSysWin::~CSysWin() {}

void CSysWin::loadSystemArc() {
    u32 allocHandle = mtl::MemManager::getHandleMEM2();
    mFileHandle = CDeviceFile::readFile(allocHandle, "menu/jp/SysWin.arc", this, 0, 0);
    CDeviceFile::setHandleTailAlloc(mFileHandle);
    mReady = false;
}

// Runs the handler of the current phase and advances the layout animation.
void CSysWin::dispatchPhase() {
    if (mOpened) {
        switch (mPhase) {
        case SYS_WIN_PHASE_OPENING:
            stepOpenAnim();
            break;
        case SYS_WIN_PHASE_OPEN:
            syncButtonHelp();
            break;
        case SYS_WIN_PHASE_CLOSING:
            stepCloseAnim();
            break;
        }
        mLayout->Animate(0);
    }
}

void CSysWin::drawLayout(nw4r::lyt::DrawInfo* drawInfo) {
    if (!mOpened) return;
    if (mPhase == SYS_WIN_PHASE_CLOSED) return;
    return ::drawLayout(mLayout, drawInfo, 0, 1);
}

// Frees the layout and its resources.
void CSysWin::termLayout() {
    closeFileHandle(&mFileHandle);
    mOpened = false;
    mAnimTrans = nullptr;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mArcAccessor);
    mArcAccessor = nullptr;
    if (mTagProcessor != nullptr) {
        delete mTagProcessor;
        mTagProcessor = nullptr;
    }
    mMemRegion.deleteRegion();
}

bool CSysWin::isReady() { return mReady; }

bool CSysWin::isOpened() { return mOpened; }

bool CSysWin::isIdle() { return mIdle; }

void CSysWin::open() {
    if (mPhase != SYS_WIN_PHASE_CLOSED) return;
    mPhase = SYS_WIN_PHASE_OPENING;
    mIdle = false;
    mOpened = true;
    return playUISound(0xd);
}

// Starts the closing animation.
void CSysWin::close() {
    if (mPhase == SYS_WIN_PHASE_OPEN) {
        mPhase = SYS_WIN_PHASE_CLOSING;
        mIdle = false;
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

// Sets the texts for the kind of the window. The close button moves with the height of the window.
void CSysWin::setTexts(char* textA, char* textB) {
    nw4r::lyt::Pane* window =
        mLayout->GetRootPane()->FindPaneByName("win_main", true);
    switch (mKind) {
    case SYS_WIN_KIND_CLOSE_SINGLE: {
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes01", textA,
                                 mTagProcessor);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_00", "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_01", "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes03", "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_00", "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_01", "", nullptr);
        nw4r::lyt::Pane* pane =
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes01", true);
        mTagProcessor->calcPageLayout(static_cast<nw4r::lyt::TextBox*>(pane),
                              window);
        nw4r::lyt::Size size = window->GetSize();
        f32 height = size.height;
        if (height >= 170.0f) {
            mClosePane->SetTranslate(nw4r::math::VEC3(0.0f, -23.0f, 0.0f));
        } else if (height >= 150.0f) {
            mClosePane->SetTranslate(nw4r::math::VEC3(0.0f, -14.0f, 0.0f));
        } else if (height >= 130.0f) {
            mClosePane->SetTranslate(nw4r::math::VEC3(0.0f, -5.0f, 0.0f));
        } else if (height >= 110.0f) {
            mClosePane->SetTranslate(nw4r::math::VEC3(0.0f, 4.0f, 0.0f));
        } else if (height >= 90.0f) {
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
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes01", "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes03", "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_00", "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_01", "", nullptr);
        nw4r::lyt::Pane* secondPane =
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes02_01", true);
        mTagProcessor->calcPageLayout(static_cast<nw4r::lyt::TextBox*>(secondPane),
                              window);
        nw4r::lyt::Size secondSize = window->GetSize();
        nw4r::lyt::Pane* firstPane =
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes02_00", true);
        mTagProcessor->calcPageLayout(static_cast<nw4r::lyt::TextBox*>(firstPane),
                              window);
        nw4r::lyt::Size firstSize = window->GetSize();
        nw4r::lyt::Size wider = secondSize.width > firstSize.width ? secondSize : firstSize;
        wider.height = 90.0f;
        window->SetSize(wider);
        mClosePane->SetTranslate(nw4r::math::VEC3(0.0f, 13.0f, 0.0f));
        break;
    }
    case SYS_WIN_KIND_SELECT_SINGLE: {
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes03", textA,
                                 mTagProcessor);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes01", "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_00", "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_01", "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_00", "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_01", "", nullptr);
        nw4r::lyt::Pane* pane =
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes03", true);
        mTagProcessor->calcPageLayout(static_cast<nw4r::lyt::TextBox*>(pane),
                              window);
        nw4r::lyt::Size size = window->GetSize();
        f32 height = size.height;
        if (height >= 130.0f) {
            mSelectPane->SetTranslate(nw4r::math::VEC3(0.0f, -82.0f, 0.0f));
        } else if (height >= 110.0f) {
            mSelectPane->SetTranslate(nw4r::math::VEC3(0.0f, -70.0f, 0.0f));
        } else if (height >= 90.0f) {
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
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes01", "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_00", "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_01", "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes03", "", nullptr);
        nw4r::lyt::Pane* secondPane =
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes04_01", true);
        mTagProcessor->calcPageLayout(static_cast<nw4r::lyt::TextBox*>(secondPane),
                              window);
        nw4r::lyt::Size secondSize = window->GetSize();
        nw4r::lyt::Pane* firstPane =
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes04_00", true);
        mTagProcessor->calcPageLayout(static_cast<nw4r::lyt::TextBox*>(firstPane),
                              window);
        nw4r::lyt::Size firstSize = window->GetSize();
        nw4r::lyt::Size wider = secondSize.width > firstSize.width ? secondSize : firstSize;
        wider.height = 70.0f;
        window->SetSize(wider);
        mSelectPane->SetTranslate(nw4r::math::VEC3(0.0f, -46.0f, 0.0f));
        break;
    }
    }
}

// Sets the two answers.
void CSysWin::setAnswers(char* answer1, char* answer2) {
    LayoutSetTextBoxFmtValue(mLayout, "txt_slct01", answer1, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_slct02", answer2, nullptr);
}

// Sets the button help: a text and the picture of the button, which depends on the controller in use.
void CSysWin::setButtonHelp(u8 help) {
    if (help >= 5) return;
    static const SysWinLabelKeys sLabelKeys = {{0x2b, 0x2c, 0x2d, 0x30, 0x31}};
    SysWinLabelKeys table = sLabelKeys;
    u8 idx = table.key[help];
    mButtonHelp = help;
    char* helpText = BdatGetStrByTableKey("MNU_kyeassign", "help", idx);
    LayoutSetTextBoxFmtValue(mLayout, "txt_close00", helpText, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_close01", helpText, nullptr);
    u32 isClassic = cf::CfGameManager::isClassicController(-1);
    mClassicController = (u8)isClassic;
    u16 pictureNo = BdatGetU16ByTableKey(
        "MNU_kyeassign",
        ((u8)isClassic != 0) ? "fileID_2" : "fileID_1", idx);
    char* texName = MakeTplNameSysFile(pictureNo);
    TPLPalette* texture = static_cast<TPLPalette*>(mArcAccessor->GetResource(
        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
    if (texture != nullptr) {
        PaneSetTexPaletteByName(mLayout, "pic_btn00", texture);
        PaneSetTexPaletteByName(mLayout, "pic_btn01", texture);
        TPLHeader* header = texture->descriptorArray->textureHeader;
        u16 texW = header->width;
        u16 texH = header->height;
        nw4r::lyt::Pane* closeButton =
            mLayout->GetRootPane()->FindPaneByName("pic_btn00", true);
        if (closeButton != nullptr) {
            nw4r::lyt::Size size(texW, texH);
            closeButton->SetSize(size);
        }
        nw4r::lyt::Pane* selectButton =
            mLayout->GetRootPane()->FindPaneByName("pic_btn01", true);
        if (selectButton != nullptr) {
            nw4r::lyt::Size size(texW, texH);
            selectButton->SetSize(size);
        }
    }
}

// The screen position of the "txt_slct" pane with number idx + 1.
nw4r::math::VEC3 CSysWin::getPaneScreenPos(CSysWin* window, u8 idx) {
    char buf[0x28];
    sprintf(buf, "txt_slct%02d", idx + 1);
    nw4r::lyt::Pane* answerPane = window->mLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::lyt::Pane* scalePane =
        window->mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    return ScalePaneWorldPos(answerPane, scalePane, window->mLayout->GetRootPane());
}

void CSysWin::stepOpenAnim() {
    if (advanceAnimTransform(mAnimTrans, 1.0f) != 0) {
        mPhase = SYS_WIN_PHASE_OPEN;
        mIdle = true;
    }
}

// The button help follows the controller.
void CSysWin::syncButtonHelp() {
    if (mButtonHelp >= 5) return;
    if (mClassicController == (u32)cf::CfGameManager::isClassicController(-1)) return;
    setButtonHelp(mButtonHelp);
}

void CSysWin::stepCloseAnim() {
    if (AnimRewindFrame(mAnimTrans, 1.0f) != 0) {
        mPhase = SYS_WIN_PHASE_CLOSED;
        mIdle = true;
        mOpened = false;
    }
}

void CSysWin::setupAfterLoad() {
    if (mLayout == nullptr) return;
    mReady = true;
    mClosePane = mLayout->GetRootPane()->FindPaneByName("nul_close00", true);
    mSelectPane = mLayout->GetRootPane()->FindPaneByName("nul_slct", true);
    LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes01", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_00", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02_01", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes03", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_00", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes04_01", "", nullptr);
    {
        nw4r::lyt::TextBox* textBox = static_cast<nw4r::lyt::TextBox*>(
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes01", true));
        textBox->SetTagProcessor(mTagProcessor);
    }
    {
        nw4r::lyt::TextBox* textBox = static_cast<nw4r::lyt::TextBox*>(
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes02_00", true));
        textBox->SetTagProcessor(mTagProcessor);
    }
    {
        nw4r::lyt::TextBox* textBox = static_cast<nw4r::lyt::TextBox*>(
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes02_01", true));
        textBox->SetTagProcessor(mTagProcessor);
    }
    {
        nw4r::lyt::TextBox* textBox = static_cast<nw4r::lyt::TextBox*>(
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes03", true));
        textBox->SetTagProcessor(mTagProcessor);
    }
    {
        nw4r::lyt::TextBox* textBox = static_cast<nw4r::lyt::TextBox*>(
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes04_00", true));
        textBox->SetTagProcessor(mTagProcessor);
    }
    {
        nw4r::lyt::TextBox* textBox = static_cast<nw4r::lyt::TextBox*>(
            mLayout->GetRootPane()->FindPaneByName("txt_sysmes04_01", true));
        textBox->SetTagProcessor(mTagProcessor);
    }
    switchKindPane(mKind);
}

bool CSysWin::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        u32 handle = mtl::MemManager::getHandleMEM2();
        mMemRegion.createRegion(handle, 0x3000, "CSysWin", 1);
        CLayoutRegionScope regionGuard(&mMemRegion);
        u8* archive = mFileHandle->getData();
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
        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}

// Nothing of CSysWin2 is in the retail image but its name, archive and two layout files in the strings after those
// of CSysWin; the bodies are guessed after CSysWin's.
CSysWin2::CSysWin2(u8 kind) : CSysWin(kind) {}

CSysWin2::~CSysWin2() {}

void CSysWin2::loadSystemArc() {
    u32 allocHandle = mtl::MemManager::getHandleMEM2();
    mFileHandle = CDeviceFile::readFile(allocHandle, "menu/jp/SysWin2.arc", this, 0, 0);
    CDeviceFile::setHandleTailAlloc(mFileHandle);
    mReady = false;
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
        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
