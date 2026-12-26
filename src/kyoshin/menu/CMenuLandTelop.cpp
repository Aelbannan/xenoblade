

#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"

#include "kyoshin/menu/CMenuLandTelop.hpp"
#include "kyoshin/menu/CMenuGetItem.hpp"
#include "kyoshin/code_80135FDC.hpp"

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
        // Any blocking screen active: park the banner timer and leave.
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
            // Banner visible: run its hold timer, then hide it again.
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

            int msgId = BdatGetU16ByTableKey("landmarklist",
                                      "getEXP", mLandmarkId);
            u8 kind = BdatGetU8ByTableKey("landmarklist",
                                    "category", mLandmarkId);
            if (msgId != 0) {
                u16 col0 = BdatGetU16ByTableKey("landmarklist",
                                         "getAP", mLandmarkId);
                u16 col1 = BdatGetU16ByTableKey("landmarklist",
                                         "getPP", mLandmarkId);
                if (kind == LAND_CATEGORY_SECRET) msgId = msgId * 10;

                // Everyone in the party gets the points for the discovery, with their bonus from passive skill effect 0x8a.
                for (int i = 1; i <= 8; i++) {
                    if (i == 3 &&
                        (u32)cf::CfGameManager::getStoryProgress() >= 0x1d)
                        continue;
                    if (!cf::CfGameManager::isCharJoined(i))
                        continue;

                    cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry((u16)i);
                    int weight = 100;
                    data->mStatusTable.ApplyBonusPercent(0x8a, weight);
                    s32 frames = (s32)(0.01f * (u32)(msgId * weight) +
                                       ((0.01f * (u32)(msgId * weight) > 0.0f) ? 0.5 : -0.5));
                    switch (kind) {
                    case LAND_CATEGORY_LANDMARK:
                        data->gainExpApSp(frames, col0, col1);
                        break;
                    case LAND_CATEGORY_SECRET:
                        data->gainExpApSp(frames, col0, col1);
                        break;
                    case LAND_CATEGORY_AREA:
                        data->gainExpApSp(frames, col0, col1);
                        break;
                    }
                }
            }

            // Area-entry cue; volume comes from the scene BGM level.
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
            // Banner finished animating in: consume the next queued entry.
            if (advanceAnimTransform(mAnimTransform, 1.0f)) {
                if (consumeEntry() != 0) return;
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
                if (consumeEntry() != 0) return;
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

// Opens the banner, or queues the name when it is open. A landmark (param 1) is not shown in battle.
CMenuLandTelop* CMenuLandTelop::create(CProcess* parent, CScn* scene, u16 landmark,
                              u8 mode) {
    if (mode == 1) {
        if (cf::CBattleManager::getInstance()->mActorList1.size() != 0) return nullptr;
    }
    if (CMenuLandTelop::sInstance != nullptr) {
        CMenuLandTelop::sInstance->retarget(landmark, mode);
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

// A landmark or area name is shown.
bool CMenuLandTelop::isIdle() {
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

// Queues a name. A landmark (param 1) that is shown or queued already is left out.
void CMenuLandTelop::retarget(u16 landmark, u8 mode) {
    if (mode == 1) {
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
int CMenuLandTelop::consumeEntry() {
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
            head = BdatTouchStringCell("MNU_update", "info", 4);
            LayoutSetTextBoxFmtValue(mLayout, "txt_head00", head, nullptr);
            land = BdatTouchStringCell("landmarklist", "name", mLandmarkId);
            LayoutSetTextBoxFmtValue(mLayout, "txt_land00", land, nullptr);
            break;
        case LAND_CATEGORY_SECRET:
            mLayout->GetRootPane()
                ->FindPaneByName("nul_land01", true)
                ->SetVisible(true);
            head = BdatTouchStringCell("MNU_update", "info", 7);
            LayoutSetTextBoxFmtValue(mLayout, "txt_head01", head, nullptr);
            land = BdatTouchStringCell("landmarklist", "name", mLandmarkId);
            LayoutSetTextBoxFmtValue(mLayout, "txt_land01", land, nullptr);
            break;
        case LAND_CATEGORY_AREA:
            mLayout->GetRootPane()
                ->FindPaneByName("nul_land02", true)
                ->SetVisible(true);
            head = BdatTouchStringCell("MNU_update", "info", 8);
            LayoutSetTextBoxFmtValue(mLayout, "txt_head02", head, nullptr);
            land = BdatTouchStringCell("landmarklist", "name", mLandmarkId);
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
                BdatTouchStringCell("landmarklist", "name",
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
                BdatTouchStringCell("landmarklist", "name",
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
                BdatTouchStringCell("landmarklist", "name",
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

