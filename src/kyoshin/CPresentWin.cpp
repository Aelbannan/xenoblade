#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/MenuUtil.hpp"
#include <nw4r/lyt.h>
#include "kyoshin/CPresentWin.hpp"

#include <stdio.h>
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId

CPresentWin::CPresentWin() {
    mAccessor = nullptr;
    mpLayout = nullptr;
    mAnimIn = nullptr;
    mAnimResult = nullptr;
    mPropPane = nullptr;
    mGiverFace = nullptr;
    mReceiverFace = nullptr;
    mGiverName = nullptr;
    mReceiverName = nullptr;
    mGiverPic = nullptr;
    mReceiverPic = nullptr;
    mIsActive = false;
    mPickReceiver = false;
    mGiver = 0;
    mReceiver = 0;
    mItemNo = 0;
    mIsGiven = false;
    mState = STATE_CLOSED;
    mIsSettled = true;
    mPartyCount = 0;
}

CPresentWin::~CPresentWin() {
}

void CPresentWin::init(nw4r::lyt::ArcResourceAccessor* accessor) {
    mAccessor = accessor;

    buildLayout(&mpLayout, accessor, "mf70_cf60_syswin07.brlyt");
    bindLayoutAnimTransform(mpLayout, &mAnimIn, mAccessor, "mf70_cf60_syswin07_in.brlan");
    bindLayoutAnimTransform(mpLayout, &mAnimResult, mAccessor, "mf70_cf60_syswin07_ef.brlan");

    ApplyFontToTxtPanes(
        mpLayout->GetRootPane(),
        CDeviceFont::getFontInfo(1)->getFont());

    mpLayout->SetAnimationEnable(mAnimResult, false);
    mpLayout->SetAnimationEnable(mAnimIn, true);
    mpLayout->Animate(0);

    nw4r::lyt::Pane* root = mpLayout->GetRootPane();
    mPropPane = root->FindPaneByName("nul_proportion", 1);
    mGiverFace = root->FindPaneByName("nul_pcface01", 1);
    mReceiverFace = root->FindPaneByName("nul_pcface02", 1);
    mGiverName = root->FindPaneByName("txt_pcname01", 1);
    mReceiverName = root->FindPaneByName("txt_pcname02", 1);
    mGiverPic = root->FindPaneByName("pic_pcface01", 1);
    mReceiverPic = root->FindPaneByName("pic_pcface02", 1);

    mpLayout->GetRootPane()->FindPaneByName("nul_slct", 1)->SetVisible(false);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_sysmes00", "", nullptr);
    SetLayoutSelfText(mGiverName, "", nullptr);
    SetLayoutSelfText(mReceiverName, "", nullptr);

    char* closeText = BdatGetStrByTableKey("MNU_kyeassign", "help", 0x2b);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_close00", closeText, nullptr);

    const char* iconColumn1 = cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1";
    char* texName1 = MakeTplNameSysFile(BdatGetU16ByTableKey("MNU_kyeassign", iconColumn1, 0x2b));
    nw4r::lyt::ArcResourceAccessor* resAcc1 = CUICfManager::getArcResourceAccessor();
    TPLPalette* tex1 = (TPLPalette*)resAcc1->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName1, nullptr);
    if (tex1) {
        PaneSetTexPaletteByName(mpLayout, "pic_btn00", tex1);
        TPLHeader* header1 = tex1->descriptorArray->textureHeader;
        u16 width1 = header1->width;
        u16 height1 = header1->height;
        nw4r::lyt::Pane* pane1 = mpLayout->GetRootPane()->FindPaneByName("pic_btn00", 1);
        if (pane1) {
            nw4r::lyt::Size size1(width1, height1);
            pane1->SetSize(size1);
        }
    }

    char* changeText = BdatGetStrByTableKey("MNU_kyeassign", "help", 0x9b);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_change00", changeText, nullptr);

    const char* iconColumn2 = cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1";
    char* texName2 = MakeTplNameSysFile(BdatGetU16ByTableKey("MNU_kyeassign", iconColumn2, 0x9b));
    nw4r::lyt::ArcResourceAccessor* resAcc2 = CUICfManager::getArcResourceAccessor();
    TPLPalette* tex2 = (TPLPalette*)resAcc2->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName2, nullptr);
    if (tex2) {
        PaneSetTexPaletteByName(mpLayout, "pic_btn02", tex2);
        TPLHeader* header2 = tex2->descriptorArray->textureHeader;
        u16 width2 = header2->width;
        u16 height2 = header2->height;
        nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName("pic_btn02", 1);
        if (pane2) {
            nw4r::lyt::Size size2(width2, height2);
            pane2->SetSize(size2);
        }
    }
}

void CPresentWin::update() {
    if (!mIsActive) {
        return;
    }
    switch (mState) {
    case STATE_OPENING:
        stepOpenAnim();
        break;
    case STATE_CLOSING:
        stepCloseAnim();
        break;
    case STATE_RESULT:
        stepResultAnim();
        break;
    }
    mpLayout->Animate(0);
}

void CPresentWin::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (!mIsActive) return;
    if (mState == STATE_CLOSED) return;
    drawLayout(mpLayout, drawInfo, 0, 1);
}

void CPresentWin::term() {
    CDeviceVI::waitForDrawDone();
    mIsActive = false;
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
    mAccessor = nullptr;
}

bool CPresentWin::isActive() { return mIsActive; }

bool CPresentWin::isSettled() { return mIsSettled; }

// Opens the window with the first party member as the giver and nobody to receive.
void CPresentWin::open() {
    if (mState != STATE_CLOSED) return;
    mState = STATE_OPENING;
    mIsSettled = false;
    mIsActive = true;
    collectParty();
    showGiver();

    SetLayoutSelfText(mReceiverName, "", nullptr);
    TPLPalette* tex = (TPLPalette*)mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
    if (tex) {
        PaneSetTexPalette(mReceiverPic, tex);
    }

    char* closeText = BdatGetStrByTableKey("MNU_kyeassign", "help", 0x2b);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_close00", closeText, nullptr);
    char* changeText = BdatGetStrByTableKey("MNU_kyeassign", "help", 0x9b);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_change00", changeText, nullptr);

    const char* iconColumn = cf::CfGameManager::isClassicController(-1)
                              ? "fileID_2"
                              : "fileID_1";
    char* texName = MakeTplNameSysFile(BdatGetU16ByTableKey("MNU_kyeassign", iconColumn, 0x9b));
    nw4r::lyt::ArcResourceAccessor* resAcc = CUICfManager::getArcResourceAccessor();
    TPLPalette* tex2 = (TPLPalette*)resAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr);
    if (tex2) {
        PaneSetTexPaletteByName(mpLayout, "pic_btn02", tex2);
        TPLHeader* header = tex2->descriptorArray->textureHeader;
        u16 width = header->width;
        u16 height = header->height;
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("pic_btn02", 1);
        if (pane) {
            nw4r::lyt::Size size(width, height);
            pane->SetSize(size);
        }
    }
    playUISound(0xd);
}

void CPresentWin::close() {
    if (mState != STATE_OPEN) return;
    mState = STATE_CLOSING;
    mIsSettled = false;
    playUISound(0xe);
}

// Gives the item: the table of affinity gains per item says how much the receiver likes it. The
// amount picks the icon and the sound and changes the affinity of the two characters.
void CPresentWin::give() {
    if (mState != STATE_OPEN) return;

    u32 itemId = BdatGetItemId(mItemNo);

    int pc = getPcId(mReceiver);
    if (pc == cf::CHARA_FIORA_MECHON) pc = cf::CHARA_FIORA; // they share a column

    char column[0x20];
    sprintf(column, "FSplus%d", pc);

    int affinity = BdatGetS8Direct(cf::CfBdat::spItmCollectListFileData, column, itemId);

    if ((s8)affinity < 0) {
        // Disliked
        mpLayout->GetRootPane()->FindPaneByName("nul_anim_b", 1)->SetVisible(true);
        mpLayout->GetRootPane()->FindPaneByName("nul_anim_g", 1)->SetVisible(false);
        mpLayout->GetRootPane()->FindPaneByName("pic_kiz_b", 1)->SetVisible(true);

        TPLPalette* tex;
        if ((s8)affinity <= -0x32) {
            tex = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf00_com00_kizp04.tpl", nullptr);
        } else if ((s8)affinity <= -0x10) {
            tex = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf00_com00_kizp02.tpl", nullptr);
        } else {
            tex = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf00_com00_kizp01.tpl", nullptr);
        }
        if (tex) {
            PaneSetTexPaletteByName(mpLayout, "pic_kiz_b", tex);
        }
    } else {
        // Liked
        mpLayout->GetRootPane()->FindPaneByName("nul_anim_b", 1)->SetVisible(false);
        mpLayout->GetRootPane()->FindPaneByName("nul_anim_g", 1)->SetVisible(true);
        mpLayout->GetRootPane()->FindPaneByName("pic_kiz_g", 1)->SetVisible(true);

        TPLPalette* tex;
        if ((s8)affinity >= 0x12c) {
            tex = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf00_com00_kizp00.tpl", nullptr);
        } else if ((s8)affinity >= 0x32) {
            tex = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf00_com00_kizp04.tpl", nullptr);
        } else if ((s8)affinity >= 0x15) {
            tex = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf00_com00_kizp03.tpl", nullptr);
        } else if ((s8)affinity >= 0x10) {
            tex = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf00_com00_kizp02.tpl", nullptr);
        } else {
            tex = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf00_com00_kizp01.tpl", nullptr);
        }
        if (tex) {
            PaneSetTexPaletteByName(mpLayout, "pic_kiz_g", tex);
        }
    }

    if ((s8)affinity >= 1 || (s8)affinity != 0) {
        if ((s8)affinity >= 1) {
            playUISound(0x34);
        } else {
            playUISound(0x36);
        }
        u32 giver = getPcId(mGiver);
        u32 receiver = getPcId(mReceiver);
        AdjustRelateValue(giver, receiver, (s8)affinity);
    }
    char* closeText = BdatGetStrByTableKey("MNU_kyeassign", "help", 0x2c);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_close00", closeText, nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_change00", "", nullptr);

    TPLPalette* tex = (TPLPalette*)mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
    if (tex) {
        PaneSetTexPaletteByName(mpLayout, "pic_btn02", tex);
    }

    mState = STATE_RESULT;
    mIsSettled = false;
    mpLayout->SetAnimationEnable(mAnimIn, false);
    mpLayout->SetAnimationEnable(mAnimResult, true);
    mAnimResult->SetFrame(0.0f);
}

void CPresentWin::setItem(u16 itemNo) {
    mItemNo = itemNo;
    char* name = BuildItemNameStr(itemNo);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_sysmes00", name, nullptr);
}

// Previous party member for the side being picked. The receiver is never the giver.
void CPresentWin::prevPc() {
    if (mIsGiven) return;
    if (mPickReceiver) {
        mReceiver = (u8)(mReceiver - 1);
        if ((s8)mReceiver < 0) mReceiver = mPartyCount - 1;
        if ((s8)mReceiver == (s8)mGiver) {
            mReceiver = (u8)(mReceiver - 1);
            if ((s8)mReceiver < 0) mReceiver = mPartyCount - 1;
        }
        showReceiver();
    } else {
        mGiver = (u8)(mGiver - 1);
        if ((s8)mGiver < 0) mGiver = mPartyCount - 1;
        showGiver();
    }
}

// Next party member for the side being picked. The receiver is never the giver.
void CPresentWin::nextPc() {
    if (mIsGiven) return;
    if (mPickReceiver) {
        mReceiver = (u8)(mReceiver + 1);
        if ((s8)mReceiver >= mPartyCount) mReceiver = 0;
        if ((s8)mReceiver == (s8)mGiver) {
            mReceiver = (u8)(mReceiver + 1);
            if ((s8)mReceiver >= mPartyCount) mReceiver = 0;
        }
        showReceiver();
    } else {
        mGiver = (u8)(mGiver + 1);
        if ((s8)mGiver >= mPartyCount) mGiver = 0;
        showGiver();
    }
}

void CPresentWin::movePrevPc() { prevPc(); }

// Goes on from the giver to the receiver, or back.
void CPresentWin::toggleReceiver() {
    mPickReceiver ^= 1;
    if (mPickReceiver) {
        if ((s8)mReceiver == (s8)mGiver) {
            mReceiver = (u8)(mGiver + 1);
            if ((s8)mReceiver >= mPartyCount) mReceiver = 0;
        }
        showReceiver();
    } else {
        SetLayoutSelfText(mReceiverName, "", nullptr);
        TPLPalette* tex = (TPLPalette*)mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
        if (tex) {
            PaneSetTexPalette(mReceiverPic, tex);
        }
    }
}

bool CPresentWin::isPickingReceiver() { return mPickReceiver; }

bool CPresentWin::isGiven() { return mIsGiven; }

// Position of the face being picked, for the cursor.
nw4r::math::VEC3 CPresentWin::getFacePos() {
    nw4r::math::VEC3 v = AccumPaneWorldPos(mPickReceiver ? mReceiverFace : mGiverFace);
    v.x = v.x * mPropPane->GetScale().x;
    return v;
}

u8 CPresentWin::getGiver() { return getPcId(mGiver); }

u8 CPresentWin::getReceiver() { return getPcId(mReceiver); }

void CPresentWin::stepOpenAnim() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mState = STATE_OPEN;
        mIsSettled = true;
    }
}

void CPresentWin::stepCloseAnim() {
    if (AnimRewindFrame(mAnimIn, 1.0f)) {
        mState = STATE_CLOSED;
        mIsSettled = true;
        mPickReceiver = false;
        mIsGiven = false;
        mIsActive = false;
    }
}

void CPresentWin::stepResultAnim() {
    if (advanceAnimTransform(mAnimResult, 1.0f) != 0) {
        mState = STATE_OPEN;
        mIsSettled = true;
        mpLayout->SetAnimationEnable(mAnimResult, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mIsGiven = true;
        mpLayout->GetRootPane()->FindPaneByName("nul_anim_b", 1)->SetVisible(false);
        mpLayout->GetRootPane()->FindPaneByName("nul_anim_g", 1)->SetVisible(false);
    }
}

void CPresentWin::showGiver() {
    u8 pcId = getPcId(mGiver);
    char* name = BdatGetStrDirect(::cf::CfBdat::spBtlPcListFileData, "name", pcId);
    SetLayoutSelfText(mGiverName, name, nullptr);
    u16 iconNo = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", pcId);
    TPLPalette* tex = (TPLPalette*)mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, MakeTplNameSysFile(iconNo), nullptr);
    if (tex != nullptr) {
        PaneSetTexPalette(mGiverPic, tex);
    }
}

void CPresentWin::showReceiver() {
    u8 pcId = getPcId(mReceiver);
    char* name = BdatGetStrDirect(::cf::CfBdat::spBtlPcListFileData, "name", pcId);
    SetLayoutSelfText(mReceiverName, name, nullptr);
    u16 iconNo = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", pcId);
    TPLPalette* tex = (TPLPalette*)mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, MakeTplNameSysFile(iconNo), nullptr);
    if (tex != nullptr) {
        PaneSetTexPalette(mReceiverPic, tex);
    }
}

void CPresentWin::collectParty() {
    mPartyCount = 0;
    u8 count = getPartyCount();
    for (u8 i = 0; i < count; i++) {
        u8 pcId = getPartyPcId(i);
        if (pcId <= 8) {
            u8 idx = mPartyCount;
            mParty[idx] = pcId;
            mPartyCount = idx + 1;
        }
    }
}

u8 CPresentWin::getPcId(u32 index) {
    if (index >= mPartyCount) return 0;
    return mParty[index];
}
