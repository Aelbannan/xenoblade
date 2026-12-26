
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CPcKizunagram.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "monolib/lib/CLibLayout.hpp"

#include "monolib/device/CDeviceFile.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CUICfManager.hpp"

CPcKizunaCur::CPcKizunaCur(nw4r::lyt::ArcResourceAccessor* accessor) {
    mAccessor = accessor;
    mpLayout = nullptr;
    mpAnimLoop = nullptr;
    mpAnimOn = nullptr;
    mState = STATE_LOOP;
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

void CPcKizunaCur::update() {
    if (mpLayout == nullptr) return;
    switch (mState) {
    case STATE_LOOP:
        advanceAnimTransform(mpAnimLoop, 1.0f);
        break;
    case STATE_ON:
        stepOnAnim();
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

void CPcKizunaCur::stepOnAnim() {
    if (advanceAnimTransform(mpAnimOn, 1.0f) == 0) return;
    mState = STATE_LOOP;
    mIdle = 1;
    mpLayout->SetAnimationEnable(mpAnimOn, false);
    mpLayout->SetAnimationEnable(mpAnimLoop, true);
    mpAnimLoop->SetFrame(0.0f);
}

CPcKizunagram::CPcKizunagram()
    : mFileHandle(nullptr), mArcRes(nullptr), mLayout(nullptr), mAnimTransform(nullptr),
      mActive(0), mState(STATE_CLOSED), mIsReady(false), mIsIdle(true), mCursorRow(0),
      mKizunaCur(nullptr) {
    mBlinkState = BLINK_STATE_DIM;
    mBlinkFrame = 0.0f;
}

CPcKizunagram::~CPcKizunagram() {}

void CPcKizunagram::load() {
    mFileHandle = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/PcKizunagram.arc", this, 0, 0);
    CDeviceFile::setHandleOptimalAlloc(mFileHandle);
}

void CPcKizunagram::update() {
    if (mActive == 0) return;
    if (mState == STATE_CLOSED) return;
    switch (mState) {
    case STATE_OPENING:
        finishOpening();
        break;
    case STATE_OPEN:
        updateBlink();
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
    if (mState == STATE_CLOSED) return;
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

bool CPcKizunagram::isReady() { return mIsReady; }

bool CPcKizunagram::isIdle() { return mIsIdle; }

void CPcKizunagram::open() {
    if (mState != STATE_CLOSED) return;
    mState = STATE_OPENING;
    mIsIdle = false;
    playUISound(0x6d);
}

void CPcKizunagram::close() {
    if (mState != STATE_OPEN) return;
    mState = STATE_CLOSING;
    mIsIdle = false;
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
    mIsIdle = true;
    placeCursor();
    mKizunaCur.mpLayout->GetRootPane()
                      ->FindPaneByName("nul_curs02", true)->SetVisible(true);
}

void CPcKizunagram::updateBlink() {
    switch (mBlinkState) {
    case BLINK_STATE_DIM:
        stepBlinkDim();
        break;
    case BLINK_STATE_LIT:
        stepBlinkLit();
        break;
    }
}

void CPcKizunagram::finishClosing() {
    if (AnimRewindFrame(mAnimTransform, 1.0f) != 0) {
        mState = STATE_CLOSED;
        mIsIdle = true;
    }
}

// Shows the characters that are in the story now, and the lines between them.
void CPcKizunagram::refreshRows() {
    BdatHeader* table = CBdat::getFP("JNL_PCrelatelist");
    u8 count = CBdat::getMaxRow(table);
    getGameFlag(FLAG_SCENARIO);

    for (u8 n = 1; n <= count; n++) {
        char* paneName = BdatGetStrDirect(table, "pain1", n);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(paneName, true);
        char buf[0x20];
        if (isRowAvailable(table, n) != 0) {
            if (pane != nullptr) pane->SetVisible(true);
            if (isRowGone(table, n) != 0) {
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
                if (isPcAvailable(table, pcId) != 0 && isPcAvailable(table, otherPcId) != 0) {
                    visible = true;
                }
                char* str = BdatGetStrByTableKey("JNL_PClinelist", "pain2", relateId + 1);
                nw4r::lyt::Pane* p = mLayout->GetRootPane()->FindPaneByName(str, true);
                if (p != nullptr) p->SetVisible(visible);
                if (visible) {
                    TPLPalette* tex = static_cast<TPLPalette*>(mArcRes->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf40_kiz_pclin_n.tpl", nullptr));
                    if (tex != nullptr) PaneSetTexPalette(p, tex);
                }
                char* iconName = BdatGetStrByTableKey("JNL_PClinelist", "icon_pain", relateId + 1);
                nw4r::lyt::Pane* iconPane = mLayout->GetRootPane()->FindPaneByName(iconName, true);
                if (iconPane != nullptr) iconPane->SetVisible(false);
                char* textName = BdatGetStrByTableKey("JNL_PClinelist", "txt_pain", relateId + 1);
                nw4r::lyt::Pane* textPane = mLayout->GetRootPane()->FindPaneByName(textName, true);
                if (textPane != nullptr) textPane->SetVisible(false);
            }
        } else {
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
                char* str = BdatGetStrByTableKey("JNL_PClinelist", "pain2", relateId + 1);
                nw4r::lyt::Pane* p = mLayout->GetRootPane()->FindPaneByName(str, true);
                if (p != nullptr) p->SetVisible(false);
                char* iconName = BdatGetStrByTableKey("JNL_PClinelist", "icon_pain", relateId + 1);
                nw4r::lyt::Pane* iconPane = mLayout->GetRootPane()->FindPaneByName(iconName, true);
                if (iconPane != nullptr) iconPane->SetVisible(false);
                char* textName = BdatGetStrByTableKey("JNL_PClinelist", "txt_pain", relateId + 1);
                nw4r::lyt::Pane* textPane = mLayout->GetRootPane()->FindPaneByName(textName, true);
                if (textPane != nullptr) textPane->SetVisible(false);
            }
        }
    }
    refreshLines();
}

// The lines of the character under the cursor get their pictures and numbers.
void CPcKizunagram::refreshLines() {
    BdatHeader* table = CBdat::getFP("JNL_PCrelatelist");
    u8 count = CBdat::getMaxRow(table);
    for (u8 i = 0; i < count; i++) {
        BdatGetStrDirect(table, "pain1", i + 1);
    }

    for (u32 k = 1; k <= 6; k++) {
        char buf[0x20];
        sprintf(buf, "on_pain%d", (u8)k);
        u8 relateId = BdatGetU8Direct(table, buf, mCursorRow + 1);
        int id;
        u16 val = getGameFlag(relateId + (FLAG_PC_RELATE + 1));
        id = relateId + 1;

        char* str1 = BdatGetStrByTableKey("JNL_PClinelist", "pain2", id);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(str1, true);
        if (pane == nullptr) continue;
        if (!pane->IsVisible()) continue;

        // The pictures depend on the affinity.
        const char* lineTexture = nullptr;
        if (val < 3000) {
            if (val < 2000)
                lineTexture = (val < 1000) ? "mf40_kiz_pclin_e.tpl" : "mf40_kiz_pclin_d.tpl";
            else
                lineTexture = "mf40_kiz_pclin_c.tpl";
        } else {
            if (val < 10001) {
                if (val < 5000)
                    lineTexture = "mf40_kiz_pclin_b.tpl";
                else
                    lineTexture = "mf40_kiz_pclin_a.tpl";
            }
        }
        TPLPalette* tex1 = static_cast<TPLPalette*>(mArcRes->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, lineTexture, nullptr));
        if (tex1 != nullptr) PaneSetTexPalette(pane, tex1);

        char* iconName = BdatGetStrByTableKey("JNL_PClinelist", "icon_pain", id);
        const char* iconTexture = nullptr;
        if (val < 3000) {
            if (val < 2000)
                iconTexture = (val < 1000) ? "mf40_kiz_pcicon_e00.tpl" : "mf40_kiz_pcicon_d00.tpl";
            else
                iconTexture = "mf40_kiz_pcicon_c00.tpl";
        } else {
            if (val < 10001) {
                if (val < 5000)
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

        char* textName = BdatGetStrByTableKey("JNL_PClinelist", "txt_pain", id);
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
        if (isRowAvailable(table, (u8)(order[idx] + 1)) != 0) {
            mCursorRow = order[idx];
            break;
        }
        tries++;
    } while (tries <= count);
}

// Puts the cursor on the selected character.
void CPcKizunagram::placeCursor() {
    char* path = BdatGetStrByTableKey("JNL_PCrelatelist", "pain1", mCursorRow + 1);
    nw4r::lyt::Pane* pane1 = mLayout->GetRootPane()->FindPaneByName(path, true);
    nw4r::lyt::Pane* pane2 =
        mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(pane1, pane2, mLayout->GetRootPane());
    mKizunaCur.setPos(pos);
}

void CPcKizunagram::stepBlinkDim() {
    mBlinkFrame += 1.0f;
    if (mBlinkFrame >= 17.0f) {
        mBlinkState = BLINK_STATE_LIT;
        mBlinkFrame = 0.0f;
        setLinePictures(1);
    }
}

void CPcKizunagram::stepBlinkLit() {
    mBlinkFrame += 1.0f;
    if (mBlinkFrame >= 9.0f) {
        mBlinkState = BLINK_STATE_DIM;
        mBlinkFrame = 0.0f;
        setLinePictures(0);
    }
}

// Changes the pictures on the lines of the character under the cursor; `frame` is 0 or 1.
void CPcKizunagram::setLinePictures(u32 frame) {
    u8 count;
    BdatHeader* table = CBdat::getFP("JNL_PCrelatelist");
    count = CBdat::getMaxRow(table);
    for (u8 i = 0; i < count; i++) {
        BdatGetStrDirect(table, "pain1", i + 1);
    }

    for (u32 k = 1; k <= 6; k++) {
        char buf1[0x20];
        sprintf(buf1, "on_pain%d", (u8)k);
        u8 relateId = BdatGetU8Direct(table, buf1, mCursorRow + 1);
        int id;
        u16 val = getGameFlag(relateId + (FLAG_PC_RELATE + 1));
        id = relateId + 1;

        char* str1 = BdatGetStrByTableKey("JNL_PClinelist", "pain2", id);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(str1, true);
        if (pane == nullptr) continue;
        if (!pane->IsVisible()) continue;

        // The pictures depend on the affinity.
        const char* lineTexture = nullptr;
        if (val < 3000) {
            if (val < 2000)
                lineTexture = (val < 1000) ? "mf40_kiz_pclin_e.tpl" : "mf40_kiz_pclin_d.tpl";
            else
                lineTexture = "mf40_kiz_pclin_c.tpl";
        } else {
            if (val < 10001) {
                if (val < 5000)
                    lineTexture = "mf40_kiz_pclin_b.tpl";
                else
                    lineTexture = "mf40_kiz_pclin_a.tpl";
            }
        }
        TPLPalette* tex1 = static_cast<TPLPalette*>(mArcRes->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, lineTexture, nullptr));
        if (tex1 != nullptr) PaneSetTexPalette(pane, tex1);

        char* iconName = BdatGetStrByTableKey("JNL_PClinelist", "icon_pain", id);
        char buf2[0x20];
        if (val < 3000) {
            if (val < 2000) {
                if (val < 1000)
                    sprintf(buf2, "mf40_kiz_pcicon_e%02d.tpl", frame);
                else
                    sprintf(buf2, "mf40_kiz_pcicon_d%02d.tpl", frame);
            } else {
                sprintf(buf2, "mf40_kiz_pcicon_c%02d.tpl", frame);
            }
        } else if (val < 10001) {
            if (val < 5000)
                sprintf(buf2, "mf40_kiz_pcicon_b%02d.tpl", frame);
            else
                sprintf(buf2, "mf40_kiz_pcicon_a%02d.tpl", frame);
        }
        TPLPalette* tex2 = static_cast<TPLPalette*>(mArcRes->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, buf2, nullptr));
        if (tex2 != nullptr) {
            nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName(iconName, true);
            PaneSetTexPalette(pane2, tex2);
            if (pane2 != nullptr) pane2->SetVisible(true);
        }

        char* textName = BdatGetStrByTableKey("JNL_PClinelist", "txt_pain", id);
        setLayoutTextBoxNumber(mLayout, textName, val);
        nw4r::lyt::Pane* pane3 = mLayout->GetRootPane()->FindPaneByName(textName, true);
        if (pane3 != nullptr) pane3->SetVisible(true);
    }
}

// Whether a character is in the story now.
int CPcKizunagram::isPcAvailable(BdatHeader* table, int pcId) {
    u8 placeOfPc[8] = {0, 1, 4, 3, 6, 7, 2, 5};
    u8 rowOfPlace[8] = {0, 1, 7, 6, 3, 4, 2, 5};
    u8 idx = placeOfPc[pcId - 1];
    return isRowAvailable(table, (u8)(rowOfPlace[idx] + 1));
}

// Whether the story is between the first two values of the row.
int CPcKizunagram::isRowAvailable(BdatHeader* table, int id) {
    u16 flagStart = BdatGetU16Direct(table, "flg_s1", id);
    u16 flagEnd = BdatGetU16Direct(table, "flg_e1", id);
    u16 scenario = getGameFlag(FLAG_SCENARIO);
    int result = 0;
    if (flagStart <= scenario && scenario <= flagEnd) result = 1;
    return result;
}

// name-guess: whether the story is between the second two values of the row: the character is shown grey.
int CPcKizunagram::isRowGone(BdatHeader* table, int id) {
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

        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        IDeviceFontInfo* fontInfo = CDeviceFont::getFontInfo(1);
        nw4r::ut::Font* font = fontInfo->getFont();
        ApplyFontToTxtPanes(rootPane, font);
        CUICfManager::getBattleFont02();

        mLayout->SetAnimationEnable(mAnimTransform, true);
        mLayout->Animate(0);

        mKizunaCur = CPcKizunaCur(mArcRes);
        mKizunaCur.initLayout();

        mIsReady = true;
        mActive = 1;
        refreshRows();
        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
