
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/CKizunagram.hpp"
#include "kyoshin/CTitle.hpp"  // setGXColorS10 (canonical C++ declaration)
#include "kyoshin/code_80135FDC.hpp"  // layout/anim/font helpers (extern "C" pre-mangled names)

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


CKizunaRadar::CKizunaRadar(nw4r::lyt::ArcResourceAccessor* arg)
    : mArg(arg), mField08(0), mField0C(0), mField10(0) {}

CKizunaRadar::~CKizunaRadar() {}


// Build the radar layout and remember the base size of its window pane.
void CKizunaRadar::buildRadarLayout() {
    buildLayout(&mField08, mArg, "mf40_kiz_rdr.brlyt");
    nw4r::lyt::Pane* res =
        mField08->GetRootPane()->FindPaneByName("win_rdr01", true);
    mField14 = res->GetSize();
}

// Size the radar window by (2 - line scale), then place it at the negated line
// scroll position scaled into the radar frame, and step the layout.
void CKizunaRadar::layoutKizLinePanes() {
    if (mField08 != 0) {
        if (mField10 != 0) {
            nw4r::math::VEC2 sc = mField10->GetScale();
            f32 sx = 2.0f - sc.x;
            f32 sy = 2.0f - sc.y;
            nw4r::lyt::Size tmp = mField14;
            tmp.width *= sx;
            tmp.height *= sy;
            nw4r::lyt::Pane* pane = mField08->GetRootPane()->FindPaneByName(
                "win_rdr01", 1);
            pane->SetSize(tmp);
        }
        if (mField0C != 0) {
            nw4r::lyt::Pane* c = mField0C;
            nw4r::math::VEC3 tr = c->GetTranslate();
            tr.x *= -1.0f;
            tr.y *= -1.0f;
            nw4r::lyt::Pane* paneA = mField08->GetRootPane()->FindPaneByName(
                "win_rdr01", 1);
            nw4r::lyt::Size sa = paneA->GetSize();
            nw4r::lyt::Pane* paneB = mField08->GetRootPane()->FindPaneByName(
                "win_rdr00", 1);
            nw4r::lyt::Size sb = paneB->GetSize();
            nw4r::lyt::Size sc2 = c->GetSize();
            sb.width -= sa.width;
            sb.height -= sa.height;
            f32 rx = sb.width / sc2.width;
            f32 ry = sb.height / sc2.height;
            tr.x *= rx;
            tr.y *= ry;
            nw4r::lyt::Pane* paneC = mField08->GetRootPane()->FindPaneByName(
                "win_rdr01", 1);
            paneC->SetTranslate(tr);
        }
        mField08->Animate(0);
    }
}

void CKizunaRadar::releaseRadarChild() {
    if (mField08 != 0) {
        delete mField08;
        mField08 = 0;
    }
}


CKizunaCur::CKizunaCur(nw4r::lyt::ArcResourceAccessor* accessor) {
    mArcResAcc = accessor;
    mField08 = 0;
    mField0C = 0;
    mField10 = 0;
    mField11 = 1;
    mField12 = 0;
}

CKizunaCur::~CKizunaCur() {}


// Build the cursor layout and start its looping animation.
void CKizunaCur::buildCurLayout() {
    buildLayout(&mField08, mArcResAcc, "mf00_reg00_curs04.brlyt");
    bindLayoutAnimTransform(mField08, &mField0C, mArcResAcc, "mf00_reg00_curs04_roop.brlan");
    mField08->SetAnimationEnable(mField0C, true);
    mField08->Animate(0);
}

// Advance the loop animation (unless paused) and step the layout.
void CKizunaCur::tickCurAnim() {
    if (mField08) {
        if (mField10 == 0) {
            advanceAnimTransform(mField0C, 1.0f);
        }
        mField08->Animate(0);
    }
}

void CKizunaCur::releaseCurChild() {
    if (mField08 != 0) {
        delete mField08;
        mField08 = 0;
    }
}

// Show the cursor pane matching the phase (0xFF hides both).
void CKizunaCur::setCurPanePhase(u32 a) {
    const char* paneNames[2] = { "nul_curs02", "nul_curs03" };
    for (u8 i = 0; i < 2; i++) {
        nw4r::lyt::Pane* res =
            mField08->GetRootPane()->FindPaneByName(paneNames[i], true);
        setPaneVisible(res, (u32)(i == a));
    }
}

CKizunaLine::CKizunaLine(nw4r::lyt::ArcResourceAccessor* arg4, nw4r::lyt::ArcResourceAccessor* arg8, u8 arg3D) {
    field4 = arg4;
    field8 = arg8;
    field0C = 0;
    field10 = 0;
    field14 = 0;
    field15 = 1;
    field16 = 0;
    field17 = 0;
    field24 = 0;
    field26 = 0;
    field28 = 0.0f;
    field2C = 0.0f;
    field30 = 0.0f;
    field34 = 0;
    field36 = 0;
    field38 = 0.0f;
    field3C = 0;
    field3D = arg3D;
    field40 = 0.0f;
}

CKizunaLine::~CKizunaLine() {}

// (Re)build the kizuna-line layout, bind its animation and the device font, then
// either show the current kizuna (id != 0) or publish the idle marker position, and
// finally refresh every label/texture pane from the BDAT tables.
void CKizunaLine::buildKizLineLayout() {
    buildLayout(&field0C, field4, "mf40_kiz_line.brlyt");
    bindLayoutAnimTransform(field0C, &field10, field4, "mf40_kiz_line_scale1.brlan");

    // Bind the device font to the layout's root pane.
    nw4r::lyt::Pane* rootPane =
        (field0C)->GetRootPane();
    const nw4r::ut::Font* font = static_cast<IDeviceFontInfo*>(
        CDeviceFont::getFontInfo(1))->getFont();
    ApplyFontToTxtPanes(rootPane, font);

    field0C->SetAnimationEnable(field10, true);
    field0C->Animate(0);

    // Reset then hide the shared line pane.
    (field0C)->GetRootPane()->FindPaneByName("nul_all", true)
        ->SetAlpha(0);
    setPaneVisible(
        (field0C)->GetRootPane()->FindPaneByName("nul_all", true),
        0);

    // Region-dependent line color overrides.
    u8 lang = (u8)gCurFldMapRow;
    if (lang == 0x19) {
        PaneMatSetTevColorsByName(field0C, "pic_bg", &kizLineTevColorRegion19First, &kizLineTevColorRegion19Second);
        PaneSetVtxColorPairsByName(field0C, "pic_bg", (int)0xF9FFF2FF, 0x94AA8CFF);
    } else if (lang == 0x1A) {
        PaneMatSetTevColorsByName(field0C, "pic_bg", &kizLineTevColorRegion1AFirst, &kizLineTevColorRegion1ASecond);
        PaneSetVtxColorPairsByName(field0C, "pic_bg", -1, 0x8CA0EBFF);
    } else {
        switch (MapValueToRank6(lang)) {
        case 1:
            PaneMatSetTevColorsByName(field0C, "pic_bg", &kizLineTevColorRank01First, &kizLineTevColorRank01Second);
            PaneSetVtxColorPairsByName(field0C, "pic_bg", 0xFFFFFFFF, 0xEEB88AFF);
            break;
        case 2:
            PaneMatSetTevColorsByName(field0C, "pic_bg", &kizLineTevColorRank2First, &kizLineTevColorRank2Second);
            PaneSetVtxColorPairsByName(field0C, "pic_bg", 0xFFFFFFFF, 0xE0C072FF);
            break;
        case 3:
            PaneMatSetTevColorsByName(field0C, "pic_bg", &kizLineTevColorRank3First, &kizLineTevColorRank3Second);
            PaneSetVtxColorPairsByName(field0C, "pic_bg", 0xFFFFFFFF, 0xE1F8A8FF);
            break;
        case 4:
            PaneMatSetTevColorsByName(field0C, "pic_bg", &kizLineTevColorRank4First, &kizLineTevColorRank4Second);
            PaneSetVtxColorPairsByName(field0C, "pic_bg", 0xFFFFFFFF, 0xB4DEFFFF);
            break;
        case 5:
            PaneMatSetTevColorsByName(field0C, "pic_bg", &kizLineTevColorRank5First, &kizLineTevColorRank5Second);
            PaneSetVtxColorPairsByName(field0C, "pic_bg", 0xFFFFFFFF, 0xBCBBE6FF);
            break;
        case 0:
            PaneMatSetTevColorsByName(field0C, "pic_bg", &kizLineTevColorRank01First, &kizLineTevColorRank01Second);
            PaneSetVtxColorPairsByName(field0C, "pic_bg", 0xFFFFFFFF, 0xEEB88AFF);
            break;
        }
    }

    // Fresh overlay pane appended under the shared root.
    nw4r::lyt::Pane* newPane = new (CLibLayout::getAllocHandle()) nw4r::lyt::Pane();
    newPane->SetName("face_icon");
    setPaneVisible(newPane, 1);
    nw4r::lyt::Pane* parent =
        (field0C)->GetRootPane()->FindPaneByName("nul_scroll", true);
    parent->AppendChild(newPane);

    u16 id = field3D ? 0 : CtrlObjectParam_GetWorkTailValue();
    if (id != 0) {
        this->field26 = id;
        BdatHeader* mgr = ::cf::CfBdat::spFldNpcListFileData;
        nw4r::lyt::Pane* rootP = field0C->GetRootPane();

        // Move the scroll pane so that this face ends up where the icons' origin is.
        nw4r::math::VEC3 scrollPos = rootP->FindPaneByName("nul_scroll", true)->GetTranslate();
        nw4r::math::VEC3 iconPos = rootP->FindPaneByName("face_icon", true)->GetTranslate();
        s16 x = BdatGetS16Direct(mgr, "rlt_posX", id);
        s16 y = BdatGetS16Direct(mgr, "rlt_posY", id);
        nw4r::math::VEC3 facePos(x, y, 0.0f);
        iconPos -= facePos;
        scrollPos += iconPos;
        rootP->FindPaneByName("nul_scroll", true)->SetTranslate(scrollPos);

        if (CtrlRemote_TouchBitByArg(BdatGetU16Direct(mgr, "rlt_meet", id) + 0xa20) != 0) {
            char* face = BdatGetPtrDirect(mgr, "rlt_face", id);
            if (strcmp(face, "") != 0) {
                char* texName = MakeTplNameSysFile(BdatGetU16Direct(mgr, "rlt_texture", id));
                void* res = field8->GetResource('timg', texName, 0);
                if (res != NULL) {
                    TPLPalette* pal = static_cast<TPLPalette*>(res);
                    nw4r::lyt::Picture* pic = new (CLibLayout::getAllocHandle())
                        nw4r::lyt::Picture(nw4r::lyt::TexMap(pal, 0));
                    char name[32];
                    sprintf(name, "%s", face);
                    pic->SetName(name);
                    s16 picX = BdatGetS16Direct(mgr, "rlt_posX", id);
                    s16 picY = BdatGetS16Direct(mgr, "rlt_posY", id);
                    nw4r::math::VEC3 picPos(picX, picY, 0.0f);
                    pic->SetTranslate(picPos);
                    setPaneVisible(pic, 1);
                    rootP->FindPaneByName("face_icon", true)->AppendChild(pic);
                }
            }
        }
    } else {
        // No current kizuna: reset state, sum the two anchor positions and
        // publish the constant-scaled result as the idle cursor position.
        field24 = 0;
        field26 = 0;
        nw4r::lyt::Pane* scroll = field0C->GetRootPane()->FindPaneByName("nul_scroll", true);
        nw4r::math::VEC3 scrollPos = scroll->GetTranslate();
        nw4r::math::VEC3 pos = scrollPos;
        nw4r::math::VEC3 pcPos = scroll->FindPaneByName("pic_pcbs", true)->GetTranslate();
        pos += pcPos;
        nw4r::lyt::Size pcSize = scroll->FindPaneByName("pic_pcbs", true)->GetSize();
        nw4r::math::VEC3 scaled;
        nw4r::math::VEC3Scale(&scaled, &pos, -1.0f);
        field18 = scaled;
        field24 = 1;
        placeKizMarker(field18);
    }

    sKizRowCursor = 0;
    sKizRevealCursor = 0;
    refreshKizEntryPanes();

    // Pick the progress message tag from the game-progress byte at 0x20.
    u16 progress = CtrlRemote_TouchBitByArg(0x20);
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

    TPLPalette* msgTex = static_cast<TPLPalette*>(field4->GetResource(0x74696D67, msg, 0));
    if (msgTex != 0) {
        PaneSetTexPaletteByName(field0C, "pic_pc", msgTex);
    }

    // Hide the five fixed number/name pane pairs.
    char nameBuf[32];
    for (u32 i = 1; i <= 5; i++) {
        sprintf(nameBuf, "pc_map%02d", (u8)i);
        setPaneVisible(
            (field0C)->GetRootPane()->FindPaneByName(nameBuf, true),
            0);
        sprintf(nameBuf, "mapicon_%02d", (u8)i);
        setPaneVisible(
            (field0C)->GetRootPane()->FindPaneByName(nameBuf, true),
            0);
    }

    // Fixed per-layout color/tag overrides, then per-row entries.
    BdatHeader* mgr = ::cf::CfBdat::spFldNpcListFileData;
    int rowCount = Bdat_GetMaxRow_B1EC(mgr);
    LayoutSetTextBoxFmtValue(field0C, "txt_area01_00", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area02_00", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area03_00", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area04_00", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area05_00", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area01_00u", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area02_00u", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area03_00u", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area04_00u", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area05_00u", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area01_00o", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area02_00o", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area03_00o", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area04_00o", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area05_00o", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area01_00r", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area02_00r", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area03_00r", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area04_00r", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area05_00r", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area01_00l", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area02_00l", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area03_00l", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area04_00l", "", 0);
    LayoutSetTextBoxFmtValue(field0C, "txt_area05_00l", "", 0);

    for (u16 row = 1; row <= rowCount; row++) {
        if (CtrlRemote_TouchBitByArg(BdatGetU16Direct(mgr, "rlt_meet", row) + 0xa20) == 0) {
            continue;
        }
        if (strcmp(BdatGetPtrDirect(mgr, "rlt_face", row), "") == 0) {
            continue;
        }
        u16 landmark = BdatGetU16Direct(mgr, "rlt_lnd", row);
        u8 area = MapValueToRank6(BdatGetU8ByTableKey("landmarklist", "mapID", landmark));
        sprintf(nameBuf, "pc_map%02d", area);
        setPaneVisible(field0C->GetRootPane()->FindPaneByName(nameBuf, true), 1);
        sprintf(nameBuf, "mapicon_%02d", area);
        setPaneVisible(field0C->GetRootPane()->FindPaneByName(nameBuf, true), 1);
        char* label = BdatTouchStringCell("MNU_relate", "name", area + 36);
        sprintf(nameBuf, "txt_area%02d_00", area);
        LayoutSetTextBoxFmtValue(field0C, nameBuf, label, 0);
        sprintf(nameBuf, "txt_area%02d_00u", area);
        LayoutSetTextBoxFmtValue(field0C, nameBuf, label, 0);
        sprintf(nameBuf, "txt_area%02d_00o", area);
        LayoutSetTextBoxFmtValue(field0C, nameBuf, label, 0);
        sprintf(nameBuf, "txt_area%02d_00r", area);
        LayoutSetTextBoxFmtValue(field0C, nameBuf, label, 0);
        sprintf(nameBuf, "txt_area%02d_00l", area);
        LayoutSetTextBoxFmtValue(field0C, nameBuf, label, 0);
    }

    // Texture panes for each affinity rank, plus its five progress digits.
    u32 d;
    for (u32 k = 1; k <= 5; k++) {
        sprintf(nameBuf, "mapicon_%02d", (u8)k);
        nw4r::lyt::Pane* visPane =
            (field0C)->GetRootPane()->FindPaneByName(nameBuf, true);
        if (isPaneVisible(visPane)) {
            const char* texTag = NULL;
            u16 prog = CtrlRemote_TouchBitByArg((u8)k + 0x21);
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
            TPLPalette* tpl = static_cast<TPLPalette*>(field4->GetResource('timg', texTag, 0));
            if (tpl != NULL) {
                sprintf(nameBuf, "pc_map%02d", (u8)k);
                PaneSetTexPaletteByName(field0C, nameBuf, tpl);
            }
            for (d = 0; d < 5; d++) {
                sprintf(nameBuf, "pic_est%02d_m%02d", (u8)d + 1, (u8)k);
                setPaneVisible(field0C->GetRootPane()->FindPaneByName(nameBuf, true),
                               prog >= (u8)d * 2000);
            }
        }
    }
}

void CKizunaLine::tickLineState() {
    if (this->field0C != 0) {
        if (buildKizEntryPanes()) {
            if (revealKizEntries()) {
                // mode-specific line-state handler
                switch (this->field34) {
                case 0:
                    lineStartSelect();
                    break;
                case 1:
                    lineTickSelIn();
                    break;
                case 2:
                    lineTickSelOut();
                    break;
                case 3:
                    lineClearSelect();
                    break;
                }
                if (this->field14 == 0) {
                    this->field16 = 1;
                }
            }
        }
        // countdown / finish pass, then notify the child (slot 14)
        switch (this->field14) {
        case 1:
            lineCountUp();
            break;
        case 3:
            lineCountDown();
            break;
        }
        this->field0C->Animate(0);
    }
}

// Delete the face-icon pictures, the face-icon pane and the layout.
void CKizunaLine::freeLinePanes() {
    if (this->field0C == 0) return;
    // list is declared before res: MWCC gives it r31 (retail), res r30
    nw4r::lyt::Pane::PaneList* list;
    nw4r::lyt::Pane* res =
        this->field0C->GetRootPane()->FindPaneByName("face_icon", true);
    list = &res->GetChildList();
    nw4r::lyt::Pane::PaneList::Iterator it = list->GetBeginIter();
    while (it != list->GetEndIter()) {
        nw4r::lyt::Pane::PaneList::Iterator next = it;
        next++;
        nw4r::lyt::Pane* child = res->FindPaneByName(it->GetName(), true);
        res->RemoveChild(child);
        if (child != 0) {
            delete child;
        }
        it = next;
    }
    nw4r::lyt::Pane* root =
        this->field0C->GetRootPane()->FindPaneByName("nul_scroll", true);
    root->RemoveChild(res);
    if (res != 0) {
        delete res;
    }
    if (this->field0C != 0) {
        delete this->field0C;
        this->field0C = 0;
    }
}

// Start the fade-in count-up (mode 1).
void CKizunaLine::lineEnterMode1() {
    this->field14 = 1;
    this->field15 = 0;
    field0C->UnbindAnimation(field10);
    this->field40 = 0.0f;
}

// Start the fade-out count-down (mode 3).
void CKizunaLine::lineEnterMode3() {
    this->field14 = 3;
    this->field15 = 0;
    field0C->UnbindAnimation(field10);
    this->field40 = 5.0f;
}

// True when the scale animation has reached its last frame.
bool CKizunaLine::kizAnimAtEnd() {
    return field10->GetFrame() >= (f32)(field10->GetFrameSize() - 1);
}

// Current scale of the whole line layout.
nw4r::math::_VEC2 CKizunaLine::getLinePanePair() {
    nw4r::lyt::Pane* res = this->field0C->GetRootPane()->FindPaneByName("nul_all", true);
    return res->GetScale();
}

void copyKizName3(char* dest, const char* src);

// Move the scroll pane by the offset, clamped to half the pane size.
void CKizunaLine::placeKizMarker(nw4r::math::VEC3 arg) {
    nw4r::lyt::Pane* res =
        this->field0C->GetRootPane()->FindPaneByName("nul_scroll", true);
    nw4r::math::VEC3 pos = res->GetTranslate();      // word-copy of the animated position
    nw4r::lyt::Size size = res->GetSize();  // copy the pane's current size pair
    f32 maxX = 0.5f * size.width;
    f32 maxY = 0.5f * size.height;
    pos.x += arg.x;
    pos.y += arg.y;
    f32 minX = -1.0f * maxX;
    f32 minY = -1.0f * maxY;
    if (pos.x > maxX) pos.x = maxX;
    if (pos.x < minX) pos.x = minX;
    if (pos.y > maxY) pos.y = maxY;
    if (pos.y < minY) pos.y = minY;
    res->SetTranslate(pos);
}

// Walk the face icons: snap to the first one within range (selecting it when
// well inside), else snap to the player base. Plays the confirm sound once.
int CKizunaLine::tickKizMarker() {
    field24 = 0;
    field26 = 0;
    nw4r::lyt::Pane* scroll = field0C->GetRootPane()->FindPaneByName("nul_scroll", true);
    nw4r::lyt::Pane* icons = field0C->GetRootPane()->FindPaneByName("face_icon", true);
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
            nw4r::math::VEC3 scaled;
            nw4r::math::VEC3Scale(&scaled, &work, -1.0f);
            field18 = scaled;
            f32 snap = 4.0f;
            if (distSq <= (snap + snap) * (snap + snap)) {
                field26 = findKizByName(cur->GetName());
            }
            if (field3C == 0) {
                field3C = 1;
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
        nw4r::math::VEC3 scaled;
        nw4r::math::VEC3Scale(&scaled, &pos, -1.0f);
        field18 = scaled;
        field24 = 1;
        if (field3C == 0) {
            field3C = 1;
            playUISound(0x7b);
        }
        return 1;
    }
    field3C = 0;
    return 0;
}

// Rewrite the relation captions of every relation row that involves the
// selected kizuna.
void CKizunaLine::refreshKizEntryPanes() {
    resetKizPaneTags();
    if (this->field26 == 0) {
        return;
    }

    setPaneVisible(
        (this->field0C)->GetRootPane()->FindPaneByName("txt_relate01", true),
        1);

    BdatHeader* mgr = ::cf::CfBdat::spFldNpcListFileData;
    char* curName = BdatGetPtrDirect(mgr, "rlt_face", this->field26);

    // 4-byte (3 chars + NUL) name copies compared as words
    char nameCur[4];
    copyKizName3(nameCur, curName);

    void* fp = getFP("JNL_relatelist");
    u16 count = Bdat_GetMaxRow_B1EC(fp);

    // single base pointer for the shared arc string table (CSE of the above)

    char nameRow[4];
    char nameRowAlt[4];
    char fmtBuf[0x20];
    for (u16 i = 1; (u32)i <= (u32)count; i++) {
        char* rowName = BdatGetPtrDirect(fp, "pain1", i);
        copyKizName3(nameRow, rowName);
        copyKizName3(nameRowAlt, rowName + 3);

        // word compare: current name equals the row name or its offset-3 form
        if (*(s32*)nameCur != *(s32*)nameRow && *(s32*)nameCur != *(s32*)nameRowAlt) {
            continue;
        }

        nw4r::lyt::Pane* resA = this->field0C->GetRootPane()->FindPaneByName(curName, true);
        nw4r::lyt::Pane* resB = this->field0C->GetRootPane()->FindPaneByName(rowName, true);
        if (resA == NULL || resB == NULL) {
            continue;
        }
        u8 state = (u8)CtrlRemote_TouchBitByArg(i + 0x608);
        if (!state) {
            continue;
        }

        // a matching position selects the pain_txt1 caption column
        nw4r::math::VEC3 posA = resA->GetTranslate();
        nw4r::math::VEC3 posB = resB->GetTranslate();
        bool samePos = posA.x == posB.x && posA.y == posB.y && posA.z == posB.z;
        char* tagName = BdatGetPtrDirect(fp, samePos ? "pain_txt1" : "pain_txt2", i);
        sprintf(fmtBuf, "caption%d", state);
        char* newName = BdatGetPtrDirect(fp, fmtBuf, i);
        LayoutSetTextBoxFmtValue(this->field0C, tagName, newName, 0);
        sprintf(fmtBuf, "%su", tagName);
        LayoutSetTextBoxFmtValue(this->field0C, fmtBuf, newName, 0);
        sprintf(fmtBuf, "%so", tagName);
        LayoutSetTextBoxFmtValue(this->field0C, fmtBuf, newName, 0);
        sprintf(fmtBuf, "%sr", tagName);
        LayoutSetTextBoxFmtValue(this->field0C, fmtBuf, newName, 0);
        sprintf(fmtBuf, "%sl", tagName);
        LayoutSetTextBoxFmtValue(this->field0C, fmtBuf, newName, 0);
    }
}

// Copies a 3-character name tag and terminates it.
void copyKizName3(char* dest, const char* src) { dest[0] = src[0]; dest[1] = src[1]; dest[2] = src[2]; dest[3] = 0; }

// Hide and blank all relation caption text boxes.
void CKizunaLine::resetKizPaneTags() {
    // retail buffer is 0x1c bytes; size drives MWCC frame allocation
    char buf[0x1C];
    nw4r::lyt::Pane* pane = this->field0C->GetRootPane()->FindPaneByName("txt_relate01", true);
    if (isPaneVisible(pane) != 0) {
        setPaneVisible(pane, 0);
        for (u8 i = 1; i <= 0x12; i++) {
            sprintf(buf, "txt_relate%02d", i);
            LayoutSetTextBoxFmtValue(this->field0C, buf, "", 0);
            sprintf(buf, "txt_relate%02du", i);
            LayoutSetTextBoxFmtValue(this->field0C, buf, "", 0);
            sprintf(buf, "txt_relate%02do", i);
            LayoutSetTextBoxFmtValue(this->field0C, buf, "", 0);
            sprintf(buf, "txt_relate%02dr", i);
            LayoutSetTextBoxFmtValue(this->field0C, buf, "", 0);
            sprintf(buf, "txt_relate%02dl", i);
            LayoutSetTextBoxFmtValue(this->field0C, buf, "", 0);
        }
    }
}


// Fade the line in; at the end switch to mode 2 and play the scale animation.
void CKizunaLine::lineCountUp() {
    this->field40 += 1.0f;
    if (this->field40 >= 5.0f) {
        this->field14 = 2;
        this->field15 = 1;
        this->field0C->BindAnimation(this->field10);
        this->field0C->SetAnimationEnable(this->field10, true);
        this->field40 = 5.0f;
    }
    int cnt = (int)(255.0f * (this->field40 / 5.0f));
    nw4r::lyt::Pane* res =
        this->field0C->GetRootPane()->FindPaneByName("nul_all", true);
    res->SetAlpha((u8)cnt);
    setPaneVisible(res, 1);
}

// Fade the line out; at the end switch to mode 4.
void CKizunaLine::lineCountDown() {
    this->field40 -= 1.0f;
    if (this->field40 <= 0.0f) {
        this->field14 = 4;
        this->field15 = 1;
        this->field40 = 0.0f;
    }
    int cnt = (int)(255.0f * (this->field40 / 5.0f));
    nw4r::lyt::Pane* res =
        (this->field0C)->GetRootPane()->FindPaneByName("nul_all", true);
    res->SetAlpha((u8)cnt);
}

// Add up to 16 face-icon pictures per frame, starting at sKizRowCursor.
// Returns true once every row has been added.
bool CKizunaLine::buildKizEntryPanes() {
    BdatHeader* table = ::cf::CfBdat::spFldNpcListFileData;
    u16 count = Bdat_GetMaxRow_B1EC(table) - 100;
    bool late = CtrlRemote_TouchBitByArg(0x20) >= 0x155;

    for (u32 i = 0; i < 16; i++, sKizRowCursor++) {
        u16 row = sKizRowCursor;
        if (row >= count) {
            return true;
        }
        u16 id = row + 101;
        u16 skipId = field3D ? 0 : CtrlObjectParam_GetWorkTailValue();
        if (skipId == id) {
            continue;
        }

        bool darken = false;
        if (late && id == 778) {
            darken = CtrlRemote_TouchBitByArg(0x54b) < 0xfe;
        }
        if (CtrlRemote_TouchBitByArg(BdatGetU16Direct(table, "rlt_meet", id) + 0xa20) == 0) {
            continue;
        }
        char* face = BdatGetPtrDirect(table, "rlt_face", id);
        if (strcmp(face, "") == 0) {
            continue;
        }
        char* texName = MakeTplNameSysFile(BdatGetU16Direct(table, "rlt_texture", id));
        void* res = field8->GetResource('timg', texName, 0);
        if (res == NULL) {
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
        setPaneVisible(pic, 1);
        field0C->GetRootPane()->FindPaneByName("face_icon", true)->AppendChild(pic);
        if (darken) {
            PaneSetVtxColorAll(pic, 0x777777ff);
        } else if (CtrlRemote_TouchBitByArg(0x20) >= 0x167) {
            u8 sex = BdatGetSexFlag(id);
            if (sex == 2 || sex == 3) {
                PaneSetVtxColorAll(pic, 0x777777ff);
            }
        }
    }
    return false;
}

// Reveal up to 16 relation lines per frame, starting at sKizRevealCursor, and bind
// each line texture for its unlock state. Returns true once every row is done.
bool CKizunaLine::revealKizEntries() {
    char texName[32];
    char* label;
    Bdat_GetTable_AA34();
    void* table = getFP("JNL_relatelist");
    u16 count = Bdat_GetMaxRow_B1EC(table);

    for (u32 i = 0; i < 16; i++) {
        u16 row = sKizRevealCursor;
        if (row >= count) {
            return true;
        }
        u16 id = row + 1;
        char* rowName = BdatGetPtrDirect(table, "pain1", id);
        nw4r::lyt::Pane* linePane = field0C->GetRootPane()->FindPaneByName(rowName, true);
        u8 state = CtrlRemote_TouchBitByArg(id + 0x608);
        if (linePane != NULL) {
            setPaneVisible(linePane, state != 0);
        }
        if (state == 0) {
            sKizRevealCursor++;
            continue;
        }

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

        if (linePane != NULL) {
            TPLPalette* pal = static_cast<TPLPalette*>(field4->GetResource('timg', texName, 0));
            if (pal != NULL) {
                PaneSetTexPalette(linePane, pal);
            }
        }
        sKizRevealCursor++;
    }
    return false;
}


// Selects the kizuna entry matching the given context-item name (the item's
// +0xBC string): walk all BDAT rows, compare each row's name against it, and
// return the first row id whose unlock progress flag (row value + 0xa20) is set.
u16 CKizunaLine::findKizByName(const char* name) {
    BdatHeader* mgr = ::cf::CfBdat::spFldNpcListFileData;
    u16 count = (u16)Bdat_GetMaxRow_B1EC(mgr);
    for (u16 id = 1; (u32)id <= count; id++) {
        if (strcmp(BdatGetPtrDirect(mgr, "rlt_face", id),
                   name) == 0 &&
            CtrlRemote_TouchBitByArg(BdatGetU16Direct(mgr, "rlt_meet",
                                                       id) + 0xa20) != 0) {
            return id;
        }
    }
    return 0;
}

// Begin highlighting the relation lines of the selected kizuna.
void CKizunaLine::lineStartSelect() {
    u16 v = this->field26;
    if (v != 0) {
        this->field34 = 1;
        this->field36 = v;
        this->field38 = 0.0f;
    }
}

void CKizunaLine::lineTickSelIn() {
    this->field38 += 1.0f;
    if (this->field38 >= 17.0f) {
        this->field34 = 2;
        this->field38 = 0.0f;
        rewriteKizEntryText(1);
    }
    if (this->field26 == 0) {
        this->field34 = 3;
        rewriteKizEntryText(0);
    }
}

void CKizunaLine::lineTickSelOut() {
    this->field38 += 1.0f;
    if (this->field38 >= 9.0f) {
        this->field34 = 1;
        this->field38 = 0.0f;
        rewriteKizEntryText(0);
    }
    if (this->field26 == 0) {
        this->field34 = 3;
        rewriteKizEntryText(0);
    }
}

void CKizunaLine::lineClearSelect() {
    this->field34 = 0;
    this->field36 = 0;
    this->field38 = 0.0f;
}

// us-8025ce58 (0x8025AC1C): rewrite the kizuna entry pane text for every BDAT
// row whose display name matches the current selection's name (or its
// region-shifted +3 variant), formatting the per-state string for the row's
// progress state and binding the 'timg' texture onto the resulting pane.
void CKizunaLine::rewriteKizEntryText(u32 frame) {
    if (field36 == 0) {
        return;
    }
    if (frame > 1) {
        return;
    }

    char* curName = BdatGetPtrDirect(::cf::CfBdat::spFldNpcListFileData, "rlt_face", field36);
    char nameCur[4];
    copyKizTag3(nameCur, curName);

    void* table = getFP("JNL_relatelist");
    u16 count = Bdat_GetMaxRow_B1EC(table);
    for (u16 i = 1; i <= count; i++) {
        char* rowName = BdatGetPtrDirect(table, "pain1", i);
        char nameRow[4];
        char nameRowAlt[4];
        copyKizTag3(nameRow, rowName);
        copyKizTag3(nameRowAlt, rowName + 3);
        if (*(s32*)nameCur != *(s32*)nameRow && *(s32*)nameCur != *(s32*)nameRowAlt) {
            continue;
        }

        nw4r::lyt::Pane* curPane = field0C->GetRootPane()->FindPaneByName(curName, true);
        nw4r::lyt::Pane* linePane = field0C->GetRootPane()->FindPaneByName(rowName, true);
        if (curPane == NULL || linePane == NULL) {
            continue;
        }
        u8 state = CtrlRemote_TouchBitByArg(i + 0x608);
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

        if (linePane != NULL) {
            TPLPalette* pal = static_cast<TPLPalette*>(field4->GetResource('timg', texName, 0));
            if (pal != NULL) {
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
    mField08 = 0;
    mField0C = 0;
    mField10 = 0;
    mField14 = 0;
    mField15 = 1;
    mField16 = 1;
    mField18 = 0;
}

CKizunaInfo::~CKizunaInfo() {}


// Build the info window layout and its two animations, bind the fonts, set the six
// title labels, then show the blank (id 0) state.
void CKizunaInfo::buildInfoLayout() {
    buildLayout(&mField08, mArcResAcc, "mf40_kiz_win.brlyt");
    bindLayoutAnimTransform(mField08, &mField0C, mArcResAcc, "mf40_kiz_win_in.brlan");
    bindLayoutAnimTransform(mField08, &mField10, mArcResAcc, "mf40_kiz_win_info_in.brlan");
    nw4r::lyt::Pane* rootPane = mField08->GetRootPane();
    const nw4r::ut::Font* font =
        static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(1))->getFont();
    ApplyFontToTxtPanes(rootPane, font);
    nw4r::ut::PackedFont* font9C = CUICfManager_getPackedFont9C();
    setLayoutTextBoxFont(mField08, "txt_info03_00", font9C);
    setLayoutTextBoxFont(mField08, "txt_info03_02", font9C);
    setLayoutTextBoxFont(mField08, "txt_info03_03", font9C);
    setLayoutTextBoxFont(mField08, "txt_info06_00", font9C);
    mField08->UnbindAllAnimation();
    LayoutSetTextBoxFmtValue(mField08, "txt_tit01",
                  BdatTouchStringCell("MNU_relate", "name", 0xb), 0);
    LayoutSetTextBoxFmtValue(mField08, "txt_tit02",
                  BdatTouchStringCell("MNU_relate", "name", 0xc), 0);
    LayoutSetTextBoxFmtValue(mField08, "txt_tit03",
                  BdatTouchStringCell("MNU_relate", "name", 0xd), 0);
    LayoutSetTextBoxFmtValue(mField08, "txt_tit04",
                  BdatTouchStringCell("MNU_relate", "name", 0xe), 0);
    LayoutSetTextBoxFmtValue(mField08, "txt_tit05",
                  BdatTouchStringCell("MNU_relate", "name", 0xf), 0);
    LayoutSetTextBoxFmtValue(mField08, "txt_tit06",
                  BdatTouchStringCell("MNU_relate", "name", 0x10), 0);
    mField18 = 0xFFFF;
    refreshKizLineDisplay(0);
}

// Per-frame update: run the handler for the current mode, then step the layout.
void CKizunaInfo::tickInfoMode() {
    if (mField08) {
        switch (mField14) {
        case 1:
            infoAnimToMode2();
            break;
        case 2:
            infoAnimToMode3();
            break;
        case 4:
            infoAnimToMode5();
            break;
        case 5:
            infoAnimToMode0();
            break;
        }
        mField08->Animate(0);
    }
}

void CKizunaInfo::releaseInfoChild() {
    if (mField08 != 0) {
        delete mField08;
        mField08 = 0;
    }
}

// Play the window-in animation (mode 1).
void CKizunaInfo::infoEnterMode1() {
    mField14 = 1;
    mField15 = 0;
    mField16 = 0;
    mField08->BindAnimation(mField0C);
    mField08->SetAnimationEnable(mField0C, true);
}

// Play the info-in animation backwards (mode 4).
void CKizunaInfo::infoEnterMode4() {
    mField14 = 4;
    mField15 = 0;
    mField16 = 0;
    mField08->BindAnimation(mField10);
    mField08->SetAnimationEnable(mField10, true);
}

// Kizuna-line display refresh for a selected kizuna id. Guards on the cached
// id at +0x18, then either resets all text panes to blanks/zero (v == 0) or
// rebinds every pane from the BDAT progress tables (name/color/heart counts).
void CKizunaInfo::refreshKizLineDisplay(u16 v) {
    char* label;
    if (mField18 == v) {
        return;
    }
    mField18 = v;
    if (v == 0) {
        // Reset path: blank all ten text panes with the shared empty string.
        LayoutSetTextBoxFmtValue(mField08, "txt_info07", "", 0);
        LayoutSetTextBoxFmtValue(mField08, "txt_info01", "", 0);
        LayoutSetTextBoxFmtValue(mField08, "txt_info04", "", 0);
        LayoutSetTextBoxFmtValue(mField08, "txt_info05", "", 0);
        LayoutSetTextBoxFmtValue(mField08, "txt_info06_00", "", 0);
        LayoutSetTextBoxFmtValue(mField08, "txt_info06_01", "", 0);
        LayoutSetTextBoxFmtValue(mField08, "txt_info02", "", 0);
        LayoutSetTextBoxFmtValue(mField08, "txt_info03_00", "", 0);
        LayoutSetTextBoxFmtValue(mField08, "txt_info03_03", "", 0);
        LayoutSetTextBoxFmtValue(mField08, "txt_info03_02", "", 0);
        // Hide the root pane fetched through slot 15 of the layout child.
        setPaneVisible(mField08->GetRootPane()->FindPaneByName("pic_npcicon", true),
                      0);
        return;
    }

    BdatHeader* mgr = ::cf::CfBdat::spFldNpcListFileData;

    // Progress-column color selector: look up the row value then map it to a
    // color index; the low byte picks which timg texture tag to bind.
    u16 progRow = BdatGetU16Direct(mgr, "rlt_lnd", v);
    u8 colIdx = BdatGetU8ByTableKey("landmarklist", "mapID", progRow);
    int rank = MapValueToRank6(colIdx);
    TPLPalette* texName = NULL;
    switch (rank) {
    case 1:
        texName = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696d67, "mf00_com12_face_area01.tpl", 0));
        break;
    case 2:
        texName = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696d67, "mf00_com12_face_area02.tpl", 0));
        break;
    case 3:
        texName = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696d67, "mf00_com12_face_area03.tpl", 0));
        break;
    case 4:
        texName = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696d67, "mf00_com12_face_area04.tpl", 0));
        break;
    case 5:
        texName = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696d67, "mf00_com12_face_area05.tpl", 0));
        break;
    }
    if (texName != NULL) {
        // Bind the color texture and show the tinted root pane.
        PaneSetTexPaletteByName(mField08, "pic_npcicon", texName);
        setPaneVisible(
            mField08->GetRootPane()->FindPaneByName("pic_npcicon", true),
            1);
    }

    // Progress color name for this save column and the kizuna's own color.
    LayoutSetTextBoxFmtValue(mField08, "txt_info07",
                  BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", colIdx), 0);
    LayoutSetTextBoxFmtValue(mField08, "txt_info01",
                  BdatGetPtrDirect(mgr, "name", v), 0);

    // Bond-stage label: stage indexes a per-language label table; stages above
    // 10 clamp to the first label.
    switch (BdatGetSexFlag(v)) {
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
    LayoutSetTextBoxFmtValue(mField08, "txt_info04", label, 0);

    // Heart-level icon name from the heart-state table (0 hides the icon).
    switch ((u8)MapSexFlagGroup(v)) {
    case 0:
        label = NULL;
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
    LayoutSetTextBoxFmtValue(mField08, "txt_info05", label, 0);

    // Encounter counter, both names, formatted "current/max" heart counts.
    u16 age = BdatGetU16Direct(mgr, "rlt_age", v);
    setLayoutTextBoxNumber(mField08, "txt_info06_00", age);
    LayoutSetTextBoxFmtValue(mField08, "txt_info06_01",
                  BdatTouchStringCell("MNU_relate", "name", 0x15), 0);
    LayoutSetTextBoxFmtValue(mField08, "txt_info02",
                  BdatGetPtrDirect(mgr, "rlt_job", v), 0);
    u8 heartsCur = BdatGetU8Direct(mgr, "range_s", v);
    u8 heartsMax = BdatGetU8Direct(mgr, "range_e", v);
    char buf[8];
    sprintf(buf, "%02d:00", heartsCur);
    LayoutSetTextBoxText(mField08, "txt_info03_00", buf, 0);
    sprintf(buf, "%02d:00", heartsMax);
    LayoutSetTextBoxText(mField08, "txt_info03_03", buf, 0);
    LayoutSetTextBoxFmtValue(mField08, "txt_info03_02",
                  BdatTouchStringCell("MNU_relate", "name", 0x14), 0);
}

// Mode 1: when the window-in animation ends, switch to the info-in animation (mode 2).
void CKizunaInfo::infoAnimToMode2() {
    if (advanceAnimTransform(mField0C, 1.0f) != 0) {
        mField14 = 2;
        mField16 = 1;
        mField08->Animate(0);
        mField08->UnbindAnimation(mField0C);
        mField08->BindAnimation(mField10);
        mField08->SetAnimationEnable(mField10, true);
    }
}

void CKizunaInfo::infoAnimToMode3() {
    if (advanceAnimTransform(mField10, 1.0f) != 0) {
        // anim reached its last frame: switch to mode 3, publish via the child.
        mField14 = 3;
        mField15 = 1;
        mField08->Animate(0);
        mField08->UnbindAnimation(mField10);
    }
}

// Mode 4: when the info-in rewind ends, rewind the window-in animation (mode 5).
void CKizunaInfo::infoAnimToMode5() {
    if (AnimRewindFrame(mField10, 1.0f) != 0) {
        // anim reached its last frame: switch to mode 5, publish via the child.
        mField14 = 5;
        mField16 = 1;
        mField08->Animate(0);
        mField08->UnbindAnimation(mField10);
        mField08->BindAnimation(mField0C);
        mField08->SetAnimationEnable(mField0C, true);
    }
}

// Mode 5: when the window-in rewind ends, the window is closed (mode 0).
void CKizunaInfo::infoAnimToMode0() {
    if (AnimRewindFrame(mField0C, 1.0f) != 0) {
        mField14 = 0;
        mField15 = 1;
        mField08->Animate(0);
        mField08->Animate(0);
        mField08->UnbindAnimation(mField0C);
    }
}

// The chart: the two scratch memory regions, the scalar state block, then
// the four display sub-objects; the ctor argument lands at +0xDE.
CKizunagram::CKizunagram(int arg)
    : field28(0), field2C(0), field30(0), field34(0),
      field38(0), field39(0), field3A(0), field3B(0), field3C(1),
      field40(0.0f), field44(0.0f), field48(0.0f),
      mInfo(0), mLine(0, 0, 0), mCur(0), mRadar(0) {
    fieldDC = 0;
    fieldDD = 1;
    fieldDE = arg;
}

CKizunagram::~CKizunagram() {}

// Load both archives; OnFileEvent receives the completions.
void CKizunagram::loadKizBindFiles() {
    CFileHandle* h2 = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                            "menu/jp/tpl/KizunaFaceData.arc",
                                            this, 0, 0);
    field2C = h2;
    CDeviceFile::setHandleFlag2(h2);
    CFileHandle* h1 = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                            "menu/jp/Kizunagram.arc",
                                            this, 0, 0);
    field28 = h1;
    CDeviceFile::setHandleFlag2(h1);
}


// Per-frame update: dispatch on the chart mode, then step every child.
void CKizunagram::tickKizMain() {
    switch (field39) {
    case 1:
        tryKizMode2();
        break;
    case 2:
        tryKizMode3();
        break;
    case 4:
        tryKizMode5();
        break;
    case 5:
        tryKizIdle();
        break;
    case 6:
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
    if (mLine.field0C != 0) {
        drawLayout(mLine.field0C, drawInfo, 0, 1);
    }
    if (field38 != 0) {
        if (field39 == 3 || field39 == 6) {
            if (fieldDD != 0 && mLine.field26 != 0 && mInfo.mField08 != 0) {
                drawLayout(mInfo.mField08, drawInfo, 0, 1);
            }
            if (mCur.mField08 != 0) {
                drawLayout(mCur.mField08, drawInfo, 0, 1);
            }
            if (mRadar.mField08 != 0) {
                drawLayout(mRadar.mField08, drawInfo, 0, 1);
            }
        }
    }
}

// Release both file handles, every child layout, both accessors and both heaps.
void CKizunagram::teardownKizuna() {
    closeFileHandle(&field28);
    closeFileHandle(&field2C);
    field38 = 0;
    mInfo.releaseInfoChild();
    mLine.freeLinePanes();
    mCur.releaseCurChild();
    mRadar.releaseRadarChild();
    releaseArcResourceAccessor(field30);
    releaseArcResourceAccessor(field34);
    mMemRegionA.deleteRegion();
    mMemRegionB.deleteRegion();
}

int CKizunagram::kizChartReady() {
    if (mLine.field16 != 0) {
        return field3B;
    } else {
        return 0;
    }
}

int CKizunagram::kizChartOpen() {
    if (mInfo.mField15 == 0)
        return 0;
    if (mLine.field15 == 0)
        return 0;
    if (mCur.mField11 != 0)
        return field3C;
    return 0;
}
void CKizunagram::kizStartChart() {
    if (field39 != 0) return;
    field39 = 1;
    field3C = 0;
    field38 = 1;
    mInfo.infoEnterMode1();
}


// Close the chart from mode 3 (mode 4), optionally with a sound.
void CKizunagram::kizCloseChart(int arg4) {
    if (field39 == 3) {
        // switch to mode 4, reset the sub-flag, re-publish all children.
        field39 = 4;
        field3C = 0;
        mInfo.infoEnterMode4();
        mLine.lineEnterMode3();
        mCur.setCurPanePhase(0xff);
        if (arg4 != 0) {
            playUISound(6);
        }
    }
}

void CKizunagram::kizOpenWinNop() {}

// Cursor steps: move the marker 20 units, then refresh the selection.
void CKizunagram::kizCursorDir1() {
    mLine.placeKizMarker(nw4r::math::VEC3(0.0f, -20.0f, 0.0f));
    mLine.tickKizMarker();
    field3A = 0;
    mCur.setCurPanePhase(0);
    mInfo.refreshKizLineDisplay(mLine.field26);
    mLine.refreshKizEntryPanes();
}

void CKizunagram::kizCursorDir2() {
    mLine.placeKizMarker(nw4r::math::VEC3(0.0f, 20.0f, 0.0f));
    mLine.tickKizMarker();
    field3A = 0;
    mCur.setCurPanePhase(0);
    mInfo.refreshKizLineDisplay(mLine.field26);
    mLine.refreshKizEntryPanes();
}
void CKizunagram::kizCursorDir3() {
    mLine.placeKizMarker(nw4r::math::VEC3(20.0f, 0.0f, 0.0f));
    mLine.tickKizMarker();
    field3A = 0;
    mCur.setCurPanePhase(0);
    mInfo.refreshKizLineDisplay(mLine.field26);
    mLine.refreshKizEntryPanes();
}

void CKizunagram::kizCursorDir4() {
    mLine.placeKizMarker(nw4r::math::VEC3(-20.0f, 0.0f, 0.0f));
    mLine.tickKizMarker();
    field3A = 0;
    mCur.setCurPanePhase(0);
    mInfo.refreshKizLineDisplay(mLine.field26);
    mLine.refreshKizEntryPanes();
}

// Dispatch on the move state at +0x3A.
void CKizunagram::tickKizMove() {
    switch (field3A) {
    case 0:
        return publishKizScaledVals();
    case 1:
        return slideKizDown();
    case 2:
        return tickCurByFlag();
    }
}
// Step the line scale animation forward (HoldB: backward) and copy the line
// scale into the cursor layout.
void CKizunagram::kizCursorHoldA() {
    advanceAnimTransform(mLine.field10, 1.0f);
    mLine.field0C->Animate(0);
    nw4r::math::_VEC2 p = mLine.getLinePanePair();
    mCur.mField08->GetRootPane()->SetScale(static_cast<const nw4r::math::VEC2&>(p));
}

void CKizunagram::kizCursorHoldB() {
    AnimRewindFrame(mLine.field10, 1.0f);
    mLine.field0C->Animate(0);
    nw4r::math::_VEC2 p = mLine.getLinePanePair();
    mCur.mField08->GetRootPane()->SetScale(static_cast<const nw4r::math::VEC2&>(p));
}


int CKizunagram::kizChartBusy() { return 0; }

int CKizunagram::kizHasSelFlag() {
    return mLine.field24;
}

// Status code for the marker snap state and the line scale animation.
u8 CKizunagram::kizChartStatus() {
    // Sense: constant status when the anim sits AT frame 0; sub-anim query
    // runs while it is still moving.
    if (mLine.field24 != 0) {
        bool atZero = (0.0f == (mLine.field10)->GetFrame());
        if (atZero) {
            return 0x54;
        }
        bool finished = mLine.kizAnimAtEnd();
        return finished ? 0x55 : 0x53;
    } else {
        bool atZero = (0.0f == (mLine.field10)->GetFrame());
        if (atZero) {
            return 0x57;
        }
        bool finished = mLine.kizAnimAtEnd();
        return finished ? 0x58 : 0x56;
    }
}

void CKizunagram::kizToggleHelp() {
    fieldDD = (u8)((fieldDD ^ 1) != 0);
}
// Mode 1: once the window is in, fade the line in (mode 2).
void CKizunagram::tryKizMode2() {
    if (mInfo.mField16 != 0) {
        field39 = 2;
        mLine.lineEnterMode1();
    }
}
// Mode 2: once both are shown, the chart is open (mode 3).
void CKizunagram::tryKizMode3() {
    if (mInfo.mField15 == 0)
        return;
    if (mLine.field15 == 0)
        return;
    field39 = 3;
    field3C = 1;
    if (mLine.field24 != 0)
        mCur.setCurPanePhase(1);
    else
        mCur.setCurPanePhase(0);
}

void CKizunagram::tryKizMode5() {
    if (mInfo.mField16 != 0) {
        field39 = 5;
    }
}

// Mode 5: once both are hidden, the chart is closed (mode 0).
void CKizunagram::tryKizIdle() {
    if (!mInfo.mField15) return;
    if (!mLine.field15) return;
    field39 = 0;
    field3C = 1;
    field38 = 0;
}


// Mode 6: slide the marker by the step until the countdown ends, then return to mode 3.
void CKizunagram::tickKizLine() {
    mLine.placeKizMarker(nw4r::math::VEC3(field40, field44, 0.0f));
    field48 -= 1.0f;
    if (field48 <= 0.0f) {
        field39 = 3;
        field3C = 1;
        mLine.tickKizMarker();
        field3A = 0;
        mCur.setCurPanePhase(0);
        mInfo.refreshKizLineDisplay(mLine.field26);
        mLine.refreshKizEntryPanes();
    }
}

// Move state 0: when the marker snapped, slide the rest of the way in three steps.
void CKizunagram::publishKizScaledVals() {
    if (mLine.tickKizMarker() != 0) {
        nw4r::math::VEC3 v = mLine.field18;
        field48 = 3.0f;
        field3A = 1;
        field40 = v.x / 3.0f;
        field44 = v.y / 3.0f;
    }
}

// Move state 1: slide the marker one step; at the end refresh the selection.
void CKizunagram::slideKizDown() {
    mLine.placeKizMarker(nw4r::math::VEC3(field40, field44, 0.0f));
    f32 f = field48 - 1.0f;
    field48 = f;
    if (f <= 0.0f) {
        field3A = 2;
        mLine.tickKizMarker();
        mInfo.refreshKizLineDisplay(mLine.field26);
        mLine.refreshKizEntryPanes();
    }
}

// 14-color kizuna line palette (.sbss 0x806647e8..0x80664858).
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

// Move state 2: show the cursor phase for the snap state.
void CKizunagram::tickCurByFlag() {
    if (mLine.field24 != 0) {
        mCur.setCurPanePhase(1);
    } else {
        mCur.setCurPanePhase(0);
    }
}

// Once both archives are attached, build a fresh line and hand its panes to the radar.
void CKizunagram::rebuildKizLine() {
// explicit == 0 early-return reproduces retail's beq / bne-b branch pair
    if (field30 == 0 || field34 == 0)
        return;
    field3B = 1;
    mLine = CKizunaLine(field30, field34, fieldDE);
    mLine.buildKizLineLayout();
    mRadar.mField0C =
        mLine.field0C->GetRootPane()->FindPaneByName("nul_scroll", true);
    mRadar.mField10 =
        mLine.field0C->GetRootPane()->FindPaneByName("nul_all", true);
}

// File-load completion: attach the finished archive to a new accessor inside its
// own heap, then build the displays that depend on it.
bool CKizunagram::OnFileEvent(CEventFile* pEventFile) {
    if (field28 == pEventFile->mFileHandle) {
        mMemRegionA.createRegion((int)mtl::MemManager::getHandleMEM2(), 0x40000,
                                 "CKizunagram", 0);
        Class_8045F858 host(&mMemRegionA);
        void* fileData = field28->getData();
        mtl::MemManager::setMemInitFlag(false);
        // Store the accessor straight into the field and re-load it from there
        // at each use - retail never keeps it live in a register across calls.
        field30 = CLibLayout::createArcResourceAccessor();
        field30->Attach(fileData,
                                                           "arc");

        mInfo = CKizunaInfo(field30);
        mInfo.buildInfoLayout();
        mCur = CKizunaCur(field30);
        mCur.buildCurLayout();
        mCur.setCurPanePhase(0xFF);
        mRadar = CKizunaRadar(field30);
        mRadar.buildRadarLayout();

        if (CtrlObjectParam_GetWorkTailValue() == 0 || fieldDE != 0) {
            fieldDC = 4;
        }
        rebuildKizLine();
        field28 = 0;
        mMemRegionA.validateHeap();
        return true;
    }
    if (field2C == pEventFile->mFileHandle) {
        mMemRegionB.createRegion((int)mtl::MemManager::getHandleMEM2(), 0x100,
                                 "CKizunagram_tex", 0);
        // Retail quirk: the branch-2 guard is still constructed against
        // mMemRegionA (r31+8), not the region just created.
        Class_8045F858 host(&mMemRegionA);
        void* fileData = field2C->getData();
        mtl::MemManager::setMemInitFlag(false);
        field34 = CLibLayout::createArcResourceAccessor();
        field34->Attach(fileData,
                                                           "arc");
        rebuildKizLine();
        field2C = 0;
        mMemRegionB.validateHeap();
        return true;
    }
    return false;
}
