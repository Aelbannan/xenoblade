
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/CKizunagram.hpp"
#include "kyoshin/CTitle.hpp"
#include "kyoshin/code_80135FDC.hpp"

#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/util/MemManager.hpp"
#include <revolution/TPL.h>
#include <new>
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include <stdio.h>
#include <string.h>
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

// Name of a character: its three letters are compared as one word. (name-guess)
union KizName {
    char text[4];
    s32 word;
};


CKizunaRadar::CKizunaRadar(nw4r::lyt::ArcResourceAccessor* arcResAcc)
    : mArcResAcc(arcResAcc), mpLayout(nullptr), mScrollPane(nullptr), mAllPane(nullptr) {}

CKizunaRadar::~CKizunaRadar() {}

// Build the radar layout and remember the base size of its window pane.
void CKizunaRadar::buildRadarLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf40_kiz_rdr.brlyt");
    nw4r::lyt::Pane* res =
        mpLayout->GetRootPane()->FindPaneByName("win_rdr01", true);
    mWindowSize = res->GetSize();
}

// The window in the radar shows which part of the chart is on the screen.
void CKizunaRadar::layoutKizLinePanes() {
    if (mpLayout != nullptr) {
        if (mAllPane != nullptr) {
            nw4r::math::VEC2 sc = mAllPane->GetScale();
            f32 sx = 2.0f - sc.x;
            f32 sy = 2.0f - sc.y;
            nw4r::lyt::Size windowSize = mWindowSize;
            windowSize.width *= sx;
            windowSize.height *= sy;
            nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(
                "win_rdr01", 1);
            pane->SetSize(windowSize);
        }
        if (mScrollPane != nullptr) {
            nw4r::lyt::Pane* c = mScrollPane;
            nw4r::math::VEC3 tr = c->GetTranslate();
            tr.x *= -1.0f;
            tr.y *= -1.0f;
            nw4r::lyt::Pane* paneA = mpLayout->GetRootPane()->FindPaneByName(
                "win_rdr01", 1);
            nw4r::lyt::Size sa = paneA->GetSize();
            nw4r::lyt::Pane* paneB = mpLayout->GetRootPane()->FindPaneByName(
                "win_rdr00", 1);
            nw4r::lyt::Size sb = paneB->GetSize();
            nw4r::lyt::Size scrollSize = c->GetSize();
            sb.width -= sa.width;
            sb.height -= sa.height;
            f32 rx = sb.width / scrollSize.width;
            f32 ry = sb.height / scrollSize.height;
            tr.x *= rx;
            tr.y *= ry;
            nw4r::lyt::Pane* paneC = mpLayout->GetRootPane()->FindPaneByName(
                "win_rdr01", 1);
            paneC->SetTranslate(tr);
        }
        mpLayout->Animate(0);
    }
}

void CKizunaRadar::releaseRadarChild() {
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
}

CKizunaCur::CKizunaCur(nw4r::lyt::ArcResourceAccessor* accessor) {
    mArcResAcc = accessor;
    mpLayout = nullptr;
    mAnimLoop = nullptr;
    mState = 0;
    mIdle = 1;
    mField12 = 0;
}

CKizunaCur::~CKizunaCur() {}

// Build the cursor layout and start its looping animation.
void CKizunaCur::buildCurLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs04.brlyt");
    bindLayoutAnimTransform(mpLayout, &mAnimLoop, mArcResAcc, "mf00_reg00_curs04_roop.brlan");
    mpLayout->SetAnimationEnable(mAnimLoop, true);
    mpLayout->Animate(0);
}

// Advance the loop animation (unless paused) and step the layout.
void CKizunaCur::tickCurAnim() {
    if (mpLayout) {
        if (mState == 0) {
            advanceAnimTransform(mAnimLoop, 1.0f);
        }
        mpLayout->Animate(0);
    }
}

void CKizunaCur::releaseCurChild() {
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
}

// Shows the pane of the phase; 0xFF hides both.
void CKizunaCur::setCurPanePhase(u32 phase) {
    const char* paneNames[2] = { "nul_curs02", "nul_curs03" };
    for (u8 i = 0; i < 2; i++) {
        nw4r::lyt::Pane* res =
            mpLayout->GetRootPane()->FindPaneByName(paneNames[i], true);
        res->SetVisible(i == phase);
    }
}

CKizunaLine::CKizunaLine(nw4r::lyt::ArcResourceAccessor* arcResAcc, nw4r::lyt::ArcResourceAccessor* faceArcResAcc, u8 showAll) {
    mArcResAcc = arcResAcc;
    mFaceArcResAcc = faceArcResAcc;
    mpLayout = nullptr;
    mAnimScale = nullptr;
    mState = KIZUNA_LINE_STATE_WAITING;
    mIdle = 1;
    mReady = 0;
    field17 = 0;
    mOnPcBase = 0;
    mNpcId = 0;
    field28 = 0.0f;
    field2C = 0.0f;
    field30 = 0.0f;
    mSelectState = KIZUNA_SELECT_NONE;
    mSelectNpcId = 0;
    mSelectFrame = 0.0f;
    mSnapped = 0;
    mShowAll = showAll;
    mFadeFrame = 0.0f;
}

CKizunaLine::~CKizunaLine() {}

void CKizunaLine::buildKizLineLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf40_kiz_line.brlyt");
    bindLayoutAnimTransform(mpLayout, &mAnimScale, mArcResAcc, "mf40_kiz_line_scale1.brlan");

    // Bind the device font to the layout's root pane.
    nw4r::lyt::Pane* rootPane =
        (mpLayout)->GetRootPane();
    const nw4r::ut::Font* font = CDeviceFont::getFontInfo(1)->getFont();
    ApplyFontToTxtPanes(rootPane, font);

    mpLayout->SetAnimationEnable(mAnimScale, true);
    mpLayout->Animate(0);

    // Reset then hide the shared line pane.
    (mpLayout)->GetRootPane()->FindPaneByName("nul_all", true)
        ->SetAlpha(0);
    mpLayout->GetRootPane()->FindPaneByName("nul_all", true)->SetVisible(false);

    // Region-dependent line color overrides.
    u8 lang = gCurFldMapRow;
    if (lang == 0x19) {
        PaneMatSetTevColorsByName(mpLayout, "pic_bg", &kizLineTevColorRegion19First, &kizLineTevColorRegion19Second);
        PaneSetVtxColorPairsByName(mpLayout, "pic_bg", 0xF9FFF2FF, 0x94AA8CFF);
    } else if (lang == 0x1A) {
        PaneMatSetTevColorsByName(mpLayout, "pic_bg", &kizLineTevColorRegion1AFirst, &kizLineTevColorRegion1ASecond);
        PaneSetVtxColorPairsByName(mpLayout, "pic_bg", -1, 0x8CA0EBFF);
    } else {
        switch (getMapTown(lang)) {
        case 1:
            PaneMatSetTevColorsByName(mpLayout, "pic_bg", &kizLineTevColorRank01First, &kizLineTevColorRank01Second);
            PaneSetVtxColorPairsByName(mpLayout, "pic_bg", 0xFFFFFFFF, 0xEEB88AFF);
            break;
        case 2:
            PaneMatSetTevColorsByName(mpLayout, "pic_bg", &kizLineTevColorRank2First, &kizLineTevColorRank2Second);
            PaneSetVtxColorPairsByName(mpLayout, "pic_bg", 0xFFFFFFFF, 0xE0C072FF);
            break;
        case 3:
            PaneMatSetTevColorsByName(mpLayout, "pic_bg", &kizLineTevColorRank3First, &kizLineTevColorRank3Second);
            PaneSetVtxColorPairsByName(mpLayout, "pic_bg", 0xFFFFFFFF, 0xE1F8A8FF);
            break;
        case 4:
            PaneMatSetTevColorsByName(mpLayout, "pic_bg", &kizLineTevColorRank4First, &kizLineTevColorRank4Second);
            PaneSetVtxColorPairsByName(mpLayout, "pic_bg", 0xFFFFFFFF, 0xB4DEFFFF);
            break;
        case 5:
            PaneMatSetTevColorsByName(mpLayout, "pic_bg", &kizLineTevColorRank5First, &kizLineTevColorRank5Second);
            PaneSetVtxColorPairsByName(mpLayout, "pic_bg", 0xFFFFFFFF, 0xBCBBE6FF);
            break;
        case 0:
            PaneMatSetTevColorsByName(mpLayout, "pic_bg", &kizLineTevColorRank01First, &kizLineTevColorRank01Second);
            PaneSetVtxColorPairsByName(mpLayout, "pic_bg", 0xFFFFFFFF, 0xEEB88AFF);
            break;
        }
    }

    // Fresh overlay pane appended under the shared root.
    nw4r::lyt::Pane* newPane = new (CLibLayout::getAllocHandle()) nw4r::lyt::Pane();
    newPane->SetName("face_icon");
    newPane->SetVisible(true);
    nw4r::lyt::Pane* parent =
        (mpLayout)->GetRootPane()->FindPaneByName("nul_scroll", true);
    parent->AppendChild(newPane);

    u16 id = mShowAll ? 0 : cf::CtrlObjectParamWork::getLastTalkNpc();
    if (id != 0) {
        mNpcId = id;
        BdatHeader* npcTable = ::cf::CfBdat::getFldNpcList();
        nw4r::lyt::Pane* rootP = mpLayout->GetRootPane();

        // Move the scroll pane so that this face ends up where the icons' origin is.
        nw4r::math::VEC3 scrollPos = rootP->FindPaneByName("nul_scroll", true)->GetTranslate();
        nw4r::math::VEC3 iconPos = rootP->FindPaneByName("face_icon", true)->GetTranslate();
        s16 x = BdatGetS16Direct(npcTable, "rlt_posX", id);
        s16 y = BdatGetS16Direct(npcTable, "rlt_posY", id);
        nw4r::math::VEC3 facePos(x, y, 0.0f);
        iconPos -= facePos;
        scrollPos += iconPos;
        rootP->FindPaneByName("nul_scroll", true)->SetTranslate(scrollPos);

        if (getGameFlag(BdatGetU16Direct(npcTable, "rlt_meet", id) + FLAG_NPC_MEET) != 0) {
            char* face = BdatGetPtrDirect(npcTable, "rlt_face", id);
            if (strcmp(face, "") != 0) {
                char* texName = MakeTplNameSysFile(BdatGetU16Direct(npcTable, "rlt_texture", id));
                void* res = mFaceArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr);
                if (res != nullptr) {
                    TPLPalette* pal = static_cast<TPLPalette*>(res);
                    nw4r::lyt::Picture* pic = new (CLibLayout::getAllocHandle())
                        nw4r::lyt::Picture(nw4r::lyt::TexMap(pal, 0));
                    char name[32];
                    sprintf(name, "%s", face);
                    pic->SetName(name);
                    s16 picX = BdatGetS16Direct(npcTable, "rlt_posX", id);
                    s16 picY = BdatGetS16Direct(npcTable, "rlt_posY", id);
                    nw4r::math::VEC3 picPos(picX, picY, 0.0f);
                    pic->SetTranslate(picPos);
                    pic->SetVisible(true);
                    rootP->FindPaneByName("face_icon", true)->AppendChild(pic);
                }
            }
        }
    } else {
        mOnPcBase = 0;
        mNpcId = 0;
        nw4r::lyt::Pane* scroll = mpLayout->GetRootPane()->FindPaneByName("nul_scroll", true);
        nw4r::math::VEC3 scrollPos = scroll->GetTranslate();
        nw4r::math::VEC3 pos = scrollPos;
        nw4r::math::VEC3 pcPos = scroll->FindPaneByName("pic_pcbs", true)->GetTranslate();
        pos += pcPos;
        nw4r::lyt::Size pcSize = scroll->FindPaneByName("pic_pcbs", true)->GetSize();
        nw4r::math::VEC3 scaled;
        nw4r::math::VEC3Scale(&scaled, &pos, -1.0f);
        mSnapOffset = scaled;
        mOnPcBase = 1;
        placeKizMarker(mSnapOffset);
    }

    sKizRowCursor = 0;
    sKizRevealCursor = 0;
    refreshKizEntryPanes();

    // Pick the progress message tag from the game-progress byte at 0x20.
    u16 progress = getGameFlag(FLAG_SCENARIO);
    const char* msg;
    if (progress >= 275) {
        msg = "mf40_kiz_pc06.tpl";
    } else if (progress >= 137) {
        msg = "mf40_kiz_pc05.tpl";
    } else if (progress >= 128) {
        msg = "mf40_kiz_pc04.tpl";
    } else if (progress >= 100) {
        msg = "mf40_kiz_pc03.tpl";
    } else if (progress >= 69) {
        msg = "mf40_kiz_pc02.tpl";
    } else if (progress >= 42) {
        msg = "mf40_kiz_pc00.tpl";
    } else if (progress >= 11) {
        msg = "mf40_kiz_pc01.tpl";
    } else {
        msg = "mf40_kiz_pc00.tpl";
    }

    TPLPalette* msgTex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, msg, nullptr));
    if (msgTex != nullptr) {
        PaneSetTexPaletteByName(mpLayout, "pic_pc", msgTex);
    }

    // Hide the five fixed number/name pane pairs.
    char nameBuf[32];
    for (u32 i = 1; i <= 5; i++) {
        sprintf(nameBuf, "pc_map%02d", (u8)i);
        mpLayout->GetRootPane()->FindPaneByName(nameBuf, true)->SetVisible(false);
        sprintf(nameBuf, "mapicon_%02d", (u8)i);
        mpLayout->GetRootPane()->FindPaneByName(nameBuf, true)->SetVisible(false);
    }

    // Fixed per-layout color/tag overrides, then per-row entries.
    BdatHeader* npcTable = ::cf::CfBdat::getFldNpcList();
    int rowCount = CBdat::getMaxRow(npcTable);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area01_00", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area02_00", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area03_00", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area04_00", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area05_00", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area01_00u", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area02_00u", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area03_00u", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area04_00u", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area05_00u", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area01_00o", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area02_00o", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area03_00o", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area04_00o", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area05_00o", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area01_00r", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area02_00r", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area03_00r", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area04_00r", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area05_00r", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area01_00l", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area02_00l", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area03_00l", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area04_00l", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_area05_00l", "", nullptr);

    for (u16 row = 1; row <= rowCount; row++) {
        if (getGameFlag(BdatGetU16Direct(npcTable, "rlt_meet", row) + FLAG_NPC_MEET) == 0) {
            continue;
        }
        if (strcmp(BdatGetPtrDirect(npcTable, "rlt_face", row), "") == 0) {
            continue;
        }
        u16 landmark = BdatGetU16Direct(npcTable, "rlt_lnd", row);
        u8 area = getMapTown(BdatGetU8ByTableKey("landmarklist", "mapID", landmark));
        sprintf(nameBuf, "pc_map%02d", area);
        mpLayout->GetRootPane()->FindPaneByName(nameBuf, true)->SetVisible(true);
        sprintf(nameBuf, "mapicon_%02d", area);
        mpLayout->GetRootPane()->FindPaneByName(nameBuf, true)->SetVisible(true);
        char* label = BdatTouchStringCell("MNU_relate", "name", area + 36);
        sprintf(nameBuf, "txt_area%02d_00", area);
        LayoutSetTextBoxFmtValue(mpLayout, nameBuf, label, nullptr);
        sprintf(nameBuf, "txt_area%02d_00u", area);
        LayoutSetTextBoxFmtValue(mpLayout, nameBuf, label, nullptr);
        sprintf(nameBuf, "txt_area%02d_00o", area);
        LayoutSetTextBoxFmtValue(mpLayout, nameBuf, label, nullptr);
        sprintf(nameBuf, "txt_area%02d_00r", area);
        LayoutSetTextBoxFmtValue(mpLayout, nameBuf, label, nullptr);
        sprintf(nameBuf, "txt_area%02d_00l", area);
        LayoutSetTextBoxFmtValue(mpLayout, nameBuf, label, nullptr);
    }

    // Texture panes for each affinity rank, plus its five progress digits.
    u32 d;
    for (u32 k = 1; k <= 5; k++) {
        sprintf(nameBuf, "mapicon_%02d", (u8)k);
        nw4r::lyt::Pane* visPane =
            (mpLayout)->GetRootPane()->FindPaneByName(nameBuf, true);
        if (visPane->IsVisible()) {
            const char* texTag = nullptr;
            u16 prog = getGameFlag((u8)k + FLAG_POPULAR);
            if (prog < 2000) {
                texTag = "mf40_kiz_pclin_e.tpl";
            } else if (prog < 4000) {
                texTag = "mf40_kiz_pclin_d.tpl";
            } else if (prog < 6000) {
                texTag = "mf40_kiz_pclin_c.tpl";
            } else if (prog < 8000) {
                texTag = "mf40_kiz_pclin_b.tpl";
            } else if (prog < 10001) {
                texTag = "mf40_kiz_pclin_a.tpl";
            }
            TPLPalette* tpl = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texTag, nullptr));
            if (tpl != nullptr) {
                sprintf(nameBuf, "pc_map%02d", (u8)k);
                PaneSetTexPaletteByName(mpLayout, nameBuf, tpl);
            }
            for (d = 0; d < 5; d++) {
                sprintf(nameBuf, "pic_est%02d_m%02d", (u8)d + 1, (u8)k);
                mpLayout->GetRootPane()->FindPaneByName(nameBuf, true)->SetVisible(prog >= (u8)d * 2000);
            }
        }
    }
}

void CKizunaLine::tickLineState() {
    if (mpLayout != nullptr) {
        if (buildKizEntryPanes()) {
            if (revealKizEntries()) {
                // mode-specific line-state handler
                switch (mSelectState) {
                case KIZUNA_SELECT_NONE:
                    lineStartSelect();
                    break;
                case KIZUNA_SELECT_DIM:
                    lineTickSelIn();
                    break;
                case KIZUNA_SELECT_LIT:
                    lineTickSelOut();
                    break;
                case KIZUNA_SELECT_END:
                    lineClearSelect();
                    break;
                }
                if (mState == KIZUNA_LINE_STATE_WAITING) {
                    mReady = 1;
                }
            }
        }
        switch (mState) {
        case KIZUNA_LINE_STATE_OPENING:
            lineCountUp();
            break;
        case KIZUNA_LINE_STATE_CLOSING:
            lineCountDown();
            break;
        }
        mpLayout->Animate(0);
    }
}

// Delete the face-icon pictures, the face-icon pane and the layout.
void CKizunaLine::freeLinePanes() {
    if (mpLayout == nullptr) return;
    nw4r::lyt::Pane::PaneList* list;
    nw4r::lyt::Pane* res =
        mpLayout->GetRootPane()->FindPaneByName("face_icon", true);
    list = &res->GetChildList();
    nw4r::lyt::Pane::PaneList::Iterator it = list->GetBeginIter();
    while (it != list->GetEndIter()) {
        nw4r::lyt::Pane::PaneList::Iterator next = it;
        next++;
        nw4r::lyt::Pane* child = res->FindPaneByName(it->GetName(), true);
        res->RemoveChild(child);
        if (child != nullptr) {
            delete child;
        }
        it = next;
    }
    nw4r::lyt::Pane* root =
        mpLayout->GetRootPane()->FindPaneByName("nul_scroll", true);
    root->RemoveChild(res);
    if (res != nullptr) {
        delete res;
    }
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
}

// Start the fade-in count-up (mode 1).
void CKizunaLine::lineEnterMode1() {
    mState = KIZUNA_LINE_STATE_OPENING;
    mIdle = 0;
    mpLayout->UnbindAnimation(mAnimScale);
    mFadeFrame = 0.0f;
}

// Start the fade-out count-down (mode 3).
void CKizunaLine::lineEnterMode3() {
    mState = KIZUNA_LINE_STATE_CLOSING;
    mIdle = 0;
    mpLayout->UnbindAnimation(mAnimScale);
    mFadeFrame = 5.0f;
}

// True when the scale animation has reached its last frame.
bool CKizunaLine::kizAnimAtEnd() {
    return mAnimScale->GetFrame() >= (f32)(mAnimScale->GetFrameSize() - 1);
}

// Current scale of the whole line layout.
nw4r::math::_VEC2 CKizunaLine::getLinePanePair() {
    nw4r::lyt::Pane* res = mpLayout->GetRootPane()->FindPaneByName("nul_all", true);
    return res->GetScale();
}

void copyKizName3(char* dest, const char* src);

// Move the scroll pane by the offset, clamped to half the pane size.
void CKizunaLine::placeKizMarker(nw4r::math::VEC3 offset) {
    nw4r::lyt::Pane* res =
        mpLayout->GetRootPane()->FindPaneByName("nul_scroll", true);
    nw4r::math::VEC3 pos = res->GetTranslate();      // word-copy of the animated position
    nw4r::lyt::Size size = res->GetSize();  // copy the pane's current size pair
    pos.x += offset.x;
    pos.y += offset.y;
    f32 minX = -1.0f * (0.5f * size.width);
    f32 minY = -1.0f * (0.5f * size.height);
    f32 maxX = 0.5f * size.width;
    f32 maxY = 0.5f * size.height;
    if (pos.x > maxX) pos.x = maxX;
    if (pos.x < minX) pos.x = minX;
    if (pos.y > maxY) pos.y = maxY;
    if (pos.y < minY) pos.y = minY;
    res->SetTranslate(pos);
}

// Snaps to a face within reach, else to the party, and plays a sound once. A face that is close enough gets
// selected.
int CKizunaLine::tickKizMarker() {
    mOnPcBase = 0;
    mNpcId = 0;
    nw4r::lyt::Pane* scroll = mpLayout->GetRootPane()->FindPaneByName("nul_scroll", true);
    nw4r::lyt::Pane* icons = mpLayout->GetRootPane()->FindPaneByName("face_icon", true);
    nw4r::lyt::Pane::PaneList& list = icons->GetChildList();
    nw4r::math::VEC3 scrollPos = scroll->GetTranslate();
    nw4r::math::VEC3 iconPos = icons->GetTranslate();

    nw4r::lyt::Pane::PaneList::Iterator cur = list.GetBeginIter();

    // Snap to the face under the cursor.
    f32 radius = 28.0f;
    f32 limit = (radius + radius) * (radius + radius);
    while (cur != list.GetEndIter()) {
        nw4r::math::VEC3 work = scrollPos;
        nw4r::math::VEC3 itemPos = cur->GetTranslate();
        work += iconPos + itemPos;
        f32 x = -work.x;
        f32 y = -work.y;
        f32 distSq = x * x + y * y;
        if (distSq <= limit) {
            cur->SetScale(nw4r::math::VEC2(1.0f, 1.0f));
            mSnapOffset = work * -1.0f;
            f32 snap = 4.0f;
            if (distSq <= (snap + snap) * (snap + snap)) {
                mNpcId = findKizByName(cur->GetName());
            }
            if (mSnapped == 0) {
                mSnapped = 1;
                playUISound(0x7b);
            }
            return 1;
        }
        cur->SetScale(nw4r::math::VEC2(0.5f, 0.5f));
        cur++;
    }

    // Otherwise snap to the centre of the party picture.
    nw4r::math::VEC3 pos = scrollPos;
    nw4r::math::VEC3 pcPos = scroll->FindPaneByName("pic_pcbs", true)->GetTranslate();
    pos += pcPos;
    nw4r::lyt::Size size = scroll->FindPaneByName("pic_pcbs", true)->GetSize();
    f32 distSq2 = -pos.x * -pos.x + -pos.y * -pos.y;
    f32 r = 0.5f * (size.width - 96.0f);
    if (distSq2 <= (r + r) * (r + r)) {
        mSnapOffset = pos * -1.0f;
        mOnPcBase = 1;
        if (mSnapped == 0) {
            mSnapped = 1;
            playUISound(0x7b);
        }
        return 1;
    }
    mSnapped = 0;
    return 0;
}

// Rewrite the relation captions of every relation row that involves the
// selected kizuna.
void CKizunaLine::refreshKizEntryPanes() {
    resetKizPaneTags();
    if (mNpcId == 0) {
        return;
    }

    mpLayout->GetRootPane()->FindPaneByName("txt_relate01", true)->SetVisible(true);

    BdatHeader* npcTable = ::cf::CfBdat::getFldNpcList();
    char* curName = BdatGetPtrDirect(npcTable, "rlt_face", mNpcId);

    // 4-byte (3 chars + NUL) name copies compared as words
    KizName nameCur;
    copyKizName3(nameCur.text, curName);

    BdatHeader* fp = CBdat::getFP("JNL_relatelist");
    u16 count = CBdat::getMaxRow(fp);

    for (u16 i = 1; i <= count; i++) {
        char* rowName = BdatGetPtrDirect(fp, "pain1", i);
        KizName nameRow;
        copyKizName3(nameRow.text, rowName);
        KizName nameRowAlt;
        copyKizName3(nameRowAlt.text, rowName + 3);

        // word compare: current name equals the row name or its offset-3 form
        if (nameCur.word != nameRow.word && nameCur.word != nameRowAlt.word) {
            continue;
        }

        nw4r::lyt::Pane* resA = mpLayout->GetRootPane()->FindPaneByName(curName, true);
        nw4r::lyt::Pane* resB = mpLayout->GetRootPane()->FindPaneByName(rowName, true);
        if (resA == nullptr || resB == nullptr) {
            continue;
        }
        u8 state = getGameFlag(i + FLAG_RELATE);
        if (!state) {
            continue;
        }

        nw4r::math::VEC3 posA = resA->GetTranslate();
        nw4r::math::VEC3 posB = resB->GetTranslate();
        bool samePos = posA.x == posB.x && posA.y == posB.y && posA.z == posB.z;
        char* tagName = BdatGetPtrDirect(fp, samePos ? "pain_txt1" : "pain_txt2", i);
        char fmtBuf[0x20];
        sprintf(fmtBuf, "caption%d", state);
        char* newName = BdatGetPtrDirect(fp, fmtBuf, i);
        LayoutSetTextBoxFmtValue(mpLayout, tagName, newName, nullptr);
        sprintf(fmtBuf, "%su", tagName);
        LayoutSetTextBoxFmtValue(mpLayout, fmtBuf, newName, nullptr);
        sprintf(fmtBuf, "%so", tagName);
        LayoutSetTextBoxFmtValue(mpLayout, fmtBuf, newName, nullptr);
        sprintf(fmtBuf, "%sr", tagName);
        LayoutSetTextBoxFmtValue(mpLayout, fmtBuf, newName, nullptr);
        sprintf(fmtBuf, "%sl", tagName);
        LayoutSetTextBoxFmtValue(mpLayout, fmtBuf, newName, nullptr);
    }
}

// Copies a 3-character name tag and terminates it.
void copyKizName3(char* dest, const char* src) { dest[0] = src[0]; dest[1] = src[1]; dest[2] = src[2]; dest[3] = 0; }

// Hide and blank all relation caption text boxes.
void CKizunaLine::resetKizPaneTags() {
    nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("txt_relate01", true);
    if (pane->IsVisible() != 0) {
        pane->SetVisible(false);
        for (u8 i = 1; i <= 0x12; i++) {
            char buf[0x1C];
            sprintf(buf, "txt_relate%02d", i);
            LayoutSetTextBoxFmtValue(mpLayout, buf, "", nullptr);
            sprintf(buf, "txt_relate%02du", i);
            LayoutSetTextBoxFmtValue(mpLayout, buf, "", nullptr);
            sprintf(buf, "txt_relate%02do", i);
            LayoutSetTextBoxFmtValue(mpLayout, buf, "", nullptr);
            sprintf(buf, "txt_relate%02dr", i);
            LayoutSetTextBoxFmtValue(mpLayout, buf, "", nullptr);
            sprintf(buf, "txt_relate%02dl", i);
            LayoutSetTextBoxFmtValue(mpLayout, buf, "", nullptr);
        }
    }
}

// Fade the line in; at the end switch to mode 2 and play the scale animation.
void CKizunaLine::lineCountUp() {
    mFadeFrame += 1.0f;
    if (mFadeFrame >= 5.0f) {
        mState = KIZUNA_LINE_STATE_OPEN;
        mIdle = 1;
        mpLayout->BindAnimation(mAnimScale);
        mpLayout->SetAnimationEnable(mAnimScale, true);
        mFadeFrame = 5.0f;
    }
    int cnt = 255.0f * (mFadeFrame / 5.0f);
    nw4r::lyt::Pane* res =
        mpLayout->GetRootPane()->FindPaneByName("nul_all", true);
    res->SetAlpha(cnt);
    res->SetVisible(true);
}

// Fade the line out; at the end switch to mode 4.
void CKizunaLine::lineCountDown() {
    mFadeFrame -= 1.0f;
    if (mFadeFrame <= 0.0f) {
        mState = KIZUNA_LINE_STATE_CLOSED;
        mIdle = 1;
        mFadeFrame = 0.0f;
    }
    int cnt = 255.0f * (mFadeFrame / 5.0f);
    nw4r::lyt::Pane* res =
        (mpLayout)->GetRootPane()->FindPaneByName("nul_all", true);
    res->SetAlpha(cnt);
}

// Adds up to 16 faces in a frame. True when all are there.
bool CKizunaLine::buildKizEntryPanes() {
    BdatHeader* table = ::cf::CfBdat::getFldNpcList();
    u16 count = CBdat::getMaxRow(table) - 100;
    bool late = getGameFlag(FLAG_SCENARIO) >= 0x155;

    for (u32 i = 0; i < 16; i++, sKizRowCursor++) {
        if (sKizRowCursor >= count) {
            return true;
        }
        u16 id = sKizRowCursor + 101;
        u16 skipId = mShowAll ? 0 : cf::CtrlObjectParamWork::getLastTalkNpc();
        if (skipId == id) {
            continue;
        }

        bool darken = false;
        if (late && id == 778) {
            darken = getGameFlag(FLAG_QUEST + 811) < QUEST_STATE_FINISHED_A;
        }
        if (getGameFlag(BdatGetU16Direct(table, "rlt_meet", id) + FLAG_NPC_MEET) == 0) {
            continue;
        }
        char* face = BdatGetPtrDirect(table, "rlt_face", id);
        if (strcmp(face, "") == 0) {
            continue;
        }
        char* texName = MakeTplNameSysFile(BdatGetU16Direct(table, "rlt_texture", id));
        void* res = mFaceArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr);
        if (res == nullptr) {
            continue;
        }
        TPLPalette* pal = static_cast<TPLPalette*>(res);

        nw4r::lyt::Picture* pic =
            new (CLibLayout::getAllocHandle()) nw4r::lyt::Picture(nw4r::lyt::TexMap(pal, 0));
        pic->SetScale(nw4r::math::VEC2(0.5f, 0.5f));
        char name[32];
        sprintf(name, "%s", face);
        pic->SetName(name);
        s16 x = BdatGetS16Direct(table, "rlt_posX", id);
        s16 y = BdatGetS16Direct(table, "rlt_posY", id);
        pic->SetTranslate(nw4r::math::VEC3(x, y, 0.0f));
        pic->SetVisible(true);
        mpLayout->GetRootPane()->FindPaneByName("face_icon", true)->AppendChild(pic);
        if (darken) {
            PaneSetVtxColorAll(pic, 0x777777ff);
        } else if (getGameFlag(FLAG_SCENARIO) >= 0x167) {
            u8 sex = getNpcSex(id);
            if (sex == 2 || sex == 3) {
                PaneSetVtxColorAll(pic, 0x777777ff);
            }
        }
    }
    return false;
}

// Adds up to 16 lines in a frame, each with the picture for its state. True when all are there.
bool CKizunaLine::revealKizEntries() {
    char* label;
    BdatHeader* table = CBdat::getInstance()->getFP("JNL_relatelist");
    u16 count = CBdat::getMaxRow(table);

    for (u32 i = 0; i < 16; i++) {
        if (sKizRevealCursor >= count) {
            return true;
        }
        u16 id = sKizRevealCursor + 1;
        char* rowName = BdatGetPtrDirect(table, "pain1", id);
        nw4r::lyt::Pane* linePane = mpLayout->GetRootPane()->FindPaneByName(rowName, true);
        u8 state = getGameFlag(id + FLAG_RELATE);
        if (linePane != nullptr) {
            linePane->SetVisible(state != 0);
        }
        if (state == 0) {
            sKizRevealCursor++;
            continue;
        }

        char texName[32];
        switch (state) {
        case 1:
            label = BdatGetPtrDirect(table, "pain_txt1", id);
            if (strcmp(label, "txt_relate07") == 0) {
                sprintf(texName, "mf40_kiz_000line_e00.tpl");
            } else if (strcmp(label, "txt_relate13") == 0) {
                sprintf(texName, "mf40_kiz_000line_e00.tpl");
            } else if (strcmp(label, "txt_relate05") == 0) {
                sprintf(texName, "mf40_kiz_018line_e00.tpl");
            } else if (strcmp(label, "txt_relate03") == 0) {
                sprintf(texName, "mf40_kiz_045line_e00.tpl");
            } else if (strcmp(label, "txt_relate16") == 0) {
                sprintf(texName, "mf40_kiz_045line_e00.tpl");
            } else if (strcmp(label, "txt_relate01") == 0) {
                sprintf(texName, "mf40_kiz_090line_e00.tpl");
            } else if (strcmp(label, "txt_relate02") == 0) {
                sprintf(texName, "mf40_kiz_135line_e00.tpl");
            } else if (strcmp(label, "txt_relate15") == 0) {
                sprintf(texName, "mf40_kiz_135line_e00.tpl");
            } else if (strcmp(label, "txt_relate04") == 0) {
                sprintf(texName, "mf40_kiz_162line_e00.tpl");
            } else {
                sprintf(texName, "none");
            }
            break;
        case 2:
            label = BdatGetPtrDirect(table, "pain_txt1", id);
            if (strcmp(label, "txt_relate07") == 0) {
                sprintf(texName, "mf40_kiz_000line_d00.tpl");
            } else if (strcmp(label, "txt_relate13") == 0) {
                sprintf(texName, "mf40_kiz_000line_d00.tpl");
            } else if (strcmp(label, "txt_relate05") == 0) {
                sprintf(texName, "mf40_kiz_018line_d00.tpl");
            } else if (strcmp(label, "txt_relate03") == 0) {
                sprintf(texName, "mf40_kiz_045line_d00.tpl");
            } else if (strcmp(label, "txt_relate16") == 0) {
                sprintf(texName, "mf40_kiz_045line_d00.tpl");
            } else if (strcmp(label, "txt_relate01") == 0) {
                sprintf(texName, "mf40_kiz_090line_d00.tpl");
            } else if (strcmp(label, "txt_relate02") == 0) {
                sprintf(texName, "mf40_kiz_135line_d00.tpl");
            } else if (strcmp(label, "txt_relate15") == 0) {
                sprintf(texName, "mf40_kiz_135line_d00.tpl");
            } else if (strcmp(label, "txt_relate04") == 0) {
                sprintf(texName, "mf40_kiz_162line_d00.tpl");
            } else {
                sprintf(texName, "none");
            }
            break;
        case 3:
            label = BdatGetPtrDirect(table, "pain_txt1", id);
            if (strcmp(label, "txt_relate07") == 0) {
                sprintf(texName, "mf40_kiz_000line_c00.tpl");
            } else if (strcmp(label, "txt_relate13") == 0) {
                sprintf(texName, "mf40_kiz_000line_c00.tpl");
            } else if (strcmp(label, "txt_relate05") == 0) {
                sprintf(texName, "mf40_kiz_018line_c00.tpl");
            } else if (strcmp(label, "txt_relate03") == 0) {
                sprintf(texName, "mf40_kiz_045line_c00.tpl");
            } else if (strcmp(label, "txt_relate16") == 0) {
                sprintf(texName, "mf40_kiz_045line_c00.tpl");
            } else if (strcmp(label, "txt_relate01") == 0) {
                sprintf(texName, "mf40_kiz_090line_c00.tpl");
            } else if (strcmp(label, "txt_relate02") == 0) {
                sprintf(texName, "mf40_kiz_135line_c00.tpl");
            } else if (strcmp(label, "txt_relate15") == 0) {
                sprintf(texName, "mf40_kiz_135line_c00.tpl");
            } else if (strcmp(label, "txt_relate04") == 0) {
                sprintf(texName, "mf40_kiz_162line_c00.tpl");
            } else {
                sprintf(texName, "none");
            }
            break;
        case 4:
            label = BdatGetPtrDirect(table, "pain_txt1", id);
            if (strcmp(label, "txt_relate07") == 0) {
                sprintf(texName, "mf40_kiz_000line_b00.tpl");
            } else if (strcmp(label, "txt_relate13") == 0) {
                sprintf(texName, "mf40_kiz_000line_b00.tpl");
            } else if (strcmp(label, "txt_relate05") == 0) {
                sprintf(texName, "mf40_kiz_018line_b00.tpl");
            } else if (strcmp(label, "txt_relate03") == 0) {
                sprintf(texName, "mf40_kiz_045line_b00.tpl");
            } else if (strcmp(label, "txt_relate16") == 0) {
                sprintf(texName, "mf40_kiz_045line_b00.tpl");
            } else if (strcmp(label, "txt_relate01") == 0) {
                sprintf(texName, "mf40_kiz_090line_b00.tpl");
            } else if (strcmp(label, "txt_relate02") == 0) {
                sprintf(texName, "mf40_kiz_135line_b00.tpl");
            } else if (strcmp(label, "txt_relate15") == 0) {
                sprintf(texName, "mf40_kiz_135line_b00.tpl");
            } else if (strcmp(label, "txt_relate04") == 0) {
                sprintf(texName, "mf40_kiz_162line_b00.tpl");
            } else {
                sprintf(texName, "none");
            }
            break;
        case 5:
            label = BdatGetPtrDirect(table, "pain_txt1", id);
            if (strcmp(label, "txt_relate07") == 0) {
                sprintf(texName, "mf40_kiz_000line_a00.tpl");
            } else if (strcmp(label, "txt_relate13") == 0) {
                sprintf(texName, "mf40_kiz_000line_a00.tpl");
            } else if (strcmp(label, "txt_relate05") == 0) {
                sprintf(texName, "mf40_kiz_018line_a00.tpl");
            } else if (strcmp(label, "txt_relate03") == 0) {
                sprintf(texName, "mf40_kiz_045line_a00.tpl");
            } else if (strcmp(label, "txt_relate16") == 0) {
                sprintf(texName, "mf40_kiz_045line_a00.tpl");
            } else if (strcmp(label, "txt_relate01") == 0) {
                sprintf(texName, "mf40_kiz_090line_a00.tpl");
            } else if (strcmp(label, "txt_relate02") == 0) {
                sprintf(texName, "mf40_kiz_135line_a00.tpl");
            } else if (strcmp(label, "txt_relate15") == 0) {
                sprintf(texName, "mf40_kiz_135line_a00.tpl");
            } else if (strcmp(label, "txt_relate04") == 0) {
                sprintf(texName, "mf40_kiz_162line_a00.tpl");
            } else {
                sprintf(texName, "none");
            }
            break;
        }

        if (linePane != nullptr) {
            TPLPalette* pal = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
            if (pal != nullptr) {
                PaneSetTexPalette(linePane, pal);
            }
        }
        sKizRevealCursor++;
    }
    return false;
}

// Number of the character with this face picture, or 0 when the player has not met him.
u16 CKizunaLine::findKizByName(const char* name) {
    BdatHeader* npcTable = ::cf::CfBdat::getFldNpcList();
    u16 count = CBdat::getMaxRow(npcTable);
    for (u16 id = 1; id <= count; id++) {
        if (strcmp(BdatGetPtrDirect(npcTable, "rlt_face", id),
                   name) == 0 &&
            getGameFlag(BdatGetU16Direct(npcTable, "rlt_meet",
                                                       id) + FLAG_NPC_MEET) != 0) {
            return id;
        }
    }
    return 0;
}

// Begin highlighting the relation lines of the selected kizuna.
void CKizunaLine::lineStartSelect() {
    if (mNpcId != 0) {
        mSelectState = KIZUNA_SELECT_DIM;
        mSelectNpcId = mNpcId;
        mSelectFrame = 0.0f;
    }
}

void CKizunaLine::lineTickSelIn() {
    mSelectFrame += 1.0f;
    if (mSelectFrame >= 17.0f) {
        mSelectState = KIZUNA_SELECT_LIT;
        mSelectFrame = 0.0f;
        rewriteKizEntryText(1);
    }
    if (mNpcId == 0) {
        mSelectState = KIZUNA_SELECT_END;
        rewriteKizEntryText(0);
    }
}

void CKizunaLine::lineTickSelOut() {
    mSelectFrame += 1.0f;
    if (mSelectFrame >= 9.0f) {
        mSelectState = KIZUNA_SELECT_DIM;
        mSelectFrame = 0.0f;
        rewriteKizEntryText(0);
    }
    if (mNpcId == 0) {
        mSelectState = KIZUNA_SELECT_END;
        rewriteKizEntryText(0);
    }
}

void CKizunaLine::lineClearSelect() {
    mSelectState = KIZUNA_SELECT_NONE;
    mSelectNpcId = 0;
    mSelectFrame = 0.0f;
}

// Changes the pictures of the lines of the selected character; `frame` is 0 or 1.
void CKizunaLine::rewriteKizEntryText(u32 frame) {
    if (mSelectNpcId == 0) {
        return;
    }
    if (frame > 1) {
        return;
    }

    char* curName = BdatGetPtrDirect(::cf::CfBdat::getFldNpcList(), "rlt_face", mSelectNpcId);
    KizName nameCur;
    copyKizTag3(nameCur.text, curName);

    BdatHeader* table = CBdat::getFP("JNL_relatelist");
    u16 count = CBdat::getMaxRow(table);
    for (u16 i = 1; i <= count; i++) {
        char* rowName = BdatGetPtrDirect(table, "pain1", i);
        KizName nameRow;
        copyKizTag3(nameRow.text, rowName);
        KizName nameRowAlt;
        copyKizTag3(nameRowAlt.text, rowName + 3);
        if (nameCur.word != nameRow.word && nameCur.word != nameRowAlt.word) {
            continue;
        }

        nw4r::lyt::Pane* curPane = mpLayout->GetRootPane()->FindPaneByName(curName, true);
        nw4r::lyt::Pane* linePane = mpLayout->GetRootPane()->FindPaneByName(rowName, true);
        if (curPane == nullptr || linePane == nullptr) {
            continue;
        }
        u8 state = getGameFlag(i + FLAG_RELATE);
        if (state == 0) {
            continue;
        }

        char texName[32];
        char* label;
        switch (state) {
        case 1:
            label = BdatGetPtrDirect(table, "pain_txt1", i);
            if (strcmp(label, "txt_relate07") == 0) {
                sprintf(texName, "mf40_kiz_000line_e%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate13") == 0) {
                sprintf(texName, "mf40_kiz_000line_e%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate05") == 0) {
                sprintf(texName, "mf40_kiz_018line_e%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate03") == 0) {
                sprintf(texName, "mf40_kiz_045line_e%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate16") == 0) {
                sprintf(texName, "mf40_kiz_045line_e%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate01") == 0) {
                sprintf(texName, "mf40_kiz_090line_e%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate02") == 0) {
                sprintf(texName, "mf40_kiz_135line_e%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate15") == 0) {
                sprintf(texName, "mf40_kiz_135line_e%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate04") == 0) {
                sprintf(texName, "mf40_kiz_162line_e%02d.tpl", frame);
            }
            break;
        case 2:
            label = BdatGetPtrDirect(table, "pain_txt1", i);
            if (strcmp(label, "txt_relate07") == 0) {
                sprintf(texName, "mf40_kiz_000line_d%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate13") == 0) {
                sprintf(texName, "mf40_kiz_000line_d%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate05") == 0) {
                sprintf(texName, "mf40_kiz_018line_d%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate03") == 0) {
                sprintf(texName, "mf40_kiz_045line_d%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate16") == 0) {
                sprintf(texName, "mf40_kiz_045line_d%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate01") == 0) {
                sprintf(texName, "mf40_kiz_090line_d%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate02") == 0) {
                sprintf(texName, "mf40_kiz_135line_d%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate15") == 0) {
                sprintf(texName, "mf40_kiz_135line_d%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate04") == 0) {
                sprintf(texName, "mf40_kiz_162line_d%02d.tpl", frame);
            }
            break;
        case 3:
            label = BdatGetPtrDirect(table, "pain_txt1", i);
            if (strcmp(label, "txt_relate07") == 0) {
                sprintf(texName, "mf40_kiz_000line_c%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate13") == 0) {
                sprintf(texName, "mf40_kiz_000line_c%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate05") == 0) {
                sprintf(texName, "mf40_kiz_018line_c%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate03") == 0) {
                sprintf(texName, "mf40_kiz_045line_c%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate16") == 0) {
                sprintf(texName, "mf40_kiz_045line_c%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate01") == 0) {
                sprintf(texName, "mf40_kiz_090line_c%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate02") == 0) {
                sprintf(texName, "mf40_kiz_135line_c%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate15") == 0) {
                sprintf(texName, "mf40_kiz_135line_c%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate04") == 0) {
                sprintf(texName, "mf40_kiz_162line_c%02d.tpl", frame);
            }
            break;
        case 4:
            label = BdatGetPtrDirect(table, "pain_txt1", i);
            if (strcmp(label, "txt_relate07") == 0) {
                sprintf(texName, "mf40_kiz_000line_b%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate13") == 0) {
                sprintf(texName, "mf40_kiz_000line_b%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate05") == 0) {
                sprintf(texName, "mf40_kiz_018line_b%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate03") == 0) {
                sprintf(texName, "mf40_kiz_045line_b%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate16") == 0) {
                sprintf(texName, "mf40_kiz_045line_b%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate01") == 0) {
                sprintf(texName, "mf40_kiz_090line_b%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate02") == 0) {
                sprintf(texName, "mf40_kiz_135line_b%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate15") == 0) {
                sprintf(texName, "mf40_kiz_135line_b%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate04") == 0) {
                sprintf(texName, "mf40_kiz_162line_b%02d.tpl", frame);
            }
            break;
        case 5:
            label = BdatGetPtrDirect(table, "pain_txt1", i);
            if (strcmp(label, "txt_relate07") == 0) {
                sprintf(texName, "mf40_kiz_000line_a%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate13") == 0) {
                sprintf(texName, "mf40_kiz_000line_a%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate05") == 0) {
                sprintf(texName, "mf40_kiz_018line_a%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate03") == 0) {
                sprintf(texName, "mf40_kiz_045line_a%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate16") == 0) {
                sprintf(texName, "mf40_kiz_045line_a%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate01") == 0) {
                sprintf(texName, "mf40_kiz_090line_a%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate02") == 0) {
                sprintf(texName, "mf40_kiz_135line_a%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate15") == 0) {
                sprintf(texName, "mf40_kiz_135line_a%02d.tpl", frame);
            } else if (strcmp(label, "txt_relate04") == 0) {
                sprintf(texName, "mf40_kiz_162line_a%02d.tpl", frame);
            }
            break;
        }

        if (linePane != nullptr) {
            TPLPalette* pal = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
            if (pal != nullptr) {
                PaneSetTexPalette(linePane, pal);
            }
        }
    }
}

void copyKizTag3(char* dst, const char* src) {
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = 0;
}

CKizunaInfo::CKizunaInfo(nw4r::lyt::ArcResourceAccessor* accessor) {
    mArcResAcc = accessor;
    mpLayout = nullptr;
    mAnimIn = nullptr;
    mAnimInfoIn = nullptr;
    mState = KIZUNA_INFO_STATE_CLOSED;
    mIdle = 1;
    mHalfDone = 1;
    mNpcId = 0;
}

CKizunaInfo::~CKizunaInfo() {}

// Builds the information window, empty at first.
void CKizunaInfo::buildInfoLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf40_kiz_win.brlyt");
    bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc, "mf40_kiz_win_in.brlan");
    bindLayoutAnimTransform(mpLayout, &mAnimInfoIn, mArcResAcc, "mf40_kiz_win_info_in.brlan");
    nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
    const nw4r::ut::Font* font =
        CDeviceFont::getFontInfo(1)->getFont();
    ApplyFontToTxtPanes(rootPane, font);
    nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
    setLayoutTextBoxFont(mpLayout, "txt_info03_00", battleFont02);
    setLayoutTextBoxFont(mpLayout, "txt_info03_02", battleFont02);
    setLayoutTextBoxFont(mpLayout, "txt_info03_03", battleFont02);
    setLayoutTextBoxFont(mpLayout, "txt_info06_00", battleFont02);
    mpLayout->UnbindAllAnimation();
    LayoutSetTextBoxFmtValue(mpLayout, "txt_tit01",
                  BdatTouchStringCell("MNU_relate", "name", 0xb), nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_tit02",
                  BdatTouchStringCell("MNU_relate", "name", 0xc), nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_tit03",
                  BdatTouchStringCell("MNU_relate", "name", 0xd), nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_tit04",
                  BdatTouchStringCell("MNU_relate", "name", 0xe), nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_tit05",
                  BdatTouchStringCell("MNU_relate", "name", 0xf), nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_tit06",
                  BdatTouchStringCell("MNU_relate", "name", 0x10), nullptr);
    mNpcId = 0xFFFF;
    refreshKizLineDisplay(0);
}

// Per-frame update: run the handler for the current mode, then step the layout.
void CKizunaInfo::tickInfoMode() {
    if (mpLayout) {
        switch (mState) {
        case KIZUNA_INFO_STATE_OPENING:
            infoAnimToMode2();
            break;
        case KIZUNA_INFO_STATE_OPENING_INFO:
            infoAnimToMode3();
            break;
        case KIZUNA_INFO_STATE_CLOSING_INFO:
            infoAnimToMode5();
            break;
        case KIZUNA_INFO_STATE_CLOSING:
            infoAnimToMode0();
            break;
        }
        mpLayout->Animate(0);
    }
}

void CKizunaInfo::releaseInfoChild() {
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
}

// Play the window-in animation (mode 1).
void CKizunaInfo::infoEnterMode1() {
    mState = KIZUNA_INFO_STATE_OPENING;
    mIdle = 0;
    mHalfDone = 0;
    mpLayout->BindAnimation(mAnimIn);
    mpLayout->SetAnimationEnable(mAnimIn, true);
}

// Play the info-in animation backwards (mode 4).
void CKizunaInfo::infoEnterMode4() {
    mState = KIZUNA_INFO_STATE_CLOSING_INFO;
    mIdle = 0;
    mHalfDone = 0;
    mpLayout->BindAnimation(mAnimInfoIn);
    mpLayout->SetAnimationEnable(mAnimInfoIn, true);
}

// Shows a character in the information window; 0 empties it.
void CKizunaInfo::refreshKizLineDisplay(u16 v) {
    if (mNpcId == v) {
        return;
    }
    mNpcId = v;
    if (v == 0) {
        // Reset path: blank all ten text panes with the shared empty string.
        LayoutSetTextBoxFmtValue(mpLayout, "txt_info07", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_info01", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_info04", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_info05", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_info06_00", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_info06_01", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_info02", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_info03_00", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_info03_03", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_info03_02", "", nullptr);
        mpLayout->GetRootPane()->FindPaneByName("pic_npcicon", true)->SetVisible(false);
        return;
    }

    BdatHeader* npcTable = ::cf::CfBdat::getFldNpcList();

    // The frame of the face depends on the town of the character.
    u16 progRow = BdatGetU16Direct(npcTable, "rlt_lnd", v);
    u8 colIdx = BdatGetU8ByTableKey("landmarklist", "mapID", progRow);
    int rank = getMapTown(colIdx);
    TPLPalette* texName = nullptr;
    switch (rank) {
    case 1:
        texName = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com12_face_area01.tpl",
            nullptr));
        break;
    case 2:
        texName = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com12_face_area02.tpl",
            nullptr));
        break;
    case 3:
        texName = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com12_face_area03.tpl",
            nullptr));
        break;
    case 4:
        texName = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com12_face_area04.tpl",
            nullptr));
        break;
    case 5:
        texName = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com12_face_area05.tpl",
            nullptr));
        break;
    }
    if (texName != nullptr) {
        // Bind the color texture and show the tinted root pane.
        PaneSetTexPaletteByName(mpLayout, "pic_npcicon", texName);
        mpLayout->GetRootPane()->FindPaneByName("pic_npcicon", true)->SetVisible(true);
    }

    // Progress color name for this save column and the kizuna's own color.
    LayoutSetTextBoxFmtValue(mpLayout, "txt_info07",
                  BdatGetPtrDirect(::cf::CfBdat::getFldMapList(), "name", colIdx), nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_info01",
                  BdatGetPtrDirect(npcTable, "name", v), nullptr);

    char* label;
    // The label has a form for each sex.
    switch (getNpcSex(v)) {
    case 0:
        label = BdatTouchStringCell("MNU_relate", "name", 0x16);
        break;
    case 1:
        label = BdatTouchStringCell("MNU_relate", "name", 0x17);
        break;
    case 2:
        label = BdatTouchStringCell("MNU_relate", "name", 0x18);
        break;
    case 3:
        label = BdatTouchStringCell("MNU_relate", "name", 0x19);
        break;
    case 4:
        label = BdatTouchStringCell("MNU_relate", "name", 0x1a);
        break;
    case 5:
        label = BdatTouchStringCell("MNU_relate", "name", 0x1b);
        break;
    case 6:
        label = BdatTouchStringCell("MNU_relate", "name", 0x1c);
        break;
    case 7:
        label = BdatTouchStringCell("MNU_relate", "name", 0x1d);
        break;
    case 8:
        label = BdatTouchStringCell("MNU_relate", "name", 0x1e);
        break;
    case 9:
        label = BdatTouchStringCell("MNU_relate", "name", 0x18);
        break;
    case 10:
        label = BdatTouchStringCell("MNU_relate", "name", 0x19);
        break;
    default:
        label = BdatTouchStringCell("MNU_relate", "name", 0x16);
        break;
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_info04", label, nullptr);

    // Heart-level icon name from the heart-state table (0 hides the icon).
    switch ((u8)getNpcRace(v)) {
    case 0:
        label = nullptr;
        break;
    case 1:
        label = BdatTouchStringCell("MNU_relate", "name", 0x20);
        break;
    case 2:
        label = BdatTouchStringCell("MNU_relate", "name", 0x21);
        break;
    case 3:
        label = BdatTouchStringCell("MNU_relate", "name", 0x22);
        break;
    case 4:
        label = BdatTouchStringCell("MNU_relate", "name", 0x23);
        break;
    case 5:
        label = BdatTouchStringCell("MNU_relate", "name", 0x24);
        break;
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_info05", label, nullptr);

    // Encounter counter, both names, formatted "current/max" heart counts.
    u16 age = BdatGetU16Direct(npcTable, "rlt_age", v);
    setLayoutTextBoxNumber(mpLayout, "txt_info06_00", age);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_info06_01",
                  BdatTouchStringCell("MNU_relate", "name", 0x15), nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_info02",
                  BdatGetPtrDirect(npcTable, "rlt_job", v), nullptr);
    u8 heartsCur = BdatGetU8Direct(npcTable, "range_s", v);
    u8 heartsMax = BdatGetU8Direct(npcTable, "range_e", v);
    char buf[8];
    sprintf(buf, "%02d:00", heartsCur);
    LayoutSetTextBoxText(mpLayout, "txt_info03_00", buf, nullptr);
    sprintf(buf, "%02d:00", heartsMax);
    LayoutSetTextBoxText(mpLayout, "txt_info03_03", buf, nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_info03_02",
                  BdatTouchStringCell("MNU_relate", "name", 0x14), nullptr);
}

// Mode 1: when the window-in animation ends, switch to the info-in animation (mode 2).
void CKizunaInfo::infoAnimToMode2() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mState = KIZUNA_INFO_STATE_OPENING_INFO;
        mHalfDone = 1;
        mpLayout->Animate(0);
        mpLayout->UnbindAnimation(mAnimIn);
        mpLayout->BindAnimation(mAnimInfoIn);
        mpLayout->SetAnimationEnable(mAnimInfoIn, true);
    }
}

void CKizunaInfo::infoAnimToMode3() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) != 0) {
        // anim reached its last frame: switch to mode 3, publish via the child.
        mState = KIZUNA_INFO_STATE_OPEN;
        mIdle = 1;
        mpLayout->Animate(0);
        mpLayout->UnbindAnimation(mAnimInfoIn);
    }
}

// Mode 4: when the info-in rewind ends, rewind the window-in animation (mode 5).
void CKizunaInfo::infoAnimToMode5() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        // anim reached its last frame: switch to mode 5, publish via the child.
        mState = KIZUNA_INFO_STATE_CLOSING;
        mHalfDone = 1;
        mpLayout->Animate(0);
        mpLayout->UnbindAnimation(mAnimInfoIn);
        mpLayout->BindAnimation(mAnimIn);
        mpLayout->SetAnimationEnable(mAnimIn, true);
    }
}

// Mode 5: when the window-in rewind ends, the window is closed (mode 0).
void CKizunaInfo::infoAnimToMode0() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mState = KIZUNA_INFO_STATE_CLOSED;
        mIdle = 1;
        mpLayout->Animate(0);
        mpLayout->Animate(0);
        mpLayout->UnbindAnimation(mAnimIn);
    }
}

CKizunagram::CKizunagram(int showAll)
    : mArcFile(nullptr), mFaceFile(nullptr), mArcResAcc(nullptr), mFaceArcResAcc(nullptr),
      mLoaded(0), mState(KIZUNAGRAM_STATE_CLOSED), mMoveState(KIZUNAGRAM_MOVE_FREE), mReady(0), mIdle(1),
      mMoveStepX(0.0f), mMoveStepY(0.0f), mMoveFrames(0.0f),
      mInfo(nullptr), mLine(nullptr, nullptr, 0), mCur(nullptr), mRadar(nullptr) {
    fieldDC = 0;
    mShowInfo = 1;
    mShowAll = showAll;
}

CKizunagram::~CKizunagram() {}

// Load both archives; OnFileEvent receives the completions.
void CKizunagram::loadKizBindFiles() {
    CFileHandle* faceHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                            "menu/jp/tpl/KizunaFaceData.arc",
                                            this, 0, 0);
    mFaceFile = faceHandle;
    CDeviceFile::setHandleOptimalAlloc(faceHandle);
    CFileHandle* arcHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                            "menu/jp/Kizunagram.arc",
                                            this, 0, 0);
    mArcFile = arcHandle;
    CDeviceFile::setHandleOptimalAlloc(arcHandle);
}

void CKizunagram::tickKizMain() {
    switch (mState) {
    case KIZUNAGRAM_STATE_OPENING_INFO:
        tryKizMode2();
        break;
    case KIZUNAGRAM_STATE_OPENING_LINE:
        tryKizMode3();
        break;
    case KIZUNAGRAM_STATE_CLOSING_INFO:
        tryKizMode5();
        break;
    case KIZUNAGRAM_STATE_CLOSING_LINE:
        tryKizIdle();
        break;
    case KIZUNAGRAM_STATE_MOVING:
        tickKizLine();
        break;
    }
    mInfo.tickInfoMode();
    mLine.tickLineState();
    mCur.tickCurAnim();
    mRadar.layoutKizLinePanes();
}

// Draw the line layout, then (while open in modes 3/6) the info window, cursor and radar.
void CKizunagram::drawKizLayouts(nw4r::lyt::DrawInfo* drawInfo) {
    if (mLine.mpLayout != nullptr) {
        drawLayout(mLine.mpLayout, drawInfo, 0, 1);
    }
    if (mLoaded != 0) {
        if (mState == KIZUNAGRAM_STATE_OPEN || mState == KIZUNAGRAM_STATE_MOVING) {
            if (mShowInfo != 0 && mLine.mNpcId != 0 && mInfo.mpLayout != nullptr) {
                drawLayout(mInfo.mpLayout, drawInfo, 0, 1);
            }
            if (mCur.mpLayout != nullptr) {
                drawLayout(mCur.mpLayout, drawInfo, 0, 1);
            }
            if (mRadar.mpLayout != nullptr) {
                drawLayout(mRadar.mpLayout, drawInfo, 0, 1);
            }
        }
    }
}

// Release both file handles, every child layout, both accessors and both heaps.
void CKizunagram::teardownKizuna() {
    closeFileHandle(&mArcFile);
    closeFileHandle(&mFaceFile);
    mLoaded = 0;
    mInfo.releaseInfoChild();
    mLine.freeLinePanes();
    mCur.releaseCurChild();
    mRadar.releaseRadarChild();
    releaseArcResourceAccessor(mArcResAcc);
    releaseArcResourceAccessor(mFaceArcResAcc);
    mMemRegion.deleteRegion();
    mFaceMemRegion.deleteRegion();
}

int CKizunagram::kizChartReady() {
    if (mLine.mReady != 0) {
        return mReady;
    } else {
        return 0;
    }
}

int CKizunagram::kizChartOpen() {
    if (mInfo.mIdle == 0)
        return 0;
    if (mLine.mIdle == 0)
        return 0;
    if (mCur.mIdle != 0)
        return mIdle;
    return 0;
}
void CKizunagram::kizStartChart() {
    if (mState != KIZUNAGRAM_STATE_CLOSED) return;
    mState = KIZUNAGRAM_STATE_OPENING_INFO;
    mIdle = 0;
    mLoaded = 1;
    mInfo.infoEnterMode1();
}

// Close the chart from mode 3 (mode 4), optionally with a sound.
void CKizunagram::kizCloseChart(int playSound) {
    if (mState == KIZUNAGRAM_STATE_OPEN) {
        // switch to mode 4, reset the sub-flag, re-publish all children.
        mState = KIZUNAGRAM_STATE_CLOSING_INFO;
        mIdle = 0;
        mInfo.infoEnterMode4();
        mLine.lineEnterMode3();
        mCur.setCurPanePhase(0xff);
        if (playSound != 0) {
            playUISound(6);
        }
    }
}

void CKizunagram::kizOpenWinNop() {}

// Cursor steps: move the marker 20 units, then refresh the selection.
void CKizunagram::kizCursorDir1() {
    mLine.placeKizMarker(nw4r::math::VEC3(0.0f, -20.0f, 0.0f));
    mLine.tickKizMarker();
    mMoveState = KIZUNAGRAM_MOVE_FREE;
    mCur.setCurPanePhase(0);
    mInfo.refreshKizLineDisplay(mLine.mNpcId);
    mLine.refreshKizEntryPanes();
}

void CKizunagram::kizCursorDir2() {
    mLine.placeKizMarker(nw4r::math::VEC3(0.0f, 20.0f, 0.0f));
    mLine.tickKizMarker();
    mMoveState = KIZUNAGRAM_MOVE_FREE;
    mCur.setCurPanePhase(0);
    mInfo.refreshKizLineDisplay(mLine.mNpcId);
    mLine.refreshKizEntryPanes();
}
void CKizunagram::kizCursorDir3() {
    mLine.placeKizMarker(nw4r::math::VEC3(20.0f, 0.0f, 0.0f));
    mLine.tickKizMarker();
    mMoveState = KIZUNAGRAM_MOVE_FREE;
    mCur.setCurPanePhase(0);
    mInfo.refreshKizLineDisplay(mLine.mNpcId);
    mLine.refreshKizEntryPanes();
}

void CKizunagram::kizCursorDir4() {
    mLine.placeKizMarker(nw4r::math::VEC3(-20.0f, 0.0f, 0.0f));
    mLine.tickKizMarker();
    mMoveState = KIZUNAGRAM_MOVE_FREE;
    mCur.setCurPanePhase(0);
    mInfo.refreshKizLineDisplay(mLine.mNpcId);
    mLine.refreshKizEntryPanes();
}

void CKizunagram::tickKizMove() {
    switch (mMoveState) {
    case KIZUNAGRAM_MOVE_FREE:
        return publishKizScaledVals();
    case KIZUNAGRAM_MOVE_SNAPPING:
        return slideKizDown();
    case KIZUNAGRAM_MOVE_SNAPPED:
        return tickCurByFlag();
    }
}
// Scales the lines, and the cursor with them.
void CKizunagram::kizCursorHoldA() {
    advanceAnimTransform(mLine.mAnimScale, 1.0f);
    mLine.mpLayout->Animate(0);
    nw4r::math::_VEC2 p = mLine.getLinePanePair();
    mCur.mpLayout->GetRootPane()->SetScale(static_cast<const nw4r::math::VEC2&>(p));
}

void CKizunagram::kizCursorHoldB() {
    AnimRewindFrame(mLine.mAnimScale, 1.0f);
    mLine.mpLayout->Animate(0);
    nw4r::math::_VEC2 p = mLine.getLinePanePair();
    mCur.mpLayout->GetRootPane()->SetScale(static_cast<const nw4r::math::VEC2&>(p));
}

int CKizunagram::kizChartBusy() { return 0; }

int CKizunagram::kizHasSelFlag() {
    return mLine.mOnPcBase;
}

// Status code for the marker snap state and the line scale animation.
u8 CKizunagram::kizChartStatus() {
    if (mLine.mOnPcBase != 0) {
        bool atZero = (0.0f == (mLine.mAnimScale)->GetFrame());
        if (atZero) {
            return 0x54;
        }
        bool finished = mLine.kizAnimAtEnd();
        return finished ? 0x55 : 0x53;
    } else {
        bool atZero = (0.0f == (mLine.mAnimScale)->GetFrame());
        if (atZero) {
            return 0x57;
        }
        bool finished = mLine.kizAnimAtEnd();
        return finished ? 0x58 : 0x56;
    }
}

void CKizunagram::kizToggleHelp() {
    mShowInfo = (mShowInfo ^ 1) != 0;
}
// Mode 1: once the window is in, fade the line in (mode 2).
void CKizunagram::tryKizMode2() {
    if (mInfo.mHalfDone != 0) {
        mState = KIZUNAGRAM_STATE_OPENING_LINE;
        mLine.lineEnterMode1();
    }
}
// Mode 2: once both are shown, the chart is open (mode 3).
void CKizunagram::tryKizMode3() {
    if (mInfo.mIdle == 0)
        return;
    if (mLine.mIdle == 0)
        return;
    mState = KIZUNAGRAM_STATE_OPEN;
    mIdle = 1;
    if (mLine.mOnPcBase != 0)
        mCur.setCurPanePhase(1);
    else
        mCur.setCurPanePhase(0);
}

void CKizunagram::tryKizMode5() {
    if (mInfo.mHalfDone != 0) {
        mState = KIZUNAGRAM_STATE_CLOSING_LINE;
    }
}

// Mode 5: once both are hidden, the chart is closed (mode 0).
void CKizunagram::tryKizIdle() {
    if (!mInfo.mIdle) return;
    if (!mLine.mIdle) return;
    mState = KIZUNAGRAM_STATE_CLOSED;
    mIdle = 1;
    mLoaded = 0;
}

// Mode 6: slide the marker by the step until the countdown ends, then return to mode 3.
void CKizunagram::tickKizLine() {
    mLine.placeKizMarker(nw4r::math::VEC3(mMoveStepX, mMoveStepY, 0.0f));
    mMoveFrames -= 1.0f;
    if (mMoveFrames <= 0.0f) {
        mState = KIZUNAGRAM_STATE_OPEN;
        mIdle = 1;
        mLine.tickKizMarker();
        mMoveState = KIZUNAGRAM_MOVE_FREE;
        mCur.setCurPanePhase(0);
        mInfo.refreshKizLineDisplay(mLine.mNpcId);
        mLine.refreshKizEntryPanes();
    }
}

// Move state 0: when the marker snapped, slide the rest of the way in three steps.
void CKizunagram::publishKizScaledVals() {
    if (mLine.tickKizMarker() != 0) {
        nw4r::math::VEC3 v = mLine.mSnapOffset;
        mMoveFrames = 3.0f;
        mMoveState = KIZUNAGRAM_MOVE_SNAPPING;
        mMoveStepX = v.x / 3.0f;
        mMoveStepY = v.y / 3.0f;
    }
}

// Move state 1: slide the marker one step; at the end refresh the selection.
void CKizunagram::slideKizDown() {
    mLine.placeKizMarker(nw4r::math::VEC3(mMoveStepX, mMoveStepY, 0.0f));
    mMoveFrames -= 1.0f;
    if (mMoveFrames <= 0.0f) {
        mMoveState = KIZUNAGRAM_MOVE_SNAPPED;
        mLine.tickKizMarker();
        mInfo.refreshKizLineDisplay(mLine.mNpcId);
        mLine.refreshKizEntryPanes();
    }
}

// Colours of the lines by rank.
CColorS10 kizLineTevColorRank01First(0x21, 0x1c, 0x15, 0x0);
CColorS10 kizLineTevColorRank01Second(0xb5, 0xb1, 0xab, 0xff);
CColorS10 kizLineTevColorRank2First(0x21, 0x1e, 0x15, 0x0);
CColorS10 kizLineTevColorRank2Second(0xb5, 0xb1, 0xab, 0xff);
CColorS10 kizLineTevColorRank3First(0x17, 0x21, 0x15, 0x0);
CColorS10 kizLineTevColorRank3Second(0xb3, 0xaf, 0x97, 0xff);
CColorS10 kizLineTevColorRank4First(0x1c, 0x24, 0x2d, 0x0);
CColorS10 kizLineTevColorRank4Second(0xb5, 0xb1, 0xab, 0xff);
CColorS10 kizLineTevColorRank5First(0x1c, 0x20, 0x31, 0x0);
CColorS10 kizLineTevColorRank5Second(0xb5, 0xb1, 0xab, 0xff);
CColorS10 kizLineTevColorRegion19First(0x1c, 0x2c, 0x1a, 0x0);
CColorS10 kizLineTevColorRegion19Second(0xe5, 0xea, 0xde, 0xff);
CColorS10 kizLineTevColorRegion1AFirst(0x21, 0x1e, 0x15, 0x0);
CColorS10 kizLineTevColorRegion1ASecond(0xb5, 0xb1, 0xab, 0xff);
u16 sKizRowCursor;
u16 sKizRevealCursor;

// Move state 2: show the cursor phase for the snap state.
void CKizunagram::tickCurByFlag() {
    if (mLine.mOnPcBase != 0) {
        mCur.setCurPanePhase(1);
    } else {
        mCur.setCurPanePhase(0);
    }
}

// Once both archives are attached, build a fresh line and hand its panes to the radar.
void CKizunagram::rebuildKizLine() {
    if (mArcResAcc == nullptr || mFaceArcResAcc == nullptr)
        return;
    mReady = 1;
    mLine = CKizunaLine(mArcResAcc, mFaceArcResAcc, mShowAll);
    mLine.buildKizLineLayout();
    mRadar.mScrollPane =
        mLine.mpLayout->GetRootPane()->FindPaneByName("nul_scroll", true);
    mRadar.mAllPane =
        mLine.mpLayout->GetRootPane()->FindPaneByName("nul_all", true);
}

// The first archive builds the chart, the second holds the faces.
bool CKizunagram::OnFileEvent(CEventFile* pEventFile) {
    if (mArcFile == pEventFile->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x40000,
                                 "CKizunagram", 0);
        CLayoutRegionScope host(&mMemRegion);
        u8* fileData = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(fileData, "arc");

        mInfo = CKizunaInfo(mArcResAcc);
        mInfo.buildInfoLayout();
        mCur = CKizunaCur(mArcResAcc);
        mCur.buildCurLayout();
        mCur.setCurPanePhase(0xFF);
        mRadar = CKizunaRadar(mArcResAcc);
        mRadar.buildRadarLayout();

        if (cf::CtrlObjectParamWork::getLastTalkNpc() == 0 || mShowAll != 0) {
            fieldDC = 4;
        }
        rebuildKizLine();
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    if (mFaceFile == pEventFile->mFileHandle) {
        mFaceMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x100,
                                 "CKizunagram_tex", 0);
        // The original uses the region of the first archive here too.
        CLayoutRegionScope host(&mMemRegion);
        u8* fileData = mFaceFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mFaceArcResAcc = CLibLayout::createArcResourceAccessor();
        mFaceArcResAcc->Attach(fileData, "arc");
        rebuildKizLine();
        mFaceFile = nullptr;
        mFaceMemRegion.validateHeap();
        return true;
    }
    return false;
}
