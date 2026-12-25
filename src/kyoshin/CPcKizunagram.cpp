
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CPcKizunagram.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "monolib/lib/CLibLayout.hpp"

#include "monolib/device/CDeviceFile.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CUICfManager.hpp"

CPcKizunaCur::CPcKizunaCur(nw4r::lyt::ArcResourceAccessor* accessor) {
    mAccessor = accessor;
    mpLayout = 0;
    mpAnim0 = 0;
    mpAnim1 = 0;
    mField14 = 0;
    mField15 = 1;
    mField16 = 0;
}

CPcKizunaCur::~CPcKizunaCur() {}

void CPcKizunaCur::initLayout() {
    buildLayout(&mpLayout, mAccessor, "mf00_reg00_curs04.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnim0, mAccessor, "mf00_reg00_curs04_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnim1, mAccessor, "mf00_reg00_curs04_on.brlan");
    mpLayout->SetAnimationEnable(mpAnim1, false);
    mpLayout->SetAnimationEnable(mpAnim0, true);
    mpLayout->Animate(0);
    nw4r::lyt::Pane* p1 = mpLayout->GetRootPane()->FindPaneByName("nul_curs02", true);
    p1->SetVisible(false);
    nw4r::lyt::Pane* p2 = mpLayout->GetRootPane()->FindPaneByName("nul_curs03", true);
    p2->SetVisible(false);
    mpLayout->GetRootPane()->SetScale(nw4r::math::VEC2(0.78f, 0.78f));
}

// Step the current sub-state of the cursor, then always re-animate its layout.
void CPcKizunaCur::update() {
    if (mpLayout == 0) return;
    switch (mField14) {
    case 0:
        advanceAnimTransform(mpAnim0, 1.0f);
        break;
    case 1:
        advanceSwapAnim();
        break;
    }
    mpLayout->Animate(0);
}

void CPcKizunaCur::destroyLayout() {
    if (mpLayout != 0) {
        delete mpLayout;
        mpLayout = 0;
    }
}

void CPcKizunaCur::setPos(nw4r::math::VEC3 pos) {
    mpLayout->GetRootPane()->SetTranslate(pos);
}

void CPcKizunaCur::advanceSwapAnim() {
    if (advanceAnimTransform(mpAnim1, 1.0f) == 0) return;
    mField14 = 0;
    mField15 = 1;
    mpLayout->SetAnimationEnable(mpAnim1, false);
    mpLayout->SetAnimationEnable(mpAnim0, true);
    mpAnim0->SetFrame(0.0f);
}

CPcKizunagram::CPcKizunagram()
    : mFileHandle(0), mArcRes(0), mLayout(0), mAnimTransform(0),
      mStateByte1(0), mStateByte2(0), mIsHidden(0), mIsOpen(1), mCursorRow(0),
      mKizunaCur(0) {
    mByte44 = 0;
    mFloat48 = 0.0f;
}

CPcKizunagram::~CPcKizunagram() {}

void CPcKizunagram::beginFileRead() {
    mFileHandle = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/PcKizunagram.arc", this, 0, 0);
    CDeviceFile::setHandleOptimalAlloc(mFileHandle);
}

void CPcKizunagram::updateMainState() {
    if (mStateByte1 == 0) return;
    if (mStateByte2 == 0) return;
    switch (mStateByte2) {
    case 1:
        finishOpening();
        break;
    case 2:
        tickPulse();
        break;
    case 3:
        finishClosing();
        break;
    }
    mLayout->Animate(0);
    mKizunaCur.update();
}

void CPcKizunagram::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mStateByte1 == 0) return;
    if (mStateByte2 == 0) return;
    drawLayout(mLayout, drawInfo, 0, 1);
    nw4r::lyt::Layout* cursorLayout = mKizunaCur.mpLayout;
    if (cursorLayout != 0) {
        drawLayout(cursorLayout, drawInfo, 0, 1);
    }
}

void CPcKizunagram::term() {
    closeFileHandle(&mFileHandle);
    mStateByte1 = 0;
    mKizunaCur.destroyLayout();
    if (mLayout != 0) {
        delete mLayout;
        mLayout = 0;
    }
    releaseArcResourceAccessor(mArcRes);
    mMemRegion.deleteRegion();
}

int CPcKizunagram::isHidden() { return mIsHidden; }

int CPcKizunagram::isOpen() { return mIsOpen; }

void CPcKizunagram::open() {
    if (mStateByte2 != 0) return;
    mStateByte2 = 1;
    mIsOpen = 0;
    playUISound(0x6d);
}

void CPcKizunagram::close() {
    if (mStateByte2 != 2) return;
    mStateByte2 = 3;
    mIsOpen = 0;
    mKizunaCur.mpLayout->GetRootPane()
                      ->FindPaneByName("nul_curs02", true)->SetVisible(false);
    playUISound(6);
}

void CPcKizunagram::cursorUp() {
    stepRow(1);
    placeCursor();
    refreshRows();
    playUISound(1);
}

void CPcKizunagram::cursorDown() {
    stepRow(0);
    placeCursor();
    refreshRows();
    playUISound(1);
}

void CPcKizunagram::cursorPageUp() {
    stepRow(1);
    placeCursor();
    refreshRows();
    playUISound(1);
}

void CPcKizunagram::cursorPageDown() {
    stepRow(0);
    placeCursor();
    refreshRows();
    playUISound(1);
}

void CPcKizunagram::finishOpening() {
    if (advanceAnimTransform(mAnimTransform, 1.0f) == 0) return;
    mStateByte2 = 2;
    mIsOpen = 1;
    placeCursor();
    mKizunaCur.mpLayout->GetRootPane()
                      ->FindPaneByName("nul_curs02", true)->SetVisible(true);
}

void CPcKizunagram::tickPulse() {
    switch (mByte44) {
    case 0:
        pulseRise();
        break;
    case 1:
        pulseFall();
        break;
    }
}

void CPcKizunagram::finishClosing() {
    if (AnimRewindFrame(mAnimTransform, 1.0f) != 0) {
        mStateByte2 = 0;
        mIsOpen = 1;
    }
}

// refreshRows: refresh all 6 affinity rows for the current character.
void CPcKizunagram::refreshRows() {
    BdatHeader* table = CBdat::getFP("JNL_PCrelatelist");
    u8 count = (u8)CBdat::getMaxRow(table);
    getGameFlag(FLAG_SCENARIO);

    for (u8 n = 1; n <= count; n++) {
        char* paneName = BdatGetPtrDirect(table, "pain1", (u8)n);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(paneName, true);
        char buf[0x20];
        if (checkRowAvailable(table, (u8)n) != 0) {
            // --- selected row ---
            if (pane != 0) pane->SetVisible(true);
            if (checkRowHighlight(table, (u8)n) != 0) {
                PaneSetVtxColorAll(pane, 0x777777FF);
            }
            for (u32 k = 1; k <= 6; k++) {
                sprintf(buf, "on_pain%d", (u8)k);
                u8 e8 = BdatGetU8Direct(table, buf, (u8)n);
                getGameFlag(e8 + (FLAG_PC_RELATE + 1));
                bool visible = false;
                u8 lb9 = 0;
                u8 lb8 = 0;
                FetchRelatePair(&lb9, &lb8, e8 + 0x29);
                if (checkMappedRowValid(table, lb9) != 0 && checkMappedRowValid(table, lb8) != 0) {
                    visible = true;
                }
                char* str = BdatTouchStringCell("JNL_PClinelist", "pain2", e8 + 1);
                nw4r::lyt::Pane* p = mLayout->GetRootPane()->FindPaneByName(str, true);
                if (p != 0) p->SetVisible(visible);
                if (visible != 0) {
                    TPLPalette* tex = static_cast<TPLPalette*>(mArcRes->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf40_kiz_pclin_n.tpl", 0));
                    if (tex != 0) PaneSetTexPalette(p, tex);
                }
                char* str2 = BdatTouchStringCell("JNL_PClinelist", "icon_pain", e8 + 1);
                nw4r::lyt::Pane* p2 = mLayout->GetRootPane()->FindPaneByName(str2, true);
                if (p2 != 0) p2->SetVisible(false);
                char* str3 = BdatTouchStringCell("JNL_PClinelist", "txt_pain", e8 + 1);
                nw4r::lyt::Pane* p3 = mLayout->GetRootPane()->FindPaneByName(str3, true);
                if (p3 != 0) p3->SetVisible(false);
            }
        } else {
            // --- deselected row ---
            if (pane != 0) pane->SetVisible(false);
            if ((u8)n == 5) {
                if (getGameFlag(FLAG_SCENARIO) <
                    (u16)BdatGetU16ByTableKey("JNL_PCrelatelist", "flg_s1", 5)) {
                    continue;
                }
            }
            for (u32 k = 1; k <= 6; k++) {
                sprintf(buf, "on_pain%d", (u8)k);
                u8 e8 = BdatGetU8Direct(table, buf, (u8)n);
                char* str = BdatTouchStringCell("JNL_PClinelist", "pain2", e8 + 1);
                nw4r::lyt::Pane* p = mLayout->GetRootPane()->FindPaneByName(str, true);
                if (p != 0) p->SetVisible(false);
                char* str2 = BdatTouchStringCell("JNL_PClinelist", "icon_pain", e8 + 1);
                nw4r::lyt::Pane* p2 = mLayout->GetRootPane()->FindPaneByName(str2, true);
                if (p2 != 0) p2->SetVisible(false);
                char* str3 = BdatTouchStringCell("JNL_PClinelist", "txt_pain", e8 + 1);
                nw4r::lyt::Pane* p3 = mLayout->GetRootPane()->FindPaneByName(str3, true);
                if (p3 != 0) p3->SetVisible(false);
            }
        }
    }
    buildRowLookup();
}

void CPcKizunagram::buildRowLookup() {
    BdatHeader* table = CBdat::getFP("JNL_PCrelatelist");
    u8 count = (u8)CBdat::getMaxRow(table);
    for (u8 i = 0; i < count; i++) {
        BdatGetPtrDirect(table, "pain1", (u8)i + 1);
    }

    for (u32 k = 1; k <= 6; k++) {
        char buf[0x20];
        sprintf(buf, "on_pain%d", (u8)k);
        u8 e8 = BdatGetU8Direct(table, buf, mCursorRow + 1);
        int id;
        u16 val = (u16)getGameFlag(e8 + (FLAG_PC_RELATE + 1));
        id = e8 + 1;

        char* str1 = BdatTouchStringCell("JNL_PClinelist", "pain2", id);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(str1, true);
        if (pane == 0) continue;
        if (pane->IsVisible() == 0) continue;

        // Select a resource name for the mood/face texture by affinity value.
        const char* s1 = 0;
        if (val < 0xbb8) {
            if (val < 0x7d0)
                s1 = (val < 0x3e8) ? "mf40_kiz_pclin_e.tpl" : "mf40_kiz_pclin_d.tpl";
            else
                s1 = "mf40_kiz_pclin_c.tpl";
        } else {
            if (val < 0x2711) {
                if (val < 0x1388)
                    s1 = "mf40_kiz_pclin_b.tpl";
                else
                    s1 = "mf40_kiz_pclin_a.tpl";
            }
        }
        TPLPalette* tex1 = static_cast<TPLPalette*>(mArcRes->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, s1, 0));
        if (tex1 != 0) PaneSetTexPalette(pane, tex1);

        char* str2 = BdatTouchStringCell("JNL_PClinelist", "icon_pain", id);
        const char* s2 = 0;
        if (val < 0xbb8) {
            if (val < 0x7d0)
                s2 = (val < 0x3e8) ? "mf40_kiz_pcicon_e00.tpl" : "mf40_kiz_pcicon_d00.tpl";
            else
                s2 = "mf40_kiz_pcicon_c00.tpl";
        } else {
            if (val < 0x2711) {
                if (val < 0x1388)
                    s2 = "mf40_kiz_pcicon_b00.tpl";
                else
                    s2 = "mf40_kiz_pcicon_a00.tpl";
            }
        }
        TPLPalette* tex2 = static_cast<TPLPalette*>(mArcRes->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, s2, 0));
        if (tex2 != 0) {
            nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName(str2, true);
            PaneSetTexPalette(pane2, tex2);
            if (pane2 != 0) pane2->SetVisible(true);
        }

        char* str3 = BdatTouchStringCell("JNL_PClinelist", "txt_pain", id);
        setLayoutTextBoxNumber(mLayout, str3, val);
        nw4r::lyt::Pane* pane3 = mLayout->GetRootPane()->FindPaneByName(str3, true);
        if (pane3 != 0) pane3->SetVisible(true);
    }
}

// The next character that is in the story now.
void CPcKizunagram::stepRow(u32 arg) {
    const u8 order[8] = {0, 1, 7, 6, 3, 4, 2, 5};
    BdatHeader* table = CBdat::getInstance()->getFP("JNL_PCrelatelist");
    int count = CBdat::getMaxRow(table);
    int idx = 0;
    for (u8 k = 0; k < 8; k++) {
        if (order[k] == mCursorRow) {
            idx = k;
            break;
        }
    }
    int tries = 0;
    do {
        if (arg != 0) {
            idx = idx - 1;
            if (idx < 0) idx = 7;
        } else {
            idx = idx + 1;
            if (idx > 7) idx = 0;
        }
        if (checkRowAvailable(table, (u8)(order[idx] + 1)) != 0) {
            mCursorRow = order[idx];
            break;
        }
        tries++;
    } while (tries <= count);
}

// Puts the cursor on the selected character.
void CPcKizunagram::placeCursor() {
    char* path = BdatTouchStringCell("JNL_PCrelatelist", "pain1", mCursorRow + 1);
    nw4r::lyt::Pane* pane1 = mLayout->GetRootPane()->FindPaneByName(path, true);
    nw4r::lyt::Pane* pane2 =
        mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(pane1, pane2, mLayout->GetRootPane());
    mKizunaCur.setPos(pos);
}

void CPcKizunagram::pulseRise() {
    mFloat48 += 1.0f;
    if (mFloat48 >= 17.0f) {
        mByte44 = 1;
        mFloat48 = 0.0f;
        updateMoodIcons(1);
    }
}

void CPcKizunagram::pulseFall() {
    mFloat48 += 1.0f;
    if (mFloat48 >= 9.0f) {
        mByte44 = 0;
        mFloat48 = 0.0f;
        updateMoodIcons(0);
    }
}

void CPcKizunagram::updateMoodIcons(u32 value) {
    u8 count;
    BdatHeader* table = CBdat::getFP("JNL_PCrelatelist");
    count = (u8)CBdat::getMaxRow(table);
    for (u8 i = 0; i < count; i++) {
        BdatGetPtrDirect(table, "pain1", (u8)i + 1);
    }

    for (u32 k = 1; k <= 6; k++) {
        char buf1[0x20];
        sprintf(buf1, "on_pain%d", (u8)k);
        u8 e8 = BdatGetU8Direct(table, buf1, mCursorRow + 1);
        int id;
        u16 val = (u16)getGameFlag((e8 & 0xff) + (FLAG_PC_RELATE + 1));
        id = (u8)e8 + 1;

        char* str1 = BdatTouchStringCell("JNL_PClinelist", "pain2", id);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(str1, true);
        if (pane == 0) continue;
        if (pane->IsVisible() == 0) continue;

        // The picture depends on the affinity.
        const char* s1 = 0;
        if (val < 0xbb8) {
            if (val < 0x7d0)
                s1 = (val < 0x3e8) ? "mf40_kiz_pclin_e.tpl" : "mf40_kiz_pclin_d.tpl";
            else
                s1 = "mf40_kiz_pclin_c.tpl";
        } else {
            if (val < 0x2711) {
                if (val < 0x1388)
                    s1 = "mf40_kiz_pclin_b.tpl";
                else
                    s1 = "mf40_kiz_pclin_a.tpl";
            }
        }
        TPLPalette* tex1 = static_cast<TPLPalette*>(mArcRes->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, s1, 0));
        if (tex1 != 0) PaneSetTexPalette(pane, tex1);

        // The line between the two as well.
        char* str2 = BdatTouchStringCell("JNL_PClinelist", "icon_pain", id);
        char buf2[0x20];
        if (val < 0xbb8) {
            if (val < 0x7d0) {
                if (val < 0x3e8)
                    sprintf(buf2, "mf40_kiz_pcicon_e%02d.tpl", value);
                else
                    sprintf(buf2, "mf40_kiz_pcicon_d%02d.tpl", value);
            } else {
                sprintf(buf2, "mf40_kiz_pcicon_c%02d.tpl", value);
            }
        } else if (val < 0x2711) {
            if (val < 0x1388)
                sprintf(buf2, "mf40_kiz_pcicon_b%02d.tpl", value);
            else
                sprintf(buf2, "mf40_kiz_pcicon_a%02d.tpl", value);
        }
        TPLPalette* tex2 = static_cast<TPLPalette*>(mArcRes->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, buf2, 0));
        if (tex2 != 0) {
            nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName(str2, true);
            PaneSetTexPalette(pane2, tex2);
            if (pane2 != 0) pane2->SetVisible(true);
        }

        char* str3 = BdatTouchStringCell("JNL_PClinelist", "txt_pain", id);
        setLayoutTextBoxNumber(mLayout, str3, val);
        nw4r::lyt::Pane* pane3 = mLayout->GetRootPane()->FindPaneByName(str3, true);
        if (pane3 != 0) pane3->SetVisible(true);
    }
}

int CPcKizunagram::checkMappedRowValid(BdatHeader* table, int val) {
    // Whether the character at this place is in the story now.
    u8 t1[8] = {0, 1, 4, 3, 6, 7, 2, 5};
    u8 t2[8] = {0, 1, 7, 6, 3, 4, 2, 5};
    u8 idx = t1[val - 1];
    return checkRowAvailable(table, (u8)(t2[idx] + 1));
}

// Whether the story is between the two values of the row.
int CPcKizunagram::checkRowAvailable(BdatHeader* table, int id) {
    u16 v1 = BdatGetU16Direct(table, "flg_s1", id);
    u16 v2 = BdatGetU16Direct(table, "flg_e1", id);
    u16 check = (u16)getGameFlag(FLAG_SCENARIO);
    int result = 0;
    if ((u32)v1 <= (u32)check && (u32)check <= (u32)v2) result = 1;
    return result;
}

int CPcKizunagram::checkRowHighlight(BdatHeader* table, int id) {
    u16 v1 = BdatGetU16Direct(table, "flg_s2", id);
    u16 v2 = BdatGetU16Direct(table, "flg_e2", id);
    u16 check = (u16)getGameFlag(FLAG_SCENARIO);
    int result = 0;
    if ((u32)v1 <= (u32)check && (u32)check <= (u32)v2) result = 1;
    return result;
}

bool CPcKizunagram::OnFileEvent(CEventFile* event) {
    if (mFileHandle == event->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x12000,
                                "CPcKizunagram", 0);
        CLayoutRegionScope regionGuard(&mMemRegion);
        void* fileData = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcRes = CLibLayout::createArcResourceAccessor();
        mArcRes->Attach(fileData, "arc");
        buildLayout(&mLayout, mArcRes, "mf40_kiz_pcline.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTransform, mArcRes, "mf40_kiz_pcline_in.brlan");

        // Bind the font handle into the layout's root pane.
        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        IDeviceFontInfo* fontInfo = CDeviceFont::getFontInfo(1);
        nw4r::ut::Font* font = fontInfo->getFont();
        ApplyFontToTxtPanes(rootPane, font);
        CUICfManager::getBattleFont02();

        mLayout->SetAnimationEnable(mAnimTransform, true);
        mLayout->Animate(0);

        mKizunaCur = CPcKizunaCur(mArcRes);
        mKizunaCur.initLayout();

        mIsHidden = 1;
        mStateByte1 = 1;
        refreshRows();
        mFileHandle = 0;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
