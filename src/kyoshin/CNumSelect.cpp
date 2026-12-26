#include "kyoshin/CNumSelect.hpp"
#include <cstdio>
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_pane.h>
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include <types.h>
#include <nw4r/ut/ut_PackedFont.h>

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CUICfManager.hpp"

CNumSelect::CNumSelect(u8 region)
    : mFileHandle(nullptr), mArcResAcc(nullptr), mpLayout(nullptr), mAnimIn(nullptr),
      mAnimLoop(nullptr), mAnimOn(nullptr), mOpen(false), mLoaded(false), mIdle(true),
      mState(NUM_SELECT_STATE_CLOSED), mRegion(region) {}

CNumSelect::~CNumSelect() {}

void CNumSelect::LoadFiles() {
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), "menu/jp/ShopSubWin.arc",
                                        this, 0, 0);
}

void CNumSelect::UpdateStates() {
    if (!mOpen) {
        return;
    }
    switch (mState) {
    case NUM_SELECT_STATE_OPENING:
        UpdateOpen();
        break;
    case NUM_SELECT_STATE_OPEN:
        advanceAnimTransform(mAnimLoop, 1.0f);
        break;
    case NUM_SELECT_STATE_CLOSING:
        UpdateClose();
        break;
    case NUM_SELECT_STATE_COUNT_UP:
        UpdateCountUp();
        break;
    case NUM_SELECT_STATE_COUNT_DOWN:
        UpdateCountDown();
        break;
    }
    mpLayout->Animate();
}

void CNumSelect::DrawLayout(nw4r::lyt::DrawInfo* drawInfo) {
    if (!mOpen) {
        return;
    }
    drawLayout(mpLayout, drawInfo, 0, 1);
}

void CNumSelect::UnloadFiles() {
    closeFileHandle(&mFileHandle);
    mOpen = false;
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
    releaseArcResourceAccessor(mArcResAcc);
    mArcResAcc = nullptr;
    mMemRegion.deleteRegion();
}

bool CNumSelect::IsLoaded() { return mLoaded; }

bool CNumSelect::IsOpen() { return mOpen; }

bool CNumSelect::IsIdle() { return mIdle; }

void CNumSelect::SetItemName(char* name) {
    LayoutSetTextBoxFmtValue(mpLayout, "txt_name", name, nullptr);
}

void CNumSelect::SetCount(u8 count) {
    setLayoutTextBoxNumber(mpLayout, "txt_value", count);
}

void CNumSelect::SetTotal(int value) {
    char* unit = BdatTouchStringCell("MNU_item", "name", 3);
    char buf[0x1C];
    sprintf(buf, "%d%s", value, unit);
    LayoutSetTextBoxText(mpLayout, "txt_total", buf, nullptr);
}

void CNumSelect::Open() {
    if (mState == NUM_SELECT_STATE_OPENING || mState == NUM_SELECT_STATE_CLOSING) {
        return;
    }
    mState = NUM_SELECT_STATE_OPENING;
    mIdle = false;
    mOpen = true;
    mpLayout->UnbindAllAnimation();
    mpLayout->BindAnimation(mAnimIn);
    mpLayout->SetAnimationEnable(mAnimIn, true);
    playUISound(0xd);
}

void CNumSelect::Close() {
    if (mState == NUM_SELECT_STATE_OPENING || mState == NUM_SELECT_STATE_CLOSING) {
        return;
    }
    mState = NUM_SELECT_STATE_CLOSING;
    mIdle = false;
    mpLayout->UnbindAllAnimation();
    mpLayout->BindAnimation(mAnimIn);
    mpLayout->SetAnimationEnable(mAnimIn, true);
    playUISound(0xe);
}

void CNumSelect::CountUp() {
    if (mState == NUM_SELECT_STATE_OPENING || mState == NUM_SELECT_STATE_CLOSING) {
        return;
    }
    mpLayout->UnbindAllAnimation();
    mpLayout->BindAnimation(mAnimOn);
    mpLayout->SetAnimationEnable(mAnimOn, true);
    mAnimOn->SetFrame(0.0f);
    mpLayout->GetRootPane()->FindPaneByName("pic_arrow_o01", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("pic_arrow_u01", true)->SetVisible(false);
    mState = NUM_SELECT_STATE_COUNT_UP;
}

void CNumSelect::CountDown() {
    if (mState == NUM_SELECT_STATE_OPENING || mState == NUM_SELECT_STATE_CLOSING) {
        return;
    }
    mpLayout->UnbindAllAnimation();
    mpLayout->BindAnimation(mAnimOn);
    mpLayout->SetAnimationEnable(mAnimOn, true);
    mAnimOn->SetFrame(0.0f);
    mpLayout->GetRootPane()->FindPaneByName("pic_arrow_o01", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("pic_arrow_u01", true)->SetVisible(true);
    mState = NUM_SELECT_STATE_COUNT_DOWN;
}

void CNumSelect::SetArrowVisible(bool visible) {
    if (mpLayout != nullptr) {
        mpLayout->GetRootPane()->FindPaneByName("pic_up", true)->SetVisible(visible);
        mpLayout->GetRootPane()->FindPaneByName("pic_down", true)->SetVisible(visible);
    }
}

void CNumSelect::UpdateOpen() {
    if (advanceAnimTransform(mAnimIn, 1.0f)) {
        mState = NUM_SELECT_STATE_OPEN;
        mIdle = true;
        mpLayout->UnbindAllAnimation();
        mpLayout->BindAnimation(mAnimLoop);
        mpLayout->SetAnimationEnable(mAnimLoop, true);
    }
}

void CNumSelect::UpdateClose() {
    if (AnimRewindFrame(mAnimIn, 1.0f)) {
        mState = NUM_SELECT_STATE_CLOSED;
        mIdle = true;
        mOpen = false;
    }
}

void CNumSelect::UpdateCountUp() {
    if (advanceAnimTransform(mAnimOn, 1.0f) == 0) {
        return;
    }
    mAnimOn->SetFrame(0.0f);
    mpLayout->Animate();
    mpLayout->UnbindAllAnimation();
    mpLayout->BindAnimation(mAnimLoop);
    mpLayout->SetAnimationEnable(mAnimLoop, true);
    mAnimLoop->SetFrame(0.0f);
    mState = NUM_SELECT_STATE_OPEN;
    mIdle = true;
}

void CNumSelect::UpdateCountDown() {
    if (advanceAnimTransform(mAnimOn, 1.0f) == 0) {
        return;
    }
    mAnimOn->SetFrame(0.0f);
    mpLayout->Animate();
    mpLayout->UnbindAllAnimation();
    mpLayout->BindAnimation(mAnimLoop);
    mpLayout->SetAnimationEnable(mAnimLoop, true);
    mAnimLoop->SetFrame(0.0f);
    mState = NUM_SELECT_STATE_OPEN;
    mIdle = true;
}

bool CNumSelect::OnFileEvent(CEventFile* evt) {
    if (mFileHandle == evt->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x8000, "CNumSelect", 0);
        CLayoutRegionScope host(&mMemRegion);
        u8* data = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);

        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(data, "arc");
        buildLayout(&mpLayout, mArcResAcc, "mf70_cf60_syswin05.brlyt");
        bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc, "mf70_cf60_syswin05_in_value.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimLoop, mArcResAcc, "mf70_cf60_syswin05_roop.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimOn, mArcResAcc, "mf70_cf60_syswin05_on.brlan");

        nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
        ApplyFontToTxtPanes(rootPane, CDeviceFont::getFontInfo(1)->getFont());
        setLayoutTextBoxFont(mpLayout, "txt_value", CUICfManager::getBattleFont02());
        setLayoutTextBoxFont(mpLayout, "txt_total", CUICfManager::getBattleFont02());

        mpLayout->UnbindAllAnimation();
        mpLayout->GetRootPane()->FindPaneByName("nul_shslct", true)->SetVisible(false);

        // The region flag selects the buy-caption row (11 vs 12).
        const char* tableName = "MNU_shop";
        const char* column = "name";
        u32 row = 11;
        if (mRegion == 1) {
            row = 12;
        }
        LayoutSetTextBoxFmtValue(mpLayout, "txt_buy01", BdatTouchStringCell(tableName, column, row), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_buy02", BdatTouchStringCell("MNU_shop", "name", 13), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_buy03", BdatTouchStringCell("MNU_shop", "name", 14), nullptr);

        char* closeText = BdatTouchStringCell("MNU_kyeassign", "help", 0x2b);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_close00", closeText, nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_close01", closeText, nullptr);

        const char* key = (cf::CfGameManager::isClassicController(-1)) ? "fileID_2" : "fileID_1";
        u16 fileId = BdatGetU16ByTableKey("MNU_kyeassign", key, 0x2b);
        char* tplName = MakeTplNameSysFile(fileId);
        TPLPalette* timg =
            (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, tplName, nullptr);
        if (timg != nullptr) {
            PaneSetTexPaletteByName(mpLayout, "pic_btn00", timg);
            PaneSetTexPaletteByName(mpLayout, "pic_btn01", timg);
            u16 width = timg->descriptorArray->textureHeader->width;
            u16 height = timg->descriptorArray->textureHeader->height;

            nw4r::lyt::Pane* paneA = mpLayout->GetRootPane()->FindPaneByName("pic_btn00", true);
            if (paneA != nullptr) {
                nw4r::lyt::Size sz(width, height);
                paneA->SetSize(sz);
            }
            nw4r::lyt::Pane* paneB = mpLayout->GetRootPane()->FindPaneByName("pic_btn01", true);
            if (paneB != nullptr) {
                nw4r::lyt::Size sz(width, height);
                paneB->SetSize(sz);
            }
        }

        if (mpLayout != nullptr) {
            mLoaded = true;
        }
        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
