#include "kyoshin/CTitleAHelp.hpp"

#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/work/CEventFile.hpp"
#include "revolution/gx/GXTypes.h"

#include <nw4r/lyt.h>
#include <nw4r/ut.h>
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/CQuestWindow_Pane.hpp"

// Help-bar layouts, one per layoutHelpRow() id: the MNU_kyeassign rows shown in
// each button/text slot from left to right (0 = slot hidden).
HelpRow sTitleAHelpRowTable[121] = {
    {{0, 0, 0, 0, 0, 0, 0}}, // 0x00
    {{69, 70, 84, 61, 0, 0, 0}}, // 0x01
    {{100, 0, 0, 0, 0, 0, 0}}, // 0x02
    {{70, 155, 0, 0, 0, 0, 0}}, // 0x03
    {{70, 0, 0, 0, 0, 0, 0}}, // 0x04
    {{86, 0, 0, 0, 0, 0, 0}}, // 0x05
    {{43, 70, 61, 0, 0, 0, 0}}, // 0x06
    {{43, 70, 84, 61, 0, 0, 0}}, // 0x07
    {{43, 57, 84, 61, 0, 0, 0}}, // 0x08
    {{43, 84, 61, 0, 0, 0, 0}}, // 0x09
    {{155, 0, 0, 0, 0, 0, 0}}, // 0x0a
    {{86, 0, 0, 0, 0, 0, 0}}, // 0x0b
    {{155, 57, 84, 0, 0, 0, 0}}, // 0x0c
    {{57, 84, 0, 0, 0, 0, 0}}, // 0x0d
    {{155, 84, 0, 0, 0, 0, 0}}, // 0x0e
    {{84, 0, 0, 0, 0, 0, 0}}, // 0x0f
    {{50, 51, 0, 0, 0, 0, 0}}, // 0x10
    {{0, 0, 0, 0, 0, 0, 0}}, // 0x11
    {{53, 0, 0, 0, 0, 0, 0}}, // 0x12
    {{51, 0, 0, 0, 0, 0, 0}}, // 0x13
    {{55, 56, 57, 58, 0, 0, 0}}, // 0x14
    {{55, 57, 58, 0, 0, 0, 0}}, // 0x15
    {{55, 56, 58, 0, 0, 0, 0}}, // 0x16
    {{55, 58, 0, 0, 0, 0, 0}}, // 0x17
    {{55, 56, 57, 70, 59, 61, 0}}, // 0x18
    {{55, 56, 70, 59, 61, 0, 0}}, // 0x19
    {{55, 56, 57, 70, 84, 61, 0}}, // 0x1a
    {{55, 56, 70, 84, 61, 0, 0}}, // 0x1b
    {{55, 56, 59, 70, 61, 0, 0}}, // 0x1c
    {{55, 56, 84, 70, 61, 0, 0}}, // 0x1d
    {{55, 57, 70, 59, 61, 0, 0}}, // 0x1e
    {{55, 70, 59, 61, 0, 0, 0}}, // 0x1f
    {{55, 57, 70, 84, 61, 0, 0}}, // 0x20
    {{55, 70, 84, 61, 0, 0, 0}}, // 0x21
    {{86, 0, 0, 0, 0, 0, 0}}, // 0x22
    {{155, 57, 70, 59, 0, 0, 0}}, // 0x23
    {{155, 57, 70, 84, 0, 0, 0}}, // 0x24
    {{155, 70, 59, 0, 0, 0, 0}}, // 0x25
    {{155, 70, 84, 0, 0, 0, 0}}, // 0x26
    {{70, 59, 0, 0, 0, 0, 0}}, // 0x27
    {{70, 84, 0, 0, 0, 0, 0}}, // 0x28
    {{70, 59, 0, 0, 0, 0, 0}}, // 0x29
    {{70, 84, 0, 0, 0, 0, 0}}, // 0x2a
    {{100, 0, 0, 0, 0, 0, 0}}, // 0x2b
    {{145, 146, 147, 148, 0, 0, 0}}, // 0x2c
    {{149, 150, 151, 152, 0, 0, 0}}, // 0x2d
    {{155, 0, 0, 0, 0, 0, 0}}, // 0x2e
    {{149, 146, 154, 152, 147, 148, 0}}, // 0x2f
    {{81, 83, 84, 61, 0, 0, 0}}, // 0x30
    {{81, 83, 84, 0, 0, 0, 0}}, // 0x31
    {{93, 0, 0, 0, 0, 0, 0}}, // 0x32
    {{82, 83, 84, 0, 0, 0, 0}}, // 0x33
    {{93, 84, 0, 0, 0, 0, 0}}, // 0x34
    {{85, 83, 0, 0, 0, 0, 0}}, // 0x35
    {{86, 0, 0, 0, 0, 0, 0}}, // 0x36
    {{93, 85, 0, 0, 0, 0, 0}}, // 0x37
    {{93, 86, 0, 0, 0, 0, 0}}, // 0x38
    {{84, 0, 0, 0, 0, 0, 0}}, // 0x39
    {{93, 0, 0, 0, 0, 0, 0}}, // 0x3a
    {{90, 0, 0, 0, 0, 0, 0}}, // 0x3b
    {{94, 95, 0, 0, 0, 0, 0}}, // 0x3c
    {{98, 0, 0, 0, 0, 0, 0}}, // 0x3d
    {{100, 0, 0, 0, 0, 0, 0}}, // 0x3e
    {{62, 63, 64, 65, 0, 0, 0}}, // 0x3f
    {{68, 0, 0, 0, 0, 0, 0}}, // 0x40
    {{62, 63, 65, 0, 0, 0, 0}}, // 0x41
    {{155, 0, 0, 0, 0, 0, 0}}, // 0x42
    {{66, 64, 0, 0, 0, 0, 0}}, // 0x43
    {{66, 0, 0, 0, 0, 0, 0}}, // 0x44
    {{64, 0, 0, 0, 0, 0, 0}}, // 0x45
    {{62, 63, 64, 0, 0, 0, 0}}, // 0x46
    {{62, 63, 0, 0, 0, 0, 0}}, // 0x47
    {{63, 64, 0, 0, 0, 0, 0}}, // 0x48
    {{63, 0, 0, 0, 0, 0, 0}}, // 0x49
    {{101, 0, 0, 0, 0, 0, 0}}, // 0x4a
    {{102, 103, 104, 105, 106, 0, 0}}, // 0x4b
    {{102, 103, 105, 106, 0, 0, 0}}, // 0x4c
    {{103, 104, 105, 106, 0, 0, 0}}, // 0x4d
    {{103, 105, 106, 0, 0, 0, 0}}, // 0x4e
    {{103, 156, 0, 0, 0, 0, 0}}, // 0x4f
    {{109, 110, 0, 0, 0, 0, 0}}, // 0x50
    {{110, 0, 0, 0, 0, 0, 0}}, // 0x51
    {{155, 0, 0, 0, 0, 0, 0}}, // 0x52
    {{123, 115, 116, 114, 0, 0, 0}}, // 0x53
    {{123, 115, 114, 0, 0, 0, 0}}, // 0x54
    {{123, 116, 114, 0, 0, 0, 0}}, // 0x55
    {{115, 116, 114, 0, 0, 0, 0}}, // 0x56
    {{115, 114, 0, 0, 0, 0, 0}}, // 0x57
    {{116, 114, 0, 0, 0, 0, 0}}, // 0x58
    {{124, 0, 0, 0, 0, 0, 0}}, // 0x59
    {{125, 126, 127, 0, 0, 0, 0}}, // 0x5a
    {{129, 134, 130, 127, 0, 0, 0}}, // 0x5b
    {{133, 0, 0, 0, 0, 0, 0}}, // 0x5c
    {{125, 126, 0, 0, 0, 0, 0}}, // 0x5d
    {{129, 134, 130, 0, 0, 0, 0}}, // 0x5e
    {{155, 0, 0, 0, 0, 0, 0}}, // 0x5f
    {{125, 127, 0, 0, 0, 0, 0}}, // 0x60
    {{129, 134, 130, 127, 0, 0, 0}}, // 0x61
    {{133, 0, 0, 0, 0, 0, 0}}, // 0x62
    {{125, 0, 0, 0, 0, 0, 0}}, // 0x63
    {{129, 130, 0, 0, 0, 0, 0}}, // 0x64
    {{155, 0, 0, 0, 0, 0, 0}}, // 0x65
    {{137, 0, 0, 0, 0, 0, 0}}, // 0x66
    {{138, 0, 0, 0, 0, 0, 0}}, // 0x67
    {{139, 0, 0, 0, 0, 0, 0}}, // 0x68
    {{140, 0, 0, 0, 0, 0, 0}}, // 0x69
    {{140, 143, 0, 0, 0, 0, 0}}, // 0x6a
    {{141, 143, 0, 0, 0, 0, 0}}, // 0x6b
    {{161, 162, 0, 0, 0, 0, 0}}, // 0x6c
    {{164, 0, 0, 0, 0, 0, 0}}, // 0x6d
    {{161, 162, 163, 0, 0, 0, 0}}, // 0x6e
    {{159, 0, 0, 0, 0, 0, 0}}, // 0x6f
    {{159, 160, 0, 0, 0, 0, 0}}, // 0x70
    {{158, 0, 0, 0, 0, 0, 0}}, // 0x71
    {{158, 160, 0, 0, 0, 0, 0}}, // 0x72
    {{165, 95, 0, 0, 0, 0, 0}}, // 0x73
    {{100, 0, 0, 0, 0, 0, 0}}, // 0x74
    {{166, 167, 168, 0, 0, 0, 0}}, // 0x75
    {{43, 70, 84, 0, 0, 0, 0}}, // 0x76
    {{100, 0, 0, 0, 0, 0, 0}}, // 0x77
    {{86, 0, 0, 0, 0, 0, 0}}, // 0x78
};

CTitleAHelp::CTitleAHelp(char* arg1, u8 arg2) {
    mFileHandle = nullptr;
    mArcResourceAccessor = nullptr;
    mLayout = nullptr;
    mAnimTrans20 = nullptr;
    mAnimTrans24 = nullptr;
    unk28 = 0;
    unk2c = 0;
    mName = arg1;
    unk34 = arg2;
    unk35 = 0;
    unk36 = 1;
    unk37 = 0;
}






CTitleAHelp::~CTitleAHelp() {}

void CTitleAHelp::CTitleAHelp_load() {
    u32 allocHandle = mtl::MemManager::getHandleMEM2();
    mFileHandle = CDeviceFile::readFile(allocHandle, "menu/jp/TitleAHelp.arc", this, 0, 0);
    CDeviceFile::setHandleFlag1(mFileHandle);
}

void CTitleAHelp::updateHelp() {
    if(unk28 == 0) return;
    switch(unk2c) {
        case 1:
            stepOpenAnim();
            break;
        case 2:
            stepShownAnim();
            break;
        case 4:
            stepCloseAnim();
            break;
        case 5:
            stepHiddenAnim(); // retail falls through to Animate (no break)
    }
    mLayout->Animate(0);
}

void CTitleAHelp::drawHelp(nw4r::lyt::DrawInfo* drawInfo) {
    if (unk28 == 0)
        return;
    drawLayout(mLayout, drawInfo, 0, 1);
}

void CTitleAHelp::teardown() {
    closeFileHandle(&mFileHandle);
    unk28 = 0;
    if(mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mArcResourceAccessor);
    unk4.deleteRegion();
}

int CTitleAHelp::isInitialized() { return unk35; }

u8 CTitleAHelp::isActive() {
	return unk28;
}

int CTitleAHelp::func_801C4124() { return unk36; }

void CTitleAHelp::func_801C412C() {
    if (unk2c == 0) {
        unk2c = 1;
        unk36 = 0;
    }
}

void CTitleAHelp::beginClose() {
    if (unk2c == 3) {
        unk2c = 4;
        unk36 = 0;
    }
}

void CTitleAHelp::reopenFromClose() {
    if(unk37 != 0 && unk2c == 4) {
        unk2c = 2;
        unk36 = 0;
    }
}

void CTitleAHelp::markReplayClose() {
    if(unk2c == 3) {
        unk2c = 4;
        unk36 = 0;
        unk37 = 1;
    }
}

void CTitleAHelp::setNameText(char* arg) {
    if(mLayout == nullptr) return;
    LayoutSetTextBoxFmtValue(mLayout, "txt_tit", arg, 0);
}

// Lays out the title-A help screen: swaps button textures by bdat key assign
// and re-flows help text boxes left-to-right with the shared icon width.
void CTitleAHelp::layoutHelpRow(u8 arg) {
    if (mLayout == nullptr) return;

    HelpRow* row = &sTitleAHelpRowTable[arg];
    char buf1[0x20];
    char buf2[0x20];

    for (u8 i = 0; i < 6; i++) {
        sprintf(buf1, "pic_btn%02d", i);
        sprintf(buf2, "txt_hlp%02d", i);

        u16 tableVal = row->cell[i];
        if (tableVal != 0) {
            setPaneVisible(mLayout->GetRootPane()->FindPaneByName(buf1, true), 1);
            setPaneVisible(mLayout->GetRootPane()->FindPaneByName(buf2, true), 1);

            const char* fileID = "fileID_1";
            if (cf::CfGameManager::isClassicController(-1) != 0) {
                fileID = "fileID_2";
            }

            u16 keyVal = BdatGetU16ByTableKey("MNU_kyeassign", fileID, tableVal);
            char* texName = MakeTplNameSysFile(keyVal);

            nw4r::lyt::ArcResourceAccessor* accessor = ::CUICfManager_getArcResourceAccessor();
            void* resource = accessor->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, NULL);

            if (resource != nullptr) {
                PaneSetTexPaletteByName(mLayout, (const char*)buf1, (TPLPalette*)resource);

                nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(buf1, true);
                if (pane != nullptr) {
                    // Resource -> pointer table -> image header (height @0, width @2).
                    u32* texPtr = *(u32**)((u8*)resource + 8);
                    u16 width = *(u16*)(*texPtr + 2);
                    u16 height = *(u16*)(*texPtr + 0);
                    pane->SetSize(nw4r::lyt::Size((f32)width, (f32)height));
                }
            }

            char* helpText = BdatTouchStringCell("MNU_kyeassign", "help", tableVal);
            LayoutSetTextBoxFmtValue(mLayout, buf2, helpText, 0);
        } else {
            setPaneVisible(mLayout->GetRootPane()->FindPaneByName(buf1, true), 0);
            setPaneVisible(mLayout->GetRootPane()->FindPaneByName(buf2, true), 0);
        }
    }

    // Second pass: flow the text boxes left to right, placing each button icon
    // just left of its text and advancing by measured text + icon width.
    u16 someWidth = 0;
    nw4r::math::VEC3 oldVec;
    char buf3[0x20];
    char buf4[0x20];

    for (u8 i = 0; i < 6; i++) {
        sprintf(buf3, "txt_hlp%02d", i);

        nw4r::lyt::TextBox* textBox = (nw4r::lyt::TextBox*)mLayout->GetRootPane()->FindPaneByName(buf3, true);
        if (!isPaneVisible(textBox)) return;

        if (i == 0) {
            oldVec = textBox->GetTranslate();
        }

        nw4r::math::VEC3 newVec = oldVec;
        newVec.x -= (f32)someWidth;
        textBox->SetTranslate(newVec);

        nw4r::ut::Font* font = const_cast<nw4r::ut::Font*>(textBox->GetFont());
        const wchar_t* text = textBox->GetString();

        u8 j = 0;
        while (text[j] != 0) {
            someWidth += (u16)font->GetCharWidth(text[j]);
            j++;
        }
        someWidth -= 4;

        sprintf(buf4, "pic_btn%02d", i);
        nw4r::lyt::Pane* picPane = mLayout->GetRootPane()->FindPaneByName(buf4, true);

        newVec = oldVec;
        newVec.x -= (f32)someWidth;
        picPane->SetTranslate(newVec);

        someWidth = (f32)someWidth + picPane->GetSize().width;

        if (i < 5) {
            sprintf(buf3, "txt_hlp%02d", i + 1);
            picPane = mLayout->GetRootPane()->FindPaneByName(buf3, true);
            if (!isPaneVisible(picPane)) return;

            wchar_t firstChar = ((nw4r::lyt::TextBox*)picPane)->GetString()[0];
            if (firstChar != 0x2b && firstChar != 0xff0b) {
                someWidth += 0x10;
            }
        } else {
            someWidth += 0x10;
        }
    }
}

bool isPaneVisible(nw4r::lyt::Pane* pane) {
    return pane->IsVisible();
}

void CTitleAHelp::setTitleVisible(bool visible) {
    if(mLayout == nullptr) return;
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("nul_ttl", true);
    setPaneVisible(pane, visible);
}

void CTitleAHelp::setInfoText(char* arg) {
    if(mLayout == nullptr) return;
    LayoutSetTextBoxFmtValue(mLayout, "txt_caution", arg, 0);
}

void CTitleAHelp::setCautionVisible(bool visible) {
    if(mLayout == nullptr) return;
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("nul_caution", true);
    setPaneVisible(pane, visible);
}

void CTitleAHelp::setActive(u8 arg) {
    unk28 = arg;
}

// Retail passes the shared name string plus the .sbss color pairs directly;
// the four GXColorS10 scratch colors live in this TU's .sbss.
CColorS10 sTitleAHelpTevColorA(0xa8, 0x52, 0x08, 0x00);
CColorS10 sCTitleAHelpColorScratch(0xa8, 0x52, 0x08, 0xff);
CColorS10 sTitleAPaneTevColorB(0x05, 0x80, 0xa6, 0x00);
CColorS10 sTitleHelpTevColorAltB(0x05, 0x80, 0xa6, 0xff);
void CTitleAHelp::applyPaneTevColors() {
    PaneMatSetTevColorsByName(mLayout, "txt_tit", (const GXColorS10*)&sTitleAHelpTevColorA, (const GXColorS10*)&sCTitleAHelpColorScratch);
}

void CTitleAHelp::applyPaneTevColorsAlt() {
    PaneMatSetTevColorsByName(mLayout, "txt_tit", (const GXColorS10*)&sTitleAPaneTevColorB, (const GXColorS10*)&sTitleHelpTevColorAltB);
}

void CTitleAHelp::stepOpenAnim() {
    if(advanceAnimTransform(mAnimTrans20, 1.0f)) {
        mLayout->SetAnimationEnable(mAnimTrans20, 0);
        mLayout->SetAnimationEnable(mAnimTrans24, 1);
        unk2c = 2;
    }
}

void CTitleAHelp::stepShownAnim() {
    if(advanceAnimTransform(mAnimTrans24, 1.0f)) {
        unk2c = 3;
        unk36 = 1;
        unk37 = 0;
    }
}

void CTitleAHelp::stepCloseAnim() {
    if(AnimRewindFrame(mAnimTrans24, 1.0f)) {
        if(unk37 == 0) {
            mLayout->SetAnimationEnable(mAnimTrans24, 0);
            mLayout->SetAnimationEnable(mAnimTrans20, 1);
            unk2c = 5;
        } else {
            unk36 = 1;
        }
    }
}

void CTitleAHelp::stepHiddenAnim() {
    if(AnimRewindFrame(mAnimTrans20, 1.0f)) {
        unk2c = 0;
        unk36 = 1;
    }
}

// Retail emits an stmw frame here (-O4,s unit).
bool CTitleAHelp::OnFileEvent(CEventFile* pEventFile) {
    if(mFileHandle == pEventFile->mFileHandle) {
        u32 allocHandle = mtl::MemManager::getHandleMEM2();
        unk4.createRegion(allocHandle, 0x3200, "CTitleAHelp", 1);

        Class_8045F858 memRegion(&unk4);
        u8* data = static_cast<u8*>(mFileHandle->getData());
        mtl::MemManager::setMemInitFlag(false);

        mArcResourceAccessor = CLibLayout::createArcResourceAccessor();
        mArcResourceAccessor->Attach(data, "arc");

        buildLayout(&mLayout, mArcResourceAccessor, "mf00_hlp_tit.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTrans20, mArcResourceAccessor, "mf00_hlp_tit_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimTrans24, mArcResourceAccessor, "mf00_hlp_tit_change.brlan");

        // Retail loads the root pane (layout + 0x10) before the font call and
        // keeps it live across ApplyFontToTxtPanes.
        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        const nw4r::ut::Font* fontHandle = static_cast<IDeviceFontInfo*>(
            CDeviceFont::getFontInfo(1, mLayout))->getFont();
        ApplyFontToTxtPanes(rootPane, fontHandle);

        mLayout->SetAnimationEnable(mAnimTrans24, false);
        mLayout->SetAnimationEnable(mAnimTrans20, true);
        mLayout->Animate(0);

        // Hide the caution pane; retail re-reads layout+0x10 here rather than
        // reusing the root pane held for ApplyFontToTxtPanes.
        setPaneVisible(mLayout->GetRootPane()->FindPaneByName("nul_caution", true), false);

        setNameText(mName);
        layoutHelpRow(unk34);
        unk35 = 1;
        unk28 = 1;
        mFileHandle = nullptr;

        unk4.validateHeap();
        return true;
    }
    return false;
}

inline CColorS10::CColorS10(s16 _r, s16 _g, s16 _b, s16 _a) {
    a = _a;
    b = _b;
    g = _g;
    r = _r;
}

