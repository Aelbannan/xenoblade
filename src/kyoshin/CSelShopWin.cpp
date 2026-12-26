
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/CSelShopWin.hpp"

#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/CUICfManager.hpp"

// Opaque resource-object layout used by OnFileEvent.
CSelShopWin::CSelShopWin() : mMemRegion() {
    mFileHandle = nullptr;
    mAccessor = nullptr;
    mLayout = nullptr;
    mAnimTransform = nullptr;
    mIsLayoutBuilt = 0;
    mIsLoaded = true;
    mAnimState = STATE_CLOSED;
    mAnimActive = true;
}

CSelShopWin::~CSelShopWin() {
}

/* Start loading the shop window arc resources. */
void CSelShopWin::loadShopWinArc() {
    mFileHandle = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/ShopSubWin.arc",
        this, 0, 0);
    mIsLoaded = false;
}

void CSelShopWin::driveShopWinAnim() {
    if (mIsLayoutBuilt == 0) return;
    switch (mAnimState) {
        case STATE_OPENING:
            advanceShopWinOpen();
            break;
        case STATE_CLOSING:
            rewindShopWinClose();
            break;
    }
    mLayout->Animate(0);
}

void CSelShopWin::drawShopWin(nw4r::lyt::DrawInfo* drawInfo) {
    if (mIsLayoutBuilt == 0) return;
    if (mAnimState == STATE_CLOSED) return;
    return drawLayout(mLayout, drawInfo, 0, 1);
}

/* Tear down the shop window layout and free its resources. */
void CSelShopWin::teardownShopWin() {
    closeFileHandle(&mFileHandle);
    mIsLayoutBuilt = 0;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mAccessor);
    mMemRegion.deleteRegion();
}

bool CSelShopWin::isShopWinLoaded() {
    return mIsLoaded;
}

bool CSelShopWin::isShopWinAnimActive() {
    return mAnimActive;
}

void CSelShopWin::showShopWin() {
    if (mAnimState != STATE_CLOSED) return;
    mAnimState = STATE_OPENING;
    mAnimActive = false;
    return playUISound(0xd);
}

void CSelShopWin::hideShopWin() {
    if (mAnimState != STATE_OPEN) return;
    mAnimState = STATE_CLOSING;
    mAnimActive = false;
    return playUISound(0xe);
}

// Screen position of an answer.
nw4r::math::VEC3 CSelShopWin::getPanePos(int idx) {
    char buf[0x28];
    sprintf(buf, "txt_%02d", idx + 1);
    nw4r::lyt::Pane* pane1 = mLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    return ScalePaneWorldPos(pane1, pane2, mLayout->GetRootPane());
}

void CSelShopWin::advanceShopWinOpen() {
    float f = 1.0f;
    if (advanceAnimTransform(mAnimTransform, f) != 0) {
        mAnimState = STATE_OPEN;
        mAnimActive = true;
    }
}

void CSelShopWin::rewindShopWinClose() {
    float f = 1.0f;
    if (AnimRewindFrame(mAnimTransform, f) != 0) {
        mAnimState = STATE_CLOSED;
        mAnimActive = true;
    }
}

void CSelShopWin::markShopWinBuilt() {
    if (mLayout != nullptr) {
        mIsLoaded = true;
        mIsLayoutBuilt = 1;
    }
}

bool CSelShopWin::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        // Build the shop window layout from the freshly-loaded arc.
        mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
        mMemRegion.createRegion(handle, 0x8000, "CSelShopWin", 0);
        CLayoutRegionScope regionScope(&mMemRegion);
        u8* archive = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mAccessor = CLibLayout::createArcResourceAccessor();
        mAccessor->Attach(archive, "arc");
        buildLayout(&mLayout, mAccessor, "mf70_cf60_syswin05.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTransform, mAccessor, "mf70_cf60_syswin05_in.brlan");

        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
        nw4r::ut::Font* font = fontObj->getFont();
        ApplyFontToTxtPanes(rootPane, font);

        mLayout->SetAnimationEnable(mAnimTransform, 1);
        mLayout->Animate(0);

        nw4r::lyt::Pane* info =
            mLayout->GetRootPane()->FindPaneByName("nul_value", true);
        info->SetVisible(false);

        const char* text = nullptr;
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        if (player != nullptr) {
            int actorId = player->getTargetId();
            if (actorId != 0) {
                cf::CfObjectMove* srcActor =
                    static_cast<cf::CfObjectMove*>(findObjectById(actorId));
                if (srcActor != nullptr) {
                    text = GetBdatNameByNumId(srcActor->getObjectName());
                }
            }
        }

        LayoutSetTextBoxFmtValue(mLayout, "txt_titlemes", text, nullptr);
        {
            char* t = BdatTouchStringCell("MNU_shop", "name", 8);
            LayoutSetTextBoxFmtValue(mLayout, "txt_01", t, nullptr);
        }
        {
            char* t = BdatTouchStringCell("MNU_shop", "name", 9);
            LayoutSetTextBoxFmtValue(mLayout, "txt_02", t, nullptr);
        }
        {
            char* t = BdatTouchStringCell("MNU_shop", "name", 10);
            LayoutSetTextBoxFmtValue(mLayout, "txt_03", t, nullptr);
        }
        char* closeHelp = BdatTouchStringCell("MNU_kyeassign", "help", 0x2b);
        LayoutSetTextBoxFmtValue(mLayout, "txt_close00", closeHelp, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_close01", closeHelp, nullptr);

        u16 val = BdatGetU16ByTableKey(
            "MNU_kyeassign",
            cf::CfGameManager::isClassicController(-1) ? "fileID_2"
                                                           : "fileID_1",
            0x2b);
        char* texName = MakeTplNameSysFile(val);

        // The texture of the button.
        nw4r::lyt::ArcResourceAccessor* mgr = CUICfManager::getArcResourceAccessor();
        TPLPalette* tex = static_cast<TPLPalette*>(mgr->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
        if (tex != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_btn00", tex);
            PaneSetTexPaletteByName(mLayout, "pic_btn01", tex);

            // Both panes take the size of the texture.
            TPLHeader* header = tex->descriptorArray->textureHeader;
            u16 width = header->width;
            u16 height = header->height;
            nw4r::lyt::Pane* button0 = mLayout->GetRootPane()->FindPaneByName("pic_btn00", true);
            if (button0 != nullptr) {
                nw4r::lyt::Size src(width, height);
                button0->SetSize(src);
            }
            nw4r::lyt::Pane* button1 = mLayout->GetRootPane()->FindPaneByName("pic_btn01", true);
            if (button1 != nullptr) {
                nw4r::lyt::Size src(width, height);
                button1->SetSize(src);
            }
        }

        markShopWinBuilt();
        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
