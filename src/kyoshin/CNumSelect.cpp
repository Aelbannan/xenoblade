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

// Layout/resource helpers used by this TU (code_80135FDC / CUICfManager).
// Retail symbol name is a placeholder guess (the call passes -1 in r3).
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CUICfManager.hpp"

CNumSelect::CNumSelect(u8 region)
    : mFileHandle(NULL), mArcResAcc(NULL), mpLayout(NULL), mAnimIn(NULL),
      mAnimLoop(NULL), mAnimOn(NULL), mOpen(0), mLoaded(0), mIdle(1),
      mState(NUM_SELECT_STATE_CLOSED), mRegion(region) {}

CNumSelect::~CNumSelect() {}

void CNumSelect::LoadFiles() {
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), "menu/jp/ShopSubWin.arc",
                                        this, 0, 0);
}

void CNumSelect::UpdateStates() {
    if (mOpen == 0) {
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
    if (mOpen == 0) {
        return;
    }
    drawLayout(mpLayout, drawInfo, 0, 1);
}

void CNumSelect::UnloadFiles() {
    closeFileHandle(&mFileHandle);
    mOpen = 0;
    if (mpLayout != NULL) {
        delete mpLayout;
        mpLayout = NULL;
    }
    releaseArcResourceAccessor(mArcResAcc);
    mArcResAcc = NULL;
    mMemRegion.deleteRegion();
}

int CNumSelect::IsLoaded() { return mLoaded; }

int CNumSelect::IsOpen() { return mOpen; }

int CNumSelect::IsIdle() { return mIdle; }

void CNumSelect::SetItemName(char* name) {
    LayoutSetTextBoxFmtValue(mpLayout, "txt_name", name, 0);
}

void CNumSelect::SetCount(u8 count) {
    setLayoutTextBoxNumber(mpLayout, "txt_value", count);
}

void CNumSelect::SetTotal(int value) {
    char buf[0x1C];
    char* unit = BdatTouchStringCell("MNU_item", "name", 3);
    sprintf(buf, "%d%s", value, unit);
    LayoutSetTextBoxText(mpLayout, "txt_total", buf, 0);
}

void CNumSelect::Open() {
    u8 state = mState;
    if (state == NUM_SELECT_STATE_OPENING || state == NUM_SELECT_STATE_CLOSING) {
        return;
    }
    mState = NUM_SELECT_STATE_OPENING;
    mIdle = 0;
    mOpen = 1;
    mpLayout->UnbindAllAnimation();
    mpLayout->BindAnimation(mAnimIn);
    mpLayout->SetAnimationEnable(mAnimIn, true);
    playUISound(0xd);
}

void CNumSelect::Close() {
    u8 state = mState;
    if (state == NUM_SELECT_STATE_OPENING || state == NUM_SELECT_STATE_CLOSING) {
        return;
    }
    mState = NUM_SELECT_STATE_CLOSING;
    mIdle = 0;
    mpLayout->UnbindAllAnimation();
    mpLayout->BindAnimation(mAnimIn);
    mpLayout->SetAnimationEnable(mAnimIn, true);
    playUISound(0xe);
}

void CNumSelect::CountUp() {
    u8 state = mState;
    if (state == NUM_SELECT_STATE_OPENING || state == NUM_SELECT_STATE_CLOSING) {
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
    u8 state = mState;
    if (state == NUM_SELECT_STATE_OPENING || state == NUM_SELECT_STATE_CLOSING) {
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
    if (mpLayout != NULL) {
        mpLayout->GetRootPane()->FindPaneByName("pic_up", true)->SetVisible(visible);
        mpLayout->GetRootPane()->FindPaneByName("pic_down", true)->SetVisible(visible);
    }
}

void CNumSelect::UpdateOpen() {
    if (advanceAnimTransform(mAnimIn, 1.0f)) {
        mState = NUM_SELECT_STATE_OPEN;
        mIdle = 1;
        mpLayout->UnbindAllAnimation();
        mpLayout->BindAnimation(mAnimLoop);
        mpLayout->SetAnimationEnable(mAnimLoop, true);
    }
}

void CNumSelect::UpdateClose() {
    if (AnimRewindFrame(mAnimIn, 1.0f)) {
        mState = NUM_SELECT_STATE_CLOSED;
        mIdle = 1;
        mOpen = 0;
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
    mIdle = 1;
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
    mIdle = 1;
}

bool CNumSelect::OnFileEvent(CEventFile* evt) {
    if (mFileHandle == evt->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x8000, "CNumSelect", 0);
        CLayoutRegionScope host(&mMemRegion);
        void* data = mFileHandle->getData();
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
        char* tableName = "MNU_shop";
        char* column = "name";
        u32 row = 11;
        if (mRegion == 1) {
            row = 12;
        }
        LayoutSetTextBoxFmtValue(mpLayout, "txt_buy01", BdatTouchStringCell(tableName, column, row), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_buy02", BdatTouchStringCell("MNU_shop", "name", 13), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_buy03", BdatTouchStringCell("MNU_shop", "name", 14), 0);

        char* closeText = BdatTouchStringCell("MNU_kyeassign", "help", 0x2b);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_close00", closeText, 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_close01", closeText, 0);

        const char* key = (cf::CfGameManager::isClassicController(-1) != 0) ? "fileID_2" : "fileID_1";
        u16 fileId = BdatGetU16ByTableKey("MNU_kyeassign", key, 0x2b);
        char* tplName = MakeTplNameSysFile(fileId);
        TPLPalette* timg =
            (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, tplName, 0);
        if (timg != NULL) {
            PaneSetTexPaletteByName(mpLayout, "pic_btn00", timg);
            PaneSetTexPaletteByName(mpLayout, "pic_btn01", timg);
            u16 width = timg->descriptorArray->textureHeader->width;
            u16 height = timg->descriptorArray->textureHeader->height;

            nw4r::lyt::Pane* paneA = mpLayout->GetRootPane()->FindPaneByName("pic_btn00", true);
            if (paneA != NULL) {
                nw4r::lyt::Size sz(width, height);
                paneA->SetSize(sz);
            }
            nw4r::lyt::Pane* paneB = mpLayout->GetRootPane()->FindPaneByName("pic_btn01", true);
            if (paneB != NULL) {
                nw4r::lyt::Size sz(width, height);
                paneB->SetSize(sz);
            }
        }

        if (mpLayout != NULL) {
            mLoaded = 1;
        }
        mFileHandle = NULL;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
