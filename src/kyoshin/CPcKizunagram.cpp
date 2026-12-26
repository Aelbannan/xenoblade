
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
    mpLayout = nullptr;
    mpAnimLoop = nullptr;
    mpAnimOn = nullptr;
    mState = 0;
    mIdle = 1;
    mField16 = 0;
}

CPcKizunaCur::~CPcKizunaCur() {}

void CPcKizunaCur::initLayout() {
    buildLayout(&mpLayout, mAccessor, "mf00_reg00_curs04.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimLoop, mAccessor, "mf00_reg00_curs04_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimOn, mAccessor, "mf00_reg00_curs04_on.brlan");
    mpLayout->SetAnimationEnable(mpAnimOn, false);
    mpLayout->SetAnimationEnable(mpAnimLoop, true);
    mpLayout->Animate(0);
    nw4r::lyt::Pane* cursor2 = mpLayout->GetRootPane()->FindPaneByName("nul_curs02", true);
    cursor2->SetVisible(false);
    nw4r::lyt::Pane* cursor3 = mpLayout->GetRootPane()->FindPaneByName("nul_curs03", true);
    cursor3->SetVisible(false);
    mpLayout->GetRootPane()->SetScale(nw4r::math::VEC2(0.78f, 0.78f));
}

// Step the current sub-state of the cursor, then always re-animate its layout.
void CPcKizunaCur::update() {
    if (mpLayout == nullptr) return;
    switch (mState) {
    case STATE_LOOP:
        advanceAnimTransform(mpAnimLoop, 1.0f);
        break;
    case STATE_SWAP:
        advanceSwapAnim();
        break;
    }
    mpLayout->Animate(0);
}

void CPcKizunaCur::destroyLayout() {
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
}

void CPcKizunaCur::setPos(nw4r::math::VEC3 pos) {
    mpLayout->GetRootPane()->SetTranslate(pos);
}

void CPcKizunaCur::advanceSwapAnim() {
    if (advanceAnimTransform(mpAnimOn, 1.0f) == 0) return;
    mState = STATE_LOOP;
    mIdle = 1;
    mpLayout->SetAnimationEnable(mpAnimOn, false);
    mpLayout->SetAnimationEnable(mpAnimLoop, true);
    mpAnimLoop->SetFrame(0.0f);
}

CPcKizunagram::CPcKizunagram()
    : mFileHandle(nullptr), mArcRes(nullptr), mLayout(nullptr), mAnimTransform(nullptr),
      mActive(0), mState(0), mIsHidden(false), mIsOpen(true), mCursorRow(0),
      mKizunaCur(nullptr) {
    mPulseState = PULSE_STATE_RISE;
    mPulseFrame = 0.0f;
}

CPcKizunagram::~CPcKizunagram() {}

void CPcKizunagram::beginFileRead() {
    mFileHandle = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/PcKizunagram.arc", this, 0, 0);
    CDeviceFile::setHandleOptimalAlloc(mFileHandle);
}

void CPcKizunagram::updateMainState() {
    if (mActive == 0) return;
    if (mState == STATE_HIDDEN) return;
    switch (mState) {
    case STATE_OPENING:
        finishOpening();
        break;
    case STATE_OPEN:
        tickPulse();
        break;
    case STATE_CLOSING:
        finishClosing();
        break;
    }
    mLayout->Animate(0);
    mKizunaCur.update();
}

void CPcKizunagram::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mActive == 0) return;
    if (mState == STATE_HIDDEN) return;
    drawLayout(mLayout, drawInfo, 0, 1);
    nw4r::lyt::Layout* cursorLayout = mKizunaCur.mpLayout;
    if (cursorLayout != nullptr) {
        drawLayout(cursorLayout, drawInfo, 0, 1);
    }
}

void CPcKizunagram::term() {
    closeFileHandle(&mFileHandle);
    mActive = 0;
    mKizunaCur.destroyLayout();
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mArcRes);
    mMemRegion.deleteRegion();
}

bool CPcKizunagram::isHidden() { return mIsHidden; }

bool CPcKizunagram::isOpen() { return mIsOpen; }

void CPcKizunagram::open() {
    if (mState != STATE_HIDDEN) return;
    mState = STATE_OPENING;
    mIsOpen = false;
    playUISound(0x6d);
}

void CPcKizunagram::close() {
    if (mState != STATE_OPEN) return;
    mState = STATE_CLOSING;
    mIsOpen = false;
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
    mState = STATE_OPEN;
    mIsOpen = true;
    placeCursor();
    mKizunaCur.mpLayout->GetRootPane()
                      ->FindPaneByName("nul_curs02", true)->SetVisible(true);
}

void CPcKizunagram::tickPulse() {
    switch (mPulseState) {
    case PULSE_STATE_RISE:
        pulseRise();
        break;
    case PULSE_STATE_FALL:
        pulseFall();
        break;
    }
}

void CPcKizunagram::finishClosing() {
    if (AnimRewindFrame(mAnimTransform, 1.0f) != 0) {
        mState = STATE_HIDDEN;
        mIsOpen = true;
    }
}

// refreshRows: refresh all 6 affinity rows for the current character.
void CPcKizunagram::refreshRows() {
    BdatHeader* table = CBdat::getFP("JNL_PCrelatelist");
    u8 count = CBdat::getMaxRow(table);
    getGameFlag(FLAG_SCENARIO);

    for (u8 n = 1; n <= count; n++) {
        char* paneName = BdatGetPtrDirect(table, "pain1", n);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(paneName, true);
        char buf[0x20];
        if (checkRowAvailable(table, n) != 0) {
            // --- selected row ---
            if (pane != nullptr) pane->SetVisible(true);
            if (checkRowHighlight(table, n) != 0) {
                PaneSetVtxColorAll(pane, 0x777777FF);
            }
            for (u32 k = 1; k <= 6; k++) {
                sprintf(buf, "on_pain%d", (u8)k);
                u8 relateId = BdatGetU8Direct(table, buf, n);
                getGameFlag(relateId + (FLAG_PC_RELATE + 1));
                bool visible = false;
                u8 pcId = 0;
                u8 otherPcId = 0;
                FetchRelatePair(&pcId, &otherPcId, relateId + 0x29);
                if (checkMappedRowValid(table, pcId) != 0 && checkMappedRowValid(table, otherPcId) != 0) {
                    visible = true;
                }
                char* str = BdatTouchStringCell("JNL_PClinelist", "pain2", relateId + 1);
                nw4r::lyt::Pane* p = mLayout->GetRootPane()->FindPaneByName(str, true);
                if (p != nullptr) p->SetVisible(visible);
                if (visible) {
                    TPLPalette* tex = static_cast<TPLPalette*>(mArcRes->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf40_kiz_pclin_n.tpl", nullptr));
                    if (tex != nullptr) PaneSetTexPalette(p, tex);
                }
                char* iconName = BdatTouchStringCell("JNL_PClinelist", "icon_pain", relateId + 1);
                nw4r::lyt::Pane* iconPane = mLayout->GetRootPane()->FindPaneByName(iconName, true);
                if (iconPane != nullptr) iconPane->SetVisible(false);
                char* textName = BdatTouchStringCell("JNL_PClinelist", "txt_pain", relateId + 1);
                nw4r::lyt::Pane* textPane = mLayout->GetRootPane()->FindPaneByName(textName, true);
                if (textPane != nullptr) textPane->SetVisible(false);
            }
        } else {
            // --- deselected row ---
            if (pane != nullptr) pane->SetVisible(false);
            if (n == 5) {
                if (getGameFlag(FLAG_SCENARIO) <
                    BdatGetU16ByTableKey("JNL_PCrelatelist", "flg_s1", 5)) {
                    continue;
                }
            }
            for (u32 k = 1; k <= 6; k++) {
                sprintf(buf, "on_pain%d", (u8)k);
                u8 relateId = BdatGetU8Direct(table, buf, n);
                char* str = BdatTouchStringCell("JNL_PClinelist", "pain2", relateId + 1);
                nw4r::lyt::Pane* p = mLayout->GetRootPane()->FindPaneByName(str, true);
                if (p != nullptr) p->SetVisible(false);
                char* iconName = BdatTouchStringCell("JNL_PClinelist", "icon_pain", relateId + 1);
                nw4r::lyt::Pane* iconPane = mLayout->GetRootPane()->FindPaneByName(iconName, true);
                if (iconPane != nullptr) iconPane->SetVisible(false);
                char* textName = BdatTouchStringCell("JNL_PClinelist", "txt_pain", relateId + 1);
                nw4r::lyt::Pane* textPane = mLayout->GetRootPane()->FindPaneByName(textName, true);
                if (textPane != nullptr) textPane->SetVisible(false);
            }
        }
    }
    buildRowLookup();
}

void CPcKizunagram::buildRowLookup() {
    BdatHeader* table = CBdat::getFP("JNL_PCrelatelist");
    u8 count = CBdat::getMaxRow(table);
    for (u8 i = 0; i < count; i++) {
        BdatGetPtrDirect(table, "pain1", i + 1);
    }

    for (u32 k = 1; k <= 6; k++) {
        char buf[0x20];
        sprintf(buf, "on_pain%d", (u8)k);
        u8 relateId = BdatGetU8Direct(table, buf, (s8)mCursorRow + 1);
        int id;
        u16 val = getGameFlag(relateId + (FLAG_PC_RELATE + 1));
        id = relateId + 1;

        char* str1 = BdatTouchStringCell("JNL_PClinelist", "pain2", id);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(str1, true);
        if (pane == nullptr) continue;
        if (!pane->IsVisible()) continue;

        // Select a resource name for the mood/face texture by affinity value.
        const char* lineTexture = nullptr;
        if (val < 0xbb8) {
            if (val < 0x7d0)
                lineTexture = (val < 0x3e8) ? "mf40_kiz_pclin_e.tpl" : "mf40_kiz_pclin_d.tpl";
            else
                lineTexture = "mf40_kiz_pclin_c.tpl";
        } else {
            if (val < 0x2711) {
                if (val < 0x1388)
                    lineTexture = "mf40_kiz_pclin_b.tpl";
                else
                    lineTexture = "mf40_kiz_pclin_a.tpl";
            }
        }
        TPLPalette* tex1 = static_cast<TPLPalette*>(mArcRes->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, lineTexture, nullptr));
        if (tex1 != nullptr) PaneSetTexPalette(pane, tex1);

        char* iconName = BdatTouchStringCell("JNL_PClinelist", "icon_pain", id);
        const char* iconTexture = nullptr;
        if (val < 0xbb8) {
            if (val < 0x7d0)
                iconTexture = (val < 0x3e8) ? "mf40_kiz_pcicon_e00.tpl" : "mf40_kiz_pcicon_d00.tpl";
            else
                iconTexture = "mf40_kiz_pcicon_c00.tpl";
        } else {
            if (val < 0x2711) {
                if (val < 0x1388)
                    iconTexture = "mf40_kiz_pcicon_b00.tpl";
                else
                    iconTexture = "mf40_kiz_pcicon_a00.tpl";
            }
        }
        TPLPalette* tex2 = static_cast<TPLPalette*>(mArcRes->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, iconTexture, nullptr));
        if (tex2 != nullptr) {
            nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName(iconName, true);
            PaneSetTexPalette(pane2, tex2);
            if (pane2 != nullptr) pane2->SetVisible(true);
        }

        char* textName = BdatTouchStringCell("JNL_PClinelist", "txt_pain", id);
        setLayoutTextBoxNumber(mLayout, textName, val);
        nw4r::lyt::Pane* pane3 = mLayout->GetRootPane()->FindPaneByName(textName, true);
        if (pane3 != nullptr) pane3->SetVisible(true);
    }
}

// The next character that is in the story now.
void CPcKizunagram::stepRow(u32 isBack) {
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
        if (isBack != 0) {
            if (--idx < 0) idx = 7;
        } else {
            if (++idx > 7) idx = 0;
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
    mPulseFrame += 1.0f;
    if (mPulseFrame >= 17.0f) {
        mPulseState = PULSE_STATE_FALL;
        mPulseFrame = 0.0f;
        updateMoodIcons(1);
    }
}

void CPcKizunagram::pulseFall() {
    mPulseFrame += 1.0f;
    if (mPulseFrame >= 9.0f) {
        mPulseState = PULSE_STATE_RISE;
        mPulseFrame = 0.0f;
        updateMoodIcons(0);
    }
}

void CPcKizunagram::updateMoodIcons(u32 value) {
    u8 count;
    BdatHeader* table = CBdat::getFP("JNL_PCrelatelist");
    count = CBdat::getMaxRow(table);
    for (u8 i = 0; i < count; i++) {
        BdatGetPtrDirect(table, "pain1", i + 1);
    }

    for (u32 k = 1; k <= 6; k++) {
        char buf1[0x20];
        sprintf(buf1, "on_pain%d", (u8)k);
        u8 relateId = BdatGetU8Direct(table, buf1, mCursorRow + 1);
        int id;
        u16 val = getGameFlag((relateId & 0xff) + (FLAG_PC_RELATE + 1));
        id = relateId + 1;

        char* str1 = BdatTouchStringCell("JNL_PClinelist", "pain2", id);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(str1, true);
        if (pane == nullptr) continue;
        if (!pane->IsVisible()) continue;

        // The picture depends on the affinity.
        const char* lineTexture = nullptr;
        if (val < 0xbb8) {
            if (val < 0x7d0)
                lineTexture = (val < 0x3e8) ? "mf40_kiz_pclin_e.tpl" : "mf40_kiz_pclin_d.tpl";
            else
                lineTexture = "mf40_kiz_pclin_c.tpl";
        } else {
            if (val < 0x2711) {
                if (val < 0x1388)
                    lineTexture = "mf40_kiz_pclin_b.tpl";
                else
                    lineTexture = "mf40_kiz_pclin_a.tpl";
            }
        }
        TPLPalette* tex1 = static_cast<TPLPalette*>(mArcRes->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, lineTexture, nullptr));
        if (tex1 != nullptr) PaneSetTexPalette(pane, tex1);

        // The line between the two as well.
        char* iconName = BdatTouchStringCell("JNL_PClinelist", "icon_pain", id);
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
        TPLPalette* tex2 = static_cast<TPLPalette*>(mArcRes->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, buf2, nullptr));
        if (tex2 != nullptr) {
            nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName(iconName, true);
            PaneSetTexPalette(pane2, tex2);
            if (pane2 != nullptr) pane2->SetVisible(true);
        }

        char* textName = BdatTouchStringCell("JNL_PClinelist", "txt_pain", id);
        setLayoutTextBoxNumber(mLayout, textName, val);
        nw4r::lyt::Pane* pane3 = mLayout->GetRootPane()->FindPaneByName(textName, true);
        if (pane3 != nullptr) pane3->SetVisible(true);
    }
}

int CPcKizunagram::checkMappedRowValid(BdatHeader* table, int val) {
    // Whether the character at this place is in the story now.
    u8 placeOfPc[8] = {0, 1, 4, 3, 6, 7, 2, 5};
    u8 rowOfPlace[8] = {0, 1, 7, 6, 3, 4, 2, 5};
    u8 idx = placeOfPc[val - 1];
    return checkRowAvailable(table, (u8)(rowOfPlace[idx] + 1));
}

// Whether the story is between the two values of the row.
int CPcKizunagram::checkRowAvailable(BdatHeader* table, int id) {
    u16 flagStart = BdatGetU16Direct(table, "flg_s1", id);
    u16 flagEnd = BdatGetU16Direct(table, "flg_e1", id);
    u16 scenario = getGameFlag(FLAG_SCENARIO);
    int result = 0;
    if (flagStart <= scenario && scenario <= flagEnd) result = 1;
    return result;
}

int CPcKizunagram::checkRowHighlight(BdatHeader* table, int id) {
    u16 flagStart = BdatGetU16Direct(table, "flg_s2", id);
    u16 flagEnd = BdatGetU16Direct(table, "flg_e2", id);
    u16 scenario = getGameFlag(FLAG_SCENARIO);
    int result = 0;
    if (flagStart <= scenario && scenario <= flagEnd) result = 1;
    return result;
}

bool CPcKizunagram::OnFileEvent(CEventFile* event) {
    if (mFileHandle == event->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x12000,
                                "CPcKizunagram", 0);
        CLayoutRegionScope regionGuard(&mMemRegion);
        u8* fileData = mFileHandle->getData();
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

        mIsHidden = true;
        mActive = 1;
        refreshRows();
        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
