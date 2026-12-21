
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

// PS kernels defined further down in this TU.
extern "C" void kizAddVec3(float* dst, const float* a, const float* b);
extern "C" void kizScaleVec3(float* dst, const float* src, float scale);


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
    char nameBuf[0x20];

    buildLayout(&field0C, field4, "mf40_kiz_line.brlyt");
    bindLayoutAnimTransform(field0C, &field10, field4, "mf40_kiz_line_scale1.brlan");

    // Bind the device font to the layout's root pane.
    nw4r::lyt::Pane* rootPane =
        (field0C)->GetRootPane();
    const nw4r::ut::Font* font = static_cast<IDeviceFontInfo*>(
        CDeviceFont::getFontInfo(1, field0C))->getFont();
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
    nw4r::lyt::Layout* layout = field0C;
    u8 lang = (u8)gCurFldMapRow;
    if (lang == 0x19) {
        PaneMatSetTevColorsByName(layout, "pic_bg", &kizLineTevColorRegion19First, &kizLineTevColorRegion19Second);
        PaneSetVtxColorPairsByName(layout, "pic_bg", (int)0xF9FFF2FF, 0x94AA8CFF);
    } else if (lang == 0x1A) {
        PaneMatSetTevColorsByName(layout, "pic_bg", &kizLineTevColorRegion1AFirst, &kizLineTevColorRegion1ASecond);
        PaneSetVtxColorPairsByName(layout, "pic_bg", -1, 0x8CA0EBFF);
    } else {
        switch (MapValueToRank6(lang)) {
        case 0:
        case 1:
            PaneMatSetTevColorsByName(layout, "pic_bg", &kizLineTevColorRank01First, &kizLineTevColorRank01Second);
            PaneSetVtxColorPairsByName(layout, "pic_bg", -1, 0xEEB88AFF);
            break;
        case 2:
            PaneMatSetTevColorsByName(layout, "pic_bg", &kizLineTevColorRank2First, &kizLineTevColorRank2Second);
            PaneSetVtxColorPairsByName(layout, "pic_bg", -1, 0xE0C072FF);
            break;
        case 3:
            PaneMatSetTevColorsByName(layout, "pic_bg", &kizLineTevColorRank3First, &kizLineTevColorRank3Second);
            PaneSetVtxColorPairsByName(layout, "pic_bg", -1, 0xE1F8A8FF);
            break;
        case 4:
            PaneMatSetTevColorsByName(layout, "pic_bg", &kizLineTevColorRank4First, &kizLineTevColorRank4Second);
            PaneSetVtxColorPairsByName(layout, "pic_bg", -1, 0xB4DEFFFF);
            break;
        case 5:
            PaneMatSetTevColorsByName(layout, "pic_bg", &kizLineTevColorRank5First, &kizLineTevColorRank5Second);
            PaneSetVtxColorPairsByName(layout, "pic_bg", -1, 0xBCBAE6FF);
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

    u16 id;
    if (this->field3D == 0) {
        id = (u16)CtrlObjectParam_GetWorkTailValue();
    } else {
        id = 0;
    }

    if (id != 0) {
        this->field26 = id;
        BdatFileData* mgr = ::cf::CfBdat::spFldNpcListFileData;
        nw4r::lyt::Pane* rootP =
            (field0C)->GetRootPane();

        // Pull both anchor panes and shift posA by the BDAT-scaled delta of
        // posB so posA ends up at the mirrored display position.
        nw4r::lyt::Pane* resA = rootP->FindPaneByName("nul_scroll", true);
        nw4r::math::VEC3 posA = resA->GetTranslate();
        nw4r::lyt::Pane* resB = rootP->FindPaneByName("face_icon", true);
        nw4r::math::VEC3 posB = resB->GetTranslate();

        s16 vx = BdatGetS16Direct(mgr, "rlt_posX", id);
        s16 vy = BdatGetS16Direct(mgr, "rlt_posY", id);
        nw4r::math::VEC3 delta;
        delta.x = (f32)vx;
        delta.y = (f32)vy;
        delta.z = 0.0f;
        nw4r::math::VEC3Sub((nw4r::math::VEC3*)&posB.x,
                            (const nw4r::math::VEC3*)&posB.x,
                            (const nw4r::math::VEC3*)&delta.x);
        kizAddVec3(&posA.x, &posA.x, &posB.x);

        resA = rootP->FindPaneByName("nul_scroll", true);
        resA->SetTranslate(posA);

        if (CtrlRemote_TouchBitByArg(BdatGetU16Direct(mgr, "rlt_meet", id) + 0xa20) != 0) {
        char* texRowName = BdatGetPtrDirect(mgr, "rlt_face", id);
        if (strcmp(texRowName, "") != 0) {
            char* tplName =
                MakeTplNameSysFile(BdatGetU16Direct(mgr, "rlt_texture", id));
            TPLPalette* pal =
                static_cast<TPLPalette*>(field8->GetResource(0x74696D67, tplName, 0));
            if (pal != 0) {
                nw4r::lyt::Picture* pic =
                    new (CLibLayout::getAllocHandle()) nw4r::lyt::Picture(nw4r::lyt::TexMap(pal, 0));
                char picNameBuf[0x20];
                sprintf(picNameBuf, "%s", texRowName);
                pic->SetName(picNameBuf);

                // Position the picture from the same BDAT columns (z fixed).
                s16 px = BdatGetS16Direct(mgr, "rlt_posX", id);
                s16 py = BdatGetS16Direct(mgr, "rlt_posY", id);
                nw4r::math::VEC3 picPos;
                picPos.x = (f32)px;
                picPos.y = (f32)py;
                picPos.z = 0.0f;
                pic->SetTranslate(picPos);

                setPaneVisible(pic, 1);
                nw4r::lyt::Pane* picParent =
                    (field0C)->GetRootPane()->FindPaneByName("face_icon", true);
                picParent->AppendChild(pic);
            }
        }
        }
    } else {
        // No current kizuna: reset state, sum the two anchor positions and
        // publish the constant-scaled result as the idle cursor position.
        this->field24 = 0;
        this->field26 = 0;
        nw4r::lyt::Pane* rootP =
            (field0C)->GetRootPane();
        nw4r::lyt::Pane* res = rootP->FindPaneByName("nul_scroll", true);
        nw4r::math::VEC3 posBase = res->GetTranslate();
        nw4r::math::VEC3 posCur = res->GetTranslate(); // retail keeps this dead copy
        nw4r::lyt::Pane* resAdd =
            res->FindPaneByName("pic_pcbs", true);
        nw4r::math::VEC3 posAdd = resAdd->GetTranslate();
        kizAddVec3(&posBase.x, &posBase.x, &posAdd.x);
        nw4r::lyt::Pane* resScale =
            res->FindPaneByName("pic_pcbs", true);
        nw4r::lyt::Size scalePair = resScale->GetSize();
        nw4r::math::VEC3 scaled;
        kizScaleVec3(&scaled.x, &posBase.x, -1.0f);
        field18 = scaled;
        this->field24 = 1;
        (void)posCur;
        placeKizMarker(field18);
    }

    sKizRowCursor = 0;
    sKizRevealCursor = 0;
    refreshKizEntryPanes();

    // Pick the progress message tag from the game-progress byte at 0x20.
    u32 prog20 = (u16)CtrlRemote_TouchBitByArg(0x20);
    const char* msg;
    if (prog20 >= 0x64) {
        if (prog20 >= 0x89) {
            msg = (prog20 >= 0x113) ? "mf40_kiz_pc06.tpl" : "mf40_kiz_pc05.tpl";
        } else {
            msg = (prog20 >= 0x80) ? "mf40_kiz_pc04.tpl" : "mf40_kiz_pc03.tpl";
        }
    } else if (prog20 >= 0x2a) {
        msg = (prog20 >= 0x45) ? "mf40_kiz_pc02.tpl" : "mf40_kiz_pc00.tpl";
    } else if (prog20 >= 0xb) {
        msg = "mf40_kiz_pc01.tpl";
    } else {
        msg = "mf40_kiz_pc00.tpl";
    }

    TPLPalette* msgTex = static_cast<TPLPalette*>(field4->GetResource(0x74696D67, msg, 0));
    if (msgTex != 0) {
        PaneSetTexPaletteByName(field0C, "pic_pc", msgTex);
    }

    // Hide the five fixed number/name pane pairs.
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
    BdatFileData* mgr = ::cf::CfBdat::spFldNpcListFileData;
    nw4r::lyt::Layout* lytL = field0C;
    u32 rowCount = Bdat_GetMaxRow_B1EC(mgr);
    LayoutSetTextBoxFmtValue(lytL, "txt_area01_00", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area02_00", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area03_00", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area04_00", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area05_00", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area01_00u", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area02_00u", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area03_00u", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area04_00u", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area05_00u", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area01_00o", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area02_00o", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area03_00o", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area04_00o", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area05_00o", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area01_00r", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area02_00r", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area03_00r", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area04_00r", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area05_00r", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area01_00l", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area02_00l", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area03_00l", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area04_00l", "", 0);
    LayoutSetTextBoxFmtValue(lytL, "txt_area05_00l", "", 0);

    for (u32 j = 1;; j++) {
        if ((s32)(u16)j > (s32)rowCount) {
            break;
        }
        u32 rowProg = BdatGetU16Direct(mgr, "rlt_meet", (u16)j);
        if (rowProg != 0 && CtrlRemote_TouchBitByArg(rowProg + 0xa20) != 0) {
            char* nm = BdatGetPtrDirect(mgr, "rlt_face", (u16)j);
            if (strcmp(nm, "") != 0) {
                u32 colv = BdatGetU16Direct(mgr, "rlt_lnd", (u16)j);
                u32 state =
                    MapValueToRank6(BdatGetU8ByTableKey("landmarklist", "mapID", colv));
                sprintf(nameBuf, "pc_map%02d", (u8)state);
                setPaneVisible(
                    (field0C)->GetRootPane()->FindPaneByName(nameBuf, true),
                    1);
                sprintf(nameBuf, "mapicon_%02d", (u8)state);
                setPaneVisible(
                    (field0C)->GetRootPane()->FindPaneByName(nameBuf, true),
                    1);
                char* label =
                    BdatTouchStringCell("MNU_relate", "name", (u8)state + 0x24);
                sprintf(nameBuf, "txt_area%02d_00", (u8)state);
                LayoutSetTextBoxFmtValue(lytL, nameBuf, label, 0);
                sprintf(nameBuf, "txt_area%02d_00u", (u8)state);
                LayoutSetTextBoxFmtValue(lytL, nameBuf, label, 0);
                sprintf(nameBuf, "txt_area%02d_00o", (u8)state);
                LayoutSetTextBoxFmtValue(lytL, nameBuf, label, 0);
                sprintf(nameBuf, "txt_area%02d_00r", (u8)state);
                LayoutSetTextBoxFmtValue(lytL, nameBuf, label, 0);
                sprintf(nameBuf, "txt_area%02d_00l", (u8)state);
                LayoutSetTextBoxFmtValue(lytL, nameBuf, label, 0);
            }
        }
    }

    // Texture panes for each affinity rank, plus its five progress digits.
    for (u32 k = 1; k <= 5; k++) {
        sprintf(nameBuf, "mapicon_%02d", (u8)k);
        nw4r::lyt::Pane* visPane =
            (field0C)->GetRootPane()->FindPaneByName(nameBuf, true);
        if (isPaneVisible(visPane)) {
            u32 prog = CtrlRemote_TouchBitByArg((u8)k + 0x21);
            const char* texTag = NULL;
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
            if (texTag != NULL) {
                TPLPalette* tpl = static_cast<TPLPalette*>(field4->GetResource(0x74696D67, texTag, 0));
                if (tpl != 0) {
                    sprintf(nameBuf, "pc_map%02d", (u8)k);
                    PaneSetTexPaletteByName(field0C, nameBuf, tpl);
                }
            }
            for (u32 d = 0; d < 5; d++) {
                sprintf(nameBuf, "pic_est%02d_m%02d", (u8)(d + 1), (u8)k);
                nw4r::lyt::Pane* pane =
                    (field0C)->GetRootPane()->FindPaneByName(nameBuf, true);
                setPaneVisible(pane,
                              prog - d * 2000 >= 2000);
            }
        }
    }
}

// Paired-single VEC3 kernels (dst = a + b, dst = src * scale). Retail bodies are pure
// psq_l/ps_add|ps_muls0/psq_st with no frame (r3=dst, r4=a/src, r5=b, f1=scale), which
// scalar C++ cannot produce. Isolated Gekko paired-single backend (PLAN.md 17.6).
// Retail places them directly after buildKizLineLayout, their first caller, which is
// where MWCC emits an uninlined weak inline - see followups.
#if defined(__MWERKS__) && !defined(NONMATCHING)
extern "C" asm void kizAddVec3(register float* dst, register const float* a,
                                  register const float* b) {
    nofralloc
    psq_l f0, 0(r4), 0, 0
    psq_l f1, 0(r5), 0, 0
    ps_add f2, f0, f1
    psq_l f0, 8(r4), 1, 0
    psq_l f1, 8(r5), 1, 0
    psq_st f2, 0(r3), 0, 0
    ps_add f2, f0, f1
    psq_st f2, 8(r3), 1, 0
    blr
}
#else
extern "C" void kizAddVec3(float* dst, const float* a, const float* b) {
    dst[0] = a[0] + b[0];
    dst[1] = a[1] + b[1];
    dst[2] = a[2] + b[2];
}
#endif

#if defined(__MWERKS__) && !defined(NONMATCHING)
extern "C" asm void kizScaleVec3(register float* dst, register const float* src,
                                  register float scale) {
    nofralloc
    psq_l f0, 0(r4), 0, 0
    ps_muls0 f2, f0, f1
    psq_l f0, 8(r4), 1, 0
    psq_st f2, 0(r3), 0, 0
    ps_muls0 f2, f0, f1
    psq_st f2, 8(r3), 1, 0
    blr
}
#else
extern "C" void kizScaleVec3(float* dst, const float* src, float scale) {
    dst[0] = src[0] * scale;
    dst[1] = src[1] * scale;
    dst[2] = src[2] * scale;
}
#endif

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
    // Statement order is load-bearing for byte-identity (MWCC scheduling):
    // x offset, both C1-scaled bounds, y offset, then the two C2 bounds.
    // The `arg` parameter must stay non-const: const-qualified TBAA changes
    // the store/commit schedule and breaks the match. Residual vs retail is
    // pure float register coloring only (0 structural, no reloc drift).
    pos.x = pos.x + arg.x;
    f32 minX, minY, maxX, maxY;
    minX = 0.5f * size.width;
    minY = 0.5f * size.height;
    pos.y += arg.y;
    maxX = -1.0f * minX;
    maxY = -1.0f * minY;
    if (pos.x > minX) pos.x = minX;
    if (pos.x < maxX) pos.x = maxX;
    if (pos.y > minY) pos.y = minY;
    if (pos.y < maxY) pos.y = maxY;
    res->SetTranslate(pos);
}

// Walk the face icons: snap to the first one within range (selecting it when
// well inside), else snap to the player base. Plays the confirm sound once.
int CKizunaLine::tickKizMarker() {
    this->field24 = 0;
    this->field26 = 0;
    // retail reloads field0C per access (no cached child pointer)
    nw4r::lyt::Pane* linePane =
        this->field0C->GetRootPane()->FindPaneByName("nul_scroll", true);
    nw4r::lyt::Pane* tagPane =
        this->field0C->GetRootPane()->FindPaneByName("face_icon", true);
    // the second pane embeds a tag processor at +0x10 driving the iteration
    nw4r::lyt::Pane::PaneList& list = tagPane->GetChildList();
    nw4r::math::VEC3 linePos = linePane->GetTranslate();   // saved before the walk
    nw4r::math::VEC3 tagPos = tagPane->GetTranslate();
    nw4r::lyt::Pane::PaneList::Iterator cur = list.GetBeginIter();
    f32 c50 = 28.0f;
    f32 nearThr = (c50 + c50) * (c50 + c50);
    while (cur != list.GetEndIter()) {
        nw4r::math::VEC3 work = linePos;
        // retail materializes the item position copy (@0x6c) before the
        // delta temp (@0x48), then adds into work in place
        nw4r::math::VEC3 itemPos = cur->GetTranslate();
        nw4r::math::VEC3 delta;
        kizAddVec3(&delta.x, &tagPos.x, &itemPos.x);
        kizAddVec3(&work.x, &work.x, &delta.x);
        // retail negates y before x
        f32 ny = -work.y;
        f32 nx = -work.x;
        f32 distSq = ny * ny + nx * nx;
        if (distSq <= nearThr) {
            nw4r::math::VEC3 scaled;
            nw4r::math::VEC2 snapA(1.0f, 1.0f);
            cur->SetScale(snapA);
            kizScaleVec3(&scaled.x, &work.x, -1.0f);
            this->field18 = scaled;
            // threshold recomputed from the constant at the use site
            // (retail does not cache it across the loop)
            f32 snapR = 4.0f;
            if (distSq <= (snapR + snapR) * (snapR + snapR)) {
                this->field26 = findKizByName(cur->GetName());
            }
            if (this->field3C == 0) {
                this->field3C = 1;
                playUISound(0x7b);
            }
            return 1;
        } else {
            nw4r::math::VEC2 far_(0.5f, 0.5f);
            cur->SetScale(far_);
            cur++;
        }
    }
    // list exhausted: ease toward the pane's registered position.
    // retail copies linePos into its own slot (@0x60) before fetching
    // the registered pane, then adds the registered pos in place.
    nw4r::math::VEC3 eased = linePos;
    nw4r::lyt::Pane* reg1 = linePane->FindPaneByName("pic_pcbs", true);
    nw4r::math::VEC3 regPos = reg1->GetTranslate();
    kizAddVec3(&eased.x, &eased.x, &regPos.x);
    nw4r::lyt::Pane* reg2 = linePane->FindPaneByName("pic_pcbs", true);
    nw4r::lyt::Size sz = reg2->GetSize();
    f32 rad = 0.5f * (sz.width - 96.0f);
    f32 distSq2 = -eased.y * -eased.y + -eased.x * -eased.x;
    if (distSq2 <= (rad + rad) * (rad + rad)) {
        nw4r::math::VEC3 scaled;
        kizScaleVec3(&scaled.x, &eased.x, -1.0f);
        this->field18 = scaled;
        u8 played = this->field3C;
        this->field24 = 1;
        if (played == 0) {
            this->field3C = 1;
            playUISound(0x7b);
        }
        return 1;
    }
    this->field3C = 0;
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

    BdatFileData* mgr = ::cf::CfBdat::spFldNpcListFileData;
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
    this->field40 = this->field40 + 1.0f;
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
    this->field40 = this->field40 - 1.0f;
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
    BdatFileData* mgr = ::cf::CfBdat::spFldNpcListFileData;
    u16 limit = (u16)(Bdat_GetMaxRow_B1EC(mgr) - 0x64);
    // Unsigned 64-bit subtract; its high word gates the legacy tint below.
    u64 sub = 0x155;
    u64 chk = CtrlRemote_TouchBitByArg(0x20) - sub;
    f32 scale = 0.5f;
    f32 posZ = 0.0f;
    u32 i = 0;
    u32 feConst = 0xfe;
    u32 texTag = 0x74696d67;
    u32 tintColor = 0x777777ff;

    for (; i < 0x10; i++, sKizRowCursor = sKizRowCursor + 1) {
        u16 cnt = sKizRowCursor;
        if (cnt >= limit) {
            return true;
        }
        u16 id = cnt + 0x65;
        u16 curId = (this->field3D == 0) ? (u16)CtrlObjectParam_GetWorkTailValue() : 0;
        if (curId == id) {
            continue;
        }
        {
            u32 tinted = 0;
            if ((u32)(chk >> 32) != 0 && id == 0x30a) {
                tinted = CtrlRemote_TouchBitByArg(0x54b) >= feConst;
            }
            u16 unlockId = BdatGetU16Direct(mgr, "rlt_meet", id);
            if (CtrlRemote_TouchBitByArg(unlockId + 0xa20) == 0) {
                continue;
            }
            char* nameStr = BdatGetPtrDirect(mgr, "rlt_face", id);
            if (strcmp(nameStr, "") == 0) {
                continue;
            }
            char* texName =
                MakeTplNameSysFile(BdatGetU16Direct(mgr, "rlt_texture", id));
            TPLPalette* pal = static_cast<TPLPalette*>(field8->GetResource(texTag, texName, 0));
            nw4r::lyt::Picture* pic = NULL;
            if (pal != 0) {
                pic = new (CLibLayout::getAllocHandle())
                    nw4r::lyt::Picture(nw4r::lyt::TexMap(pal, 0));
            }
            {
                nw4r::math::VEC2 pairA(scale, scale);
                pic->SetScale(pairA);
                char name[0x40];
                sprintf(name, "%s", nameStr);
                pic->SetName(name);
                s16 px = BdatGetS16Direct(mgr, "rlt_posX", id);
                s16 py = BdatGetS16Direct(mgr, "rlt_posY", id);
                nw4r::math::VEC3 v;
                v.x = (f32)px;
                v.y = (f32)py;
                v.z = posZ;
                pic->SetTranslate(v);
                setPaneVisible(pic, 1);
                nw4r::lyt::Pane* parent = this->field0C->GetRootPane()->FindPaneByName("face_icon", true);
                parent->AppendChild(pic);
            }
            if (tinted != 0) {
                PaneSetVtxColorAll(pic, tintColor);
            } else if (CtrlRemote_TouchBitByArg(0x20) >= 0x167) {
                int w = BdatGetSexFlag(id);
                if ((u8)(w + 0xfe) <= 1) {
                    PaneSetVtxColorAll(pic, tintColor);
                }
            }
        }
    }
    return false;
}

// Reveal up to 16 relation lines per frame, starting at sKizRevealCursor, and bind
// each line texture for its unlock state. Returns true once every row is done.
bool CKizunaLine::revealKizEntries() {
    // declaration/statement order mirrors retail's register assignment
    // (self=r28, str=r26, fp=r31, count=r30, i=r29, tag-const=r27)
    char buf[0x24];

    Bdat_GetTable_AA34();
    void* fp = getFP("JNL_relatelist");
    u32 count = Bdat_GetMaxRow_B1EC(fp) & 0xffff;

    for (u32 i = 0; i < 0x10; i++) {
        u16 cnt = sKizRevealCursor;
        if ((u32)cnt >= count) {
            return true;
        }
        u32 id = (cnt + 1) & 0xffff;
        char* rowName = BdatGetPtrDirect(fp, "pain1", id);
        nw4r::lyt::Pane* pane =
            this->field0C->GetRootPane()->FindPaneByName(rowName, true);
        enum RevealState {
            REVEAL_STATE_LOCKED = 0,
            REVEAL_STATE_LEVEL_E = 1,
            REVEAL_STATE_LEVEL_D = 2,
            REVEAL_STATE_LEVEL_C = 3,
            REVEAL_STATE_LEVEL_B = 4,
            REVEAL_STATE_LEVEL_A = 5
        };
        u32 state = CtrlRemote_TouchBitByArg(id + 0x608) & 0xff;
        if (pane != NULL) {
            setPaneVisible(pane, state != REVEAL_STATE_LOCKED);
        }
        if (state == REVEAL_STATE_LOCKED) {
            // still locked: just advance the cursor
            sKizRevealCursor = sKizRevealCursor + 1;
            continue;
        }

        // Per-state tag: pick the formatted texture name from this row's tag.
        char* tag = BdatGetPtrDirect(fp, "pain_txt1", id);
        switch (state) {
        case REVEAL_STATE_LEVEL_E:
            if (strcmp(tag, "txt_relate07") == 0) {
                sprintf(buf, "mf40_kiz_000line_e00.tpl");
            } else if (strcmp(tag, "txt_relate13") == 0) {
                sprintf(buf, "mf40_kiz_000line_e00.tpl");
            } else if (strcmp(tag, "txt_relate05") == 0) {
                sprintf(buf, "mf40_kiz_018line_e00.tpl");
            } else if (strcmp(tag, "txt_relate03") == 0) {
                sprintf(buf, "mf40_kiz_045line_e00.tpl");
            } else if (strcmp(tag, "txt_relate16") == 0) {
                sprintf(buf, "mf40_kiz_045line_e00.tpl");
            } else if (strcmp(tag, "txt_relate01") == 0) {
                sprintf(buf, "mf40_kiz_090line_e00.tpl");
            } else if (strcmp(tag, "txt_relate02") == 0) {
                sprintf(buf, "mf40_kiz_135line_e00.tpl");
            } else if (strcmp(tag, "txt_relate15") == 0) {
                sprintf(buf, "mf40_kiz_135line_e00.tpl");
            } else if (strcmp(tag, "txt_relate04") == 0) {
                sprintf(buf, "mf40_kiz_162line_e00.tpl");
            } else {
                sprintf(buf, "none");
            }
            break;
        case REVEAL_STATE_LEVEL_D:
            if (strcmp(tag, "txt_relate07") == 0) {
                sprintf(buf, "mf40_kiz_000line_d00.tpl");
            } else if (strcmp(tag, "txt_relate13") == 0) {
                sprintf(buf, "mf40_kiz_000line_d00.tpl");
            } else if (strcmp(tag, "txt_relate05") == 0) {
                sprintf(buf, "mf40_kiz_018line_d00.tpl");
            } else if (strcmp(tag, "txt_relate03") == 0) {
                sprintf(buf, "mf40_kiz_045line_d00.tpl");
            } else if (strcmp(tag, "txt_relate16") == 0) {
                sprintf(buf, "mf40_kiz_045line_d00.tpl");
            } else if (strcmp(tag, "txt_relate01") == 0) {
                sprintf(buf, "mf40_kiz_090line_d00.tpl");
            } else if (strcmp(tag, "txt_relate02") == 0) {
                sprintf(buf, "mf40_kiz_135line_d00.tpl");
            } else if (strcmp(tag, "txt_relate15") == 0) {
                sprintf(buf, "mf40_kiz_135line_d00.tpl");
            } else if (strcmp(tag, "txt_relate04") == 0) {
                sprintf(buf, "mf40_kiz_162line_d00.tpl");
            } else {
                sprintf(buf, "none");
            }
            break;
        case REVEAL_STATE_LEVEL_C:
            if (strcmp(tag, "txt_relate07") == 0) {
                sprintf(buf, "mf40_kiz_000line_c00.tpl");
            } else if (strcmp(tag, "txt_relate13") == 0) {
                sprintf(buf, "mf40_kiz_000line_c00.tpl");
            } else if (strcmp(tag, "txt_relate05") == 0) {
                sprintf(buf, "mf40_kiz_018line_c00.tpl");
            } else if (strcmp(tag, "txt_relate03") == 0) {
                sprintf(buf, "mf40_kiz_045line_c00.tpl");
            } else if (strcmp(tag, "txt_relate16") == 0) {
                sprintf(buf, "mf40_kiz_045line_c00.tpl");
            } else if (strcmp(tag, "txt_relate01") == 0) {
                sprintf(buf, "mf40_kiz_090line_c00.tpl");
            } else if (strcmp(tag, "txt_relate02") == 0) {
                sprintf(buf, "mf40_kiz_135line_c00.tpl");
            } else if (strcmp(tag, "txt_relate15") == 0) {
                sprintf(buf, "mf40_kiz_135line_c00.tpl");
            } else if (strcmp(tag, "txt_relate04") == 0) {
                sprintf(buf, "mf40_kiz_162line_c00.tpl");
            } else {
                sprintf(buf, "none");
            }
            break;
        case REVEAL_STATE_LEVEL_B:
            if (strcmp(tag, "txt_relate07") == 0) {
                sprintf(buf, "mf40_kiz_000line_b00.tpl");
            } else if (strcmp(tag, "txt_relate13") == 0) {
                sprintf(buf, "mf40_kiz_000line_b00.tpl");
            } else if (strcmp(tag, "txt_relate05") == 0) {
                sprintf(buf, "mf40_kiz_018line_b00.tpl");
            } else if (strcmp(tag, "txt_relate03") == 0) {
                sprintf(buf, "mf40_kiz_045line_b00.tpl");
            } else if (strcmp(tag, "txt_relate16") == 0) {
                sprintf(buf, "mf40_kiz_045line_b00.tpl");
            } else if (strcmp(tag, "txt_relate01") == 0) {
                sprintf(buf, "mf40_kiz_090line_b00.tpl");
            } else if (strcmp(tag, "txt_relate02") == 0) {
                sprintf(buf, "mf40_kiz_135line_b00.tpl");
            } else if (strcmp(tag, "txt_relate15") == 0) {
                sprintf(buf, "mf40_kiz_135line_b00.tpl");
            } else if (strcmp(tag, "txt_relate04") == 0) {
                sprintf(buf, "mf40_kiz_162line_b00.tpl");
            } else {
                sprintf(buf, "none");
            }
            break;
        case REVEAL_STATE_LEVEL_A:
            if (strcmp(tag, "txt_relate07") == 0) {
                sprintf(buf, "mf40_kiz_000line_a00.tpl");
            } else if (strcmp(tag, "txt_relate13") == 0) {
                sprintf(buf, "mf40_kiz_000line_a00.tpl");
            } else if (strcmp(tag, "txt_relate05") == 0) {
                sprintf(buf, "mf40_kiz_018line_a00.tpl");
            } else if (strcmp(tag, "txt_relate03") == 0) {
                sprintf(buf, "mf40_kiz_045line_a00.tpl");
            } else if (strcmp(tag, "txt_relate16") == 0) {
                sprintf(buf, "mf40_kiz_045line_a00.tpl");
            } else if (strcmp(tag, "txt_relate01") == 0) {
                sprintf(buf, "mf40_kiz_090line_a00.tpl");
            } else if (strcmp(tag, "txt_relate02") == 0) {
                sprintf(buf, "mf40_kiz_135line_a00.tpl");
            } else if (strcmp(tag, "txt_relate15") == 0) {
                sprintf(buf, "mf40_kiz_135line_a00.tpl");
            } else if (strcmp(tag, "txt_relate04") == 0) {
                sprintf(buf, "mf40_kiz_162line_a00.tpl");
            } else {
                sprintf(buf, "none");
            }
            break;
        }

        if (pane != NULL) {
            TPLPalette* tex = static_cast<TPLPalette*>(field8->GetResource(0x74696D67, buf, 0));
            if (tex != 0) {
                PaneSetTexPalette(pane, tex);
            }
        }
        sKizRevealCursor = sKizRevealCursor + 1;
    }
    return false;
}


// Selects the kizuna entry matching the given context-item name (the item's
// +0xBC string): walk all BDAT rows, compare each row's name against it, and
// return the first row id whose unlock progress flag (row value + 0xa20) is set.
u16 CKizunaLine::findKizByName(const char* name) {
    BdatFileData* mgr = ::cf::CfBdat::spFldNpcListFileData;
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
    f32 f = this->field38 + 1.0f;
    this->field38 = f;
    if (f >= 17.0f) {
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
    f32 f = this->field38 + 1.0f;
    this->field38 = f;
    if (f >= 9.0f) {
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
void CKizunaLine::rewriteKizEntryText(u32 a) {
    if (field36 == 0) {
        return;
    }
    if (a > 1) {
        return;
    }

    BdatFileData* mgr = ::cf::CfBdat::spFldNpcListFileData;
    char* curName = BdatGetPtrDirect(mgr, "rlt_face", field36);

    // 4-byte (3 chars + NUL) name copies compared as words
    char nameCur[4];
    copyKizTag3(nameCur, curName);

    void* fp = getFP("JNL_relatelist");
    u16 count = (u16)Bdat_GetMaxRow_B1EC(fp);

    // shared arc string table base (CSE'd into a register across the loop)

    // fourcc of the texture tag ('timg'), hoisted out of the loop by MWCC
    int timg = 0x74696d67;

        char nameRow[4];
        char nameRowAlt[4];
        char fmtBuf[0x20];
        for (u32 i = 1; (u16)i <= count; i++) {
            char* rowName = BdatGetPtrDirect(fp, "pain1", i);
            copyKizTag3(nameRow, rowName);
            copyKizTag3(nameRowAlt, rowName + 3);

        // word compare: current name equals the row name or its offset-3 form
        if (*(s32*)nameCur != *(s32*)nameRow && *(s32*)nameCur != *(s32*)nameRowAlt) {
            continue;
        }

        nw4r::lyt::Pane* paneA =
            field0C->GetRootPane()->FindPaneByName(curName, true);
        nw4r::lyt::Pane* paneB =
            field0C->GetRootPane()->FindPaneByName(rowName, true);
        if (paneA == NULL || paneB == NULL) {
            continue;
        }

        u8 state = (u8)CtrlRemote_TouchBitByArg(i + 0x608);
        if (state != 0) {
            // Per-state label: pick the format string from the row's tag name.
            // (the tag lookup is repeated in every arm, matching retail)
            if (state == 1) {
                char* label = BdatGetPtrDirect(fp, "pain_txt1", i);
                if (strcmp(label, "txt_relate07") == 0 || strcmp(label, "txt_relate13") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_000line_e%02d.tpl", a);
                } else if (strcmp(label, "txt_relate05") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_018line_e%02d.tpl", a);
                } else if (strcmp(label, "txt_relate03") == 0 || strcmp(label, "txt_relate16") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_045line_e%02d.tpl", a);
                } else if (strcmp(label, "txt_relate01") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_090line_e%02d.tpl", a);
                } else if (strcmp(label, "txt_relate02") == 0 || strcmp(label, "txt_relate15") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_135line_e%02d.tpl", a);
                } else if (strcmp(label, "txt_relate04") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_162line_e%02d.tpl", a);
                }
            } else if (state == 2) {
                char* label = BdatGetPtrDirect(fp, "pain_txt1", i);
                if (strcmp(label, "txt_relate07") == 0 || strcmp(label, "txt_relate13") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_000line_d%02d.tpl", a);
                } else if (strcmp(label, "txt_relate05") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_018line_d%02d.tpl", a);
                } else if (strcmp(label, "txt_relate03") == 0 || strcmp(label, "txt_relate16") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_045line_d%02d.tpl", a);
                } else if (strcmp(label, "txt_relate01") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_090line_d%02d.tpl", a);
                } else if (strcmp(label, "txt_relate02") == 0 || strcmp(label, "txt_relate15") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_135line_d%02d.tpl", a);
                } else if (strcmp(label, "txt_relate04") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_162line_d%02d.tpl", a);
                }
            } else if (state == 3) {
                char* label = BdatGetPtrDirect(fp, "pain_txt1", i);
                if (strcmp(label, "txt_relate07") == 0 || strcmp(label, "txt_relate13") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_000line_c%02d.tpl", a);
                } else if (strcmp(label, "txt_relate05") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_018line_c%02d.tpl", a);
                } else if (strcmp(label, "txt_relate03") == 0 || strcmp(label, "txt_relate16") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_045line_c%02d.tpl", a);
                } else if (strcmp(label, "txt_relate01") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_090line_c%02d.tpl", a);
                } else if (strcmp(label, "txt_relate02") == 0 || strcmp(label, "txt_relate15") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_135line_c%02d.tpl", a);
                } else if (strcmp(label, "txt_relate04") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_162line_c%02d.tpl", a);
                }
            } else if (state == 4) {
                char* label = BdatGetPtrDirect(fp, "pain_txt1", i);
                if (strcmp(label, "txt_relate07") == 0 || strcmp(label, "txt_relate13") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_000line_b%02d.tpl", a);
                } else if (strcmp(label, "txt_relate05") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_018line_b%02d.tpl", a);
                } else if (strcmp(label, "txt_relate03") == 0 || strcmp(label, "txt_relate16") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_045line_b%02d.tpl", a);
                } else if (strcmp(label, "txt_relate01") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_090line_b%02d.tpl", a);
                } else if (strcmp(label, "txt_relate02") == 0 || strcmp(label, "txt_relate15") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_135line_b%02d.tpl", a);
                } else if (strcmp(label, "txt_relate04") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_162line_b%02d.tpl", a);
                }
            } else if (state == 5) {
                char* label = BdatGetPtrDirect(fp, "pain_txt1", i);
                if (strcmp(label, "txt_relate07") == 0 || strcmp(label, "txt_relate13") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_000line_a%02d.tpl", a);
                } else if (strcmp(label, "txt_relate05") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_018line_a%02d.tpl", a);
                } else if (strcmp(label, "txt_relate03") == 0 || strcmp(label, "txt_relate16") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_045line_a%02d.tpl", a);
                } else if (strcmp(label, "txt_relate01") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_090line_a%02d.tpl", a);
                } else if (strcmp(label, "txt_relate02") == 0 || strcmp(label, "txt_relate15") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_135line_a%02d.tpl", a);
                } else if (strcmp(label, "txt_relate04") == 0) {
                    sprintf(fmtBuf, "mf40_kiz_162line_a%02d.tpl", a);
                }
            }

            // Bind the shared 'timg' texture resource onto the refreshed pane.
            TPLPalette* tex = static_cast<TPLPalette*>(field4->GetResource(timg, fmtBuf, 0));
            if (tex != NULL) {
                PaneSetTexPalette(paneB, tex);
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
        static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(1, mField08))->getFont();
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

    BdatFileData* mgr = ::cf::CfBdat::spFldNpcListFileData;

    // Progress-column color selector: look up the row value then map it to a
    // color index; the low byte picks which timg texture tag to bind.
    u16 progRow = BdatGetU16Direct(mgr, "rlt_lnd", v);
    u8 colIdx = BdatGetU8ByTableKey("landmarklist", "mapID", progRow);
    TPLPalette* texName = NULL;
    switch (MapValueToRank6(colIdx)) {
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
    char* stageLabel;
    switch ((u8)BdatGetSexFlag(v)) {
    case 0:
        stageLabel = BdatTouchStringCell("MNU_relate", "name", 0x16);
        break;
    case 1:
        stageLabel = BdatTouchStringCell("MNU_relate", "name", 0x17);
        break;
    case 2:
        stageLabel = BdatTouchStringCell("MNU_relate", "name", 0x18);
        break;
    case 3:
        stageLabel = BdatTouchStringCell("MNU_relate", "name", 0x19);
        break;
    case 4:
        stageLabel = BdatTouchStringCell("MNU_relate", "name", 0x1a);
        break;
    case 5:
        stageLabel = BdatTouchStringCell("MNU_relate", "name", 0x1b);
        break;
    case 6:
        stageLabel = BdatTouchStringCell("MNU_relate", "name", 0x1c);
        break;
    case 7:
        stageLabel = BdatTouchStringCell("MNU_relate", "name", 0x1d);
        break;
    case 8:
        stageLabel = BdatTouchStringCell("MNU_relate", "name", 0x1e);
        break;
    case 9:
        stageLabel = BdatTouchStringCell("MNU_relate", "name", 0x18);
        break;
    case 10:
        stageLabel = BdatTouchStringCell("MNU_relate", "name", 0x19);
        break;
    default:
        stageLabel = BdatTouchStringCell("MNU_relate", "name", 0x16);
        break;
    }
    LayoutSetTextBoxFmtValue(mField08, "txt_info04", stageLabel, 0);

    // Heart-level icon name from the heart-state table (0 hides the icon).
    char* heartLabel;
    switch ((u8)MapSexFlagGroup(v)) {
    case 0:
        heartLabel = NULL;
        break;
    case 1:
        heartLabel = BdatTouchStringCell("MNU_relate", "name", 0x20);
        break;
    case 2:
        heartLabel = BdatTouchStringCell("MNU_relate", "name", 0x21);
        break;
    case 3:
        heartLabel = BdatTouchStringCell("MNU_relate", "name", 0x22);
        break;
    case 4:
        heartLabel = BdatTouchStringCell("MNU_relate", "name", 0x23);
        break;
    case 5:
        heartLabel = BdatTouchStringCell("MNU_relate", "name", 0x24);
        break;
    }
    LayoutSetTextBoxFmtValue(mField08, "txt_info05", heartLabel, 0);

    // Encounter counter, both names, formatted "current/max" heart counts.
    setLayoutTextBoxNumber(
        mField08, "txt_info06_00",
        (u8)BdatGetU16Direct(mgr, "rlt_age", v));
    LayoutSetTextBoxFmtValue(mField08, "txt_info06_01",
                  BdatTouchStringCell("MNU_relate", "name", 0x15), 0);
    LayoutSetTextBoxFmtValue(mField08, "txt_info02",
                  BdatGetPtrDirect(mgr, "rlt_job", v), 0);
    u8 heartsCur = BdatGetU8Direct(mgr, "range_s", v);
    u8 heartsMax = BdatGetU8Direct(mgr, "range_e", v);
    char buf[0x14];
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
