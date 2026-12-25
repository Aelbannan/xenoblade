#include "kyoshin/action/CActParamAnim.hpp"
// CTalkWindow - talk-window process (unit kyoshin/CTalkWindow).
//
// Real MI class (IUIWindow + IWorkEvent + IScnRender, see the header): the
// composite vtable __vt__11CTalkWindow (0x8052DFA8), its 0x40 base list, the
// weak RTTI record, the +0x6C/+0x70 adjusting thunks, the "CTalkWindow"
// type-name string and the TU static initializer that fills TalkWinPagePos
// are compiler output.

#include <nw4r/lyt/lyt_drawInfo.h>

// The retail CTalkWindow destructor calls the CProcess destructor directly: the
// IUIWindow / CTTask<IUIWindow> / IWorkEvent destructor bodies are inlined
// into this TU (cs. CSysWinBuff / CSysWinSave).
#include "kyoshin/CTalkWindow.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"  // getMoveObject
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
// .data (retail 0x8052DF70): page-pane names indexed by mPageIndex. The two
// short literals are also spelled directly in Init, hence the duplicate
// .sdata2 copies retail carries.
const char* TalkWinPagePaneName[4] = {"win_n", "win_a", "win_n", "win_n"};

// Page-position table (retail .bss 0x80573A70, 0xC0). CVec3 has a user ctor, so
// the initializer is a dynamic one: the compiler reserves .bss and emits the
// TU static initializer (retail sinit_8012DE98) that stores the 48 floats.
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

// .sbss (retail 0x80664040): page-mode flag byte + live talk-window counter.
u8 gTalkWinPageModeFlag = 0; // name-guess: page-mode flag (retail .sbss 0x80664040)
u32 gTalkWinLiveCount = 0; // name-guess: live talk-window counter (retail .sbss 0x80664044)

// ---------------------------------------------------------------------------
// CTalkWindow::CTalkWindow (us-8012c710)
// CProcess base, then the inlined CTTask<IUIWindow>/IUIWindow base ctors (base
// vptr + null Move/Draw pmf hooks + layout/state members), the composite and
// sub-vptrs, the embedded layout-build region and the animation/state fields.
// The window id (IUIWindow::mObjectId) is stored last.
// ---------------------------------------------------------------------------
CTalkWindow::CTalkWindow(CScn* scene, u32 sourceId, wchar_t* msg, u32 defaultAnimFlag, u32 tailOverFlag,
                         u32 voiceEnable)
    : mScene(scene), mMemRegion(), mAnimIn(0), mAnimDefault(0), mAnimOut(0),
      mAnimFadeOut(0), mAnimFadeIn(0), mMsgBuffer(msg), mDefaultAnimFlag(defaultAnimFlag), mTailOverFlag(tailOverFlag),
      mPageIndex(0), mPagePosIndex(0), mCloseWhenDone(0), mWindowState(CTalkWindow::TALK_WINDOW_STATE_INTRO), mVoiceEnable(voiceEnable) {
    mObjectId = sourceId;
}

// ---------------------------------------------------------------------------
// ~CTalkWindow (us-8012c828)
// Complete-object destructor. The embedded layout-build region is destroyed
// (flags -1), then the CProcess base guarded by the nested double null-check
// (an MWCC D2-inlined-into-D1 artifact; the IUIWindow/CTTask/IWorkEvent base
// dtors are the inline-empty variants selected by the macros at the top of
// this file), then the deleting path calls operator delete. Same shape as
// ~CSysWinSave.
// ---------------------------------------------------------------------------
CTalkWindow::~CTalkWindow() {}

// (gTalkWinLiveCount is the live talk-window counter)
void CTalkWindow::clearLiveCount() { gTalkWinLiveCount = 0; }

// ---------------------------------------------------------------------------
// CTalkWindow::Init (us-8012c8a8)
// Open a scratch region (CLayoutRegionScope RAII guard), allocate and prime the
// tag processor, then dispatch on the tag. CLEAR and SELECTOR build the
// full talk layout (5 animations, font binding, message panes, corner
// pictures), wires the page panes and registers the render callback.
// ---------------------------------------------------------------------------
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
        cf::CfObject* s3 = findObjectById(mObjectId);
        if (s3 != 0) {
            s3->setVisible(0);
        }
        mRemoveRequest = 1;
        break;
    }
    case TagParam::TAG_PARAM_CODE_PRESENT:
        mRemoveRequest = 1;
        break;
    case TagParam::TAG_PARAM_CODE_EXCHANGE: {
        cf::CfObject* s5 = findObjectById(mObjectId);
        CUIWindowManager::createItemExchange(s5->mDataIndex);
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
        nw4r::lyt::TextBox* paneB0 =
            static_cast<nw4r::lyt::TextBox*>(mLayout->GetRootPane()->FindPaneByName("txt_name", true));
        paneB0->FreeStringBuffer();
        paneB0->AllocStringBuffer(0x20);

        char* msg = GetBdatNameByNumId(findObjectById(mObjectId)->CObjectParam_getObjectName());
        LayoutSetTextBoxFmtValue(mLayout, "txt_name", msg, 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_shadow_01", msg, 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_shadow_02", msg, 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_shadow_03", msg, 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_shadow_04", msg, 0);

        // Page-select pane: attach the tag processor and name the sub-panes.
        nw4r::lyt::TextBox* paneF1 =
            static_cast<nw4r::lyt::TextBox*>(mLayout->GetRootPane()->FindPaneByName("txt_mess00", true));
        paneF1->FreeStringBuffer();
        paneF1->AllocStringBuffer(0x400);
        paneF1->SetVisible(true);
        paneF1->SetTagProcessor(mTagProc);
        LayoutSetTextBoxFmtValue(mLayout, "txt_mess01", "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_mess02", "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_mess03", "", 0);

        nw4r::lyt::Pane* messagePane = mLayout->GetRootPane()->FindPaneByName("txt_mess00", true);
        nw4r::lyt::Pane* windowPane = mLayout->GetRootPane()->FindPaneByName(TalkWinPagePaneName[mPageIndex], true);
        nw4r::lyt::Pane* namePane = mLayout->GetRootPane()->FindPaneByName("txt_name", true);
        mTagProc->renderPage(static_cast<nw4r::lyt::TextBox*>(messagePane),
                          static_cast<nw4r::lyt::TextBox*>(windowPane),
                          static_cast<nw4r::lyt::TextBox*>(namePane), 0);

        updateTalkWindow();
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
            0x74696d67, "mf70_cf00_twin_tail_n.tpl", 0));
        CUICfManager::getArcResourceAccessor()->GetResource(
            0x74696d67, "mf70_cf00_twin_line_n.tpl", 0);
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
                         0x74696d67, "mf70_cf00_twin_tail_n.tpl", 0));
                    CUICfManager::getArcResourceAccessor()->GetResource(
                        0x74696d67, "mf70_cf00_twin_line_n.tpl", 0);
                    playUISound(0x29);
                    break;
                case 1:
                    mLayout->GetRootPane()->
                        FindPaneByName("win_n", true)->SetVisible(false);
                    mLayout->GetRootPane()->
                        FindPaneByName("win_a", true)->SetVisible(true);
                    res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(
                         0x74696d67, "mf70_cf00_twin_tail_a.tpl", 0));
                    CUICfManager::getArcResourceAccessor()->GetResource(
                        0x74696d67, "mf70_cf00_twin_line_a.tpl", 0);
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
                         0x74696d67, "mf70_cf00_twin_tail_t.tpl", 0));
                    CUICfManager::getArcResourceAccessor()->GetResource(
                        0x74696d67, "mf70_cf00_twin_line_t.tpl", 0);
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

        // Bind the page texture to the two arrow panes.
        if (res != 0) {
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

// ---------------------------------------------------------------------------
// CTalkWindow::Term (us-8012d2c4)
// Wait for VI draw completion, drop the instance counter, detach the render
// callback, delete the two layout objects and release the layout-build
// scratch region.
// ---------------------------------------------------------------------------
void CTalkWindow::Term() {
    CDeviceVI::waitForDrawDone();
    gTalkWinLiveCount--;
    mScene->removeRenderCB(this);
    if (mTagProc != 0) {
        delete mTagProc;
        mTagProc = 0;
    }
    if (mLayout != 0) {
        delete mLayout;
        mLayout = 0;
    }
    mMemRegion.deleteRegion();
}

// ---------------------------------------------------------------------------
// CTalkWindow::Move (us-8012d374)
// Per-frame driver: gate on the task/global flags, run the shared
// updateTalkWindow update, dispatch the state machine (1..5), then always
// advance the layout animations.
// ---------------------------------------------------------------------------
void CTalkWindow::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000)) return;
    if (isMenuEnabled() == 0) return;
    if (cf::CfGameManager::isSceneLoading() != 0) return;
    updateTalkWindow();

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
        // Declared p2-first: MWCC allocates the two pane locals in reverse
        // declaration order, matching retail's r28/r29 split.
        nw4r::lyt::Pane* p2;
        nw4r::lyt::Pane* p1;
        p1 = mLayout->GetRootPane()->
            FindPaneByName("txt_mess00", 1);
        p2 = mLayout->GetRootPane()->FindPaneByName(
            TalkWinPagePaneName[mPageIndex], 1);
        nw4r::lyt::Pane* p3 = mLayout->GetRootPane()->FindPaneByName(
            "txt_name", 1);
        mTagProc->resetPage(p1, p2, p3);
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

// ---------------------------------------------------------------------------
// CTalkWindow::cbRenderBefore (us-8012d6a0)
// Gate prefix (task busy / global bit / scene-active / talk source) then draw
// the layout through a stack DrawInfo.
// ---------------------------------------------------------------------------
void CTalkWindow::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (isMenuEnabled() == 0)
        return;
    if (findObjectById(mObjectId) == 0)
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

// ---------------------------------------------------------------------------
// CTalkWindow::create (us-8012d744)
// Talk-window factory: copy the message source into a zeroed stack buffer,
// allocate the 0xB8-byte CTalkWindow on the work heap, run the ctor and
// register it under the caller's parent.
// ---------------------------------------------------------------------------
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
    u32 v = gTalkWinLiveCount;
    return ((-v) & ~v) >> 31;
}

void CTalkWindow::updateTalkWindow() {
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

    // Mirror the tail picture towards the speaker; a speaker near the middle
    // takes the side the tail is on.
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

// ---------------------------------------------------------------------------
// layoutTalkPanes (us-8012dea8)
// Place the four corner message panes around the reference pane (0xb0) and
// lay out the remaining page panes with scale-derived offsets, using the
// page-name table (lbl_eu_8052DF70) for the final pane.
// ---------------------------------------------------------------------------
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

// ---------------------------------------------------------------------------
// driveTalkIntro (us-8012e390)
// Window-state 1 driver: play the intro anim (mAnimIn); when the talk-enable
// flag (mVoiceEnable) is set, run the character-voice playback through the talk
// source (with the page-id / talk-source checks), then switch the enabled
// animations to state 2.
// ---------------------------------------------------------------------------
void CTalkWindow::driveTalkIntro() {
    f32 frame = 1.0f;
    if (advanceAnimTransform(mAnimIn, frame) == 0) return;
    if (mVoiceEnable != 0) {
        if (isSimpleEvent() == 0) {
            cf::CfObject* obj = findObjectById(mObjectId);
            if (obj != 0) {
                cf::CfObjectMove* src = getMoveObject(obj);
                // Re-read mTalkC4 at each use: retail reloads the field
                // around the voice call (memory-clobber), and keeping it in
                // a local would shrink the body by two loads.
                if (src->mTarget[0] != 0) {
                    // Talk-stop flag: leave the intro playing.
                    if (src->mTarget[0]->mData.mMain.mFlags.test(ACT_FLAG_TURN_OVER_ANIM)) return;
                    src->mModel->setTalking(1, 0);
                    int page = src->mTarget[0]->getCurrentActionId();
                    if (page < 0x21 || 0x26 < page) {
                        startAnimSlot(src->mTarget[0], 0x1f, 0, -1, 0);
                    }
                }
            }
        } else if (isKizunaTalk() != 0) {
            cf::CfObject* obj = findObjectById(mObjectId);
            if (obj != 0) {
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

// ---------------------------------------------------------------------------
// driveTalkMessage (us-8012e53c)
// Window-state 2 driver: find the three page panes, blend the tag-processor
// animation (CTagProcessor::pumpMessage / CTagProcessor::stepMessage depending on the confirm button),
// then dispatch the result: state 4 accepts the selection, otherwise the
// voice/page logic runs (or the page-loop flag flips).
// ---------------------------------------------------------------------------
void CTalkWindow::driveTalkMessage() {
    nw4r::lyt::TextBox* p2;
    nw4r::lyt::TextBox* p3;
    nw4r::lyt::TextBox* p1;
    p1 = static_cast<nw4r::lyt::TextBox*>(mLayout->GetRootPane()->FindPaneByName("txt_mess00", true));
    p2 = static_cast<nw4r::lyt::TextBox*>(mLayout->GetRootPane()->FindPaneByName(TalkWinPagePaneName[mPageIndex], true));
    p3 = static_cast<nw4r::lyt::TextBox*>(mLayout->GetRootPane()->FindPaneByName("txt_name", true));

    int state;
    if (isTalkTextInstant() != 0) {
        state = mTagProc->pumpMessage(p1, p2, p3);
    } else {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        int confirm;
        // Co-op (Classic) vs single-player (Wiimote) confirm-press bits.
        if (cf::CfGameManager::isClassicController(-1) != 0)
            confirm = (pad->mPressedButtonFlags & 0x00600000) != 0;
        else
            confirm = (pad->mPressedButtonFlags & 0x00000030) != 0;
        if (confirm != 0)
            state = mTagProc->pumpMessage(p1, p2, p3);
        else
            state = mTagProc->stepMessage(p1, p2, p3);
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
                if (obj != 0) {
                    cf::CfObjectMove* src = getMoveObject(obj);
                    if (src->mTarget[0] != 0) {
                        src->mModel->setTalking(0, 0);
                        int page = src->mTarget[0]->getCurrentActionId();
                        if (page < 0x21 || 0x26 < page) {
                            startAnimSlot(src->mTarget[0], 1, 0, -1, 0);
                        }
                    }
                }
            } else if (isKizunaTalk() != 0) {
                cf::CfObject* obj = findObjectById(mObjectId);
                if (obj != 0) {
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
        // Page-loop flag flips (only reached when mCloseRequest/mForceClose are clear).
        if (state == 1) {
            if (mCloseRequest == 0) mCloseRequest = 1;
        } else if (state == 3) {
            mIsBlocking = 0;
            if (mCloseWhenDone != 0) mCloseRequest = 1;
        }
    }

    advanceAnimTransform(mAnimDefault, 1.0f);
}

