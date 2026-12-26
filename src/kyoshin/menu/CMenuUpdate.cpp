// The message that something has changed. This file is compiled without inlining: every small inline function is
// called and stands behind its first caller.
#include "kyoshin/cf/CfBdat.hpp"
#include <string.h>
#include <types.h>
#include "kyoshin/menu/CMenuUpdate.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CHelpManager.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "kyoshin/menu/CMenuSkipTimer.hpp"
#include "monolib/util/FixStr.hpp"
#include <revolution/gx/GXPixel.h>
#include <revolution/gx/GXTypes.h>
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_pane.h>
#include <nw4r/lyt/lyt_animation.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include <nw4r/lyt/lyt_resourceAccessor.h>
#include <nw4r/lyt/lyt_arcResourceAccessor.h>
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/menu/CMenuKizunaTalk.hpp"
#include "kyoshin/menu/CMenuQstCnt.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/CUIWindowManager.hpp"

// name-guess: the open window.
CMenuUpdate* gpMenuUpdate;

CMenuUpdate::CMenuUpdate(CScn* scene, u32 type, u32 id, u32 target, u32 delta)
    : mScene(scene), mAnimIn(nullptr), mAnimKizunaIn(nullptr), mActiveAnim(nullptr) {
    mMode = MODE_IDLE;
    f32 zero = 0.0f;
    mFloat128 = zero;
    mTutorialWait = zero;
    memset(mEntries, 0, sizeof(mEntries));
    memset(&mCurrent, 0, sizeof(mCurrent));

    UpsertEntry(type, id, target, delta);
}

CMenuUpdate::~CMenuUpdate() {}

void CMenuUpdate::Init() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mMemRegion.createRegion(handle, 0x4000, "CMenuUpdate", 0);

    CLayoutRegionScope stackObj(&mMemRegion);

    nw4r::lyt::ArcResourceAccessor* accessor =
        CUICfManager::getArcResourceAccessor();
    buildLayout(&mLayout, accessor, "mf70_cf52_sideinfo.brlyt");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimIn, accessor, "mf70_cf52_sideinfo_in.brlan");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimKizunaIn, accessor, "mf70_cf52_sideinfo_kizuna_in.brlan");

    IDeviceFontInfo* fontInfo = CDeviceFont::getFontInfo(1);
    ApplyFontToTxtPanes(mLayout->GetRootPane(), fontInfo->getFont());

    // Disable the alt animation, enable the main one, then tick the layout.
    mLayout->SetAnimationEnable(mAnimKizunaIn, false);
    mLayout->SetAnimationEnable(mAnimIn, true);
    mLayout->Animate(0);

    setBlocking(false);
    mScene->addRenderCB(this, 7, 0);
    mMemRegion.validateHeap();
}

void CMenuUpdate::Term() {
    CDeviceVI::waitForDrawDone();
    mScene->removeRenderCB(this);
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    mMemRegion.deleteRegion();
    gpMenuUpdate = nullptr;
}

void CMenuUpdate::Move() {
    CTaskGame* taskGame = CTaskGame::getInstance();
    if (taskGame->isExiting() || isPauseFlagSet(PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;
    if (CheckBootGates()) return;

    switch ((int)mMode) {
    case MODE_START: EnterMode1Chime(); break;
    case MODE_SHOW: MaintainActive(); break;
    case MODE_IDLE: GuardFirstEntry(); break;
    }

    mLayout->Animate(0);
}

void CMenuUpdate::cbRenderBefore(CScn*) {
    CTaskGame* taskGame = CTaskGame::getInstance();
    if (taskGame->isExiting() || isPauseFlagSet(PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;
    if (CheckBootGates()) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);

    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

// Opens the message or adds one to the open message. Mode 6 is the help for a buff,
// which can be limited to the first time.
CMenuUpdate* CMenuUpdate::create(CProcess* process, CScn* scene, int mode, int id, int target, int delta) {
    if (mode == 2) { cf::CHelpManager::getInstance()->setKizunaChanged(); }
    if (mode == 6) {
        u16 result = BdatGetU16Direct(getBuffTable(), "help", id);
        if (!result) return nullptr;
        if (getGameFlag(id + FLAG_BUFF_HELP)) {
            if (isBuffHelpOnce()) {
                return nullptr;
            }
        } else {
            setGameFlag(id + FLAG_BUFF_HELP, 1);
        }
    }
    if (gpMenuUpdate != nullptr) {
        gpMenuUpdate->UpsertEntry(mode, id, target, delta);
        return nullptr;
    }
    mtl::ALLOC_HANDLE workMem = CWorkThreadSystem::getWorkMem();
    CMenuUpdate* obj = new (workMem)
        CMenuUpdate(scene, mode, id, target, delta);
    gpMenuUpdate = obj;
    gpMenuUpdate->Regist(process, 0);
    return gpMenuUpdate;
}

// The original has these two functions of CHelpManager in this file.
void cf::CHelpManager::setKizunaChanged() { mKizunaChanged = true; }
cf::CHelpManager* cf::CHelpManager::getInstance() { return cf::CHelpManager::sInstance; }
BdatHeader* getBuffTable() { return ::cf::CfBdat::spBtlBuffListFileData; }
void CMenuUpdate::requestRemove() {
    if (gpMenuUpdate) {
        gpMenuUpdate->setRemoveRequest(true);
    }
}

// Shows a picture with a formatted name in the message.
void CMenuUpdate::FormatNotifyText(const char* name, const char* fmtArg) {
    if (!name) return;
    if (!fmtArg) return;

    ml::FixStr<32> buf;
    buf.format("%s.tpl", fmtArg);
    const char* str = buf.c_str();

    nw4r::lyt::ResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();
    TPLPalette* text = static_cast<TPLPalette*>(accessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, str, nullptr));
    if (text) PaneSetTexPaletteByName(mLayout, name, text);
}

// Shows the texts, pictures and animation of the current message.
void CMenuUpdate::RebindLayout() {
    mLayout->UnbindAllAnimation();

    // Shared icon texture: message id picked by controller type.
    char* icon = MakeTplNameSysFile(
        BdatGetU16ByTableKey("MNU_kyeassign",
                      cf::CfGameManager::isClassicController(-1) ? "fileID_2"
                                                           : "fileID_1",
                      0x2a));
    TPLPalette* tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                    ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE /* 'timg' */, icon, nullptr));
    if (tex != nullptr) {
        PaneSetTexPaletteByName(mLayout, "pic_button_q", tex);
        PaneSetTexPaletteByName(mLayout, "pic_button_g", tex);
        PaneSetTexPaletteByName(mLayout, "pic_button_b", tex);

        // Size the button panes to the first texture of the palette.
        u32 width = tex->descriptorArray->textureHeader->width;
        u32 height = tex->descriptorArray->textureHeader->height;

        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("pic_button_q", true);
        if (pane != nullptr) {
            pane->SetSize(nw4r::lyt::Size(width, height));
        }
        pane = mLayout->GetRootPane()->FindPaneByName("pic_button_g", true);
        if (pane != nullptr) {
            pane->SetSize(nw4r::lyt::Size(width, height));
        }
        pane = mLayout->GetRootPane()->FindPaneByName("pic_button_b", true);
        if (pane != nullptr) {
            pane->SetSize(nw4r::lyt::Size(width, height));
        }
    }

    char* animName =
        BdatTouchStringCell("MNU_kyeassign", "help",
                      0x2a);
    LayoutSetTextBoxFmtValue(mLayout, "txt_kakunin_q", animName, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_kakunin_g", animName, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_kakunin_b", animName, nullptr);

    nw4r::lyt::Pane* paneA = mLayout->GetRootPane()->FindPaneByName("nul_kizuna", true);
    nw4r::lyt::Pane* paneB = mLayout->GetRootPane()->FindPaneByName("nul_quest", true);
    nw4r::lyt::Pane* paneC = mLayout->GetRootPane()->FindPaneByName("nul_gram", true);
    nw4r::lyt::Pane* paneD = mLayout->GetRootPane()->FindPaneByName("nul_buf", true);
    paneA->SetVisible(false);
    paneB->SetVisible(false);
    paneC->SetVisible(false);
    paneD->SetVisible(false);

    switch (mCurrent.mType) {
    case CUIWindowManager::NOTICE_QUEST:
        paneB->SetVisible(true);
        mActiveAnim = mAnimIn;
        break;

    TPLPalette* res;
    case CUIWindowManager::NOTICE_KIZUNAGRAM: {
        paneC->SetVisible(true);
        res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                  ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf70_cf52_sideinfo03.tpl", nullptr));
        if (res != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_icon_g", res);
        }
        mActiveAnim = mAnimIn;
        break;
    }

    case CUIWindowManager::NOTICE_TOWN_AFFINITY: {
        const char* faceArea = "mf00_com12_face_area";
        char* s = BdatTouchStringCell("SYS_filelist", "filename", mCurrent.mId + 0x6f);
        FormatNotifyText("pic_face00", faceArea);
        FormatNotifyText("pic_face01", s);

        // The picture depends on the kind of the message.
        res = nullptr;
        switch (mCurrent.mTarget) {
        case 1:
            res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                      ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com12_face_area01.tpl", nullptr));
            break;
        case 2:
            res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                      ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com12_face_area02.tpl", nullptr));
            break;
        case 3:
            res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                      ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com12_face_area03.tpl", nullptr));
            break;
        case 4:
            res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                      ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com12_face_area04.tpl", nullptr));
            break;
        case 5:
            res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                      ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com12_face_area05.tpl", nullptr));
            break;
        }
        if (res != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_face00", res);
        }

        // Counter sign selects the countdown vs count-up gauge group; the
        // magnitude picks the number-strip texture bound to the gauge pane.
        if (mCurrent.mDelta < 0) {
            mLayout->GetRootPane()->FindPaneByName("nul_anim_b", true)->SetVisible(true);
            mLayout->GetRootPane()->FindPaneByName("nul_anim_g", true)->SetVisible(false);
            mLayout->GetRootPane()->FindPaneByName("pic_kiz_b", true)->SetVisible(false);
            mLayout->GetRootPane()->FindPaneByName("pic_rp_b", true)->SetVisible(true);
            if (mCurrent.mDelta <= -200) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_rp03.tpl",
                    nullptr));
            } else if (mCurrent.mDelta <= -100) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_rp02.tpl",
                    nullptr));
            } else {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_rp01.tpl",
                    nullptr));
            }
            if (res != nullptr) {
                PaneSetTexPaletteByName(mLayout, "pic_rp_b", res);
            }
        } else {
            mLayout->GetRootPane()->FindPaneByName("nul_anim_b", true)->SetVisible(false);
            mLayout->GetRootPane()->FindPaneByName("nul_anim_g", true)->SetVisible(true);
            mLayout->GetRootPane()->FindPaneByName("pic_kiz_g", true)->SetVisible(false);
            mLayout->GetRootPane()->FindPaneByName("pic_rp_g", true)->SetVisible(true);
            if (mCurrent.mDelta >= 500) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_rp00.tpl",
                    nullptr));
            } else if (mCurrent.mDelta >= 300) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_rp04.tpl",
                    nullptr));
            } else if (mCurrent.mDelta >= 200) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_rp03.tpl",
                    nullptr));
            } else if (mCurrent.mDelta >= 100) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_rp02.tpl",
                    nullptr));
            } else {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_rp01.tpl",
                    nullptr));
            }
            if (res != nullptr) {
                PaneSetTexPaletteByName(mLayout, "pic_rp_g", res);
            }
        }
        paneA->SetVisible(true);
        mActiveAnim = mAnimKizunaIn;
        break;
    }

    case CUIWindowManager::NOTICE_PARTY_AFFINITY: {
        // Later in the story the faces are other ones.
        u32 wideFlag = 0;
        u32 len = BdatGetU16ByTableKey("JNL_PCrelatelist",
                                "flg_s1", 5);
        if ((u32)getGameFlag(FLAG_SCENARIO) >= (u32)(u16)len) {
            wideFlag = 1;
        }

        // Columns of the faces before and after that.
        const char* face1Cols[2] = {"face_n01", "face_m01"};
        const char* face2Cols[2] = {"face_n02", "face_m02"};
        u16 faces[2];
        faces[0] = BdatGetU16ByTableKey("JNL_PClinelist", face1Cols[wideFlag], mCurrent.mTarget);
        faces[1] = BdatGetU16ByTableKey("JNL_PClinelist", face2Cols[wideFlag], mCurrent.mTarget);
        char* names[2];
        names[0] = BdatTouchStringCell("SYS_filelist", "filename", faces[0]);
        names[1] = BdatTouchStringCell("SYS_filelist", "filename", faces[1]);
        FormatNotifyText("pic_face00", names[0]);
        FormatNotifyText("pic_face01", names[1]);
        PaneSetVtxColorByName(mLayout, "pic_face00", -1);

        if (mCurrent.mDelta < 0) {
            mLayout->GetRootPane()->FindPaneByName("nul_anim_b", true)->SetVisible(true);
            mLayout->GetRootPane()->FindPaneByName("nul_anim_g", true)->SetVisible(false);
            mLayout->GetRootPane()->FindPaneByName("pic_kiz_b", true)->SetVisible(true);
            mLayout->GetRootPane()->FindPaneByName("pic_rp_b", true)->SetVisible(false);
            if (mCurrent.mDelta <= -50) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_kizp04.tpl",
                    nullptr));
            } else if (mCurrent.mDelta <= -16) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_kizp02.tpl",
                    nullptr));
            } else {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_kizp01.tpl",
                    nullptr));
            }
            if (res != nullptr) {
                PaneSetTexPaletteByName(mLayout, "pic_kiz_b", res);
            }
        } else {
            mLayout->GetRootPane()->FindPaneByName("nul_anim_b", true)->SetVisible(false);
            mLayout->GetRootPane()->FindPaneByName("nul_anim_g", true)->SetVisible(true);
            mLayout->GetRootPane()->FindPaneByName("pic_kiz_g", true)->SetVisible(true);
            mLayout->GetRootPane()->FindPaneByName("pic_rp_g", true)->SetVisible(false);
            if (mCurrent.mDelta >= 300) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_kizp00.tpl",
                    nullptr));
            } else if (mCurrent.mDelta >= 50) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_kizp04.tpl",
                    nullptr));
            } else if (mCurrent.mDelta >= 21) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_kizp03.tpl",
                    nullptr));
            } else if (mCurrent.mDelta >= 16) {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_kizp02.tpl",
                    nullptr));
            } else {
                res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_kizp01.tpl",
                    nullptr));
            }
            if (res != nullptr) {
                PaneSetTexPaletteByName(mLayout, "pic_kiz_g", res);
            }
        }
        paneA->SetVisible(true);
        mActiveAnim = mAnimKizunaIn;
        break;
    }

    case CUIWindowManager::NOTICE_BUFF:
        LayoutSetTextBoxFmtValue(mLayout, "txt_buf",
                      BdatGetPtrDirect(getBuffTable(),
                                    "name", mCurrent.mId),
                      nullptr);
        paneD->SetVisible(true);
        mActiveAnim = mAnimIn;
        break;

    case CUIWindowManager::NOTICE_TUTORIAL: {
        paneC->SetVisible(true);
        res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                  ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_tut.tpl", nullptr));
        if (res != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_icon_g", res);
        }
        mActiveAnim = mAnimIn;
        break;
    }
    }

    mLayout->BindAnimation(mActiveAnim);
    mLayout->SetAnimationEnable(mActiveAnim, true);
    mActiveAnim->SetFrame(0.0f);
    mLayout->Animate(0);
}

// Queues a message. Types below 4 wait only once, type 6 once for each help.
void CMenuUpdate::UpsertEntry(int type, u32 id, u32 target, u32 delta) {
    u32 targetCopy = target;
    u32 idCopy = id;
    u32 deltaCopy = delta;

    // The original does not look at the last of the eight entries here.
    int found = 0;
    if (mEntries[0].mType == CUIWindowManager::NOTICE_NONE) found = 1;
    else if (mEntries[1].mType == CUIWindowManager::NOTICE_NONE) found = 1;
    else if (mEntries[2].mType == CUIWindowManager::NOTICE_NONE) found = 1;
    else if (mEntries[3].mType == CUIWindowManager::NOTICE_NONE) found = 1;
    else if (mEntries[4].mType == CUIWindowManager::NOTICE_NONE) found = 1;
    else if (mEntries[5].mType == CUIWindowManager::NOTICE_NONE) found = 1;
    else if (mEntries[6].mType == CUIWindowManager::NOTICE_NONE) found = 1;
    if (!found) return;

    if (type < CUIWindowManager::NOTICE_TOWN_AFFINITY) {
        if (mCurrent.mType == type) return;
        for (u8 i = 0; i < 8; i++) {
            CMenuUpdateEntry* e = &mEntries[i];
            if (e->mType == type) return;
            if (e->mType == CUIWindowManager::NOTICE_NONE) {
                *e = CMenuUpdateEntry(type, idCopy, targetCopy, deltaCopy);
                if (!isRemoveRequested()) return;
                setRemoveRequest(false);
                return;
            }
        }
        return;
    }

    if (type == CUIWindowManager::NOTICE_BUFF) {
        if (mCurrent.mId == (int)idCopy) return;
        // The same message is waiting already.
        u8 i;
        for (i = 0; i < 8; i++) {
            CMenuUpdateEntry* e = &mEntries[i];
            if (e->mType == CUIWindowManager::NOTICE_BUFF && e->mId == (int)idCopy) return;
        }
        for (i = 0; i < 8; i++) {
            CMenuUpdateEntry* e = &mEntries[i];
            if (e->mType == CUIWindowManager::NOTICE_NONE) {
                *e = CMenuUpdateEntry(type, idCopy, targetCopy, deltaCopy);
                if (!isRemoveRequested()) return;
                setRemoveRequest(false);
                return;
            }
        }
        return;
    }

    // The new message goes behind those about affinity and before the others.
    CMenuUpdateEntry keepA[8];

    u8 i;
    u8 nA = 0;
    for (i = 0; i < 8; i++) {
        CMenuUpdateEntry* e = &mEntries[i];
        if (e->mType != CUIWindowManager::NOTICE_TOWN_AFFINITY && e->mType != CUIWindowManager::NOTICE_PARTY_AFFINITY) break;
        keepA[nA++] = *e;
    }

    CMenuUpdateEntry keepB[8];

    u8 idx = nA;
    u8 nB = 0;
    for (; idx < 8; idx++) {
        if (mEntries[idx].mType == CUIWindowManager::NOTICE_NONE) break;
        keepB[nB++] = mEntries[idx];
    }

    for (u8 k = 0; k < 8; k++) {
        mEntries[k] = CMenuUpdateEntry();
    }

    // Back into the table: those of type 4 and 5, the new one, the others.
    u8 w = 0;
    for (u8 j = 0; j < nA; j++) {
        mEntries[w++] = keepA[j];
    }

    mEntries[w++] = CMenuUpdateEntry(type, idCopy, targetCopy, deltaCopy);

    for (u8 j = 0; j < nB; j++) {
        mEntries[w++] = keepB[j];
    }
}

int CMenuUpdate::CheckBootGates() {
    if (!isKizunaTalk() && !cf::CfGameManager::testGameFlags(GAME_FLAG_TALK_EVENT) &&
        cf::CfGameManager::testGameFlags((int)(GAME_MASK_BUSY | GAME_FLAG_EVENT | GAME_FLAG_VOICE_EVENT))) {
        return 1;
    }
    if (CMenuTutorial::isCreated()) mTutorialWait = 4.0f;
    if (cf::CfGameManager::isSceneStopped()) return 1;
    if (cf::CfGameManager::isFadeOutDone()) return 1;
    if (!cf::CfGameManager::isFadeInDone()) return 1;
    if (CMenuKizunaTalk::isCreated()) return 1;
    if (CMenuSkipTimer::isCreated()) return 1;
    mTutorialWait = mTutorialWait - 1.0f;
    if (mTutorialWait < 0.0f) {
        mTutorialWait = 0.0f;
    }
    return 0;
}

void CMenuUpdate::EnterMode1Chime() {
    playUISound(0x1F);
    mMode = MODE_SHOW;
}

void CMenuUpdate::MaintainActive() {
    if (cf::CfGameManager::testGameFlags(GAME_FLAG_TALK_EVENT) && mCurrent.mType != CUIWindowManager::NOTICE_TOWN_AFFINITY &&
        mCurrent.mType != CUIWindowManager::NOTICE_PARTY_AFFINITY) {
        // The message goes back into the table behind those about affinity.
        mMode = MODE_IDLE;
        mActiveAnim->SetFrame(0.0f);

        u8 nAct, iA, nRest, iB, k, w, j, iRest;
        CMenuUpdateEntry act[8];
        nAct = 0;
        iA = 0;
        for (; iA < 8; iA++) {
            s32 f = mEntries[iA].mType;
            if (f != CUIWindowManager::NOTICE_TOWN_AFFINITY && f != CUIWindowManager::NOTICE_PARTY_AFFINITY) break;
            act[nAct++] = mEntries[iA];
        }

        CMenuUpdateEntry rest[8];
        iB = nAct;
        nRest = 0;
        while (iB < 8) {
            if (mEntries[iB].mType == CUIWindowManager::NOTICE_NONE) break;
            rest[nRest++] = mEntries[iB];
            iB++;
        }

        for (k = 0; k < 8; k++) {
            mEntries[k] = CMenuUpdateEntry();
        }

        w = 0;
        for (j = 0; j < nAct; j++) {
            mEntries[w++] = act[j];
        }
        mEntries[w++] = mCurrent;
        for (iRest = 0; iRest < nRest; iRest++) {
            mEntries[w++] = rest[iRest];
        }

        mCurrent = CMenuUpdateEntry();
    } else {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        if (pad->mPressedButtonFlags & PAD_INPUT_FLAG_PLUS) {
            if (isKizunaTalk() || CUICfManager::hasQuestRequest() || hasQuestWindow() ||
                CMenuQstCnt::isCreated()) {
                playUISound(5);
            } else {
                f32 v = getSceneFadeRemain(CfRes_getGameScene());
                if (!(v >= 1.0f) || !(mTutorialWait <= 0.0f)) {
                } else {
                    switch (mCurrent.mType) {
                    case CUIWindowManager::NOTICE_QUEST: CUICfManager::queueQuestLogMenu(mCurrent.mId & 0xFFFF); break;
                    case CUIWindowManager::NOTICE_KIZUNAGRAM: CUICfManager::queueKizunagramMenu(0); break;
                    case CUIWindowManager::NOTICE_BUFF: CUIWindowManager::createSysWinBuff(mCurrent.mId & 0xFFFF); break;
                    case CUIWindowManager::NOTICE_TUTORIAL: CUICfManager::queueTutorialListMenu(mCurrent.mId & 0xFFFF); break;
                    }
                }
            }
        }
        if (advanceAnimTransform(mActiveAnim, 1.0f))
            mMode = MODE_IDLE;
    }
}

// Remaining visibility (1 - fade alpha) of `scene`.
f32 getSceneFadeRemain(CScn* scene) {
    return 1.0f - scene->getFadeColor()->a;
}

// GuardFirstEntry
// GuardFirstEntry - handler of MODE_IDLE: closes the front window and
// compacts the remaining non-empty entries toward the front.
void CMenuUpdate::GuardFirstEntry() {
    if (cf::CfGameManager::testGameFlags(GAME_FLAG_TALK_EVENT) && mEntries[0].mType != CUIWindowManager::NOTICE_TOWN_AFFINITY &&
        mEntries[0].mType != CUIWindowManager::NOTICE_PARTY_AFFINITY)
        return;
    if (CUICfManager::hasQuestRequest() || hasQuestWindow() || CMenuQstCnt::isCreated())
        return;

    if (mEntries[0].mType == CUIWindowManager::NOTICE_NONE) {
        setRemoveRequest(true);
        return;
    }

    mFloat128 = 0.0f;
    mMode = MODE_START;
    // The first waiting message becomes the current one.
    mCurrent = mEntries[0];
    {
        mEntries[0] = CMenuUpdateEntry();
    }
    RebindLayout();

    // The others move up.
    CMenuUpdateEntry packed[8];
    u8 i;
    u8 n = 0;
    i = 1;
    for (; i < 8; i++) {
        if (mEntries[i].mType == CUIWindowManager::NOTICE_NONE) break;
        packed[n++] = mEntries[i];
    }
    CMenuUpdateEntry* dst = mEntries;
    CMenuUpdateEntry* src = packed;
    for (int k = 0; k < 8; k++) {
        *dst = *src;
        src++;
        dst++;
    }
}

