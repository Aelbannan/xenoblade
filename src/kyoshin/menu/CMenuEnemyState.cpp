#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/menu/CMenuEnemyState.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"  // CfObjectModel::mModel
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include <types.h>
#include <nw4r/ut/ut_PackedFont.h>

int sprintf(char*, const char*, ...);

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"

#include "monolib/scn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/util/reslist.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include "decomp.h"
#include <nw4r/math.h>
#include <revolution/GX.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

CMenuEnemyState* CMenuEnemyState::sInstance;

// TEV colour pairs (black, white) of the target marker: the layout's own, then
// enemy, event and NPC. The alphas are copied from the layout's pair in Init.
CColorS10 sEnemyColorQuad0(0, 0, 0, 0);
CColorS10 sEnemyColorQuad1(0, 0, 0, 0);
CColorS10 sEnemyColorQuad2(120, 0, 0, 0);
CColorS10 sEnemyColorQuad3(255, 90, 50, 0);
CColorS10 sEnemyColorQuad4(84, 67, 0, 0);
CColorS10 sEnemyColorQuad5(255, 255, 0, 0);
CColorS10 sEnemyColorQuad6(0, 35, 110, 0);
CColorS10 sEnemyColorQuad7(70, 180, 255, 0);

#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/CBattleManager.hpp"

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/CUICfManager.hpp"

extern cf::CfObjectPc* getCfObjectPc(cf::CfObjectMove* objMove);

// Menu sound effect for the enemy-menu.
extern void playUISound(u32);

// The steps of update(); each finishes its animation and moves to the next state.
void CPcSelectCursor::stepShow() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mIdle = 1;
        mState = PC_CURSOR_OPEN;
    }
}
void CPcSelectCursor::stepHide() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mIdle = 1;
        mState = PC_CURSOR_CLOSED;
    }
}
void CPcSelectCursor::stepDecide() {
    if (advanceAnimTransform(mAnimOn, 1.0f) != 0) {
        mAnimOn->SetFrame(0.0f);
        mpLayout->Animate(0);
        mpLayout->SetAnimationEnable(mAnimOn, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mState = PC_CURSOR_CLOSING;
    }
}

// Step the show/hide animation, then follow the target while shown.
void CPcSelectCursor::update() {
    switch (mState) {
    case PC_CURSOR_OPENING:
        stepShow();
        break;
    case PC_CURSOR_CLOSING:
        stepHide();
        break;
    case PC_CURSOR_DECIDED:
        stepDecide();
        break;
    }
    if (mState != PC_CURSOR_CLOSED) {
        updatePosition();
    }

    mpLayout->Animate(0);
}

CPcSelectCursor::CPcSelectCursor()
    : mScene(0), mMemRegion() {
    mArcResAcc = 0;
    mpLayout = NULL;
    mAnimIn = NULL;
    mAnimOn = NULL;
    mCursorPane = 0;
    mCursorPic02 = 0;
    mCursorPic03 = 0;
    mCursorFPane = 0;
    mCursorFPic02 = 0;
    mCursorFPic03 = 0;
    mIdle = 1;
    mState = PC_CURSOR_CLOSED;
}

CPcSelectCursor::~CPcSelectCursor() {
}

void CPcSelectCursor::build() {
    mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x2000,
                             "CPcSelectCursor", 0);
    CLayoutRegionScope regionGuard(&mMemRegion);
    mtl::MemManager::setMemInitFlag(false);

    buildLayout(&mpLayout,
                  mArcResAcc,
                  "mf80_info00_target_pc.brlyt");
    bindLayoutAnimTransform(mpLayout, &mAnimIn,
                  mArcResAcc,
                  "mf80_info00_target_pc_in.brlan");
    bindLayoutAnimTransform(mpLayout, &mAnimOn,
                  mArcResAcc,
                  "mf80_info00_target_pc_on.brlan");

    mCursorPane = mpLayout->GetRootPane()->FindPaneByName(
        "nul_crs", true);
    mCursorFPane = mpLayout->GetRootPane()->FindPaneByName(
        "nul_crs_f", true);
    mCursorPic02 = mpLayout->GetRootPane()->FindPaneByName(
        "pic_crs02", true);
    mCursorPic03 = mpLayout->GetRootPane()->FindPaneByName(
        "pic_crs03", true);
    mCursorFPic02 = mpLayout->GetRootPane()->FindPaneByName(
        "pic_crs_f02", true);
    mCursorFPic03 = mpLayout->GetRootPane()->FindPaneByName(
        "pic_crs_f03", true);

    mpLayout->SetAnimationEnable(mAnimOn, false);
    mpLayout->SetAnimationEnable(mAnimIn, true);
    mpLayout->Animate(0);
}

void CPcSelectCursor::activate() {
    CPcSelectCursor* cursor = this;
    if (cursor->mState == PC_CURSOR_CLOSED) {
        cursor->mState = PC_CURSOR_OPENING;
        cursor->mIdle = 0;
    }
}

void CPcSelectCursor::close() {
    CPcSelectCursor* cursor = this;
    if (cursor->mState == PC_CURSOR_OPEN) {
        cursor->mState = PC_CURSOR_CLOSING;
        cursor->mIdle = 0;
    }
}

void CPcSelectCursor::decide() {
    CPcSelectCursor* cursor = this;
    if (cursor->mState == PC_CURSOR_OPEN) {
        cursor->mState = PC_CURSOR_DECIDED;
        cursor->mIdle = 0;
        cursor->mpLayout->SetAnimationEnable(cursor->mAnimIn, false);
        cursor->mpLayout->SetAnimationEnable(cursor->mAnimOn, true);
    }
}

int CPcSelectCursor::isIdle() {
    CPcSelectCursor* cursor = this;
    return cursor->mIdle;
}

void CPcSelectCursor::setTarget(u8 value) {
    CPcSelectCursor* cursor = this;
    cursor->mTarget = value;
    return cursor->updatePosition();
}

void CPcSelectCursor::reset() {
    CPcSelectCursor* cursor = this;
    cursor->mState = PC_CURSOR_CLOSED;
    cursor->mAnimIn->SetFrame(0.0f);
    cursor->mpLayout->Animate(0);
    cursor->mIdle = 1;
}

// Puts the cursor over the chosen party member.
void CPcSelectCursor::updatePosition() {
    mCursorPane->SetVisible(false);
    mCursorFPane->SetVisible(false);
    mCursorPic02->SetVisible(false);
    mCursorPic03->SetVisible(false);
    mCursorFPic02->SetVisible(false);
    mCursorFPic03->SetVisible(false);

    // In a battle the cursor has its two extra pictures.
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    _reslist_node<cf::CfObjectActor*>* node;
    u32 count;
    _reslist_node<cf::CfObjectActor*>* end = bm->mActorList1.mStartNodePtr;
    node = end->mNext;
    count = 0;
    while (node != end) {
        node = node->mNext;
        count++;
    }
    if (count != 0) {
        mCursorPic02->SetVisible(true);
        mCursorPic03->SetVisible(true);
        mCursorFPic02->SetVisible(true);
        mCursorFPic03->SetVisible(true);
    }

    nw4r::lyt::Pane* arrow = mCursorPane;
    cf::CfObjectMove* target =
        findPcByDataId(cf::CtrlObjectParamWork::getSlots()->ids.arr1[mTarget]);
    if (target != NULL) {
        cf::CVisionSub* bt = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (bt != NULL && bt->mTargetId != 0 &&
            target->mObjectId == bt->mTargetId) {
            arrow = mCursorFPane;
        }
        arrow->SetVisible(true);

        ml::CMat34* sample = target->getEffectPointMatrix(100);
        ml::CVec3 pos = sample != nullptr ? sample->getTranslation() : *target->getPosVector();

        CScnItemCamera* camera = mScene->findCamera(-1);
        ml::CVec3 screen;
        CamMan_ProjectToScreen(&screen, camera, pos);

        arrow->SetVisible(true);
        if (screen.x <= 0.0f) {
            arrow->SetVisible(false);
        }
        // Keep the arrow on screen, but not above the target's own position.
        screen.x -= 320.0f;
        screen.y -= 224.0f;
        screen.y *= -1.0f;
        screen.z = 0.0f;
        pos = screen;
        if (screen.y > 160.0f) {
            screen.y = 160.0f;
            ml::CVec3 base;
            CamMan_ProjectToScreen(&base, camera, *target->getPosVector());
            base.y -= 224.0f;
            base.y *= -1.0f;
            base.y -= 16.0f;
            if (screen.y < (base.y < screen.y ? screen.y : base.y)) {
                screen.y = base.y < screen.y ? screen.y : base.y;
            }
        }
        arrow->SetTranslate(*static_cast<nw4r::math::VEC3*>(screen));
    }
}

CMenuEnemyState::CMenuEnemyState(CScn* scn)
    : mScene(scn), mInfoLayout(NULL), mInfoAnimLoop(NULL), mNpcPane(0), mEnemyPane(0), mEnemySPane(0),
      mEnemyGPane(0), mGaugePic0(0), mGaugePic1(0), mDebuffPic(0), mBuffPic(0), mSensesPic(0),
      mMarksPane(0), mReady(0), mPcBarWidth(0.0f), mEnemyBarWidth(0.0f),
      mTargetBarWidth(0.0f), mLastTargetId(0), mStatusTimer(0.0f), mDebuffIndex(0),
      mBuffIndex(0), mTargetId(0), mPulseId(0), mPulseFalling(0), mPulseValue(0.5f) {
    mSelectCursor = CPcSelectCursor();
}

CMenuEnemyState::~CMenuEnemyState() {
}

void CMenuEnemyState::Init() {
    mMemRegion.createRegion(
        mtl::MemManager::getHandleMEM2(), 0x3EC00, "CMenuEnemyState", 0);
    CLayoutRegionScope regionGuard(&mMemRegion);

    nw4r::lyt::Layout** pLayout2;
    u8 i;
    for (i = 0; i < 24; i++) {
        MenuEnemyPanel* panel = &mPanels[i];
        nw4r::lyt::Layout** pLayout1 = &panel->gaugeLayout;
        *panel = MenuEnemyPanel();

        // ---- gaugeLayout arc + panes ----
        buildLayout(pLayout1,
                      CUICfManager::getArcResourceAccessor(),
                      "mf71_battle10_hpgage.brlyt");
        PaneSetVtxColorByName(*pLayout1, "pic_pcbar", 0x0CD8FDFF);
        PaneSetVtxColorByName(*pLayout1, "pic_enbar", 0xFAF01EFF);

        {
            nw4r::lyt::Pane* p = (*pLayout1)->GetRootPane()
                ->FindPaneByName("pic_tgbar_f", true);
            p->SetVisible(false);
        }
        {
            nw4r::lyt::Pane* p = (*pLayout1)->GetRootPane()
                ->FindPaneByName("pic_pic_death", true);
            p->SetVisible(false);
        }
        {
            nw4r::lyt::Pane* p = (*pLayout1)->GetRootPane()
                ->FindPaneByName("pic_panic", true);
            p->SetVisible(false);
        }

        // Re-seat the nul_pc and nul_enemmy panes vertically (x/z kept).
        {
            nw4r::math::VEC3 tmp = (*pLayout1)->GetRootPane()
                ->FindPaneByName("nul_pc", true)->GetTranslate();
            tmp.y = 0.0f;
            (*pLayout1)->GetRootPane()->FindPaneByName("nul_pc", true)->SetTranslate(tmp);
            tmp = (*pLayout1)->GetRootPane()
                ->FindPaneByName("nul_enemmy", true)->GetTranslate();
            tmp.y = 45.0f;
            (*pLayout1)->GetRootPane()->FindPaneByName("nul_enemmy", true)->SetTranslate(tmp);
        }

        // First pass: snapshot the indicator-pane widths for the scale math.
        if (i == 0) {
            mPcBarWidth = (*pLayout1)->GetRootPane()
                ->FindPaneByName("pic_pcbar", true)->GetSize().width;
            mEnemyBarWidth = (*pLayout1)->GetRootPane()
                ->FindPaneByName("pic_enbar", true)->GetSize().width;
            mTargetBarWidth = (*pLayout1)->GetRootPane()
                ->FindPaneByName("pic_tgbar", true)->GetSize().width;
        }

        panel->targetPane = (*pLayout1)->GetRootPane()
            ->FindPaneByName("nul_tg", true);
        panel->panicPic = (*pLayout1)->GetRootPane()
            ->FindPaneByName("pic_panic", true);

        pLayout2 = &panel->targetLayout;
        buildLayout(pLayout2,
                      CUICfManager::getArcResourceAccessor(),
                      "mf80_info00_target.brlyt");

        if (i == 0) {
            nw4r::lyt::Pane* pane = (*pLayout2)->GetRootPane()
                ->FindPaneByName("pic_crs00", true);
            sEnemyColorQuad0 = PaneMatGetS16Quad(pane, 0);
            sEnemyColorQuad1 = PaneMatGetS16Quad(pane, 1);
            sEnemyColorQuad2.a = sEnemyColorQuad0.a;
            sEnemyColorQuad3.a = sEnemyColorQuad1.a;
            sEnemyColorQuad4.a = sEnemyColorQuad0.a;
            sEnemyColorQuad5.a = sEnemyColorQuad1.a;
            sEnemyColorQuad6.a = sEnemyColorQuad0.a;
            sEnemyColorQuad7.a = sEnemyColorQuad1.a;
        }

        panel->bsPic = (*pLayout2)->GetRootPane()
            ->FindPaneByName("pic_bs", true);
        panel->sensesPic = (*pLayout2)->GetRootPane()
            ->FindPaneByName("pic_sns", true);
        panel->marksPane = (*pLayout2)->GetRootPane()
            ->FindPaneByName("nul_mkgr", true);
        panel->cursorPic = (*pLayout2)->GetRootPane()
            ->FindPaneByName("pic_crs00", true);
        panel->cursorPane = (*pLayout2)->GetRootPane()
            ->FindPaneByName("nul_crs", true);
        panel->cursorSmallPic = (*pLayout2)->GetRootPane()
            ->FindPaneByName("pic_crs_s", true);
    }

    // ---- main menu layout ----
    buildLayout(&mInfoLayout,
                  CUICfManager::getArcResourceAccessor(),
                  "mf80_info00_targetinfo.brlyt");
    bindLayoutAnimTransform(mInfoLayout, &mInfoAnimLoop,
                  CUICfManager::getArcResourceAccessor(),
                  "mf80_info00_targetinfo_roop.brlan");

    nw4r::lyt::Pane* rootPane = mInfoLayout->GetRootPane();
    ApplyFontToTxtPanes(rootPane, CDeviceFont::getFontInfo(1)->getFont());

    setLayoutTextBoxFont(mInfoLayout, "txt_lv00", CUICfManager::getBattleFont03());
    setLayoutTextBoxFont(mInfoLayout, "txt_lv01", CUICfManager::getBattleFont03());

    mInfoLayout->SetAnimationEnable(mInfoAnimLoop, true);
    mInfoAnimLoop->SetFrame(0.0f);
    mInfoLayout->Animate(0);

    mNpcPane = mInfoLayout->GetRootPane()->FindPaneByName("nul_npc", true);
    mEnemyPane = mInfoLayout->GetRootPane()->FindPaneByName("nul_enemmy", true);
    mEnemySPane = mInfoLayout->GetRootPane()->FindPaneByName("nul_en_s", true);
    mEnemyGPane = mInfoLayout->GetRootPane()->FindPaneByName("nul_en_g", true);
    mGaugePic0 = mInfoLayout->GetRootPane()->FindPaneByName("pic_gr_e00", true);
    mGaugePic1 = mInfoLayout->GetRootPane()->FindPaneByName("pic_gr_e01", true);
    mDebuffPic = mInfoLayout->GetRootPane()->FindPaneByName("pic_status_b", true);
    mBuffPic = mInfoLayout->GetRootPane()->FindPaneByName("pic_status_g", true);
    mSensesPic = mInfoLayout->GetRootPane()->FindPaneByName("pic_sns", true);
    mMarksPane = mInfoLayout->GetRootPane()->FindPaneByName("nul_mkgr", true);

    // Cursor: stash the shared arc accessor + scene, then build the layouts.
    CScn* scn = mScene;
    mSelectCursor.mArcResAcc = CUICfManager::getArcResourceAccessor();
    mSelectCursor.mScene = scn;
    mSelectCursor.build();

    mReady = 1;

    mScene->addRenderCB(this, 8, 0);

    mMemRegion.validateHeap();
}

void CMenuEnemyState::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    for (u8 i = 0; i < 24; i++) {
        MenuEnemyPanel& p = mPanels[i];
        if (p.gaugeLayout != 0) {
            delete p.gaugeLayout;
            p.gaugeLayout = 0;
        }
        if (p.targetLayout != 0) {
            delete p.targetLayout;
            p.targetLayout = 0;
        }
    }

    if (mInfoLayout != 0) {
        delete mInfoLayout;
        mInfoLayout = 0;
    }
    if (mSelectCursor.mpLayout != 0) {
        delete mSelectCursor.mpLayout;
        mSelectCursor.mpLayout = 0;
    }

    mSelectCursor.mMemRegion.deleteRegion();
    mMemRegion.deleteRegion();
    CMenuEnemyState::sInstance = 0;
}

// Fade the selected target's model in and out.
inline void CMenuEnemyState::pulseTarget(cf::CfObject* obj, u32 targetId) {
    cf::CfObjectModel* model = static_cast<cf::CfObjectModel*>(obj);
    if (model == NULL) {
        return;
    }
    if (mPulseFalling != 0) {
        mPulseValue -= 0.05f;
        if (mPulseValue <= 0.5f) {
            mPulseValue = 0.5f;
        }
    } else {
        mPulseValue += 0.05f;
        if (mPulseValue >= 1.0f) {
            mPulseValue = 1.0f;
            mPulseFalling = 1;
        }
    }

    if (targetId != mPulseId) {
        mPulseFalling = 0;
        mPulseValue = 0.5f;
        cf::CfObject* previous = findObjectById(static_cast<int>(mPulseId));
        if (previous != NULL) {
            if (previous != NULL) {
                static_cast<cf::CfObjectModel*>(previous)->resetAmbientColor();
            }
        }
        mPulseId = targetId;
    }

    static ml::CVec3 pulse;
    float size = nw4r::math::SinFIdx(40.743664f * (ml::pi * mPulseValue));
    pulse.x = size;
    pulse.y = size;
    pulse.z = 1.0f;
    model->setAmbientColor(&pulse.x);
}

void CMenuEnemyState::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & (1u << 21)) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (gmGameFlags & 0xAFA40000u) {
        return;
    }
    if (cf::CfGameManager::isSceneActive()) {
        return;
    }

    {
    // The model of the target pulses.
    {
        cf::CfObjectMove* leader = cf::CfGameManager::getPlayer(0);
        bool noTarget = true;
        if (leader != NULL) {
            u32 targetId = cf::CfObjectSelectorData::getInstance()->getTargetId();
            if (targetId != 0) {
                cf::CfObject* obj = findObjectById(static_cast<int>(targetId));
                if (obj != NULL && obj->isKind(cf::CfObject::KIND_ENE)) {
                    pulseTarget(obj, targetId);
                    noTarget = false;
                }
            }
        }
        if (noTarget) {
            if (mPulseId != 0) {
                cf::CfObject* h = findObjectById(static_cast<int>(mPulseId));
                if (h != NULL) {
                    if (h != NULL) {
                        static_cast<cf::CfObjectModel*>(h)->resetAmbientColor();
                    }
                }
                mPulseId = 0;
            }
        }
    }

    refreshMenu();

    cf::CfObjectPc* pc =
        getCfObjectPc(cf::CfGameManager::getPlayer(0));
    for (u8 i = 0; i < 24; i++) {
        MenuEnemyPanel& panel = mPanels[i];

        if (panel.visible == 0) {
            continue;
        }

        if (panel.isSelected == 0) {
            if (isEnemyIconShown()) {
                panel.bsPic->SetVisible(true);
                panel.sensesPic->SetVisible(true);
                panel.marksPane->SetVisible(true);
            }
        }

        u32 actorId = panel.actorId;
        cf::CfObject* handle = findObjectById(static_cast<int>(actorId));
        if (handle == NULL) {
            panel.visible = 0;
            continue;
        }

        cf::CfObjectActor* actor2 = getObjectActor(handle);
        int skipDist = 0;
        bool hasModel = actor2 != NULL && actor2->getSubModel() != NULL;
        if (hasModel && actor2->getSubModel()->mFlags.bit(26)) {
            skipDist = 1;
        }

        if ((actor2 != NULL && 0.0f == actor2->getHp() && panel.isPc == 0) || skipDist) {
            panel.visible = 0;
            continue;
        }

        // No panel beyond 100 m or outside the view.
        if (panel.isSelected == 0 && pc != NULL) {
            if ((*pc->getPosVector() - *handle->getPosVector()).lenSq() > 10000.0f) {
                panel.visible = 0;
                continue;
            }

            CScnItemCamera* camera = mScene->findCamera(-1);
            ml::CVec3 eye = camera->mTransform.mPrevPos;
            ml::CVec3 target = camera->mTarget;
            ml::CVec3 pos = *handle->getPosVector();
            if (!CheckViewAngle60(eye, target, pos)) {
                panel.visible = 0;
                continue;
            }
        }

        if (panel.isSelected == 0) {
            if (panel.isEnemy != 0) {
                if (actor2 != NULL) {

                    panel.bsPic->SetVisible(true);
                    panel.sensesPic->SetVisible(false);

                    switch (*actor2->getDetects()) {
                    case 1:
                    case 2:
                    case 3:
                    case 4:
                        panel.sensesPic->SetVisible(true);
                        break;
                    }

                    panel.marksPane->SetVisible(actor2->isAssist());
                }
            } else {
                panel.bsPic->SetVisible(false);
                panel.sensesPic->SetVisible(false);
                panel.marksPane->SetVisible(false);
            }
        }

        updatePanelHighlight(&panel);

        {
            ml::CMat34* sample = handle->getEffectPointMatrix(100);
            ml::CVec3 posA = sample != nullptr ? sample->getTranslation() : *handle->getPosVector();
            ml::CVec3 posB = *handle->getPosVector();

            if (handle->isKind(cf::CfObject::KIND_POINT) || handle->isKind(cf::CfObject::KIND_ATTR)) {
                // Map icons sit one unit higher.
                if (handle != NULL
                    && static_cast<cf::CfObjectPoint*>(handle)->getKind() == cf::CfObjectPoint::CF_OBJECT_POINT_KIND_MAP_ICON) {
                    posA.y += 1.0f;
                }
            }

            positionPanel(&panel, posA, posB);
        }

        if (panel.isPoint == 0 && actor2 != NULL) {
            refreshNameColor(&panel);

            if (panel.isPc != 0) {
                panel.hideGauge = cf::CBattleManager::getInstance()->mActorList1.size() == 0;
            } else {
                u32 localVal = *actor2->mObjectState->getStateData();
                panel.hideGauge = !testActorStatus(actor2, &localVal, 0x803);
            }

            if (!panel.hideGauge) {
                scalePaneWidths(&panel, actor2->getHp(), actor2->getMaxHp());
                updateIndicator(&panel, actor2->getHp(), actor2->getMaxHp());

                searchHighlightTexture(&panel, actor2);
            }
        }

        if (panel.isSelected == 0) {
            if (!isEnemyIconShown()) {
                panel.bsPic->SetVisible(false);
                panel.sensesPic->SetVisible(false);
                panel.marksPane->SetVisible(false);
            }
        } else {
            panel.bsPic->SetVisible(false);
            panel.sensesPic->SetVisible(false);
            panel.marksPane->SetVisible(false);
        }
    }

    if (mPanels[23].visible != 0) {
        // The selected target has its own panel; drop its ordinary one.
        for (u8 i = 0; i < 23; i++) {
            MenuEnemyPanel& panel = mPanels[i];
            if (panel.visible != 0 && panel.actorId == mPanels[23].actorId) {
                panel.visible = 0;
                break;
            }
        }
    }

    advanceAnimTransform(mInfoAnimLoop, 1.0f);
    mInfoLayout->Animate(0);

    mSelectCursor.update();
    }
}

void CMenuEnemyState::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & (1u << 21)) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (gmGameFlags & 0xAFA40000u) {
        return;
    }

    {
        GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);

        u32 indices[0x18];
        u8 fill;
        for (fill = 0; fill < 0x18; fill++) {
            indices[fill] = fill;
        }

        // Bubble-sort the panel indices by depth; stop early when a
        // pass makes no swap.
        {
            u8 pass = 0;
            u32 left;
            for (left = 0x17; left != 0; left--) {
                u8 swapped = 0;
                u8 j;
                for (j = 0; (s32)j < 0x17 - (s32)pass; j++) {
                    u32 idxA = indices[j];
                    u32 idxB = indices[j + 1];
                    if (mPanels[idxA].depth > mPanels[idxB].depth) {
                        indices[j] ^= indices[j + 1];
                        swapped = 1;
                        indices[j + 1] ^= indices[j];
                        indices[j] ^= indices[j + 1];
                    }
                }
                if (swapped == 0) {
                    break;
                }
                pass++;
            }
        }

        // The panels by mOrder; the declarations are in this order because the code depends on it.
        {
            u32* order;
            u32 i;
            order = indices;
            i = 0;
            do {
                MenuEnemyPanel& p = mPanels[order[static_cast<u8>(i)]];
                if (p.visible != 0 && p.inView != 0) {
                    if (p.isSelected != 0) {
                        drawLayout(mInfoLayout, &drawInfo, 0, 1);
                    }
                    {
                        int drawFlag = (p.isSelected == 0) ? 0 : 1;
                        drawFlag = (drawFlag == 0) ? 1 : 0;
                        drawLayout(p.targetLayout, &drawInfo, drawFlag, 1);
                    }
                    if (!p.hideGauge) {
                        drawLayout(p.gaugeLayout, &drawInfo, 0, 1);
                    }
                }
                i++;
            } while (i < 0x18);
        }

        if (mSelectCursor.mState != PC_CURSOR_CLOSED) {
            drawLayout(mSelectCursor.mpLayout, &drawInfo, 0, 1);
        }
    }
}

// Opens the menu, or gives the object a panel in the open one.
CMenuEnemyState* CMenuEnemyState::create(CProcess* parent, CScn* scene, u32 objectId) {
    if (sInstance == NULL) {
        if (CUICfManager::getArcResourceAccessor() == 0) {
            return NULL;
        }
        CMenuEnemyState* menu = new (CWorkThreadSystem::getWorkMem()) CMenuEnemyState(scene);
        sInstance = menu;
        menu->Regist(parent, false);
    } else {
        sInstance->registerPanel(objectId);
    }
    return sInstance;
}

CMenuEnemyState* CMenuEnemyState::getInstance() { return CMenuEnemyState::sInstance; }

// Gives an actor a panel, unless it has one.
void CMenuEnemyState::registerPanel(u32 actorId) {
    CMenuEnemyState* state = this;
    if (state->mReady == 0) return;

    u8 idx;
    for (idx = 0; idx < 24; idx++) {
        const MenuEnemyPanel& panel = state->mPanels[idx];
        if (panel.visible != 0 && panel.actorId == actorId) {
            return;
        }
    }

    // The last panel belongs to the selected target.
    s32 freeIdx = -1;
    for (idx = 0; idx < 23; idx++) {
        if (state->mPanels[idx].visible == 0) {
            freeIdx = idx;
            break;
        }
    }
    if (freeIdx == -1) return;

    cf::CfObject* obj = findObjectById(static_cast<int>(actorId));
    if (obj == NULL) return;

    MenuEnemyPanel* panel = &state->mPanels[freeIdx];
    panel->isPc = static_cast<u8>((obj->mKindFlags >> 1) & 1);
    panel->isEnemy = static_cast<u8>((obj->mKindFlags >> 2) & 1);
    panel->isNpc = static_cast<u8>((obj->mKindFlags >> 3) & 1);
    panel->isPoint = static_cast<u8>((obj->mKindFlags >> 14) & 1);
    panel->isTbox = 0;
    if (panel->isPoint == 0) {
        panel->isPoint = static_cast<u8>((obj->mKindFlags >> 15) & 1);
    }

    panel->actorId = actorId;
    panel->visible = 1;
    panel->depth = 0.0f;
    panel->hideGauge = true;
    panel->level = 0;
    panel->isSelected = 0;

    ml::CMat34* sample = obj->getEffectPointMatrix(100);
    ml::CVec3 posA = sample != nullptr ? sample->getTranslation() : *obj->getPosVector();
    ml::CVec3 posB = *obj->getPosVector();
    positionPanel(panel, posA, posB);

    // The marker is tinted by what the target is.
    CColorS10 black = sEnemyColorQuad0;
    CColorS10 white = sEnemyColorQuad1;
    if (panel->isEnemy != 0) {
        black = sEnemyColorQuad2;
        white = sEnemyColorQuad3;
    } else if (panel->isNpc != 0) {
        black = sEnemyColorQuad4;
        white = sEnemyColorQuad5;
    } else if (panel->isPoint != 0) {
        black = sEnemyColorQuad6;
        white = sEnemyColorQuad7;
    }
    PaneMatSetTevColors(panel->cursorPic, &black, &white);

    panel->sensesPic->SetVisible(false);
    panel->marksPane->SetVisible(false);
    panel->cursorPane->SetVisible(false);
    panel->cursorSmallPic->SetVisible(false);
    panel->bsPic->SetVisible(false);

    if (panel->isPoint != 0) return;

    cf::CfObjectActor* actor2 = (getObjectActor(obj));
    if (actor2 == NULL) return;

    panel->hideGauge = actor2->hasActorStatus(0x802);

    panel->level = actor2->getLevel();

    highlightPane(panel, panel->isPc ? HIGHLIGHT_PC : HIGHLIGHT_ENEMY);

    // How it notices the player.
    TPLPalette* tex = NULL;
    switch (*actor2->getDetects()) {
    case 1:
        tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                  ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf80_tginf00_enmk00.tpl", 0));
        break;
    case 2:
        tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                  ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf80_tginf00_enmk01.tpl", 0));
        break;
    case 3:
        tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                  ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf80_tginf00_enmk02.tpl", 0));
        break;
    default:
        break;
    }
    if (tex != NULL) {
        PaneSetTexPalette(panel->sensesPic, tex);
        panel->sensesPic->SetVisible(true);
    }

    bool byteVal = actor2->isAssist();
    nw4r::lyt::Pane* f34 = panel->marksPane;
    f34->SetVisible(byteVal);
}

void CMenuEnemyState::requestRemove() {
    CMenuEnemyState* state = this;
    state->mRemoveRequest = 1;
}

// Puts a panel onto its target's place on the screen.
void CMenuEnemyState::positionPanel(MenuEnemyPanel* panel, ml::CVec3& pos, ml::CVec3& basePos) {
    CScnItemCamera* camera = mScene->findCamera(-1);
    ml::CVec3 screen;
    CamMan_ProjectToScreen(&screen, camera, pos);
    panel->depth = screen.z;

    panel->gaugeLayout->GetRootPane()->SetVisible(true);
    panel->targetLayout->GetRootPane()->SetVisible(true);
    if (screen.x <= 0.0f) {
        panel->gaugeLayout->GetRootPane()->SetVisible(false);
        panel->targetLayout->GetRootPane()->SetVisible(false);
    }

    if (panel->isSelected == 0) {
        // One unit right and up of the target on screen gives the pixel size there.
        ml::CVec3 unit(1.0f, 1.0f, 0.0f);
        nw4r::math::VEC3TransformNormal(unit, camera->mTransform.mLocalMat, unit);
        camera->projectToScreen(unit, pos + unit);
        float scaleX = 1.0f / ml::math::abs(screen.x - unit.x);
        float scaleY = 1.0f / ml::math::abs(screen.y - unit.y);
        if (!CDeviceVI::isWideAspectRatio()) {
            scaleX *= 1.3333334f;
        }
        panel->targetLayout->GetRootPane()->SetTranslate(*static_cast<const nw4r::math::VEC3*>(pos));
        float toDegrees = 180.0f / ml::pi;
        panel->targetLayout->GetRootPane()->SetRotate(
            *static_cast<const nw4r::math::VEC3*>(camera->mTransform.mPrevRot * toDegrees));
        panel->targetLayout->GetRootPane()->SetScale(nw4r::math::VEC2(scaleX, scaleY));
    } else {
        panel->targetLayout->GetRootPane()->SetRotate(*static_cast<const nw4r::math::VEC3*>(ml::CVec3::zero));
        panel->targetLayout->GetRootPane()->SetScale(nw4r::math::VEC2(1.0f, 1.0f));
    }

    panel->inView = 1;
    ml::CVec3 eye = camera->mTransform.mPrevPos;
    ml::CVec3 target = camera->mTarget;
    ml::CVec3 viewPos = pos;
    if (!CheckViewAngle60(eye, target, viewPos)) {
        panel->inView = 0;
    }

    // Keep the marker on screen, but not above the target's own position.
    screen.x -= 320.0f;
    screen.y -= 224.0f;
    screen.y *= -1.0f;
    screen.z = 0.0f;
    ml::CVec3 markPos = screen;
    if (panel->isSelected != 0) {
        if (screen.y > 118.0f) {
            screen.y = 118.0f;
            ml::CVec3 base;
            CamMan_ProjectToScreen(&base, camera, basePos);
            base.y -= 224.0f;
            base.y *= -1.0f;
            base.y -= 48.0f;
            if (screen.y < (base.y < screen.y ? screen.y : base.y)) {
                screen.y = base.y < screen.y ? screen.y : base.y;
                panel->cursorPane->SetVisible(false);
            }
        }
    } else if (panel->isPc != 0) {
        if (screen.y > 160.0f) {
            screen.y = 160.0f;
            ml::CVec3 base;
            CamMan_ProjectToScreen(&base, camera, basePos);
            base.y -= 224.0f;
            base.y *= -1.0f;
            base.y -= 16.0f;
            if (screen.y < (base.y < screen.y ? screen.y : base.y)) {
                screen.y = base.y < screen.y ? screen.y : base.y;
                panel->cursorPane->SetVisible(false);
            }
        }
    } else {
        if (screen.y > 118.0f) {
            screen.y = 118.0f;
            ml::CVec3 base;
            CamMan_ProjectToScreen(&base, camera, basePos);
            base.y -= 224.0f;
            base.y *= -1.0f;
            base.y -= 48.0f;
            if (screen.y < (base.y < screen.y ? screen.y : base.y)) {
                screen.y = base.y < screen.y ? screen.y : base.y;
                panel->cursorPane->SetVisible(false);
            }
        }
    }

    panel->gaugeLayout->GetRootPane()->SetTranslate(*static_cast<nw4r::math::VEC3*>(screen));
    if (panel->isSelected != 0) {
        panel->targetLayout->GetRootPane()->SetTranslate(*static_cast<nw4r::math::VEC3*>(screen));
    }
    if (panel->isSelected != 0) {
        mInfoLayout->GetRootPane()->SetTranslate(*static_cast<nw4r::math::VEC3*>(screen));
    }
}

// Shows name, level and icons of the selected target.
void CMenuEnemyState::updatePanelHighlight(MenuEnemyPanel* panel) {
    panel->isSelected = 0;
    cf::CfObject* obj =
        findObjectById(static_cast<int>(panel->actorId));
    if (obj == NULL) return;

    // The rest is for the selected target only.
    panel->cursorPane->SetVisible(false);
    if (panel->isEnemy != 0) {
        panel->bsPic->SetVisible(true);
    }
    highlightPane(panel, panel->isPc ? HIGHLIGHT_PC : HIGHLIGHT_ENEMY);

    u32 targetId = cf::CfObjectSelectorData::getInstance()->mPrimary.mResult;
    if (targetId != panel->actorId) {
        return;
    }
    cf::CfObject* lastObj = findObjectById(
        static_cast<int>(cf::CfObjectSelectorData::getInstance()->mPrimary.mResult));
    if (lastObj == NULL) return;

    u32 sub74 = lastObj->getObjectId();
    panel->cursorPane->SetVisible(true);
    panel->bsPic->SetVisible(false);
    highlightPane(panel, HIGHLIGHT_TARGET);
    panel->isSelected = 1;
    if (mLastTargetId != sub74) {
        mLastTargetId = sub74;
    }

    mNpcPane->SetVisible(false);
    mEnemyPane->SetVisible(false);
    mEnemySPane->SetVisible(false);
    mEnemyGPane->SetVisible(false);

    if (panel->isNpc != 0 || panel->isPoint != 0) {
        mNpcPane->SetVisible(true);
        if (panel->isTbox != 0) {
            char* npcName = BdatTouchStringCell("MNU_battle", "name", 8);
            LayoutSetTextBoxFmtValue(mInfoLayout, "txt_name_npc", npcName, 0);
        } else if (panel->isPoint != 0) {
            LayoutSetTextBoxFmtValue(mInfoLayout, "txt_name_npc",
                          obj->CObjectParam_getObjectName(),
                          0);
        } else {
            LayoutSetTextBoxFmtValue(mInfoLayout, "txt_name_npc",
                          GetBdatNameByNumId(obj->CObjectParam_getObjectName()),
                          0);
        }
    } else if (panel->isEnemy != 0) {
        mEnemyPane->SetVisible(true);
        cf::CfObjectActor* actor2 = (getObjectActor(obj));
        u32 special = 0;
        if ((obj->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
            int id = obj->mDataIndex;
            if ((u32)(id - 0x967) <= 1 || id == 0x96b || id == 0x9c9) {
                special = 1;
            }
        }
        s32 a2id = static_cast<s32>(static_cast<u32>(
            actor2->getLevel()));
        if (special != 0) {
            LayoutSetTextBoxFmtValue(mInfoLayout, "txt_lv00",
                          BdatTouchStringCell("MNU_battle",
                                        "name", 7),
                          0);
        } else {
            char buf[4];
            sprintf(buf, "%03d", a2id);
            LayoutSetTextBoxText(mInfoLayout, "txt_lv00", buf, 0);
        }
        a2id = static_cast<s32>(static_cast<u32>(
            actor2->getLevel()));
        if (static_cast<s32>(panel->level) != a2id) {
            panel->level = static_cast<u32>(
                actor2->getLevel());
            refreshNameColor(panel);
        }
        LayoutSetTextBoxFmtValue(mInfoLayout, "txt_name_enemmy",
                      actor2->CObjectParam_getObjectName(),
                      0);
        PaneSetVtxColorByName(mInfoLayout, "txt_name_enemmy", 0xEDE7DAFF);
        scanStatusIcons(actor2);

        cf::CfObjectEne* sub = getObjectEne(obj);
        if (sub != NULL) {
            u8 v = BdatGetU8Direct(::cf::CfBdat::spCurBtlEneListFileData, "frame",
                                 sub->mDataIndex);
            switch (v) {
            case 1:
                mEnemySPane->SetVisible(true);
                break;
            case 2:
                mEnemyGPane->SetVisible(true);
                break;
            }
        }

        if (actor2->hasActorStatus(0xa) != 0 ||
            actor2->hasActorStatus(9) != 0) {
            cf::CActorMove* v298 = actor2->getMove();
            if (v298->mArts != NULL) {
                cf::CAttackParam* o50 = v298->mArts;
                if ((o50->mFlags & (1 << 30)) != 0) {
                    float rest = o50->mCastLeft;
                    if (0.0f == rest) {
                        LayoutSetTextBoxFmtValue(mInfoLayout, "txt_name_enemmy",
                                      o50->mName.mString, 0);
                        PaneSetVtxColorByName(mInfoLayout, "txt_name_enemmy", 0xF52819FF);
                    }
                }
            }
        }
    }
    nw4r::lyt::Pane* v = panel->targetPane;
    nw4r::math::VEC3 tmp = v->GetTranslate();
    tmp.y = 36.0f;
    v->SetTranslate(tmp);
}

// The bars show v128 of v12c.
void CMenuEnemyState::scalePaneWidths(MenuEnemyPanel* panel, f32 v128, f32 v12c) {
    CMenuEnemyState* state = this;
    f32 t = 0.0f;
    if (v12c > 0.0f && v128 > 0.0f) {
        t = v128 / v12c;
        if (t > 1.0f) {
            t = 1.0f;
        }
    }

    nw4r::lyt::Pane* p;
    p = panel->gaugeLayout->GetRootPane()->FindPaneByName(
        "pic_pcbar", true);
    nw4r::lyt::Size sz = p->GetSize();
    sz.width = state->mPcBarWidth * t;
    p->SetSize(sz);

    p = panel->gaugeLayout->GetRootPane()->FindPaneByName(
        "pic_enbar", true);
    sz.height = p->GetSize().height;
    sz.width = state->mEnemyBarWidth * t;
    p->SetSize(sz);

    p = panel->gaugeLayout->GetRootPane()->FindPaneByName(
        "pic_tgbar", true);
    sz.height = p->GetSize().height;
    sz.width = state->mTargetBarWidth * t;
    p->SetSize(sz);

    panel->gaugeLayout->Animate(0);
}

// Shows one of the three bars. Characters and enemies have the target's bar in their own colours.
void CMenuEnemyState::highlightPane(MenuEnemyPanel* panel, int which) {

    nw4r::lyt::Pane* f1 = panel->gaugeLayout->GetRootPane()->FindPaneByName("nul_pc", true);
    nw4r::lyt::Pane* f2 = panel->gaugeLayout->GetRootPane()->FindPaneByName("nul_enemmy", true);
    nw4r::lyt::Pane* f3 = panel->targetPane;

    switch (which) {
    case HIGHLIGHT_NONE:
        f1->SetVisible(false);
        f2->SetVisible(false);
        f3->SetVisible(false);
        break;
    case HIGHLIGHT_PC:
        f1->SetVisible(true);
        f2->SetVisible(false);
        f3->SetVisible(false);
        break;
    case HIGHLIGHT_ENEMY:
        f1->SetVisible(false);
        f2->SetVisible(true);
        f3->SetVisible(false);
        break;
    case HIGHLIGHT_TARGET:
        f1->SetVisible(false);
        f2->SetVisible(false);
        f3->SetVisible(true);
        PaneSetVtxColorByName(panel->gaugeLayout, "pic_tgbar",
                      (panel->isPc != 0) ? 0x0CD8FDFF : 0xFAF01EFF);
        if (panel->isPc != 0) {
            nw4r::lyt::Pane* v = panel->targetPane;
            nw4r::math::VEC3 tmp = v->GetTranslate();
            tmp.y = 0.0f;
            v->SetTranslate(tmp);
        } else if (panel->isEnemy != 0 && panel->isSelected == 0) {
            nw4r::lyt::Pane* v = panel->targetPane;
            nw4r::math::VEC3 tmp = v->GetTranslate();
            tmp.y = 45.0f;
            v->SetTranslate(tmp);
        }
        break;
    }
}

// The target of the shown vision: its bar with the damage to come, and the mark of a death.
void CMenuEnemyState::updateIndicator(MenuEnemyPanel* panel, f32 v128, f32 v12c) {
    CMenuEnemyState* state = this;

    nw4r::lyt::Pane* paneE7 =
        panel->gaugeLayout->GetRootPane()->FindPaneByName("pic_tgbar_f", true);
    paneE7->SetVisible(false);
    {
        nw4r::lyt::Pane* p = panel->gaugeLayout->GetRootPane()->FindPaneByName("pic_pic_death", true);
        p->SetVisible(false);
    }
    panel->panicPic->SetVisible(false);

    cf::CVisionSub* bmRes = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
    if (bmRes == NULL) {
        return;
    }

    // The vision is about a party member when bit 0x20000 is set, else about its target.
    if ((bmRes->mFlags & 0x20000) == 0) {
        cf::CfObject* cur =
            findObjectById(static_cast<int>(panel->actorId));
        if (cur == NULL) {
            return;
        }
        u32 targetId = bmRes->mTargetId;
        if (targetId == 0) {
            return;
        }
        cf::CfObject* tgt =
            findObjectById(static_cast<int>(targetId));
        if (tgt == NULL || cur != tgt) {
            return;
        }
    } else if (panel->isPc == 0) {
        return;
    }

    state->highlightPane(panel, HIGHLIGHT_TARGET);
    paneE7->SetVisible(true);

    // What is left after the damage.
    f32 hpDiff = v128 - static_cast<f32>(bmRes->getVisionDamage());
    f32 ratio = 0.0f;
    if (v12c > 0.0f && hpDiff > 0.0f) {
        ratio = hpDiff / v12c;
        if (ratio > 1.0f) {
            ratio = 1.0f;
        }
    }
    nw4r::lyt::Size size = paneE7->GetSize();
    size.width = state->mTargetBarWidth * ratio;
    paneE7->SetSize(size);
    PaneSetVtxColorByName(panel->gaugeLayout, "pic_tgbar_f",
                  (panel->isPc != 0) ? 0x0CD8FDFF : 0xFAF01EFF);

    if (((bmRes->mFlags & 0x400) != 0) || ((bmRes->mFlags & 0x20000) != 0)) {
        nw4r::lyt::Pane* pp = panel->gaugeLayout->GetRootPane()
                ->FindPaneByName("pic_pic_death", true);
        pp->SetVisible(true);
        nw4r::math::VEC3 tmp = pp->GetTranslate();
        tmp.y = 2.0f;
        pp->SetTranslate(tmp);
    }

    // Pane 11d: always rescaled by the plain clamped ratio + fixed sound.
    f32 ratio2 = 0.0f;
    if (v12c > 0.0f && v128 > 0.0f) {
        ratio2 = v128 / v12c;
        if (ratio2 > 1.0f) {
            ratio2 = 1.0f;
        }
    }
    {
        nw4r::lyt::Pane* pp11d =
            panel->gaugeLayout->GetRootPane()->FindPaneByName("pic_tgbar", true);
        size.height = pp11d->GetSize().height;
        size.width = state->mTargetBarWidth * ratio2;
        pp11d->SetSize(size);
    }
    PaneSetVtxColorByName(panel->gaugeLayout, "pic_tgbar", 0xD81610FF);
}

// The colour tells how far the enemy's level is from the player's; some enemies always have the red one.
void CMenuEnemyState::refreshNameColor(MenuEnemyPanel* panel) {
    if (panel->isEnemy == 0) return;

    cf::CfObjectPc* pc = getCfObjectPc(cf::CfGameManager::getPlayer(0));
    if (pc == NULL) return;
    s32 tgt = (s32)pc->getLevel();

    s32 special = 0;
    cf::CfObject* obj =
        findObjectById(static_cast<int>(panel->actorId));
    if (obj != NULL && (obj->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
        int id = obj->mDataIndex;
        if ((u32)(id - 0x967) <= 1 || id == 0x96b || id == 0x9c9) {
            special = 1;
        }
    }

    if (special != 0) {
        nw4r::lyt::Pane* pane = panel->targetLayout->GetRootPane()->FindPaneByName(
            "pic_gr", true);
        PaneSetVtxColorPairs(pane, 0xFF5A3CFF, 0xFF5A3CFF);
        if (panel->isSelected != 0) {
            nw4r::lyt::Pane* p90 = mGaugePic1;
            PaneSetVtxColorPairs(mGaugePic0, 0xFF5A3CFF, 0xFF5A3C00);
            PaneSetVtxColorPairs(p90, 0xFF5A3CFF, 0xFF5A3C00);
        }
    } else {
        nw4r::lyt::Pane* pane = panel->targetLayout->GetRootPane()->FindPaneByName(
            "pic_gr", true);
        tgt = static_cast<s32>(panel->level) - tgt;
        if (tgt >= 6) {
            PaneSetVtxColorPairs(pane, 0xFF5A3CFF, 0xFF5A3CFF);
        } else if (tgt >= 3) {
            PaneSetVtxColorPairs(pane, 0xD2D228FF, 0xD2D228FF);
        } else if (tgt <= -6) {
            PaneSetVtxColorPairs(pane, 0, 0);
        } else if (tgt <= -3) {
            PaneSetVtxColorPairs(pane, 0x288CFFFF, 0x288CFFFF);
        } else {
            PaneSetVtxColorPairs(pane, 0xD2D2D2FF, 0xD2D2D2FF);
        }
        if (panel->isSelected != 0) {
            nw4r::lyt::Pane* p8C = mGaugePic0;
            nw4r::lyt::Pane* p90 = mGaugePic1;
            if (tgt >= 6) {
                PaneSetVtxColorPairs(p8C, 0xFF5A3CFF, 0xFF5A3C00);
                PaneSetVtxColorPairs(p90, 0xFF5A3CFF, 0xFF5A3C00);
            } else if (tgt >= 3) {
                PaneSetVtxColorPairs(p8C, 0xD2D228FF, 0xD2D22800);
                PaneSetVtxColorPairs(p90, 0xD2D228FF, 0xD2D22800);
            } else if (tgt <= -6) {
                PaneSetVtxColorPairs(p8C, 0, 0);
                PaneSetVtxColorPairs(p90, 0, 0);
            } else if (tgt <= -3) {
                PaneSetVtxColorPairs(p8C, 0x288CFFFF, 0x288CFF00);
                PaneSetVtxColorPairs(p90, 0x288CFFFF, 0x288CFF00);
            } else {
                PaneSetVtxColorPairs(p8C, 0xD2D2D2FF, 0xD2D2D200);
                PaneSetVtxColorPairs(p90, 0xD2D2D2FF, 0xD2D2D200);
            }
        }
    }

    // A mark when the enemy is after the selected target's actor.
    panel->cursorSmallPic->SetVisible(false);
    u32 lastId = cf::CfObjectSelectorData::getInstance()->mPrimary.mResult;
    cf::CfObject* lastObj =
        findObjectById(static_cast<int>(lastId));
    if (lastObj != NULL) {
        cf::CfObjectEne* sub = getObjectEne(lastObj);
        if (sub != NULL) {
            cf::CfPartyInfo* list = findPartyInfoOf(sub);
            if (list != NULL) {
                for (u32 i = 0; i < 0x10; i++) {
                    cf::CfObjectEne* e = static_cast<cf::CfObjectEne*>(
                        list->getMember(static_cast<u8>(i)));
                    if (e != NULL && e != sub && e->mObjectId == panel->actorId) {
                        panel->cursorSmallPic->SetVisible(true);
                        break;
                    }
                }
            }
        }
    }
}

// The debuff icon and the buff icon change once a second, through all that the actor has.
void CMenuEnemyState::scanStatusIcons(cf::CfObjectActor* actor2) {
    mStatusTimer += 1.0f;
    if (mStatusTimer > 60.0f) {
        mStatusTimer = 0.0f;
        u8 idx = (u8)(mDebuffIndex + 1);
        for (;;) {
            if (idx >= 0x20) {
                idx = 0;
            }
            nw4r::lyt::Pane* f94 = mDebuffPic;
            f94->SetVisible(false);
            cf::CBattleStateEntry* res = actor2->getDebuffEntry(idx);
            if (res->mFlags != 0x800 && res->mId != 0 && res->mId != 0xF &&
                res->mId != 0x10 && res->mId != 0x12) {
                u16 id = BdatGetU16Direct(::cf::CfBdat::spBtlBuffListFileData,
                                       "icon", res->mId);
                if (id != 0) {
                    char* name = MakeTplNameSysFile(id);
                    nw4r::lyt::ArcResourceAccessor* accessor =
                        CUICfManager::getArcResourceAccessor();
                    TPLPalette* tex = static_cast<TPLPalette*>(accessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0));
                    if (tex != 0) {
                        f94->SetVisible(true);
                        PaneSetTexPalette(f94, tex);
                        mDebuffIndex = idx;
                        break;
                    }
                }
            }
            if ((s32)(u8)idx == (s32)mDebuffIndex) {
                break;
            }
            idx++;
        }

        {
            u16 arr16[0x21];
            for (u8 i = 0; i < 0x20; i++) {
                cf::CBattleStateEntry* res = actor2->getBuffEntry(i);
                arr16[i] = (res->mFlags == 0x800) ? 0 : res->mId;
            }
            arr16[0x20] = (u16)actor2->mHeldStatusId;

            u8 idx2 = (u8)(mBuffIndex + 1);
            for (;;) {
                if (idx2 >= 0x21) {
                    idx2 = 0;
                }
                nw4r::lyt::Pane* f98 = mBuffPic;
                f98->SetVisible(false);
                u16 v = arr16[idx2];
                if (v != 0) {
                    if (idx2 == 0x20) {
                        char* name = MakeTplNameSysFile(0x13d);
                        nw4r::lyt::ArcResourceAccessor* accessor =
                            CUICfManager::getArcResourceAccessor();
                        TPLPalette* tex = static_cast<TPLPalette*>(accessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0));
                        if (tex != 0) {
                            f98->SetVisible(true);
                            PaneSetTexPalette(f98, tex);
                            mBuffIndex = idx2;
                            break;
                        }
                    } else {
                        u16 id = BdatGetU16Direct(::cf::CfBdat::spBtlBuffListFileData,
                                               "icon", v);
                        if (id != 0) {
                            char* name = MakeTplNameSysFile(id);
                            nw4r::lyt::ArcResourceAccessor* accessor =
                                CUICfManager::getArcResourceAccessor();
                            TPLPalette* tex = static_cast<TPLPalette*>(accessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0));
                            if (tex != 0) {
                                f98->SetVisible(true);
                                PaneSetTexPalette(f98, tex);
                                mBuffIndex = idx2;
                                break;
                            }
                        }
                    }
                }
                if ((s32)(u8)idx2 == (s32)mBuffIndex) {
                    break;
                }
                idx2++;
            }
        }
    }
}

// The last panel follows the selection.
void CMenuEnemyState::refreshMenu() {
    u32 lastId;
    MenuEnemyPanel* panel;
    panel = &mPanels[23];
    lastId = cf::CfObjectSelectorData::getInstance()->mPrimary.mResult;

    if (panel->visible != 0) {
        // The selection has changed.
        if (lastId == 0) {
            panel->visible = 0;
            mTargetId = lastId;
            playUISound(0x58);
            return;
        }
        if (mTargetId == lastId) return;

        panel->visible = 0;
        mTargetId = 0;
        cf::CfObject* obj =
            findObjectById(static_cast<int>(lastId));
        if (obj == NULL) return;
        mTargetId = lastId;

                panel->isPc = ((obj->mKindFlags >> 1) & 1);
        panel->isEnemy = ((obj->mKindFlags >> 2) & 1);
        panel->isNpc = ((obj->mKindFlags >> 3) & 1);
        panel->isPoint = ((obj->mKindFlags >> 14) & 1);
        panel->isTbox = 0;
        panel->isTargetPoint = 0;
        panel->isSymbolMark = 0;
        if (panel->isPoint == 0) {
            panel->isPoint = ((obj->mKindFlags >> 15) & 1);
        }
        if (panel->isPoint == 0) {
            u8 fv = ((obj->mKindFlags >> 8) & 1);
            panel->isPoint = fv;
            panel->isTbox = fv;
        }
        if (panel->isPoint != 0 && panel->isTbox == 0 && obj != NULL) {
            switch (static_cast<cf::CfObjectPoint*>(obj)->mFlag91) {
            case cf::CfObjectPoint::CF_OBJECT_POINT_KIND_TARGET:
                panel->isTargetPoint = 1;
                break;
            case cf::CfObjectPoint::CF_OBJECT_POINT_KIND_SYMBOL_MARK:
                panel->isSymbolMark = 1;
                break;
            }
        }

        panel->actorId = lastId;
        panel->visible = 1;
        panel->depth = 0.0f;
        panel->hideGauge = true;
        panel->level = 0;
        panel->isSelected = 1;

        ml::CMat34* sample = obj->getEffectPointMatrix(100);
        ml::CVec3 posA = sample != nullptr ? sample->getTranslation() : *obj->getPosVector();
        ml::CVec3 posB = *obj->getPosVector();
        positionPanel(panel, posA, posB);

        // The marker is tinted by what the target is.
        CColorS10 black = sEnemyColorQuad0;
        CColorS10 white = sEnemyColorQuad1;
        if (panel->isEnemy != 0) {
            black = sEnemyColorQuad2;
            white = sEnemyColorQuad3;
        } else if (panel->isNpc != 0) {
            black = sEnemyColorQuad4;
            white = sEnemyColorQuad5;
        } else if (panel->isPoint != 0) {
            black = sEnemyColorQuad6;
            white = sEnemyColorQuad7;
        }
        PaneMatSetTevColors(panel->cursorPic, &black, &white);

        // Clear the highlight bits on the panel + shared panes.
        panel->sensesPic->SetVisible(false);
        panel->marksPane->SetVisible(false);
        panel->cursorPane->SetVisible(false);
        panel->cursorSmallPic->SetVisible(false);
        panel->bsPic->SetVisible(false);
        nw4r::lyt::Pane* markPane = mSensesPic;
        markPane->SetVisible(false);
        mMarksPane->SetVisible(false);

        if (panel->isPoint == 0) {
            cf::CfObjectActor* actor2 = (getObjectActor(obj));
            if (actor2 != NULL) {
                panel->hideGauge = actor2->hasActorStatus(0x802);

                panel->level = actor2->getLevel();

                highlightPane(panel, panel->isPc ? HIGHLIGHT_PC : HIGHLIGHT_ENEMY);

                // How it notices the player.
                TPLPalette* tex = NULL;
                switch (*actor2->getDetects()) {
                case 1:
                    tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                              ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf80_tginf00_enmk00.tpl", 0));
                    break;
                case 2:
                    tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                              ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf80_tginf00_enmk01.tpl", 0));
                    break;
                case 3:
                    tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                              ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf80_tginf00_enmk02.tpl", 0));
                    break;
                }
                if (tex != NULL) {
                    PaneSetTexPalette(markPane, tex);
                    markPane->SetVisible(true);
                }

                nw4r::lyt::Pane* visiblePane = mMarksPane;
                visiblePane->SetVisible(actor2->isAssist());
            }
        }

        // Reset the highlight-scan panes and the scan timer.
        mDebuffPic->SetVisible(false);
        mBuffPic->SetVisible(false);
        mStatusTimer = 60.0f;
        mDebuffIndex = 0;
        mBuffIndex = 0;
        playUISound(0x59);
    } else {
        // The target has a panel now: its ordinary one goes.
        if (lastId == 0) {
            panel->visible = 0;
            mTargetId = lastId;
            return;
        }
        if (mTargetId == lastId) return;

        for (u8 i = 0; i < 23; i++) {
            MenuEnemyPanel& other = mPanels[i];
            if (other.visible != 0 && other.actorId == lastId) {
                other.visible = 0;
                break;
            }
        }

        panel->visible = 0;
        mTargetId = 0;
        cf::CfObject* obj =
            findObjectById(static_cast<int>(lastId));
        if (obj == NULL) return;
        mTargetId = lastId;

                panel->isPc = ((obj->mKindFlags >> 1) & 1);
        panel->isEnemy = ((obj->mKindFlags >> 2) & 1);
        panel->isNpc = ((obj->mKindFlags >> 3) & 1);
        panel->isPoint = ((obj->mKindFlags >> 14) & 1);
        panel->isTbox = 0;
        if (panel->isPoint == 0) {
            panel->isPoint = ((obj->mKindFlags >> 15) & 1);
        }
        if (panel->isPoint == 0) {
            u8 fv = ((obj->mKindFlags >> 8) & 1);
            panel->isPoint = fv;
            panel->isTbox = fv;
        }

        panel->actorId = lastId;
        panel->visible = 1;
        panel->depth = 0.0f;
        panel->hideGauge = true;
        panel->level = 0;
        panel->isSelected = 1;

        ml::CMat34* sample = obj->getEffectPointMatrix(100);
        ml::CVec3 posA = sample != nullptr ? sample->getTranslation() : *obj->getPosVector();
        ml::CVec3 posB = *obj->getPosVector();
        positionPanel(panel, posA, posB);

        // The marker is tinted by what the target is.
        CColorS10 black = sEnemyColorQuad0;
        CColorS10 white = sEnemyColorQuad1;
        if (panel->isEnemy != 0) {
            black = sEnemyColorQuad2;
            white = sEnemyColorQuad3;
        } else if (panel->isNpc != 0) {
            black = sEnemyColorQuad4;
            white = sEnemyColorQuad5;
        } else if (panel->isPoint != 0) {
            black = sEnemyColorQuad6;
            white = sEnemyColorQuad7;
        }
        PaneMatSetTevColors(panel->cursorPic, &black, &white);

        // Clear the highlight bits on the panel + shared panes.
        panel->sensesPic->SetVisible(false);
        panel->marksPane->SetVisible(false);
        panel->cursorPane->SetVisible(false);
        panel->cursorSmallPic->SetVisible(false);
        panel->bsPic->SetVisible(false);
        nw4r::lyt::Pane* markPane = mSensesPic;
        markPane->SetVisible(false);
        mMarksPane->SetVisible(false);

        if (panel->isPoint == 0) {
            cf::CfObjectActor* actor2 = (getObjectActor(obj));
            if (actor2 != NULL) {
                panel->hideGauge = actor2->hasActorStatus(0x802);

                panel->level = actor2->getLevel();

                highlightPane(panel, panel->isPc ? HIGHLIGHT_PC : HIGHLIGHT_ENEMY);

                // How it notices the player.
                TPLPalette* tex2 = NULL;
                switch (*actor2->getDetects()) {
                case 1:
                    tex2 = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                               ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf80_tginf00_enmk00.tpl", 0));
                    break;
                case 2:
                    tex2 = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                               ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf80_tginf00_enmk01.tpl", 0));
                    break;
                case 3:
                    tex2 = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                               ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf80_tginf00_enmk02.tpl", 0));
                    break;
                }
                if (tex2 != NULL) {
                    PaneSetTexPalette(markPane, tex2);
                    markPane->SetVisible(true);
                }

                nw4r::lyt::Pane* visiblePane = mMarksPane;
                visiblePane->SetVisible(actor2->isAssist());
            }
        }

        // Reset the highlight-scan panes and the scan timer.
        mDebuffPic->SetVisible(false);
        mBuffPic->SetVisible(false);
        mStatusTimer = 60.0f;
        mDebuffIndex = 0;
        mBuffIndex = 0;
        playUISound(0x57);
    }
}

// The mark for one of four debuffs over the target.
void CMenuEnemyState::searchHighlightTexture(MenuEnemyPanel* panel, cf::CfObjectActor* actor2) {
    CMenuEnemyState* state = this;
    nw4r::lyt::Pane* obj48 = panel->panicPic;
    obj48->SetVisible(false);

    const u8 kinds[4] = { 0x0F, 0x09, 0x10, 0x12 };
    const char* names[4] = {
        "mf71_btl00_pnmk00.tpl",
        "mf71_btl00_pnmk01.tpl",
        "mf71_btl00_pnmk02.tpl",
        "mf71_btl00_pnmk03.tpl",
    };

    for (u8 oi = 0; oi < 4; oi++) {
        for (u8 ii = 0; ii < 0x20; ii++) {
            cf::CBattleStateEntry* res = actor2->getDebuffEntry(ii);
            if (res->mId != 0 && res->mId == kinds[oi]) {
                nw4r::lyt::ArcResourceAccessor* accessor =
                    CUICfManager::getArcResourceAccessor();
                TPLPalette* tex = static_cast<TPLPalette*>(accessor->GetResource(
                    nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, names[oi], 0));
                if (tex != 0) {
                    obj48->SetVisible(true);
                    PaneSetTexPalette(obj48, tex);
                    break;
                }
            }
        }
        if (obj48->IsVisible()) {
            break;
        }
    }

    if (obj48->IsVisible()) {
        // Re-derive the pane translate and scale from panel state.
        nw4r::math::VEC3 v3 = obj48->GetTranslate();
        nw4r::math::VEC2 v2 = obj48->GetScale();
        v3.z = 0.0f;
        if (panel->isSelected != 0) {
            v3.x = 94.0f;
            v3.y = 96.0f;
            v2.x = 1.0f;
            v2.y = 1.0f;
        } else {
            v2.x = 0.7f;
            v2.y = 0.7f;
            if (panel->isPc != 0) {
                nw4r::lyt::Pane* p44 = panel->targetPane;
                if (p44->IsVisible()) {
                    v3.x = 46.0f;
                    v3.y = 0.0f;
                } else {
                    v3.x = 37.0f;
                    v3.y = 0.0f;
                }
            } else if (panel->isEnemy != 0) {
                nw4r::lyt::Pane* p44 = panel->targetPane;
                if (p44->IsVisible()) {
                    v3.x = 46.0f;
                    v3.y = 45.0f;
                } else {
                    v3.x = 31.0f;
                    v3.y = 45.0f;
                }
            }
        }
        obj48->SetTranslate(v3);
        obj48->SetScale(v2);
    }
}

bool func_801135C8() { return false; }
