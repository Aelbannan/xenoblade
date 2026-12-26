#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"

#include "kyoshin/menu/CMenuLandTelop.hpp"
#include "kyoshin/menu/CMenuGetItem.hpp"
#include "kyoshin/MenuUtil.hpp"

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <nw4r/lyt.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include <revolution/gx/GXPixel.h>

CMenuLandTelop* CMenuLandTelop::sInstance;

#include <new>
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/menu/CMenuBattlePlayerState.hpp"
#include "kyoshin/menu/CMenuPTChangeNotice.hpp"
#include "kyoshin/menu/CMenuQstCnt.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/menu/CMenuGetItemMulti.hpp"
#include "kyoshin/CSystemWindow.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/CQuestWindow.hpp"

CMenuLandTelop::CMenuLandTelop(CScn* scene, u16 landmark, u8 mode)
    : mScene(scene), mAnimTransform(nullptr), mLandmarkId(landmark), mTelopMode(mode), mState(TELOP_STATE_START),
      mStateTimer(0.0f), mGetItemActive(0), mBannerBlocked(0), mBannerBlockTimer(0.0f), mQstCntActive(false) {}

CMenuLandTelop::~CMenuLandTelop() {}

void CMenuLandTelop::Init() {
    buildTelopLayout();
    mQstCntActive = CMenuQstCnt::isCreated();
    mIsBlocking = false;
    mScene->addRenderCB(this, 0xa, 0);
}

void CMenuLandTelop::Term() {
    CDeviceVI::waitForDrawDone();
    mScene->removeRenderCB(this);
    if (mLayout) {
        delete mLayout;
        mLayout = nullptr;
    }
    mMemRegion.deleteRegion();
    CMenuLandTelop::sInstance = nullptr;
}

// Shows the name, holds it and takes it away again, then the next one from the queue.
void CMenuLandTelop::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) return;
    if (!isMenuEnabled()) return;
    if (gmGameFlags & (GAME_MASK_BUSY | GAME_FLAG_EVENT | GAME_FLAG_VOICE_EVENT)) return;

    switch (mTelopMode) {
    case TELOP_MODE_SYSWIN: {
        // The window waits while another window is open.
        int blocked;
        if (cf::CfGameManager::isSceneStopped()) {
            blocked = 1;
        } else if (CMenuPTChangeNotice::isCreated()) {
            blocked = 1;
        } else if (CMenuTutorial::isCreated()) {
            blocked = 1;
        } else if (CMenuGetItemMulti::isActive()) {
            blocked = 1;
        } else if (hasQuestWindow()) {
            blocked = 1;
        } else {
            blocked = CSystemWindow::getInstance() != nullptr;
        }
        if (blocked) {
            mBannerBlocked = 1;
            mBannerBlockTimer = 0.0f;
            return;
        }
        if (mBannerBlocked != 0) {
            // Nothing blocks any more: waits three frames, then goes on.
            mBannerBlockTimer += 1.0f;
            if (mBannerBlockTimer > 3.0f) {
                mBannerBlocked = 0;
                mBannerBlockTimer = 0.0f;
            }
            return;
        }

        switch (mState) {
        case TELOP_STATE_START: {
            if (CMenuBattlePlayerState::getInstance() == nullptr) return;
            if (mQstCntActive) {
                mQstCntActive = CMenuQstCnt::isCreated();
                if (mQstCntActive) return;
            }

            int exp = BdatGetU16ByTableKey("landmarklist",
                                      "getEXP", mLandmarkId);
            u8 kind = BdatGetU8ByTableKey("landmarklist",
                                    "category", mLandmarkId);
            if (exp != 0) {
                u16 ap = BdatGetU16ByTableKey("landmarklist",
                                         "getAP", mLandmarkId);
                u16 sp = BdatGetU16ByTableKey("landmarklist",
                                         "getPP", mLandmarkId);
                if (kind == LAND_CATEGORY_SECRET) exp = exp * 10;

                // Everyone in the party gets the points for the discovery, more with SKILL_DISCOVERY_EXP_UP.
                for (int i = 1; i <= 8; i++) {
                    if (i == cf::CHARA_FIORA &&
                        (u32)cf::CfGameManager::getStoryProgress() >= 0x1d)
                        continue;
                    if (!cf::CfGameManager::isCharJoined(i))
                        continue;

                    cf::CtrlObjectParamEntry* entry = cf::CtrlObjectParamWork::getCharEntry((u16)i);
                    int percent = 100;
                    entry->mStatusTable.ApplyBonusPercent(cf::SKILL_DISCOVERY_EXP_UP, percent);
                    s32 gain = (s32)(0.01f * (u32)(exp * percent) +
                                       ((0.01f * (u32)(exp * percent) > 0.0f) ? 0.5 : -0.5));
                    switch (kind) {
                    case LAND_CATEGORY_LANDMARK:
                        entry->gainExpApSp(gain, ap, sp);
                        break;
                    case LAND_CATEGORY_SECRET:
                        entry->gainExpApSp(gain, ap, sp);
                        break;
                    case LAND_CATEGORY_AREA:
                        entry->gainExpApSp(gain, ap, sp);
                        break;
                    }
                }
            }

            // The jingle of the kind, at the volume of the music.
            switch (kind) {
            case LAND_CATEGORY_LANDMARK:
                CTaskGame::openStream(0, "snd/adx/j04.adx", MenuSndManager::getBgmOptionVolume(),
                                     gmScene->getBaseHandle(), 2, 1, 0);
                break;
            case LAND_CATEGORY_SECRET:
                CTaskGame::openStream(0, "snd/adx/j05.adx", MenuSndManager::getBgmOptionVolume(),
                                     gmScene->getBaseHandle(), 2, 1, 0x5a);
                break;
            case LAND_CATEGORY_AREA:
                CTaskGame::openStream(0, "snd/adx/j03.adx", 0.5f * MenuSndManager::getBgmOptionVolume(),
                                     gmScene->getBaseHandle(), 2, 1, 0);
                break;
            }
            mState = TELOP_STATE_OUT;
            break;
        }
        case TELOP_STATE_OUT:
            // The name has come and gone: the next one follows.
            if (advanceAnimTransform(mAnimTransform, 1.0f)) {
                if (showNext() != 0) return;
                mRemoveRequest = true;
            }
            break;
        }
        break;
    }
    case TELOP_MODE_SIDEINFO: {
        if (cf::CfGameManager::isSceneStopped()) return;
        switch (mState) {
        case TELOP_STATE_START:
            if (mGetItemActive != 0) {
                mGetItemActive = CMenuGetItem::isCreated();
                if (mGetItemActive != 0 && !CMenuGetItem::isWaiting()) return;
            }
            playUISound(0x8b);
            mState = TELOP_STATE_IN;
            break;
        case TELOP_STATE_IN:
            if (advanceAnimTransform(mAnimTransform, 1.0f)) mState = TELOP_STATE_HOLD;
            break;
        case TELOP_STATE_HOLD:
            mStateTimer += 1.0f;
            if (mStateTimer >= 90.0f) mState = TELOP_STATE_OUT;
            break;
        case TELOP_STATE_OUT:
            if (AnimRewindFrame(mAnimTransform, 1.0f)) {
                if (showNext() != 0) return;
                mRemoveRequest = true;
            }
            break;
        }
        break;
    }
    }

    mLayout->Animate();
}

void CMenuLandTelop::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) return;
    if (!isMenuEnabled()) return;
    if (gmGameFlags & (GAME_MASK_BUSY | GAME_FLAG_EVENT | GAME_FLAG_VOICE_EVENT)) return;
    if (cf::CfGameManager::isSceneStopped()) return;
    if (mBannerBlocked != 0) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

// Opens the banner, or queues the name when it is open. A side info is not shown in battle.
CMenuLandTelop* CMenuLandTelop::create(CProcess* parent, CScn* scene, u16 landmark,
                              u8 mode) {
    if (mode == TELOP_MODE_SIDEINFO) {
        if (cf::CBattleManager::getInstance()->mActors.size() != 0) return nullptr;
    }
    if (CMenuLandTelop::sInstance != nullptr) {
        CMenuLandTelop::sInstance->queueName(landmark, mode);
        return nullptr;
    }
    CMenuLandTelop::sInstance =
        new (CWorkThreadSystem::getWorkMem()) CMenuLandTelop(scene, landmark, mode);
    CMenuLandTelop::sInstance->Regist(parent, 0);
    return CMenuLandTelop::sInstance;
}

// A side info is shown.
bool CMenuLandTelop::isSideInfo() {
    if (sInstance != nullptr && sInstance->mTelopMode == CMenuLandTelop::TELOP_MODE_SIDEINFO) {
        return true;
    }
    return false;
}

// The system window with a name is shown.
bool CMenuLandTelop::isSysWin() {
    CMenuLandTelop* p = CMenuLandTelop::sInstance;
    if (p != nullptr && p->mTelopMode == CMenuLandTelop::TELOP_MODE_SYSWIN) {
        return true;
    }
    return false;
}

void CMenuLandTelop::requestClose() {
    CMenuLandTelop* p = CMenuLandTelop::sInstance;
    if (p != nullptr) {
        p->mRemoveRequest = true;
    }
}

bool CMenuLandTelop::isQstCntActive() {
    if (CMenuLandTelop::sInstance != nullptr) {
        return CMenuLandTelop::sInstance->mQstCntActive;
    }
    return false;
}

// Queues a name. A side info that is shown or queued already is left out.
void CMenuLandTelop::queueName(u16 landmark, u8 mode) {
    if (mode == TELOP_MODE_SIDEINFO) {
        if (landmark == mLandmarkId) return;
        for (u8 i = 0; i < 16; i++) {
            if (landmark == mEntries[i].telopId) return;
        }
    }

    CLandTelopEntry pending[16];
    u8 count = 0;
    for (u8 i = 0; i < 16; i++) {
        CLandTelopEntry& e = mEntries[i];
        if (e.telopId != 0) {
            pending[count++] = e;
        }
    }
    if (count >= 16) return;

    for (u8 i = 0; i < 16; i++) {
        if (i >= count) {
            mEntries[i] = CLandTelopEntry();
        } else {
            mEntries[i] = pending[i];
        }
    }
    mEntries[count].telopId = landmark;
    mEntries[count].mode = mode;
    mEntries[count].mode = mode;
    mEntries[count].mode = mode;
}

// Takes the next name from the queue; 0 when there is none.
int CMenuLandTelop::showNext() {
    int found = 0;
    for (u8 i = 0; i < 16; i++) {
        u16 v = mEntries[i].telopId;
        if (v != 0) {
            mLandmarkId = v;
            mTelopMode = mEntries[i].mode;
            mEntries[i].telopId = 0;
            mEntries[i].mode = 0;
            found = 1;
            break;
        }
    }
    if (found == 0) return 0;
    if (mLayout) {
        delete mLayout;
        mLayout = nullptr;
    }
    f32 v = 0.0f;
    mAnimTransform = nullptr;
    CLayoutRegion* mem = &mMemRegion;
    mStateTimer = v;
    mem->deleteRegion();
    buildTelopLayout();
    return 1;
}

// The picture depends on what kind of name it is.
void CMenuLandTelop::buildTelopLayout() {
    mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x3000,
                                  "CMenuLandTelop", 0);
    CLayoutRegionScope regionGuard(&mMemRegion);

    mGetItemActive = CMenuGetItem::isCreated();
    mState = TELOP_STATE_START;

    const char* head;
    const char* land;
    u8 category;
    switch (mTelopMode) {
    case CMenuLandTelop::TELOP_MODE_SYSWIN:
        buildLayout(&mLayout, CUICfManager::getArcResourceAccessor(),
                      "mf70_cf60_syswin11.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTransform, CUICfManager::getArcResourceAccessor(),
                      "mf70_cf60_syswin11_land_mes.brlan");

        mLayout->GetRootPane()
            ->FindPaneByName("nul_land00", true)
            ->SetVisible(false);
        mLayout->GetRootPane()
            ->FindPaneByName("nul_land01", true)
            ->SetVisible(false);
        mLayout->GetRootPane()
            ->FindPaneByName("nul_land02", true)
            ->SetVisible(false);

        category = BdatGetU8ByTableKey("landmarklist", "category", mLandmarkId);
        switch (category) {
        case LAND_CATEGORY_LANDMARK:
            mLayout->GetRootPane()
                ->FindPaneByName("nul_land00", true)
                ->SetVisible(true);
            head = BdatGetStrByTableKey("MNU_update", "info", 4);
            LayoutSetTextBoxFmtValue(mLayout, "txt_head00", head, nullptr);
            land = BdatGetStrByTableKey("landmarklist", "name", mLandmarkId);
            LayoutSetTextBoxFmtValue(mLayout, "txt_land00", land, nullptr);
            break;
        case LAND_CATEGORY_SECRET:
            mLayout->GetRootPane()
                ->FindPaneByName("nul_land01", true)
                ->SetVisible(true);
            head = BdatGetStrByTableKey("MNU_update", "info", 7);
            LayoutSetTextBoxFmtValue(mLayout, "txt_head01", head, nullptr);
            land = BdatGetStrByTableKey("landmarklist", "name", mLandmarkId);
            LayoutSetTextBoxFmtValue(mLayout, "txt_land01", land, nullptr);
            break;
        case LAND_CATEGORY_AREA:
            mLayout->GetRootPane()
                ->FindPaneByName("nul_land02", true)
                ->SetVisible(true);
            head = BdatGetStrByTableKey("MNU_update", "info", 8);
            LayoutSetTextBoxFmtValue(mLayout, "txt_head02", head, nullptr);
            land = BdatGetStrByTableKey("landmarklist", "name", mLandmarkId);
            LayoutSetTextBoxFmtValue(mLayout, "txt_land02", land, nullptr);
            break;
        }
        break;
    case CMenuLandTelop::TELOP_MODE_SIDEINFO:
        buildLayout(&mLayout, CUICfManager::getArcResourceAccessor(),
                      "mf70_cf51_sideinfo.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTransform, CUICfManager::getArcResourceAccessor(),
                      "mf70_cf51_sideinfo_in.brlan");

        mLayout->GetRootPane()
            ->FindPaneByName("pic_landmark", true)
            ->SetVisible(false);
        mLayout->GetRootPane()
            ->FindPaneByName("pic_secret", true)
            ->SetVisible(false);
        mLayout->GetRootPane()
            ->FindPaneByName("pic_area", true)
            ->SetVisible(false);
        mLayout->GetRootPane()
            ->FindPaneByName("txt_landmark", true)
            ->SetVisible(false);
        mLayout->GetRootPane()
            ->FindPaneByName("txt_area", true)
            ->SetVisible(false);

        category = BdatGetU8ByTableKey("landmarklist", "category", mLandmarkId);
        switch (category) {
        case LAND_CATEGORY_LANDMARK:
            mLayout->GetRootPane()
                ->FindPaneByName("pic_landmark", true)
                ->SetVisible(true);
            mLayout->GetRootPane()
                ->FindPaneByName("txt_landmark", true)
                ->SetVisible(true);
            LayoutSetTextBoxFmtValue(
                mLayout, "txt_landmark",
                BdatGetStrByTableKey("landmarklist", "name",
                              mLandmarkId),
                nullptr);
            break;
        case LAND_CATEGORY_SECRET:
            mLayout->GetRootPane()
                ->FindPaneByName("pic_secret", true)
                ->SetVisible(true);
            mLayout->GetRootPane()
                ->FindPaneByName("txt_landmark", true)
                ->SetVisible(true);
            LayoutSetTextBoxFmtValue(
                mLayout, "txt_landmark",
                BdatGetStrByTableKey("landmarklist", "name",
                              mLandmarkId),
                nullptr);
            break;
        case LAND_CATEGORY_AREA:
            mLayout->GetRootPane()
                ->FindPaneByName("pic_area", true)
                ->SetVisible(true);
            mLayout->GetRootPane()
                ->FindPaneByName("txt_area", true)
                ->SetVisible(true);
            LayoutSetTextBoxFmtValue(
                mLayout, "txt_area",
                BdatGetStrByTableKey("landmarklist", "name",
                              mLandmarkId),
                nullptr);
            break;
        }
        break;
    }

    ApplyFontToTxtPanes(mLayout->GetRootPane(),
                   CDeviceFont::getFontInfo(1)->getFont());

    mAnimTransform->SetFrame(0.0f);
    mLayout->Animate();

    mMemRegion.validateHeap();
}

