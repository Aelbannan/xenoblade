// The message that something has changed. This file is compiled without inlining: every small inline function is
// called and stands behind its first caller.
#include "kyoshin/cf/CfBdat.hpp"
#include <string.h>
#include <types.h>
#include "kyoshin/menu/CMenuUpdate.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "kyoshin/MenuUtil.hpp"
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
#include "kyoshin/CQuestWindow.hpp"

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

    addMessage(type, id, target, delta);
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
    if (isHeldBack()) return;

    switch ((int)mMode) {
    case MODE_START: stepStart(); break;
    case MODE_SHOW: stepShow(); break;
    case MODE_IDLE: stepIdle(); break;
    }

    mLayout->Animate(0);
}

void CMenuUpdate::cbRenderBefore(CScn*) {
    CTaskGame* taskGame = CTaskGame::getInstance();
    if (taskGame->isExiting() || isPauseFlagSet(PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;
    if (isHeldBack()) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);

    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

// Opens the window or gives the open one another message. The help for a buff can be limited to the first time.
CMenuUpdate* CMenuUpdate::create(CProcess* process, CScn* scene, int type, int id, int target, int delta) {
    if (type == CUIWindowManager::NOTICE_KIZUNAGRAM) { cf::CHelpManager::getInstance()->setKizunaChanged(); }
    if (type == CUIWindowManager::NOTICE_BUFF) {
        u16 help = BdatGetU16Direct(getBuffTable(), "help", id);
        if (!help) return nullptr;
        if (getGameFlag(id + FLAG_BUFF_HELP)) {
            if (isBuffHelpOnce()) {
                return nullptr;
            }
        } else {
            setGameFlag(id + FLAG_BUFF_HELP, 1);
        }
    }
    if (gpMenuUpdate != nullptr) {
        gpMenuUpdate->addMessage(type, id, target, delta);
        return nullptr;
    }
    mtl::ALLOC_HANDLE workMem = CWorkThreadSystem::getWorkMem();
    CMenuUpdate* obj = new (workMem)
        CMenuUpdate(scene, type, id, target, delta);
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

// Puts the picture `<tplName>.tpl` into a pane.
void CMenuUpdate::setPicture(const char* paneName, const char* tplName) {
    if (!paneName) return;
    if (!tplName) return;

    ml::FixStr<32> fileName;
    fileName.format("%s.tpl", tplName);
    const char* str = fileName.c_str();

    nw4r::lyt::ResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();
    TPLPalette* picture = static_cast<TPLPalette*>(accessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, str, nullptr));
    if (picture) PaneSetTexPaletteByName(mLayout, paneName, picture);
}

// Shows the texts, pictures and animation of the current message.
void CMenuUpdate::showCurrent() {
    mLayout->UnbindAllAnimation();

    // The button to press.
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

    char* helpText =
        BdatGetStrByTableKey("MNU_kyeassign", "help",
                      0x2a);
    LayoutSetTextBoxFmtValue(mLayout, "txt_kakunin_q", helpText, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_kakunin_g", helpText, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_kakunin_b", helpText, nullptr);

    nw4r::lyt::Pane* affinityPane = mLayout->GetRootPane()->FindPaneByName("nul_kizuna", true);
    nw4r::lyt::Pane* questPane = mLayout->GetRootPane()->FindPaneByName("nul_quest", true);
    nw4r::lyt::Pane* gramPane = mLayout->GetRootPane()->FindPaneByName("nul_gram", true);
    nw4r::lyt::Pane* buffPane = mLayout->GetRootPane()->FindPaneByName("nul_buf", true);
    affinityPane->SetVisible(false);
    questPane->SetVisible(false);
    gramPane->SetVisible(false);
    buffPane->SetVisible(false);

    switch (mCurrent.mType) {
    case CUIWindowManager::NOTICE_QUEST:
        questPane->SetVisible(true);
        mActiveAnim = mAnimIn;
        break;

    TPLPalette* picture;
    case CUIWindowManager::NOTICE_KIZUNAGRAM: {
        gramPane->SetVisible(true);
        picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                  ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf70_cf52_sideinfo03.tpl", nullptr));
        if (picture != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_icon_g", picture);
        }
        mActiveAnim = mAnimIn;
        break;
    }

    case CUIWindowManager::NOTICE_TOWN_AFFINITY: {
        const char* faceArea = "mf00_com12_face_area";
        char* s = BdatGetStrByTableKey("SYS_filelist", "filename", mCurrent.mId + 0x6f);
        setPicture("pic_face00", faceArea);
        setPicture("pic_face01", s);

        // The picture of the town.
        picture = nullptr;
        switch (mCurrent.mTarget) {
        case 1:
            picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                      ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com12_face_area01.tpl", nullptr));
            break;
        case 2:
            picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                      ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com12_face_area02.tpl", nullptr));
            break;
        case 3:
            picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                      ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com12_face_area03.tpl", nullptr));
            break;
        case 4:
            picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                      ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com12_face_area04.tpl", nullptr));
            break;
        case 5:
            picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                      ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com12_face_area05.tpl", nullptr));
            break;
        }
        if (picture != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_face00", picture);
        }

        // A fall and a rise have their own panes, and the picture grows with the change.
        if (mCurrent.mDelta < 0) {
            mLayout->GetRootPane()->FindPaneByName("nul_anim_b", true)->SetVisible(true);
            mLayout->GetRootPane()->FindPaneByName("nul_anim_g", true)->SetVisible(false);
            mLayout->GetRootPane()->FindPaneByName("pic_kiz_b", true)->SetVisible(false);
            mLayout->GetRootPane()->FindPaneByName("pic_rp_b", true)->SetVisible(true);
            if (mCurrent.mDelta <= -200) {
                picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_rp03.tpl",
                    nullptr));
            } else if (mCurrent.mDelta <= -100) {
                picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_rp02.tpl",
                    nullptr));
            } else {
                picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_rp01.tpl",
                    nullptr));
            }
            if (picture != nullptr) {
                PaneSetTexPaletteByName(mLayout, "pic_rp_b", picture);
            }
        } else {
            mLayout->GetRootPane()->FindPaneByName("nul_anim_b", true)->SetVisible(false);
            mLayout->GetRootPane()->FindPaneByName("nul_anim_g", true)->SetVisible(true);
            mLayout->GetRootPane()->FindPaneByName("pic_kiz_g", true)->SetVisible(false);
            mLayout->GetRootPane()->FindPaneByName("pic_rp_g", true)->SetVisible(true);
            if (mCurrent.mDelta >= 500) {
                picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_rp00.tpl",
                    nullptr));
            } else if (mCurrent.mDelta >= 300) {
                picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_rp04.tpl",
                    nullptr));
            } else if (mCurrent.mDelta >= 200) {
                picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_rp03.tpl",
                    nullptr));
            } else if (mCurrent.mDelta >= 100) {
                picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_rp02.tpl",
                    nullptr));
            } else {
                picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_rp01.tpl",
                    nullptr));
            }
            if (picture != nullptr) {
                PaneSetTexPaletteByName(mLayout, "pic_rp_g", picture);
            }
        }
        affinityPane->SetVisible(true);
        mActiveAnim = mAnimKizunaIn;
        break;
    }

    case CUIWindowManager::NOTICE_PARTY_AFFINITY: {
        // Later in the story the faces are other ones.
        u32 lateStory = 0;
        u32 lateScenario = BdatGetU16ByTableKey("JNL_PCrelatelist",
                                "flg_s1", 5);
        if ((u32)getGameFlag(FLAG_SCENARIO) >= (u32)(u16)lateScenario) {
            lateStory = 1;
        }

        // Columns of the faces before and after that.
        const char* face1Cols[2] = {"face_n01", "face_m01"};
        const char* face2Cols[2] = {"face_n02", "face_m02"};
        u16 faces[2];
        faces[0] = BdatGetU16ByTableKey("JNL_PClinelist", face1Cols[lateStory], mCurrent.mTarget);
        faces[1] = BdatGetU16ByTableKey("JNL_PClinelist", face2Cols[lateStory], mCurrent.mTarget);
        char* names[2];
        names[0] = BdatGetStrByTableKey("SYS_filelist", "filename", faces[0]);
        names[1] = BdatGetStrByTableKey("SYS_filelist", "filename", faces[1]);
        setPicture("pic_face00", names[0]);
        setPicture("pic_face01", names[1]);
        PaneSetVtxColorByName(mLayout, "pic_face00", -1);

        if (mCurrent.mDelta < 0) {
            mLayout->GetRootPane()->FindPaneByName("nul_anim_b", true)->SetVisible(true);
            mLayout->GetRootPane()->FindPaneByName("nul_anim_g", true)->SetVisible(false);
            mLayout->GetRootPane()->FindPaneByName("pic_kiz_b", true)->SetVisible(true);
            mLayout->GetRootPane()->FindPaneByName("pic_rp_b", true)->SetVisible(false);
            if (mCurrent.mDelta <= -50) {
                picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_kizp04.tpl",
                    nullptr));
            } else if (mCurrent.mDelta <= -16) {
                picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_kizp02.tpl",
                    nullptr));
            } else {
                picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_kizp01.tpl",
                    nullptr));
            }
            if (picture != nullptr) {
                PaneSetTexPaletteByName(mLayout, "pic_kiz_b", picture);
            }
        } else {
            mLayout->GetRootPane()->FindPaneByName("nul_anim_b", true)->SetVisible(false);
            mLayout->GetRootPane()->FindPaneByName("nul_anim_g", true)->SetVisible(true);
            mLayout->GetRootPane()->FindPaneByName("pic_kiz_g", true)->SetVisible(true);
            mLayout->GetRootPane()->FindPaneByName("pic_rp_g", true)->SetVisible(false);
            if (mCurrent.mDelta >= 300) {
                picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_kizp00.tpl",
                    nullptr));
            } else if (mCurrent.mDelta >= 50) {
                picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_kizp04.tpl",
                    nullptr));
            } else if (mCurrent.mDelta >= 21) {
                picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_kizp03.tpl",
                    nullptr));
            } else if (mCurrent.mDelta >= 16) {
                picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_kizp02.tpl",
                    nullptr));
            } else {
                picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_kizp01.tpl",
                    nullptr));
            }
            if (picture != nullptr) {
                PaneSetTexPaletteByName(mLayout, "pic_kiz_g", picture);
            }
        }
        affinityPane->SetVisible(true);
        mActiveAnim = mAnimKizunaIn;
        break;
    }

    case CUIWindowManager::NOTICE_BUFF:
        LayoutSetTextBoxFmtValue(mLayout, "txt_buf",
                      BdatGetStrDirect(getBuffTable(),
                                    "name", mCurrent.mId),
                      nullptr);
        buffPane->SetVisible(true);
        mActiveAnim = mAnimIn;
        break;

    case CUIWindowManager::NOTICE_TUTORIAL: {
        gramPane->SetVisible(true);
        picture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                  ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_tut.tpl", nullptr));
        if (picture != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_icon_g", picture);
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

// Queues a message. Quests, the kizunagram and tutorials wait only once each, a buff once for each buff.
void CMenuUpdate::addMessage(int type, u32 id, u32 target, u32 delta) {
    u32 targetCopy = target;
    u32 idCopy = id;
    u32 deltaCopy = delta;

    // The original does not look at the last of the eight entries here.
    int hasRoom = 0;
    if (mEntries[0].mType == CUIWindowManager::NOTICE_NONE) hasRoom = 1;
    else if (mEntries[1].mType == CUIWindowManager::NOTICE_NONE) hasRoom = 1;
    else if (mEntries[2].mType == CUIWindowManager::NOTICE_NONE) hasRoom = 1;
    else if (mEntries[3].mType == CUIWindowManager::NOTICE_NONE) hasRoom = 1;
    else if (mEntries[4].mType == CUIWindowManager::NOTICE_NONE) hasRoom = 1;
    else if (mEntries[5].mType == CUIWindowManager::NOTICE_NONE) hasRoom = 1;
    else if (mEntries[6].mType == CUIWindowManager::NOTICE_NONE) hasRoom = 1;
    if (!hasRoom) return;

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
    CMenuUpdateEntry affinity[8];

    u8 i;
    u8 affinityCount = 0;
    for (i = 0; i < 8; i++) {
        CMenuUpdateEntry* e = &mEntries[i];
        if (e->mType != CUIWindowManager::NOTICE_TOWN_AFFINITY && e->mType != CUIWindowManager::NOTICE_PARTY_AFFINITY) break;
        affinity[affinityCount++] = *e;
    }

    CMenuUpdateEntry others[8];

    u8 idx = affinityCount;
    u8 otherCount = 0;
    for (; idx < 8; idx++) {
        if (mEntries[idx].mType == CUIWindowManager::NOTICE_NONE) break;
        others[otherCount++] = mEntries[idx];
    }

    for (u8 k = 0; k < 8; k++) {
        mEntries[k] = CMenuUpdateEntry();
    }

    // Back into the table: those about affinity, the new one, the others.
    u8 count = 0;
    for (u8 j = 0; j < affinityCount; j++) {
        mEntries[count++] = affinity[j];
    }

    mEntries[count++] = CMenuUpdateEntry(type, idCopy, targetCopy, deltaCopy);

    for (u8 j = 0; j < otherCount; j++) {
        mEntries[count++] = others[j];
    }
}

bool CMenuUpdate::isHeldBack() {
    if (!isKizunaTalk() && !cf::CfGameManager::testGameFlags(GAME_FLAG_TALK_EVENT) &&
        cf::CfGameManager::testGameFlags((int)(GAME_MASK_BUSY | GAME_FLAG_EVENT | GAME_FLAG_VOICE_EVENT))) {
        return true;
    }
    if (CMenuTutorial::isCreated()) mTutorialWait = 4.0f;
    if (cf::CfGameManager::isSceneStopped()) return true;
    if (cf::CfGameManager::isFadeOutDone()) return true;
    if (!cf::CfGameManager::isFadeInDone()) return true;
    if (CMenuKizunaTalk::isCreated()) return true;
    if (CMenuSkipTimer::isCreated()) return true;
    mTutorialWait = mTutorialWait - 1.0f;
    if (mTutorialWait < 0.0f) {
        mTutorialWait = 0.0f;
    }
    return false;
}

void CMenuUpdate::stepStart() {
    playUISound(0x1F);
    mMode = MODE_SHOW;
}

void CMenuUpdate::stepShow() {
    if (cf::CfGameManager::testGameFlags(GAME_FLAG_TALK_EVENT) && mCurrent.mType != CUIWindowManager::NOTICE_TOWN_AFFINITY &&
        mCurrent.mType != CUIWindowManager::NOTICE_PARTY_AFFINITY) {
        // The message goes back into the table behind those about affinity.
        mMode = MODE_IDLE;
        mActiveAnim->SetFrame(0.0f);

        u8 affinityCount, iA, otherCount, iB, k, count, j, iRest;
        CMenuUpdateEntry affinity[8];
        affinityCount = 0;
        iA = 0;
        for (; iA < 8; iA++) {
            s32 f = mEntries[iA].mType;
            if (f != CUIWindowManager::NOTICE_TOWN_AFFINITY && f != CUIWindowManager::NOTICE_PARTY_AFFINITY) break;
            affinity[affinityCount++] = mEntries[iA];
        }

        CMenuUpdateEntry others[8];
        iB = affinityCount;
        otherCount = 0;
        while (iB < 8) {
            if (mEntries[iB].mType == CUIWindowManager::NOTICE_NONE) break;
            others[otherCount++] = mEntries[iB];
            iB++;
        }

        for (k = 0; k < 8; k++) {
            mEntries[k] = CMenuUpdateEntry();
        }

        count = 0;
        for (j = 0; j < affinityCount; j++) {
            mEntries[count++] = affinity[j];
        }
        mEntries[count++] = mCurrent;
        for (iRest = 0; iRest < otherCount; iRest++) {
            mEntries[count++] = others[iRest];
        }

        mCurrent = CMenuUpdateEntry();
    } else {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        if (pad->mPressedButtonFlags & PAD_INPUT_FLAG_PLUS) {
            if (isKizunaTalk() || CUICfManager::hasQuestRequest() || hasQuestWindow() ||
                CMenuQstCnt::isCreated()) {
                playUISound(5);
            } else {
                f32 visible = getSceneFadeRemain(CfRes_getGameScene());
                if (!(visible >= 1.0f) || !(mTutorialWait <= 0.0f)) {
                } else {
                    switch (mCurrent.mType) {
                    case CUIWindowManager::NOTICE_QUEST: CUICfManager::createQuestLogMenu(mCurrent.mId & 0xFFFF); break;
                    case CUIWindowManager::NOTICE_KIZUNAGRAM: CUICfManager::createKizunagramMenu(0); break;
                    case CUIWindowManager::NOTICE_BUFF: CUIWindowManager::createSysWinBuff(mCurrent.mId & 0xFFFF); break;
                    case CUIWindowManager::NOTICE_TUTORIAL: CUICfManager::createTutorialListMenu(mCurrent.mId & 0xFFFF); break;
                    }
                }
            }
        }
        if (advanceAnimTransform(mActiveAnim, 1.0f))
            mMode = MODE_IDLE;
    }
}

// How much of the scene is seen: 1 without a fade, 0 when it is faded out.
f32 getSceneFadeRemain(CScn* scene) {
    return 1.0f - scene->getFadeColor()->a;
}

// Takes the next waiting message, or closes the window when there is none.
void CMenuUpdate::stepIdle() {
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
    showCurrent();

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

