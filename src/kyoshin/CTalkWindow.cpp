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
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CTagProcessorBase.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/menu/CMenuFade.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
// Text pane for each kind of window.
const char* TalkWinPaneName[4] = {"win_n", "win_a", "win_n", "win_n"};

// Places on the screen for <POS=...>, counted from 1.
ml::CVec3 TalkWinPos[16] = {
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

u8 gTalkWinTailOff = 0; // the tail is hidden; never read
u32 gTalkWinLiveCount = 0;

// The layout is created by Init.
CTalkWindow::CTalkWindow(CScn* scene, u32 sourceId, wchar_t* msg, u32 replacesWindow, u32 tailOver,
                         u32 animateSpeaker)
    : mScene(scene), mMemRegion(), mAnimIn(nullptr), mAnimDefault(nullptr), mAnimOut(nullptr),
      mAnimFadeOut(nullptr), mAnimFadeIn(nullptr), mMsgBuffer(msg), mReplacesWindow(replacesWindow), mTailOver(tailOver),
      mType(TagParam::WINDOW_DEF), mPos(0), mCloseWhenDone(0), mWindowState(TALK_WINDOW_STATE_IN),
      mAnimateSpeaker(animateSpeaker) {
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
    u8 code = tagProc->mParam.mCode;
    switch (code) {
    case TagParam::TAG_PARAM_CODE_FADE: {
        f32 time = tagProc->mParam.mFadeTime;
        CUICfManager::createFadeMenu(tagProc->mParam.mFadeKind, CMenuFade::COLOR_BLACK, time, -1.0f, -1.0f);
        mRemoveRequest = true;
        break;
    }
    case TagParam::TAG_PARAM_CODE_QUEST:
        CUIWindowManager::createQuestWin(tagProc->mParam.mValue, 0, 0);
        mRemoveRequest = true;
        break;
    case TagParam::TAG_PARAM_CODE_INVISIBLE: {
        cf::CfObject* speaker = findObjectById(mObjectId);
        if (speaker != nullptr) {
            speaker->setVisible(0);
        }
        mRemoveRequest = true;
        break;
    }
    case TagParam::TAG_PARAM_CODE_PRESENT:
        mRemoveRequest = true;
        break;
    case TagParam::TAG_PARAM_CODE_EXCHANGE: {
        cf::CfObject* speaker = findObjectById(mObjectId);
        CUIWindowManager::createItemExchange(speaker->mDataIndex);
        mRemoveRequest = true;
        break;
    }
    case TagParam::TAG_PARAM_CODE_SHOP:
        CUIWindowManager::createSelectShop(tagProc->mParam.mValue);
        mRemoveRequest = true;
        break;
    case TagParam::TAG_PARAM_CODE_MAKE_CRYSTAL:
        CUICfManager::createMakeCrystalMenu();
        mRemoveRequest = true;
        break;
    case TagParam::TAG_PARAM_CODE_CLEAR:
    case TagParam::TAG_PARAM_CODE_SELECTOR: {
        mType = tagProc->mParam.mType;

        buildLayout(&mLayout, CUICfManager::getArcResourceAccessor(), "mf70_cf00_twin00.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimIn, CUICfManager::getArcResourceAccessor(), "mf70_cf00_twin00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimDefault, CUICfManager::getArcResourceAccessor(), "mf70_cf00_twin00_def.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimOut, CUICfManager::getArcResourceAccessor(), "mf70_cf00_twin00_out.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimFadeOut, CUICfManager::getArcResourceAccessor(), "mf70_cf00_twin00_fadeout.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimFadeIn, CUICfManager::getArcResourceAccessor(), "mf70_cf00_twin00_fadein.brlan");

        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        IDeviceFontInfo* font = CDeviceFont::getFontInfo(1);
        ApplyFontToTxtPanes(rootPane, font->getFont());

        // The name of the speaker, with four shadows.
        nw4r::lyt::TextBox* nameBox =
            static_cast<nw4r::lyt::TextBox*>(mLayout->GetRootPane()->FindPaneByName("txt_name", true));
        nameBox->FreeStringBuffer();
        nameBox->AllocStringBuffer(0x20);

        const char* speakerName = GetBdatNameByNumId(findObjectById(mObjectId)->getObjectName());
        LayoutSetTextBoxFmtValue(mLayout, "txt_name", speakerName, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_shadow_01", speakerName, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_shadow_02", speakerName, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_shadow_03", speakerName, nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_shadow_04", speakerName, nullptr);

        // The message goes into the first text box through the tag processor.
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
        nw4r::lyt::Pane* windowPane = mLayout->GetRootPane()->FindPaneByName(TalkWinPaneName[mType], true);
        nw4r::lyt::Pane* namePane = mLayout->GetRootPane()->FindPaneByName("txt_name", true);
        mTagProc->renderPage(static_cast<nw4r::lyt::TextBox*>(messagePane),
                          static_cast<nw4r::lyt::TextBox*>(windowPane),
                          static_cast<nw4r::lyt::TextBox*>(namePane), nullptr);

        moveToSpeaker();
        layoutTalkPanes();

        // Only the tail on the side of the speaker is shown.
        mLayout->GetRootPane()->
            FindPaneByName("pic_tail_over", true)->SetVisible(false);
        mLayout->GetRootPane()->
            FindPaneByName("pic_tail_under", true)->SetVisible(false);
        if (mTailOver != 0) {
            mLayout->GetRootPane()->
                FindPaneByName("pic_tail_over", true)->SetVisible(true);
        } else {
            mLayout->GetRootPane()->
                FindPaneByName("pic_tail_under", true)->SetVisible(true);
        }

        if (mReplacesWindow == 0) {
            gTalkWinTailOff = 0;
            mLayout->SetAnimationEnable(mAnimDefault, false);
            mLayout->SetAnimationEnable(mAnimOut, false);
            mLayout->SetAnimationEnable(mAnimFadeOut, false);
            mLayout->SetAnimationEnable(mAnimFadeIn, false);
            mLayout->SetAnimationEnable(mAnimIn, true);
            mAnimIn->SetFrame(0.0f);
        }
        mLayout->Animate(0);

        // The look of a plain window; the options below change it.
        u8 flags = tagProc->mParam.mFlags;
        mLayout->GetRootPane()->
            FindPaneByName("win_n", true)->SetVisible(true);
        mLayout->GetRootPane()->
            FindPaneByName("win_a", true)->SetVisible(false);
        TPLPalette* tailPicture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf70_cf00_twin_tail_n.tpl", nullptr));
        CUICfManager::getArcResourceAccessor()->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf70_cf00_twin_line_n.tpl", nullptr);
        playUISound(0x29);

        // A plain message has no options.
        if (code != TagParam::TAG_PARAM_CODE_CLEAR) {
            if ((flags & TagParam::TAG_PARAM_FLAG_TYPE) != 0) {
                switch (mType) {
                case TagParam::WINDOW_DEF:
                    mLayout->GetRootPane()->
                        FindPaneByName("win_n", true)->SetVisible(true);
                    mLayout->GetRootPane()->
                        FindPaneByName("win_a", true)->SetVisible(false);
                    tailPicture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(
                         nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf70_cf00_twin_tail_n.tpl", nullptr));
                    CUICfManager::getArcResourceAccessor()->GetResource(
                        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf70_cf00_twin_line_n.tpl", nullptr);
                    playUISound(0x29);
                    break;
                case TagParam::WINDOW_ANGER:
                    mLayout->GetRootPane()->
                        FindPaneByName("win_n", true)->SetVisible(false);
                    mLayout->GetRootPane()->
                        FindPaneByName("win_a", true)->SetVisible(true);
                    tailPicture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(
                         nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf70_cf00_twin_tail_a.tpl", nullptr));
                    CUICfManager::getArcResourceAccessor()->GetResource(
                        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf70_cf00_twin_line_a.tpl", nullptr);
                    gTalkWinTailOff = 1;
                    mLayout->GetRootPane()->
                        FindPaneByName("pic_tail_over", true)->SetVisible(false);
                    mLayout->GetRootPane()->
                        FindPaneByName("pic_tail_under", true)->SetVisible(false);
                    playUISound(0x72);
                    break;
                case TagParam::WINDOW_THINK:
                    mLayout->GetRootPane()->
                        FindPaneByName("win_n", true)->SetVisible(true);
                    mLayout->GetRootPane()->
                        FindPaneByName("win_a", true)->SetVisible(false);
                    tailPicture = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(
                         nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf70_cf00_twin_tail_t.tpl", nullptr));
                    CUICfManager::getArcResourceAccessor()->GetResource(
                        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf70_cf00_twin_line_t.tpl", nullptr);
                    playUISound(0x74);
                    break;
                }
            }
            if ((flags & TagParam::TAG_PARAM_FLAG_TAIL_OFF) != 0) {
                gTalkWinTailOff = 1;
                mLayout->GetRootPane()->
                    FindPaneByName("pic_tail_over", true)->SetVisible(false);
                mLayout->GetRootPane()->
                    FindPaneByName("pic_tail_under", true)->SetVisible(false);
            }
            if ((flags & TagParam::TAG_PARAM_FLAG_POS) != 0) {
                mPos = tagProc->mParam.mPos;
            }
        }

        if (tailPicture != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_tail_over", tailPicture);
            PaneSetTexPaletteByName(mLayout, "pic_tail_under", tailPicture);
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
    if (!isMenuEnabled()) return;
    if (cf::CfGameManager::isSceneStopped()) return;
    moveToSpeaker();

    switch (mWindowState) {
    case TALK_WINDOW_STATE_IN:
        stepIn();
        break;
    case TALK_WINDOW_STATE_MESSAGE:
        stepMessage();
        break;
    case TALK_WINDOW_STATE_OUT:
        if (advanceAnimTransform(mAnimOut, 1.0f) != 0) {
            mScene->removeRenderCB(this);
            mRemoveRequest = true;
            mWindowState = TALK_WINDOW_STATE_CLOSED;
        }
        break;
    case TALK_WINDOW_STATE_PAGE_OUT: {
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
            TalkWinPaneName[mType], 1);
        nw4r::lyt::Pane* namePane = mLayout->GetRootPane()->FindPaneByName(
            "txt_name", 1);
        mTagProc->nextPage(textPane, windowPane, namePane);
        layoutTalkPanes();
        mWindowState = TALK_WINDOW_STATE_PAGE_IN;
        break;
    }
    case TALK_WINDOW_STATE_PAGE_IN:
        if (advanceAnimTransform(mAnimFadeIn, 1.0f) != 0) {
            mLayout->SetAnimationEnable(mAnimOut, false);
            mLayout->SetAnimationEnable(mAnimFadeOut, false);
            mLayout->SetAnimationEnable(mAnimIn, false);
            mLayout->SetAnimationEnable(mAnimFadeIn, false);
            mLayout->SetAnimationEnable(mAnimDefault, true);
            mAnimDefault->SetFrame(0.0f);
            mWindowState = TALK_WINDOW_STATE_MESSAGE;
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
    if (!isMenuEnabled())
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
                                 const char* msgSrc, u32 replacesWindow,
                                 u32 tailOver, u32 animateSpeaker) {
    wchar_t buf[0x400];
    memset(buf, 0, sizeof(buf));
    Utf8ToWcsCopyFix(msgSrc, buf, 0x400);

    u32 workMem = CWorkThreadSystem::getWorkMem();
    CTalkWindow* obj = new (workMem)
        CTalkWindow(scene, sourceId, buf, replacesWindow, tailOver, animateSpeaker);
    obj->Regist(parent, 0);
    return obj;
}

bool CTalkWindow::isActive() {
    return (s32)gTalkWinLiveCount > 0;
}

// Places the window at the speaker, or where the message says; without a speaker it goes away.
void CTalkWindow::moveToSpeaker() {
    cf::CfObject* speaker = findObjectById(mObjectId);
    if (speaker == nullptr) {
        mScene->removeRenderCB(this);
        mRemoveRequest = true;
        mWindowState = TALK_WINDOW_STATE_CLOSED;
        return;
    }

    // Anchor the window at the speaker's head node, or at its position when
    // the model has none.
    const ml::CMat34* headMtx = speaker->findNodeMatrix("ep100");
    ml::CVec3 speakerPos = headMtx != nullptr ? headMtx->getTranslation()
                                              : *speaker->getPosVector();

    ml::CVec3 windowPos;
    CamMan_ProjectToScreen(&windowPos, mScene->findCamera(-1), speakerPos);
    screenToLayoutPos(windowPos);
    speakerPos = windowPos;

    nw4r::lyt::Pane* window = mLayout->GetRootPane()->FindPaneByName(TalkWinPaneName[mType], 1);
    nw4r::lyt::Size windowSize = window->GetSize();
    windowPos.y += windowSize.height / 2;
    windowPos.y += 20.0f;
    if (mTailOver != 0) {
        windowPos.y *= -1.0f;
    }
    if (mPos != 0) {
        windowPos = ml::CVec3(TalkWinPos[mPos]);
    }

    // Keep the whole window on the screen.
    if (windowPos.x - windowSize.width / 2 < -320.0f) {
        windowPos.x += -320.0f - (windowPos.x - windowSize.width / 2);
    } else if (windowPos.x + windowSize.width / 2 > 320.0f) {
        windowPos.x -= windowPos.x + windowSize.width / 2 - 320.0f;
    }
    if (windowPos.y + windowSize.height / 2 > 224.0f) {
        windowPos.y -= windowPos.y + windowSize.height / 2 - 224.0f;
    } else if (windowPos.y - windowSize.height / 2 < -224.0f) {
        windowPos.y += -224.0f - (windowPos.y - windowSize.height / 2);
    }

    if (mTailOver != 0 && mPos == 0) {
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

    pane = mLayout->GetRootPane()->FindPaneByName(TalkWinPaneName[mType], 1);
    nw4r::math::VEC3 windowPos = pane->GetTranslate();
    nw4r::lyt::Size windowSize = pane->GetSize();

    // The tail sits a sixth of the window width off centre, on the side the
    // window was moved away from.
    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    nw4r::math::VEC3 rootPos = rootPane->GetTranslate();
    windowPos.x = windowSize.width / 3.0f / 2.0f;
    if (rootPos.x <= 0.0f) {
        windowPos.x *= -1.0f;
    }

    pane = rootPane->FindPaneByName("pic_tail_over", 1);
    nw4r::math::VEC3 tailPos = pane->GetTranslate();
    nw4r::lyt::Size tailSize = pane->GetSize();
    pane->SetTranslate(nw4r::math::VEC3(
        windowPos.x, windowPos.y + windowSize.height / 2.0f + tailSize.height / 2.0f - 39.0f, windowPos.z));

    pane = mLayout->GetRootPane()->FindPaneByName("pic_tail_under", 1);
    tailPos = pane->GetTranslate();
    tailSize = pane->GetSize();
    pane->SetTranslate(nw4r::math::VEC3(
        windowPos.x, windowPos.y - windowSize.height / 2.0f - tailSize.height / 2.0f + 39.0f, windowPos.z));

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
void CTalkWindow::stepIn() {
    f32 frame = 1.0f;
    if (advanceAnimTransform(mAnimIn, frame) == 0) return;
    if (mAnimateSpeaker != 0) {
        if (!isSimpleEvent()) {
            cf::CfObject* obj = findObjectById(mObjectId);
            if (obj != nullptr) {
                cf::CfObjectMove* speaker = getMoveObject(obj);
                if (speaker->mTarget[0] != nullptr) {
                    // It still turns: the window waits.
                    if (speaker->mTarget[0]->mData.mMain.mFlags.test(ACT_FLAG_TURN_OVER_ANIM)) return;
                    speaker->mModel->setTalking(1, 0);
                    int actionId = speaker->mTarget[0]->getCurrentActionId();
                    if (actionId < 0x21 || 0x26 < actionId) {
                        speaker->mTarget[0]->startAnimSlot(cf::ACTION_SPEAK, 0, -1, 0);
                    }
                }
            }
        } else if (isKizunaTalk()) {
            cf::CfObject* obj = findObjectById(mObjectId);
            if (obj != nullptr) {
                cf::CfObjectMove* speaker = getMoveObject(obj);
                speaker->mModel->setTalking(1, 0);
            }
        }
    }
    mLayout->SetAnimationEnable(mAnimOut, false);
    mLayout->SetAnimationEnable(mAnimFadeOut, false);
    mLayout->SetAnimationEnable(mAnimFadeIn, false);
    mLayout->SetAnimationEnable(mAnimIn, false);
    mLayout->SetAnimationEnable(mAnimDefault, true);
    mWindowState = TALK_WINDOW_STATE_MESSAGE;
}

// Shows the message, at once with the A or the B button. At its end the speaker stops talking and the window goes out, or
// the next page comes in.
void CTalkWindow::stepMessage() {
    nw4r::lyt::TextBox* windowBox;
    nw4r::lyt::TextBox* textBox = static_cast<nw4r::lyt::TextBox*>(mLayout->GetRootPane()->FindPaneByName("txt_mess00", true));
    windowBox = static_cast<nw4r::lyt::TextBox*>(mLayout->GetRootPane()->FindPaneByName(TalkWinPaneName[mType], true));
    nw4r::lyt::TextBox* nameBox = static_cast<nw4r::lyt::TextBox*>(mLayout->GetRootPane()->FindPaneByName("txt_name", true));

    int state;
    if (isTalkTextInstant()) {
        state = mTagProc->pumpMessage(textBox, windowBox, nameBox);
    } else {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        int read;
        if (cf::CfGameManager::isClassicController(-1))
            read = (pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CLASSIC_A | PAD_INPUT_FLAG_CLASSIC_B)) != 0;
        else
            read = (pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CORE_A | PAD_INPUT_FLAG_CORE_B)) != 0;
        if (read != 0)
            state = mTagProc->pumpMessage(textBox, windowBox, nameBox);
        else
            state = mTagProc->stepMessage(textBox, windowBox, nameBox);
    }

    if (state == CTagProcessorBase::RESULT_NEXT_PAGE) {
        // The page has been read and another follows.
        mLayout->SetAnimationEnable(mAnimIn, false);
        mLayout->SetAnimationEnable(mAnimDefault, false);
        mLayout->SetAnimationEnable(mAnimFadeIn, false);
        mLayout->SetAnimationEnable(mAnimOut, false);
        mLayout->SetAnimationEnable(mAnimFadeOut, true);
        mAnimFadeOut->SetFrame(0.0f);
        playUISound(0x2b);
        mWindowState = TALK_WINDOW_STATE_PAGE_OUT;
    } else if (state == CTagProcessorBase::RESULT_CLOSE || mCloseRequest != 0 || mForceClose != 0) {
        // The message has ended: the speaker stops talking and the window goes out.
        if (mCloseRequest != 0) mCloseRequest = 0;
        if (mAnimateSpeaker != 0) {
            if (!isSimpleEvent()) {
                cf::CfObject* obj = findObjectById(mObjectId);
                if (obj != nullptr) {
                    cf::CfObjectMove* speaker = getMoveObject(obj);
                    if (speaker->mTarget[0] != nullptr) {
                        speaker->mModel->setTalking(0, 0);
                        int actionId = speaker->mTarget[0]->getCurrentActionId();
                        if (actionId < 0x21 || 0x26 < actionId) {
                            speaker->mTarget[0]->startAnimSlot(cf::ACTION_IDLE, 0, -1, 0);
                        }
                    }
                }
            } else if (isKizunaTalk()) {
                cf::CfObject* obj = findObjectById(mObjectId);
                if (obj != nullptr) {
                    cf::CfObjectMove* speaker = getMoveObject(obj);
                    speaker->mModel->setTalking(0, 0);
                }
            }
        }
        mLayout->SetAnimationEnable(mAnimFadeOut, false);
        mLayout->SetAnimationEnable(mAnimIn, false);
        mLayout->SetAnimationEnable(mAnimDefault, false);
        mLayout->SetAnimationEnable(mAnimFadeIn, false);
        mLayout->SetAnimationEnable(mAnimOut, true);
        mAnimOut->SetFrame(0.0f);
        switch (mType) {
        case TagParam::WINDOW_DEF:
            playUISound(0x2a);
            break;
        case TagParam::WINDOW_ANGER:
            playUISound(0x73);
            break;
        case TagParam::WINDOW_THINK:
            playUISound(0x75);
            break;
        default:
            break;
        }
        mWindowState = TALK_WINDOW_STATE_OUT;
    } else {
        if (state == CTagProcessorBase::RESULT_CLOSE_ALL) {
            if (mCloseRequest == 0) mCloseRequest = 1;
        } else if (state == CTagProcessorBase::RESULT_END) {
            mIsBlocking = false;
            if (mCloseWhenDone != 0) mCloseRequest = 1;
        }
    }

    advanceAnimTransform(mAnimDefault, 1.0f);
}

