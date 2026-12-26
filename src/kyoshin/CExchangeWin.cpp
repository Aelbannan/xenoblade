#include <types.h>
#include <stdio.h>
#include <revolution/tpl/TPL.h>
#include "kyoshin/CExchangeWin.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CEventFile.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

CExchangeWin::CExchangeWin() {
    mFileHandle = nullptr;
    mAccessor = nullptr;
    mLayout = nullptr;
    mAnimTransform = nullptr;
    mOpen = false;
    mLoaded = true;
    mState = EXCHANGE_WIN_STATE_CLOSED;
    mIdle = true;
}

CExchangeWin::~CExchangeWin() {
}

void CExchangeWin::loadFile() {
    mFileHandle = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(),
        "menu/jp/ExchangeWin.arc",
        this,
        0,
        0
    );
    mLoaded = false;
}

void CExchangeWin::update() {
    if (!mOpen) {
        return;
    }
    switch (mState) {
    case EXCHANGE_WIN_STATE_ENTERING:
        advanceEnter();
        break;
    case EXCHANGE_WIN_STATE_EXITING:
        advanceExit();
        break;
    }
    mLayout->Animate(0);
}

void CExchangeWin::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (!mOpen) {
        return;
    }
    if (mState == EXCHANGE_WIN_STATE_CLOSED) {
        return;
    }
    drawLayout(mLayout, drawInfo, 0, 1);
}

void CExchangeWin::term() {
    closeFileHandle(&mFileHandle);
    mOpen = false;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mAccessor);
    mMemRegion.deleteRegion();
}

bool CExchangeWin::isLoaded() { return mLoaded; }

bool CExchangeWin::isOpen() { return mOpen; }

bool CExchangeWin::isIdle() { return mIdle; }

// If mState is already non-zero, do nothing; otherwise initialize state and fire event 0xd
void CExchangeWin::requestOpen() {
    if (mState != EXCHANGE_WIN_STATE_CLOSED) {
        return;
    }
    mState = EXCHANGE_WIN_STATE_ENTERING;
    mIdle = false;
    mOpen = true;
    playUISound(0xd);
}

void CExchangeWin::requestClose() {
    if (mState != EXCHANGE_WIN_STATE_OPEN) {
        return;
    }
    mState = EXCHANGE_WIN_STATE_EXITING;
    mIdle = false;
    playUISound(0xe);
}

// Position of an answer on the screen.
nw4r::math::VEC3 CExchangeWin::getPanePos(u8 val) {
    char buf[40];
    sprintf(buf, "txt_slct%02d", val + 1);
    nw4r::lyt::Pane* pane1 = mLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    return ScalePaneWorldPos(pane1, pane2, mLayout->GetRootPane());
}

void CExchangeWin::setTexts(char* text1, char* text2) {
    LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes00", text1, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes01", text2, nullptr);
}

void CExchangeWin::advanceEnter() {
    float f = 1.0f;
    if (advanceAnimTransform(mAnimTransform, f)) {
        mState = EXCHANGE_WIN_STATE_OPEN;
        mIdle = true;
    }
}

void CExchangeWin::advanceExit() {
    float f = 1.0f;
    if (AnimRewindFrame(mAnimTransform, f)) {
        mState = EXCHANGE_WIN_STATE_CLOSED;
        mIdle = true;
        mOpen = false;
    }
}

// The archive builds the window.
bool CExchangeWin::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        mMemRegion.createRegion(
            mtl::MemManager::getHandleMEM2(),
            0x8000,
            "CExchangeWin",
            0
        );

        CLayoutRegionScope regionGuard(&mMemRegion);

    void* arcData = mFileHandle->mData;
    mFileHandle->mData = nullptr;
    mtl::MemManager::setMemInitFlag(false);

    mAccessor = CLibLayout::createArcResourceAccessor();
    mAccessor->Attach(arcData, "arc");

    buildLayout(&mLayout, mAccessor, "mf70_cf60_syswin06.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimTransform, mAccessor,
                  "mf70_cf60_syswin06_in.brlan");

    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
    ApplyFontToTxtPanes(rootPane, fontObj->getFont());

    mLayout->SetAnimationEnable(mAnimTransform, true);
    mLayout->Animate(0);

    // Set text fields from message table
    char* question = BdatTouchStringCell("MNU_shop", "name", 0x24);
    LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes02", question, nullptr);

    char* choiceA = BdatTouchStringCell("MNU_shop", "name", 0x25);
    LayoutSetTextBoxFmtValue(mLayout, "txt_slct01", choiceA, nullptr);

    char* choiceB = BdatTouchStringCell("MNU_shop", "name", 0x26);
    LayoutSetTextBoxFmtValue(mLayout, "txt_slct02", choiceB, nullptr);

    char* closeText = BdatTouchStringCell("MNU_kyeassign", "help", 0x2b);
    LayoutSetTextBoxFmtValue(mLayout, "txt_close00", closeText, nullptr);

    // The picture of the button for the current controller.
    const char* fileID = cf::CfGameManager::isClassicController(-1)
                             ? "fileID_2"
                             : "fileID_1";

    u16 keyVal = BdatGetU16ByTableKey("MNU_kyeassign", fileID, 0x2b);
    char* name = MakeTplNameSysFile(keyVal);

    nw4r::lyt::ArcResourceAccessor* resAcc = CUICfManager::getArcResourceAccessor();
    TPLPalette* resource =
        (TPLPalette*)resAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr);

    if (resource != nullptr) {
        PaneSetTexPaletteByName(mLayout, "pic_btn00", resource);

        TPLHeader* header = resource->descriptorArray->textureHeader;
        u16 w = header->width;
        u16 h = header->height;
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
            "pic_btn00", true);
        if (pane != nullptr) {
            pane->SetSize(nw4r::lyt::Size(w, h));
        }
    }

    if (mLayout != nullptr) {
        mLoaded = true;
    }

    mFileHandle = nullptr;
    mMemRegion.validateHeap();

    return true;
    }
    return false;
}
