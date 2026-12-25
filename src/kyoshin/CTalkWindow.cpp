#include "kyoshin/action/CActParamAnim.hpp"
// The window in which the persons of the field talk.

#include <nw4r/lyt/lyt_drawInfo.h>

#include "kyoshin/CTalkWindow.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/core/CPadManager.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/device/CDeviceVI.hpp"

#include <revolution/gx/GXPixel.h>
#include <new>
#include <string.h>
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CTagProcessorBase.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/CUICfManager.hpp"
// Text pane for each kind of window.
const char* TalkWinPagePaneName[4] = {"win_n", "win_a", "win_n", "win_n"};

// Places on the screen for <POS=...>, counted from 1.
ml::CVec3 TalkWinPagePos[16] = {
    ml::CVec3(0.0f, 0.0f, 0.0f),
    ml::CVec3(-320.0f, 240.0f, 0.0f),
    ml::CVec3(0.0f, 240.0f, 0.0f),
    ml::CVec3(320.0f, 240.0f, 0.0f),
    ml::CVec3(-320.0f, 0.0f, 0.0f),
    ml::CVec3(0.0f, 0.0f, 0.0f),
    ml::CVec3(320.0f, 0.0f, 0.0f),
    ml::CVec3(-320.0f, -240.0f, 0.0f),
    ml::CVec3(0.0f, -240.0f, 0.0f),
    ml::CVec3(320.0f, -240.0f, 0.0f),
    ml::CVec3(0.0f, 0.0f, 0.0f),
    ml::CVec3(0.0f, 0.0f, 0.0f),
    ml::CVec3(0.0f, 0.0f, 0.0f),
    ml::CVec3(0.0f, 0.0f, 0.0f),
    ml::CVec3(0.0f, 0.0f, 0.0f),
    ml::CVec3(0.0f, 0.0f, 0.0f),
};

u8 gTalkWinPageModeFlag = 0; // name-guess: page-mode flag
u32 gTalkWinLiveCount = 0; // name-guess: number of open talk windows

// The layout is created by Init.
CTalkWindow::CTalkWindow(CScn* scene, u32 sourceId, wchar_t* msg, u32 defaultAnimFlag, u32 tailOverFlag,
                         u32 voiceEnable)
    : mScene(scene), mMemRegion(), mAnimIn(nullptr), mAnimDefault(nullptr), mAnimOut(nullptr),
      mAnimFadeOut(nullptr), mAnimFadeIn(nullptr), mMsgBuffer(msg), mDefaultAnimFlag(defaultAnimFlag), mTailOverFlag(tailOverFlag),
      mPageIndex(0), mPagePosIndex(0), mCloseWhenDone(0), mWindowState(CTalkWindow::TALK_WINDOW_STATE_INTRO), mVoiceEnable(voiceEnable) {
    mObjectId = sourceId;
}

CTalkWindow::~CTalkWindow() {}

void CTalkWindow::clearLiveCount() { gTalkWinLiveCount = 0; }

// Reads the message. A message that is only a command (fade, quest, shop, exchange, crystals, invisible) starts it
// and closes the window again; all others build the window.
void CTalkWindow::Init() {
    mMemRegion.createRegion(
        mtl::MemManager::getHandleMEM2(), 0x4000, "CTalkWindow", 0);
    CLayoutRegionScope guard(&mMemRegion);

    gTalkWinLiveCount++;

    mTagProc = new (CLibLayout::getAllocHandle()) CTagProcessor();
    mTagProc->Proc(mMsgBuffer, mObjectId, 38.0f, 38.0f);
    CTagProcessor* tagProc = mTagProc;

    // The message either opens another window or is shown in this one.
    u8 type = tagProc->mParam.mCode;
    switch (type) {
    case TagParam::TAG_PARAM_CODE_FADE: {
        f32 time = tagProc->mParam.mFadeTime;
        CUICfManager::queueFadeMenu(tagProc->mParam.mFadeKind, 0, time, -1.0f, -1.0f);
        mRemoveRequest = 1;
        break;
    }
    case TagParam::TAG_PARAM_CODE_QUEST:
        CUIWindowManager::createQuestWin(tagProc->mParam.mValue, 0, 0);
        mRemoveRequest = 1;
        break;
    case TagParam::TAG_PARAM_CODE_INVISIBLE: {
        cf::CfObject* speaker = findObjectById(mObjectId);
        if (speaker != nullptr) {
            speaker->setVisible(0);
        }
        mRemoveRequest = 1;
        break;
    }
    case TagParam::TAG_PARAM_CODE_PRESENT:
        mRemoveRequest = 1;
        break;
    case TagParam::TAG_PARAM_CODE_EXCHANGE: {
        cf::CfObject* speaker = findObjectById(mObjectId);
        CUIWindowManager::createItemExchange(speaker->mDataIndex);
        mRemoveRequest = 1;
        break;
    }
    case TagParam::TAG_PARAM_CODE_SHOP:
        CUIWindowManager::createSelectShop(tagProc->mParam.mValue);
        mRemoveRequest = 1;
        break;
    case TagParam::TAG_PARAM_CODE_MAKE_CRYSTAL:
        CUICfManager::queueMakeCrystalMenu();
        mRemoveRequest = 1;
        break;
    case TagParam::TAG_PARAM_CODE_CLEAR:
    case TagParam::TAG_PARAM_CODE_SELECTOR: {
        // Full layout build: page index, layout + 5 animations from the
        // shared arc (re-acquired per build call), font binding, then the
        // message / corner panes.
        mPageIndex = tagProc->mParam.mType;

        buildLayout(&mLayout, CUICfManager::getArcResourceAccessor(), "mf70_cf00_twin00.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimIn, CUICfManager::getArcResourceAccessor(), "mf70_cf00_twin00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimDefault, CUICfManager::getArcResourceAccessor(), "mf70_cf00_twin00_def.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimOut, CUICfManager::getArcResourceAccessor(), "mf70_cf00_twin00_out.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimFadeOut, CUICfManager::getArcResourceAccessor(), "mf70_cf00_twin00_fadeout.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimFadeIn, CUICfManager::getArcResourceAccessor(), "mf70_cf00_twin00_fadein.brlan");

        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        IDeviceFontInfo* font = CDeviceFont::getFontInfo(1);
        ApplyFontToTxtPanes(rootPane, font->getFont());

        // Prime the message-window pane and bind the four corner panes.
        nw4r::lyt::TextBox* nameBox =
            static_cast<nw4r::lyt::TextBox*>(mLayout->GetRootPane()->FindPaneByName("txt_name", true));
        nameBox->FreeStringBuffer();
        nameBox->AllocStringBuffer(0x20);

        const char* msg = GetBdatNameByNumId(findObjectById(mObjectId)->getObjectName());
        LayoutSetTextBoxFmtValue(mLayout, "txt_name", msg, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_shadow_01", msg, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_shadow_02", msg, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_shadow_03", msg, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_shadow_04", msg, nullptr);

        // Page-select pane: attach the tag processor and name the sub-panes.
        nw4r::lyt::TextBox* messageBox =
            static_cast<nw4r::lyt::TextBox*>(mLayout->GetRootPane()->FindPaneByName("txt_mess00", true));
        messageBox->FreeStringBuffer();
        messageBox->AllocStringBuffer(0x400);
        messageBox->SetVisible(true);
        messageBox->SetTagProcessor(mTagProc);
        LayoutSetTextBoxFmtValue(mLayout, "txt_mess01", "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_mess02", "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_mess03", "", nullptr);

        nw4r::lyt::Pane* messagePane = mLayout->GetRootPane()->FindPaneByName("txt_mess00", true);
        nw4r::lyt::Pane* windowPane = mLayout->GetRootPane()->FindPaneByName(TalkWinPagePaneName[mPageIndex], true);
        nw4r::lyt::Pane* namePane = mLayout->GetRootPane()->FindPaneByName("txt_name", true);
        mTagProc->renderPage(static_cast<nw4r::lyt::TextBox*>(messagePane),
                          static_cast<nw4r::lyt::TextBox*>(windowPane),
                          static_cast<nw4r::lyt::TextBox*>(namePane), nullptr);

        update();
        layoutTalkPanes();

        // Hide the arrow panes, then reveal the active side.
        mLayout->GetRootPane()->
            FindPaneByName("pic_tail_over", true)->SetVisible(false);
        mLayout->GetRootPane()->
            FindPaneByName("pic_tail_under", true)->SetVisible(false);
        if (mTailOverFlag != 0) {
            mLayout->GetRootPane()->
                FindPaneByName("pic_tail_over", true)->SetVisible(true);
        } else {
            mLayout->GetRootPane()->
                FindPaneByName("pic_tail_under", true)->SetVisible(true);
        }

        // Default animation set: intro anim active, page anims off.
        if (mDefaultAnimFlag == 0) {
            gTalkWinPageModeFlag = 0;
            mLayout->SetAnimationEnable(mAnimDefault, false);
            mLayout->SetAnimationEnable(mAnimOut, false);
            mLayout->SetAnimationEnable(mAnimFadeOut, false);
            mLayout->SetAnimationEnable(mAnimFadeIn, false);
            mLayout->SetAnimationEnable(mAnimIn, true);
            mAnimIn->SetFrame(0.0f);
        }
        mLayout->Animate(0);

        // Page-mode banner panes + the shared 'timg' page texture.
        u8 opt = tagProc->mParam.mFlags;
        mLayout->GetRootPane()->
            FindPaneByName("win_n", true)->SetVisible(true);
        mLayout->GetRootPane()->
            FindPaneByName("win_a", true)->SetVisible(false);
        TPLPalette* res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf70_cf00_twin_tail_n.tpl", nullptr));
        CUICfManager::getArcResourceAccessor()->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf70_cf00_twin_line_n.tpl", nullptr);
        playUISound(0x29);

        // A plain message has no options.
        if (type != TagParam::TAG_PARAM_CODE_CLEAR) {
            if ((opt & TagParam::TAG_PARAM_FLAG_TYPE) != 0) {
                switch (mPageIndex) {
                case 0:
                    mLayout->GetRootPane()->
                        FindPaneByName("win_n", true)->SetVisible(true);
                    mLayout->GetRootPane()->
                        FindPaneByName("win_a", true)->SetVisible(false);
                    res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(
                         nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf70_cf00_twin_tail_n.tpl", nullptr));
                    CUICfManager::getArcResourceAccessor()->GetResource(
                        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf70_cf00_twin_line_n.tpl", nullptr);
                    playUISound(0x29);
                    break;
                case 1:
                    mLayout->GetRootPane()->
                        FindPaneByName("win_n", true)->SetVisible(false);
                    mLayout->GetRootPane()->
                        FindPaneByName("win_a", true)->SetVisible(true);
                    res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(
                         nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf70_cf00_twin_tail_a.tpl", nullptr));
                    CUICfManager::getArcResourceAccessor()->GetResource(
                        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf70_cf00_twin_line_a.tpl", nullptr);
                    gTalkWinPageModeFlag = 1;
                    mLayout->GetRootPane()->
                        FindPaneByName("pic_tail_over", true)->SetVisible(false);
                    mLayout->GetRootPane()->
                        FindPaneByName("pic_tail_under", true)->SetVisible(false);
                    playUISound(0x72);
                    break;
                case 3:
                    mLayout->GetRootPane()->
                        FindPaneByName("win_n", true)->SetVisible(true);
                    mLayout->GetRootPane()->
                        FindPaneByName("win_a", true)->SetVisible(false);
                    res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(
                         nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf70_cf00_twin_tail_t.tpl", nullptr));
                    CUICfManager::getArcResourceAccessor()->GetResource(
                        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf70_cf00_twin_line_t.tpl", nullptr);
                    playUISound(0x74);
                    break;
                }
            }
            if ((opt & TagParam::TAG_PARAM_FLAG_TAIL_OFF) != 0) {
                gTalkWinPageModeFlag = 1;
                mLayout->GetRootPane()->
                    FindPaneByName("pic_tail_over", true)->SetVisible(false);
                mLayout->GetRootPane()->
                    FindPaneByName("pic_tail_under", true)->SetVisible(false);
            }
            if ((opt & TagParam::TAG_PARAM_FLAG_POS) != 0) {
                mPagePosIndex = tagProc->mParam.mPos;
            }
        }

        if (res != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_tail_over", res);
            PaneSetTexPaletteByName(mLayout, "pic_tail_under", res);
        }

        mScene->addRenderCB(this, 0xa, 0);
        break;
    }
    default:
        break;
    }

    mMemRegion.validateHeap();
}

// Unloads the window.
void CTalkWindow::Term() {
    CDeviceVI::waitForDrawDone();
    gTalkWinLiveCount--;
    mScene->removeRenderCB(this);
    if (mTagProc != nullptr) {
        delete mTagProc;
        mTagProc = nullptr;
    }
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    mMemRegion.deleteRegion();
}

// Steps the window: coming in, message, next page, going out.
void CTalkWindow::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) return;
    if (isMenuEnabled() == 0) return;
    if (cf::CfGameManager::isSceneStopped() != 0) return;
    update();

    switch (mWindowState) {
    case CTalkWindow::TALK_WINDOW_STATE_INTRO:
        driveTalkIntro();
        break;
    case CTalkWindow::TALK_WINDOW_STATE_MESSAGE:
        driveTalkMessage();
        break;
    case CTalkWindow::TALK_WINDOW_STATE_ADVANCE:
        if (advanceAnimTransform(mAnimOut, 1.0f) != 0) {
            mScene->removeRenderCB(this);
            mRemoveRequest = 1;
            mWindowState = CTalkWindow::TALK_WINDOW_STATE_CLOSED;
        }
        break;
    case CTalkWindow::TALK_WINDOW_STATE_ACCEPT_FADE: {
        if (advanceAnimTransform(mAnimFadeOut, 1.0f) == 0) break;
        mLayout->SetAnimationEnable(mAnimOut, false);
        mLayout->SetAnimationEnable(mAnimFadeOut, false);
        mLayout->SetAnimationEnable(mAnimIn, false);
        mLayout->SetAnimationEnable(mAnimDefault, false);
        mLayout->SetAnimationEnable(mAnimFadeIn, true);
        mAnimFadeIn->SetFrame(0.0f);
        nw4r::lyt::Pane* windowPane;
        nw4r::lyt::Pane* textPane = mLayout->GetRootPane()->
            FindPaneByName("txt_mess00", 1);
        windowPane = mLayout->GetRootPane()->FindPaneByName(
            TalkWinPagePaneName[mPageIndex], 1);
        nw4r::lyt::Pane* namePane = mLayout->GetRootPane()->FindPaneByName(
            "txt_name", 1);
        mTagProc->resetPage(textPane, windowPane, namePane);
        layoutTalkPanes();
        mWindowState = CTalkWindow::TALK_WINDOW_STATE_FADE_IN;
        break;
    }
    case CTalkWindow::TALK_WINDOW_STATE_FADE_IN:
        if (advanceAnimTransform(mAnimFadeIn, 1.0f) != 0) {
            mLayout->SetAnimationEnable(mAnimOut, false);
            mLayout->SetAnimationEnable(mAnimFadeOut, false);
            mLayout->SetAnimationEnable(mAnimIn, false);
            mLayout->SetAnimationEnable(mAnimFadeIn, false);
            mLayout->SetAnimationEnable(mAnimDefault, true);
            mAnimDefault->SetFrame(0.0f);
            mWindowState = CTalkWindow::TALK_WINDOW_STATE_MESSAGE;
        }
        break;
    default:
        break;
    }

    mLayout->Animate(0);
}

void CTalkWindow::Draw() {}

// Draws the window, unless the menus are off or the speaker is gone.
void CTalkWindow::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0)
        return;
    if (findObjectById(mObjectId) == nullptr)
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

// Creates a talk window for an object.
CTalkWindow* CTalkWindow::create(CProcess* parent, CScn* scene, u32 sourceId,
                                 const char* msgSrc, u32 defaultAnimFlag,
                                 u32 tailOverFlag, u32 voiceEnable) {
    wchar_t buf[0x400];
    memset(buf, 0, sizeof(buf));
    Utf8ToWcsCopyFix(msgSrc, buf, 0x400);

    u32 workMem = CWorkThreadSystem::getWorkMem();
    CTalkWindow* obj = new (workMem)
        CTalkWindow(scene, sourceId, buf, defaultAnimFlag, tailOverFlag, voiceEnable);
    obj->Regist(parent, 0);
    return obj;
}

bool CTalkWindow::isActive() {
    return (s32)gTalkWinLiveCount > 0;
}

void CTalkWindow::update() {
    cf::CfObject* speaker = findObjectById(mObjectId);
    if (speaker == nullptr) {
        mScene->removeRenderCB(this);
        mRemoveRequest = 1;
        mWindowState = CTalkWindow::TALK_WINDOW_STATE_CLOSED;
        return;
    }

    // Anchor the window at the speaker's head node, or at its position when
    // the model has none.
    const ml::CMat34* headMtx = speaker->findNodeMatrix("ep100");
    ml::CVec3 speakerPos = headMtx != nullptr ? headMtx->getTranslation()
                                              : *speaker->getPosVector();

    ml::CVec3 windowPos;
    CamMan_ProjectToScreen(&windowPos, mScene->findCamera(-1), speakerPos);
    windowPos.x -= 320.0f;
    windowPos.y -= 224.0f;
    windowPos.y *= -1.0f;
    windowPos.z = 0.0f;
    speakerPos = windowPos;

    nw4r::lyt::Pane* page = mLayout->GetRootPane()->FindPaneByName(TalkWinPagePaneName[mPageIndex], 1);
    nw4r::lyt::Size pageSize = page->GetSize();
    windowPos.y += pageSize.height / 2;
    windowPos.y += 20.0f;
    if (mTailOverFlag != 0) {
        windowPos.y *= -1.0f;
    }
    if (mPagePosIndex != 0) {
        windowPos = ml::CVec3(TalkWinPagePos[mPagePosIndex]);
    }

    // Keep the whole window on the screen.
    if (windowPos.x - pageSize.width / 2 < -320.0f) {
        windowPos.x += -320.0f - (windowPos.x - pageSize.width / 2);
    } else if (windowPos.x + pageSize.width / 2 > 320.0f) {
        windowPos.x -= windowPos.x + pageSize.width / 2 - 320.0f;
    }
    if (windowPos.y + pageSize.height / 2 > 224.0f) {
        windowPos.y -= windowPos.y + pageSize.height / 2 - 224.0f;
    } else if (windowPos.y - pageSize.height / 2 < -224.0f) {
        windowPos.y += -224.0f - (windowPos.y - pageSize.height / 2);
    }

    if (mTailOverFlag != 0 && mPagePosIndex == 0) {
        windowPos.y += 50.0f;
    }
    mLayout->GetRootPane()->SetTranslate(*static_cast<nw4r::math::VEC3*>(windowPos));

    f32 offset = speakerPos.x - windowPos.x;
    if (-200.0f <= speakerPos.x && speakerPos.x <= 200.0f) {
        offset = 0.0f;
    }

    // Turns the tail to the speaker; a speaker near the middle takes the side the tail is on.
    nw4r::lyt::Picture* tailOver = static_cast<nw4r::lyt::Picture*>(
        mLayout->GetRootPane()->FindPaneByName("pic_tail_over", 1));
    if (tailOver != nullptr) {
        nw4r::math::VEC3 tailOverPos = tailOver->GetTranslate();
        nw4r::lyt::Size tailOverSize = tailOver->GetSize();
        if (offset > 0.0f) {
            nw4r::math::VEC2 uv[4];
            uv[0] = nw4r::math::VEC2(1.0f, 1.0f);
            uv[1] = nw4r::math::VEC2(0.0f, 1.0f);
            uv[2] = nw4r::math::VEC2(1.0f, 0.0f);
            uv[3] = nw4r::math::VEC2(0.0f, 0.0f);
            tailOver->SetTexCoord(0, uv);
        } else if (offset < 0.0f) {
            nw4r::math::VEC2 uv[4];
            uv[0] = nw4r::math::VEC2(0.0f, 1.0f);
            uv[1] = nw4r::math::VEC2(1.0f, 1.0f);
            uv[2] = nw4r::math::VEC2(0.0f, 0.0f);
            uv[3] = nw4r::math::VEC2(1.0f, 0.0f);
            tailOver->SetTexCoord(0, uv);
        } else if (tailOverPos.x <= 0.0f) {
            nw4r::math::VEC2 uv[4];
            uv[0] = nw4r::math::VEC2(1.0f, 1.0f);
            uv[1] = nw4r::math::VEC2(0.0f, 1.0f);
            uv[2] = nw4r::math::VEC2(1.0f, 0.0f);
            uv[3] = nw4r::math::VEC2(0.0f, 0.0f);
            tailOver->SetTexCoord(0, uv);
        } else {
            nw4r::math::VEC2 uv[4];
            uv[0] = nw4r::math::VEC2(0.0f, 1.0f);
            uv[1] = nw4r::math::VEC2(1.0f, 1.0f);
            uv[2] = nw4r::math::VEC2(0.0f, 0.0f);
            uv[3] = nw4r::math::VEC2(1.0f, 0.0f);
            tailOver->SetTexCoord(0, uv);
        }
    }

    nw4r::lyt::Picture* tailUnder = static_cast<nw4r::lyt::Picture*>(
        mLayout->GetRootPane()->FindPaneByName("pic_tail_under", 1));
    if (tailUnder != nullptr) {
        nw4r::math::VEC3 tailUnderPos = tailUnder->GetTranslate();
        nw4r::lyt::Size tailUnderSize = tailUnder->GetSize();
        if (offset > 0.0f) {
            nw4r::math::VEC2 uv[4];
            uv[0] = nw4r::math::VEC2(1.0f, 0.0f);
            uv[1] = nw4r::math::VEC2(0.0f, 0.0f);
            uv[2] = nw4r::math::VEC2(1.0f, 1.0f);
            uv[3] = nw4r::math::VEC2(0.0f, 1.0f);
            tailUnder->SetTexCoord(0, uv);
        } else if (offset < 0.0f) {
            nw4r::math::VEC2 uv[4];
            uv[0] = nw4r::math::VEC2(0.0f, 0.0f);
            uv[1] = nw4r::math::VEC2(1.0f, 0.0f);
            uv[2] = nw4r::math::VEC2(0.0f, 1.0f);
            uv[3] = nw4r::math::VEC2(1.0f, 1.0f);
            tailUnder->SetTexCoord(0, uv);
        } else if (tailUnderPos.x <= 0.0f) {
            nw4r::math::VEC2 uv[4];
            uv[0] = nw4r::math::VEC2(1.0f, 0.0f);
            uv[1] = nw4r::math::VEC2(0.0f, 0.0f);
            uv[2] = nw4r::math::VEC2(1.0f, 1.0f);
            uv[3] = nw4r::math::VEC2(0.0f, 1.0f);
            tailUnder->SetTexCoord(0, uv);
        } else {
            nw4r::math::VEC2 uv[4];
            uv[0] = nw4r::math::VEC2(0.0f, 0.0f);
            uv[1] = nw4r::math::VEC2(1.0f, 0.0f);
            uv[2] = nw4r::math::VEC2(0.0f, 1.0f);
            uv[3] = nw4r::math::VEC2(1.0f, 1.0f);
            tailUnder->SetTexCoord(0, uv);
        }
    }
}

// Puts the shadows behind the name, the tail at the window and the lines of the message below each other.
void CTalkWindow::layoutTalkPanes() {
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("txt_name", 1);
    nw4r::math::VEC3 namePos = pane->GetTranslate();
    nw4r::lyt::Size nameSize = pane->GetSize();

    pane = mLayout->GetRootPane()->FindPaneByName("txt_shadow_01", 1);
    pane->SetTranslate(nw4r::math::VEC3(namePos.x - 0.8f, namePos.y + 0.8f, namePos.z));
    pane->SetSize(nameSize);

    pane = mLayout->GetRootPane()->FindPaneByName("txt_shadow_02", 1);
    pane->SetTranslate(nw4r::math::VEC3(namePos.x + 0.8f, namePos.y + 0.8f, namePos.z));
    pane->SetSize(nameSize);

    pane = mLayout->GetRootPane()->FindPaneByName("txt_shadow_03", 1);
    pane->SetTranslate(nw4r::math::VEC3(namePos.x + 0.8f, namePos.y - 0.8f, namePos.z));
    pane->SetSize(nameSize);

    pane = mLayout->GetRootPane()->FindPaneByName("txt_shadow_04", 1);
    pane->SetTranslate(nw4r::math::VEC3(namePos.x - 0.8f, namePos.y - 0.8f, namePos.z));
    pane->SetSize(nameSize);

    pane = mLayout->GetRootPane()->FindPaneByName(TalkWinPagePaneName[mPageIndex], 1);
    nw4r::math::VEC3 pagePos = pane->GetTranslate();
    nw4r::lyt::Size pageSize = pane->GetSize();

    // The tail sits a sixth of the window width off centre, on the side the
    // window was moved away from.
    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    nw4r::math::VEC3 rootPos = rootPane->GetTranslate();
    pagePos.x = pageSize.width / 3.0f / 2.0f;
    if (rootPos.x <= 0.0f) {
        pagePos.x *= -1.0f;
    }

    pane = rootPane->FindPaneByName("pic_tail_over", 1);
    nw4r::math::VEC3 tailPos = pane->GetTranslate();
    nw4r::lyt::Size tailSize = pane->GetSize();
    pane->SetTranslate(nw4r::math::VEC3(
        pagePos.x, pagePos.y + pageSize.height / 2.0f + tailSize.height / 2.0f - 39.0f, pagePos.z));

    pane = mLayout->GetRootPane()->FindPaneByName("pic_tail_under", 1);
    tailPos = pane->GetTranslate();
    tailSize = pane->GetSize();
    pane->SetTranslate(nw4r::math::VEC3(
        pagePos.x, pagePos.y - pageSize.height / 2.0f - tailSize.height / 2.0f + 39.0f, pagePos.z));

    pane = mLayout->GetRootPane()->FindPaneByName("txt_mess00", 1);
    nw4r::math::VEC3 messagePos = pane->GetTranslate();
    nw4r::lyt::Size messageSize = pane->GetSize();

    // The other three message lines follow the first at 18 pixels a line.
    pane = mLayout->GetRootPane()->FindPaneByName("txt_mess01", 1);
    nw4r::math::VEC3 linePos = messagePos;
    pane->SetTranslate(linePos);

    pane = mLayout->GetRootPane()->FindPaneByName("txt_mess02", 1);
    linePos = messagePos;
    linePos.y -= 18.0f;
    pane->SetTranslate(linePos);

    pane = mLayout->GetRootPane()->FindPaneByName("txt_mess03", 1);
    linePos = messagePos;
    linePos.y -= 36.0f;
    pane->SetTranslate(linePos);
}

// When the window has come in, the speaker starts to move its mouth and plays its talk animation.
void CTalkWindow::driveTalkIntro() {
    f32 frame = 1.0f;
    if (advanceAnimTransform(mAnimIn, frame) == 0) return;
    if (mVoiceEnable != 0) {
        if (isSimpleEvent() == 0) {
            cf::CfObject* obj = findObjectById(mObjectId);
            if (obj != nullptr) {
                cf::CfObjectMove* src = getMoveObject(obj);
                if (src->mTarget[0] != nullptr) {
                    // Talk-stop flag: leave the intro playing.
                    if (src->mTarget[0]->mData.mMain.mFlags.test(ACT_FLAG_TURN_OVER_ANIM)) return;
                    src->mModel->setTalking(1, 0);
                    int page = src->mTarget[0]->getCurrentActionId();
                    if (page < 0x21 || 0x26 < page) {
                        src->mTarget[0]->startAnimSlot(0x1f, 0, -1, 0);
                    }
                }
            }
        } else if (isKizunaTalk() != 0) {
            cf::CfObject* obj = findObjectById(mObjectId);
            if (obj != nullptr) {
                cf::CfObjectMove* src = getMoveObject(obj);
                src->mModel->setTalking(1, 0);
            }
        }
    }
    mLayout->SetAnimationEnable(mAnimOut, false);
    mLayout->SetAnimationEnable(mAnimFadeOut, false);
    mLayout->SetAnimationEnable(mAnimFadeIn, false);
    mLayout->SetAnimationEnable(mAnimIn, false);
    mLayout->SetAnimationEnable(mAnimDefault, true);
    mWindowState = CTalkWindow::TALK_WINDOW_STATE_MESSAGE;
}

// Shows the message, at once with the confirm button. At its end the speaker stops talking and the window goes out, or
// the next page comes in.
void CTalkWindow::driveTalkMessage() {
    nw4r::lyt::TextBox* windowBox;
    nw4r::lyt::TextBox* textBox = static_cast<nw4r::lyt::TextBox*>(mLayout->GetRootPane()->FindPaneByName("txt_mess00", true));
    windowBox = static_cast<nw4r::lyt::TextBox*>(mLayout->GetRootPane()->FindPaneByName(TalkWinPagePaneName[mPageIndex], true));
    nw4r::lyt::TextBox* nameBox = static_cast<nw4r::lyt::TextBox*>(mLayout->GetRootPane()->FindPaneByName("txt_name", true));

    int state;
    if (isTalkTextInstant() != 0) {
        state = mTagProc->pumpMessage(textBox, windowBox, nameBox);
    } else {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        int confirm;
        // Co-op (Classic) vs single-player (Wiimote) confirm-press bits.
        if (cf::CfGameManager::isClassicController(-1) != 0)
            confirm = (pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CLASSIC_A | PAD_INPUT_FLAG_CLASSIC_B)) != 0;
        else
            confirm = (pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CORE_A | PAD_INPUT_FLAG_CORE_B)) != 0;
        if (confirm != 0)
            state = mTagProc->pumpMessage(textBox, windowBox, nameBox);
        else
            state = mTagProc->stepMessage(textBox, windowBox, nameBox);
    }

    if (state == 4) {
        // Selection accepted: play the confirm voice and switch to state 4.
        mLayout->SetAnimationEnable(mAnimIn, false);
        mLayout->SetAnimationEnable(mAnimDefault, false);
        mLayout->SetAnimationEnable(mAnimFadeIn, false);
        mLayout->SetAnimationEnable(mAnimOut, false);
        mLayout->SetAnimationEnable(mAnimFadeOut, true);
        mAnimFadeOut->SetFrame(0.0f);
        playUISound(0x2b);
        mWindowState = CTalkWindow::TALK_WINDOW_STATE_ACCEPT_FADE;
    } else if (state == 0 || mCloseRequest != 0 || mForceClose != 0) {
        // Page-advance path: clear the pending flag, run the character-voice
        // playback, then switch the enabled animations to state 3.
        if (mCloseRequest != 0) mCloseRequest = 0;
        if (mVoiceEnable != 0) {
            if (isSimpleEvent() == 0) {
                cf::CfObject* obj = findObjectById(mObjectId);
                if (obj != nullptr) {
                    cf::CfObjectMove* src = getMoveObject(obj);
                    if (src->mTarget[0] != nullptr) {
                        src->mModel->setTalking(0, 0);
                        int page = src->mTarget[0]->getCurrentActionId();
                        if (page < 0x21 || 0x26 < page) {
                            src->mTarget[0]->startAnimSlot(1, 0, -1, 0);
                        }
                    }
                }
            } else if (isKizunaTalk() != 0) {
                cf::CfObject* obj = findObjectById(mObjectId);
                if (obj != nullptr) {
                    cf::CfObjectMove* src = getMoveObject(obj);
                    src->mModel->setTalking(0, 0);
                }
            }
        }
        mLayout->SetAnimationEnable(mAnimFadeOut, false);
        mLayout->SetAnimationEnable(mAnimIn, false);
        mLayout->SetAnimationEnable(mAnimDefault, false);
        mLayout->SetAnimationEnable(mAnimFadeIn, false);
        mLayout->SetAnimationEnable(mAnimOut, true);
        mAnimOut->SetFrame(0.0f);
        switch (mPageIndex) {
        case 0:
            playUISound(0x2a);
            break;
        case 1:
            playUISound(0x73);
            break;
        case 3:
            playUISound(0x75);
            break;
        default:
            break;
        }
        mWindowState = CTalkWindow::TALK_WINDOW_STATE_ADVANCE;
    } else {
        if (state == 1) {
            if (mCloseRequest == 0) mCloseRequest = 1;
        } else if (state == 3) {
            mIsBlocking = 0;
            if (mCloseWhenDone != 0) mCloseRequest = 1;
        }
    }

    advanceAnimTransform(mAnimDefault, 1.0f);
}

