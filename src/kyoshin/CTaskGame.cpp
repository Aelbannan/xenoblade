#include "kyoshin/CTaskGame.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/cf/CfObjectManager.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "monolib/effect/EffectRoot.hpp"
#include "monolib/scn/CScnNw4r.hpp"
#include "kyoshin/cf/CfNandManager.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "monolib/mpfsys/MpfMapPart.hpp"
#include "monolib/scn/CWalkerSet.hpp"
#include "kyoshin/CUIErrMesWin.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/lib/CLibCri.hpp"

#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"
#include "kyoshin/menu/MenuSnd.hpp"
#include "kyoshin/cf/CTaskGameCf.hpp"
#include "kyoshin/CTaskGameEvt.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadTask.hpp"
#include "kyoshin/CGame.hpp"
#include "kyoshin/CLoad.hpp"
#include "kyoshin/CBattery.hpp"
#include "kyoshin/CSaveLoad.hpp"
#include "kyoshin/CTaskGamePic.hpp"
#include "kyoshin/menu/CMenuTitle.hpp"
#include "kyoshin/menu/CMenuGCItem.hpp"
#include "kyoshin/menu/CMenuOption.hpp"
#include "kyoshin/menu/CMenuSave.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/CMainMenu.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/CfRes.hpp"

// Name of the game scene.
static const char* sTaskGameSceneName = "GM";

CTaskGame* gTaskGameInstance;
CLoad* gLoadScreen;
CBattery* gBatteryDisplay;
s32 gLoadStep;
s32 gBatteryShownFrames; // how long gBatteryDisplay is up beside a load screen or a black scene, 0 for not at all
u8 gTitleWasShown;       // the game was started again: no strap pictures and no checks of the save data
s32 gBatteryWarnWait;    // frames since the last warning of an empty battery
s32 gBatteryWarnFrames;  // frames that the warning is still shown

CTaskGame::CTaskGame(CView* pView, CProc* pThread, int initFlag) :
    mThread(pThread),
    mView(pView),
    mScene(nullptr),
    mWaitFrames(0),
    mStrapLoops(0),
    mMapId(1),
    mMapSub(1),
    mScriptNameIndex(0),
    mReqMapId(0),
    mReqMapSub(0),
    mReqScriptNameIndex(0),
    mDuckFrames(0),
    mScriptName(true),
    mReqScriptName(),
    mInitFlag(initFlag),
    mStrapPicA(nullptr),
    mStrapPicB(nullptr),
    mEvt(nullptr),
    mStreamHandle(-1),
    mStreamPriority(2),
    unkE0(1.0f),
    mStreamVoiceId(0),
    mVoiceHandle(-1),
    mVoiceId(0),
    mMenuTitle(nullptr),
    mTitleSelect(TITLE_ENTRY_START),
    mErrWinSelect(-1),
    mNandFileNo(0),
    mBootFrames(0),
    mMissionName(true),
    mStartMode(0),
    mStreamPath(true),
    mWasFadeSettled(false) {
    mVoiceReq.set(0, 1.0f, -1, 2, 0, 0, 0);
    gTaskGameInstance = this;
    gLoadScreen = nullptr;
    gLoadStep = 0;
    gBatteryWarnWait = 0;
    gBatteryWarnFrames = 0;
}

CTaskGame::~CTaskGame(){
    gTaskGameInstance = nullptr;
}

CTaskGame* CTaskGame::getInstance(){
    return gTaskGameInstance;
}

bool CTaskGame::isSaveDisabled() {
    if (gTaskGameInstance == nullptr) {
        return false;
    }
    return gTaskGameInstance->mFlags.test(FLAG_NO_SAVING);
}

// Create the scene, the collision, LOD and NAND tasks, the start mission and the event task, and begin with the
// wrist strap screens.
void CTaskGame::Init(){
    // Enumeration lists handed out by allocEnumList.
    for (u32 i = 0; i < 4; i++) {
        mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM1();
        mEnumLists[i] = new (handle) cf::CfObjEnumList;
        mEnumListBusy[i] = 0;
    }

    ScnInitParam param;
    param.mGroupMax[0] = 3;
    param.mGroupMax[1] = 0x40;
    param.mGroupMax[2] = 3;
    param.mGroupMax[3] = 3;
    param.mGroupMax[4] = 3;
    param.mGroupMax[5] = 3;
    param.mGroupMax[6] = 0x80;
    param.mGroupMax[7] = 0xA0;
    param.mGroupMax[8] = 0xF0;
    param.mGroupMax[9] = 3;
    param.mMaxAnim = 0x100;

    mScene = CScnNw4r::create(CTaskManager::GetRootProcScn(), sTaskGameSceneName, 0x440000,
                             mtl::MemManager::getHandleMEM1(), &param);
    mScene->swapViewParam(mView, 0);
    cf::CfRes::setScene(mScene);
    cf::CtrlObjectParamWork::create();
    CTaskGameEff::create(this, mScene);
    mtl::ALLOC_HANDLE mem2 = mtl::MemManager::getHandleMEM2();
    CTaskLOD::create(this, mScene, mView, mem2, 0);
    CTaskColiManager::create(CTaskManager::GetRootProcGame(), mScene, mView);
    MpfMapPart::createSharedBuffer();
    CWalkerSet::refreshPoolMemory();
    cf::CfNandManager::create(this, mScene);
    mScene->addRenderCB(this, 0x14, 1);

    EffCtl_StoreFlagAndParams(0, nullptr);

    mStrapLoops = 0;
    mScene->startFade(0, ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));

    cf::CTaskGameCf::create(this, 1);
    cf::CTaskGameCf* gameCf = cf::CTaskGameCf::getInstance();
    gameCf->startMission(
        0, 0, "abcd", 0);

    CTaskGameEvt* evt = CTaskGameEvt::create(this, mScene);
    mEvt = evt;
    evt->mFlags |= CTaskGameEvt::FLAG_ENABLED;

    if (gTitleWasShown != 0) {
        setLoadScreen(1, 1);
        mMoveFunc = &CTaskGame::moveRemoveStraps;
    } else {
        CLibHbm::setHomeIgnored(true);

        CTaskGamePic* pic1 = CTaskGamePic::create(this, mScene);
        mStrapPicA = pic1;
        if (CDeviceSC::getLanguage() == SC_LANG_NL) {
            mStrapPicA->startFileLoad("menu/jp/tpl/strap_a_ned.tpl");
        } else {
            mStrapPicA->startFileLoad("menu/jp/tpl/strap_a.tpl");
        }

        CTaskGamePic* pic2 = CTaskGamePic::create(this, mScene);
        mStrapPicB = pic2;
        if (CDeviceSC::getLanguage() == SC_LANG_NL) {
            mStrapPicB->startFileLoad("menu/jp/tpl/strap_b_ned.tpl");
        } else {
            mStrapPicB->startFileLoad("menu/jp/tpl/strap_b.tpl");
        }

        mMoveFunc = &CTaskGame::moveWaitStrapA;
    }
}

// Stop the streams, take the scene callback out, and delete the lists and the load screen.
void CTaskGame::Term() {
    mStrapPicA = nullptr;
    mStrapPicB = nullptr;
    mMenuTitle = nullptr;
    closeStream();
    if (mVoiceHandle != 0xFFFFFFFFu) {
        CLibCri::stopStream(mVoiceHandle);
        mVoiceHandle = -1;
        mVoiceId = 0;
    }
    mScene->removeRenderCB(this);
    cf::CtrlObjectParamWork::destroy();
    // The original uses two counters.
    u32 i = 0;
    for (; i < 4; i++) {
        cf::CfObjEnumList* obj = mEnumLists[i];
        if (obj != nullptr) {
            delete obj;
            mEnumLists[i] = nullptr;
        }
    }
    if (gLoadScreen != nullptr) {
        gLoadScreen->term();
        if (gLoadScreen != nullptr) {
            delete gLoadScreen;
            gLoadScreen = nullptr;
        }
    }
    MpfMapPart::destroySharedBuffer();
    CWalkerSet::releasePoolMemory();
    CLibHbm::setHbmForbidden(false);
}

void CTaskGame::Draw() {
    updateStream();
}

// Ask for another mission. moveStartMission takes it over after the fade.
void CTaskGame::reqMission(u16 mapId, u16 mapSub, const char* scriptName, s16 scriptNameIndex) {
    mReqMapId = mapId;
    mReqMapSub = mapSub;
    if (scriptName != nullptr) {
        mReqScriptName = scriptName;
    } else {
        mReqScriptName = "";
    }
    mReqScriptNameIndex = scriptNameIndex;
    mFlags.set(FLAG_NEW_MISSION);
    mStartMode = START_MISSION;
    if (mEvt != nullptr) {
        mEvt->endSeq();
        mEvt->mFlags &= ~CTaskGameEvt::FLAG_ENABLED;
    }
}

// Wait until the first wrist strap picture is loaded.
void CTaskGame::moveWaitStrapA() {
    mBootFrames++;
    if (mStrapPicA->mFileData != nullptr) {
        mWaitFrames = 1;
        mMoveFunc = &CTaskGame::moveFadeInStrapA;
    }
}

// Fade the first wrist strap picture in when the waiting time is over.
void CTaskGame::moveFadeInStrapA() {
    mBootFrames++;
    mWaitFrames--;
    if ((s32)mWaitFrames > 0) {
        return;
    }
    mStrapPicA->mRenderActive = 1;
    mStrapPicA->fadeTo(0,
                          ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
    mStrapPicA->fadeTo(CDeviceVI::getTargetFramerate() >> 1,
                          ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    mScene->startFade(0, ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    mMoveFunc = &CTaskGame::moveShowStrapA;
}

// Show the first strap picture for five seconds, or go to the title screen when that was shown before.
void CTaskGame::moveShowStrapA() {
    mBootFrames++;
    if (checkInterrupt() == 0) {
        mWaitFrames = CDeviceVI::getTargetFramerate() * 5;
        mMoveFunc = &CTaskGame::moveStrapA;
        mStrapPicB->mRenderActive = 0;
        if (gTitleWasShown != 0) {
            mMoveFunc = &CTaskGame::moveShowTitle;
        } else {
            mStrapPicA->mRenderActive = 1;
        }
    }
}

// First strap picture: a button skips the rest once it has been shown for a second and a half; otherwise the
// second picture follows.
void CTaskGame::moveStrapA() {
    mBootFrames++;
    if (checkInterrupt() != 0) {
        return;
    }
    mWaitFrames--;
    if ((s32)mWaitFrames > 0) {
        if (mWaitFrames <= CDeviceVI::getTargetFramerate() * 4 - (CDeviceVI::getTargetFramerate() >> 1)) {
            if (isAnyButtonPressed() != 0) {
                mWaitFrames = CDeviceVI::getTargetFramerate() >> 1;
                mStrapPicA->fadeTo(CDeviceVI::getTargetFramerate() >> 1,
                                      ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
                setLoadScreen(1, 1);
                mMoveFunc = &CTaskGame::moveRemoveStraps;
            }
        }
    } else {
        mMoveFunc = &CTaskGame::moveShowStrapB;
    }
}

// Show the second strap picture instead of the first one.
void CTaskGame::moveShowStrapB() {
    mBootFrames++;
    if (checkInterrupt() == 0) {
        mWaitFrames = CDeviceVI::getTargetFramerate() * 5;
        mMoveFunc = &CTaskGame::moveStrapB;
        mStrapPicA->mRenderActive = 0;
        mStrapPicA->fadeTo(0,
                              ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
        mStrapPicB->mRenderActive = 1;
        mStrapPicB->fadeTo(0,
                              ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    }
}

// Second strap picture: a button ends it. Without one both pictures are shown twice.
void CTaskGame::moveStrapB() {
    mBootFrames++;
    if (checkInterrupt() != 0) {
        return;
    }
    mWaitFrames--;
    if ((s32)mWaitFrames > 0) {
        if (isAnyButtonPressed() != 0) {
            mWaitFrames = CDeviceVI::getTargetFramerate() >> 1;
            mStrapPicB->fadeTo(CDeviceVI::getTargetFramerate() >> 1,
                                  ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
            setLoadScreen(1, 1);
            mMoveFunc = &CTaskGame::moveRemoveStraps;
        }
    } else {
        mStrapLoops++;
        if ((s32)mStrapLoops >= 2) {
            mWaitFrames = CDeviceVI::getTargetFramerate() >> 1;
            mStrapPicB->fadeTo(CDeviceVI::getTargetFramerate() >> 1,
                                  ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
            setLoadScreen(1, 1);
            mMoveFunc = &CTaskGame::moveRemoveStraps;
        } else {
            mMoveFunc = &CTaskGame::moveShowStrapA;
        }
    }
}

// Remove the strap pictures when their fade is over, then go to the title screen or, at the first start, to the
// save data checks.
void CTaskGame::moveRemoveStraps() {
    mBootFrames++;
    if (checkInterrupt() != 0) {
        return;
    }
    mWaitFrames--;
    if ((s32)mWaitFrames > 0) {
        return;
    }
    if (mStrapPicA != nullptr) {
        mStrapPicA->fadeTo(0,
                              ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
    }
    if (mStrapPicB != nullptr) {
        mStrapPicB->fadeTo(0,
                              ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
    }
    mScene->startFade(0, ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
    if (mStrapPicA != nullptr) {
        mStrapPicA->SetRemove();
        mStrapPicA = nullptr;
    }
    if (mStrapPicB != nullptr) {
        mStrapPicB->SetRemove();
        mStrapPicB = nullptr;
    }
    if (cf::CTaskGameCf::getInstance() != nullptr) {
        if (mBootFrames >= CDeviceVI::getTargetFramerate() * 8) {
            if (gTitleWasShown != 0) {
                mMoveFunc = &CTaskGame::moveShowTitle;
            } else {
                mMoveFunc = &CTaskGame::moveSlotsCheck;
            }
        }
    }
}
// Check the save files, with the HOME menu locked.
void CTaskGame::moveSlotsCheck() {
    CWorkSystem::setSaveLoadInvalidReset(true);
    CLibHbm::setHomeIgnored(false);
    CLibHbm::setHbmForbidden(true);
    CDeviceFile::setDriveCheck(false);
    mFlags.set(FLAG_CHECKING_SAVES);
    mFlags.reset(FLAG_NAND_ALL);
    cf::CfNandManager::queueStaleRemove(nullptr);
    if (cf::CfNandManager::queueSlotsCheck(&CTaskGame::nandCallback) != 0) {
        mFlags.set(FLAG_NAND_BUSY);
        mMoveFunc = &CTaskGame::moveSlotsCheckWait;
    } else {
        mFlags.set(FLAG_NO_SAVING);
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Result of the check: go on, or show the error window that fits mNandFileNo.
void CTaskGame::moveSlotsCheckWait() {
    if (!mFlags.test(FLAG_NAND_BUSY)) {
        if (!mFlags.test(FLAG_SLOTS_OK)) {
            if (mFlags.test(FLAG_SLOT_DAMAGED)) {
                mFlags.set(FLAG_NO_SAVING | FLAG_DAMAGED_WIN);
                int code = 0x5F;
                if ((s32)mNandFileNo == 2) {
                    code = 0x60;
                } else if ((s32)mNandFileNo == 3) {
                    code = 0x61;
                }
                CUIErrMesWin::create(this, mScene, code, 4);
                CWorkSystem::setSaveLoadInvalidReset(false);
                mMoveFunc = &CTaskGame::moveDamagedWinWait;
            } else {
                mMoveFunc = &CTaskGame::moveSpaceCheck;
            }
        } else {
            mMoveFunc = &CTaskGame::moveBannerLoad;
        }
    }
}
// Error window closed: check again.
void CTaskGame::moveDamagedWinWait() {
    if (spErrMesWin == nullptr) {
        CWorkSystem::setSaveLoadInvalidReset(true);
        mFlags.reset(FLAG_NO_SAVING | FLAG_SLOT_DAMAGED | FLAG_DAMAGED_WIN);
        mMoveFunc = &CTaskGame::moveSlotRemove;
        mErrWinSelect = -1;
    }
}
// Remove the damaged file mNandFileNo (after error 0x5F to 0x61).
void CTaskGame::moveSlotRemove() {
    mFlags.reset(FLAG_NAND_BUSY | FLAG_SLOT_REMOVED);
    if (cf::CfNandManager::queueSlotRemove(mNandFileNo, &CTaskGame::nandCallback) != 0) {
        mFlags.set(FLAG_NAND_BUSY);
        mMoveFunc = &CTaskGame::moveSlotRemoveWait;
    } else {
        mFlags.set(FLAG_NO_SAVING);
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Result of the removal: go on, or show error window 0x56.
void CTaskGame::moveSlotRemoveWait() {
    if (mFlags.test(FLAG_NAND_BUSY)) {
        return;
    }
    if (!mFlags.test(FLAG_SLOT_REMOVED)) {
        mFlags.set(FLAG_NO_SAVING);
        CUIErrMesWin::create(this, mScene, 0x56, 3);
        CWorkSystem::setSaveLoadInvalidReset(false);
        mMoveFunc = &CTaskGame::moveErrWinWait;
    } else {
        mMoveFunc = &CTaskGame::moveSlotClear;
    }
}
// Write an empty file in its place.
void CTaskGame::moveSlotClear() {
    mFlags.reset(FLAG_NAND_BUSY | FLAG_SLOT_CLEARED);
    if (cf::CfNandManager::queueSlotClear(mNandFileNo, &CTaskGame::nandCallback) != 0) {
        mFlags.set(FLAG_NAND_BUSY);
        mMoveFunc = &CTaskGame::moveSlotClearWait;
    } else {
        mFlags.set(FLAG_NO_SAVING);
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Result: check all files again, or show error window 0x56.
void CTaskGame::moveSlotClearWait() {
    if (mFlags.test(FLAG_NAND_BUSY)) {
        return;
    }
    if (!mFlags.test(FLAG_SLOT_CLEARED)) {
        mFlags.set(FLAG_NO_SAVING);
        CUIErrMesWin::create(this, mScene, 0x56, 3);
        CWorkSystem::setSaveLoadInvalidReset(false);
        mMoveFunc = &CTaskGame::moveErrWinWait;
    } else {
        mMoveFunc = &CTaskGame::moveSlotsCheck;
    }
}

// No save data was found: check whether there is room for it.
void CTaskGame::moveSpaceCheck() {
    mFlags.reset(FLAG_NAND_BUSY | FLAG_SPACE_OK | FLAG_NO_BLOCKS | FLAG_NO_FILES);
    if (cf::CfNandManager::queueSpaceCheck(&CTaskGame::nandCallback) != 0) {
        mFlags.set(FLAG_NAND_BUSY);
        mMoveFunc = &CTaskGame::moveSpaceCheckWait;
    } else {
        mFlags.set(FLAG_NO_SAVING);
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Result: go on, or show error window 0x54 or 0x55.
void CTaskGame::moveSpaceCheckWait() {
    if (mFlags.test(FLAG_NAND_BUSY)) {
        return;
    }
    if (!mFlags.test(FLAG_SPACE_OK)) {
        mFlags.set(FLAG_NO_SAVING);
        if (mFlags.test(FLAG_NO_BLOCKS)) {
            CUIErrMesWin::create(this, mScene, 0x54, 3);
            CWorkSystem::setSaveLoadInvalidReset(false);
        } else {
            CUIErrMesWin::create(this, mScene, 0x55, 3);
            CWorkSystem::setSaveLoadInvalidReset(false);
        }
        mMoveFunc = &CTaskGame::moveErrWinWait;
    } else {
        mMoveFunc = &CTaskGame::moveSlotsCreate;
    }
}
// Write three empty files.
void CTaskGame::moveSlotsCreate() {
    mFlags.reset(FLAG_NAND_BUSY | FLAG_SLOTS_CREATED);
    if (cf::CfNandManager::queueSlotsCreate(&CTaskGame::nandCallback) != 0) {
        mFlags.set(FLAG_NAND_BUSY);
        mMoveFunc = &CTaskGame::moveSlotsCreateWait;
    } else {
        mFlags.set(FLAG_NO_SAVING);
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Result: go on, or show error window 0x56.
void CTaskGame::moveSlotsCreateWait() {
    if (mFlags.test(FLAG_NAND_BUSY)) {
        return;
    }
    if (!mFlags.test(FLAG_SLOTS_CREATED)) {
        mFlags.set(FLAG_NO_SAVING);
        CUIErrMesWin::create(this, mScene, 0x56, 3);
        CWorkSystem::setSaveLoadInvalidReset(false);
        mMoveFunc = &CTaskGame::moveErrWinWait;
    } else {
        mMoveFunc = &CTaskGame::moveBannerLoad;
    }
}
// The save files are there: load the banner.
void CTaskGame::moveBannerLoad() {
    mFlags.reset(FLAG_NAND_BUSY | FLAG_BANNER_LOADED);
    if (cf::CfNandManager::queueBannerLoad(&CTaskGame::nandCallback) != 0) {
        mFlags.set(FLAG_NAND_BUSY);
        mMoveFunc = &CTaskGame::moveBannerLoadWait;
    } else {
        mFlags.set(FLAG_NO_SAVING);
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Result: go to the title screen, or write the banner first.
void CTaskGame::moveBannerLoadWait() {
    if (mFlags.test(FLAG_NAND_BUSY)) {
        return;
    }
    if (!mFlags.test(FLAG_BANNER_LOADED)) {
        mMoveFunc = &CTaskGame::moveBannerSave;
    } else {
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Write the banner.
void CTaskGame::moveBannerSave() {
    mFlags.reset(FLAG_NAND_BUSY | FLAG_BANNER_SAVED);
    if (cf::CfNandManager::queueBannerSave(&CTaskGame::nandCallback) != 0) {
        mFlags.set(FLAG_NAND_BUSY);
        mMoveFunc = &CTaskGame::moveBannerSaveWait;
    } else {
        mFlags.set(FLAG_NO_SAVING);
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Both results lead to the title screen; without the flag the error flag is set too.
void CTaskGame::moveBannerSaveWait() {
    if (mFlags.test(FLAG_NAND_BUSY)) {
        return;
    }
    if (!mFlags.test(FLAG_BANNER_SAVED)) {
        mFlags.set(FLAG_NO_SAVING);
        mMoveFunc = &CTaskGame::moveShowTitle;
    } else {
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Error window closed: go to the title screen.
void CTaskGame::moveErrWinWait() {
    if (spErrMesWin == nullptr) {
        CWorkSystem::setSaveLoadInvalidReset(true);
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Create the title menu once the strap pictures and the load screen are gone.
void CTaskGame::moveShowTitle() {
    CWorkSystem::setSaveLoadInvalidReset(false);
    CLibHbm::setHbmForbidden(false);
    CLibHbm::setHomeIgnored(false);
    CDeviceFile::setDriveCheck(true);
    mFlags.reset(FLAG_CHECKING_SAVES);
    gTitleWasShown = 1;
    if (checkInterrupt() == 0) {
        if (mStrapPicA != nullptr) {
            mStrapPicA->SetRemove();
            mStrapPicA = nullptr;
        }
        if (mStrapPicB != nullptr) {
            mStrapPicB->SetRemove();
            mStrapPicB = nullptr;
        }
        deleteLoad();
        if (mMenuTitle != nullptr) {
            mMenuTitle->SetRemove();
        }
        mMenuTitle = CMenuTitle::create(this, mScene, this);
        if (mEvt != nullptr) {
            mEvt->releaseSeqStart();
        }
        mWaitFrames = 0;
        mMoveFunc = &CTaskGame::moveTitle;
    }
}

// Title screen: start its music, and fade out when the menu has a selection.
void CTaskGame::moveTitle() {
    mFlags.set(FLAG_TITLE_SHOWN);
    if (checkInterrupt() == 0) {
        if (mReqMapId == 0 && !isStreamOpen() && cf::CTaskREvtSequence::isStarted()) {
            openStream(0, "snd/adx/e02_loop.adx", 1.0f, mScene->getBaseHandle(), 0, 1, 0);
        }
        if (mEvt != nullptr) {
            mEvt->releaseSeqStart();
        }
        if (mFlags.test(FLAG_TITLE_SELECTED)) {
            mFlags.reset(FLAG_TITLE_SELECTED);
            if (mTitleSelect == TITLE_ENTRY_START) {
                if (mMenuTitle != nullptr) {
                    mMenuTitle->SetRemove();
                    mMenuTitle = nullptr;
                }
            } else if (mTitleSelect == TITLE_ENTRY_LOAD) {
                CUICfManager::createTitleLoadMenu();
                mWasFadeSettled = mScene->isFadeSettled();
            } else if (mTitleSelect == TITLE_ENTRY_OPTIONS) {
                CUICfManager::createOptionMenu(0);
                mWasFadeSettled = mScene->isFadeSettled();
            }
            mScene->startFade(CDeviceVI::getTargetFramerate() >> 1,
                             ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
            mMoveFunc = &CTaskGame::moveTitleSelected;
        } else {
            if (mMenuTitle != nullptr) {
                mMenuTitle->setInputLock(0);
            }
        }
    }
}

// The fade after the selection: then start the game, or wait for the load or the option menu.
void CTaskGame::moveTitleSelected() {
    if (mScene->isFadeIdle()) {
        if (mTitleSelect == TITLE_ENTRY_START) {
            reqMission(0, 0, "", 0);
            mMoveFunc = &CTaskGame::moveEndScene;
        } else if (mTitleSelect == TITLE_ENTRY_LOAD) {
            if (mMenuTitle != nullptr) {
                mMenuTitle->setActive(0);
            }
            mMoveFunc = &CTaskGame::moveLoadMenu;
        } else if (mTitleSelect == TITLE_ENTRY_OPTIONS) {
            if (mMenuTitle != nullptr) {
                mMenuTitle->setActive(0);
            }
            mMoveFunc = &CTaskGame::moveOptionMenu;
        }
    }
}

// The load menu is open. When it closes, fade back to the title screen.
void CTaskGame::moveLoadMenu() {
    if (checkInterrupt() != 0) {
        return;
    }
    if (CMenuSave::isCreated()) {
        return;
    }
    mMoveFunc = &CTaskGame::moveTitle;
    if (mWasFadeSettled) {
        mScene->startFade(0, ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
    } else {
        mScene->startFade(CDeviceVI::getTargetFramerate() >> 1,
                         ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    }
    mWasFadeSettled = false;
    if (mMenuTitle != nullptr) {
        mMenuTitle->setActive(1);
    }
    mFlags.reset(FLAG_TITLE_SELECTED);
}

// The option menu is open. When it closes, fade back to the title screen.
void CTaskGame::moveOptionMenu() {
    if (checkInterrupt() != 0) {
        return;
    }
    if (CMenuOption::isCreated()) {
        return;
    }
    mMoveFunc = &CTaskGame::moveTitle;
    if (mWasFadeSettled) {
        mScene->startFade(0, ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
    } else {
        mScene->startFade(CDeviceVI::getTargetFramerate() >> 1,
                         ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    }
    mWasFadeSettled = false;
    if (mMenuTitle != nullptr) {
        mMenuTitle->setActive(1);
    }
    mFlags.reset(FLAG_TITLE_SELECTED);
}

// Leave the title screen or the mission: remove what is on screen, and end the mission or fade out.
void CTaskGame::moveEndScene() {
    if (mStrapPicA != nullptr) {
        mStrapPicA->SetRemove();
        mStrapPicA = nullptr;
    }
    if (mStrapPicB != nullptr) {
        mStrapPicB->SetRemove();
        mStrapPicB = nullptr;
    }
    if (mMenuTitle != nullptr) {
        mMenuTitle->SetRemove();
        mMenuTitle = nullptr;
    }
    EffCtl_StoreFlagAndParams(1, nullptr);
    if (cf::CTaskGameCf::getInstance() != nullptr) {
        mFlags.set(FLAG_MISSION_ENDING);
        cf::CTaskGameCf::getInstance()->reqExit();
        mMoveFunc = &CTaskGame::moveWaitMissionEnd;
    } else {
        mWaitFrames = CDeviceVI::getTargetFramerate() >> 1;
        fadeStream(CDeviceVI::getTargetFramerate() >> 1, 0.0f);
        mScene->startFade(CDeviceVI::getTargetFramerate() >> 1,
                         ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
        mMoveFunc = &CTaskGame::moveStartMission;
    }
}

// After the fade: take over the requested mission and create its task.
void CTaskGame::moveStartMission() {
    if (!mScene->isFadeIdle()) {
        return;
    }
    closeStream();
    mFlags.reset(FLAG_NEW_MISSION);
    mFlags.set(FLAG_MISSION_RUNNING);
    if ((int)mStartMode == START_MISSION) {
        mMapId = mReqMapId;
        mMapSub = mReqMapSub;
        mScriptName = mReqScriptName.c_str();
        mScriptNameIndex = mReqScriptNameIndex;

        // Name: "<script>_[0]<index>", or the zero-padded ids without a script.
        ml::FixStr<32> num;
        mMissionName = "";
        if (!mReqScriptName.empty()) {
            mMissionName = mReqScriptName;
            mMissionName += "_";
            if (mMapId < 10) {
                mMissionName += "0";
            }
            num.format("%d", mReqScriptNameIndex);
            mMissionName += num;
        } else {
            if (mMapId < 10) {
                mMissionName += "0";
            }
            num.format("%d", mMapId);
            mMissionName += num;
            if (mMapSub < 10) {
                mMissionName += "0";
            }
            num.format("%d", mMapSub);
            mMissionName += num;
        }
        mReqMapId = 0;
        mReqMapSub = 0;
        mReqScriptName = "";
        mReqScriptNameIndex = 0;
    }
    CLibHbm::setHomeIgnored(false);
    cf::CTaskGameCf::create(this, 0);
    gmPauseFlags |= PAUSE_FLAG_CHECK_EXTENSION;
    if ((int)mStartMode == START_NEW_GAME) {
        cf::CTaskGameCf::getInstance()->beginNewGame();
    } else if ((int)mStartMode == START_CONTINUE) {
        cf::CTaskGameCf::getInstance()->beginContinue();
    } else if ((int)mStartMode == START_MISSION) {
        cf::CTaskGameCf::getInstance()->startMission(mMapId, mMapSub, mScriptName.c_str(), mScriptNameIndex);
    }
    mMoveFunc = &CTaskGame::moveMission;
}

// While the mission runs: end it on a reset or when another mission is requested.
void CTaskGame::moveMission() {
    if (isExiting() || mFlags.test(FLAG_NEW_MISSION)) {
        mFlags.set(FLAG_MISSION_ENDING);
        cf::CTaskGameCf::getInstance()->reqExit();
        if (mFlags.test(FLAG_NEW_MISSION)) {
            cf::CTaskGameCf* inst = cf::CTaskGameCf::getInstance();
            inst->mFlags |= cf::CTaskGameCf::FLAG_KEEP_MANAGER;
        }
        mMoveFunc = &CTaskGame::moveWaitMissionEnd;
    }
}

// Wait for the mission task to end, then start the next one or finish.
void CTaskGame::moveWaitMissionEnd() {
    if (cf::CTaskGameCf::getInstance() != nullptr) {
        if ((cf::CTaskGameCf::getInstance()->mFlags & cf::CTaskGameCf::FLAG_FINISHED) == 0) {
            return;
        }
        cf::CTaskGameCf* inst = cf::CTaskGameCf::getInstance();
        inst->SetRemove();
    }
    mMissionName = "";
    mFlags.reset(FLAG_MISSION_RUNNING | FLAG_MISSION_ENDING);
    if (mFlags.test(FLAG_NEW_MISSION)) {
        mMoveFunc = &CTaskGame::moveEndScene;
    } else {
        mMoveFunc = &CTaskGame::moveFinish;
    }
}

// The last mission is over: clear the selection and the objects. CGame goes on with the shutdown.
void CTaskGame::moveFinish() {
    if (CTaskGameEff::getInstance() != nullptr) {
        CTaskGameEff::getInstance();
        noopGameEffTask();
    }
    cf::CfObjectSelectorData::getInstance()->resetState();
    ::getInstance()->termManager();
    mMoveFunc = &CTaskGame::moveIdle;
    mFlags.set(FLAG_FINISHED);
}

void CTaskGame::moveIdle() {}

void CTaskGame::startLoadedGame() {
    if (getSaveLoadOp() == CSaveLoad::OPERATION_LOAD) {
        CTaskGame* taskGame = getInstance();
        taskGame->reqMission(0, 0, "acbd", 1);
    }
}
bool CTaskGame::isExiting() {
    if (gTaskGameInstance == nullptr) return true;
    return gTaskGameInstance->mFlags.test(FLAG_EXIT);
}
void CTaskGame::requestExit() {
    mFlags.set(FLAG_EXIT);
}

// End the current mission.
void CTaskGame::endMission() {
    mFlags.set(FLAG_MISSION_ENDING);
    if (cf::CTaskGameCf::getInstance() != nullptr) {
        cf::CTaskGameCf::getInstance()->reqExit();
    }
    mMoveFunc = &CTaskGame::moveWaitMissionEnd;
}
// Whether the game leaves the current step: a reset, or another mission was requested. Ends the mission task then.
// name-guess
u32 CTaskGame::checkInterrupt() {
    if (isExiting()) {
        if (mEvt != nullptr) {
            mEvt->endSeq();
            mEvt->mFlags &= ~CTaskGameEvt::FLAG_ENABLED;
        }
        if (cf::CTaskGameCf::getInstance() != nullptr) {
            cf::CTaskGameCf::getInstance()->reqExit();
        }
        mMoveFunc = &CTaskGame::moveWaitMissionEnd;
        return 1;
    }
    if (mFlags.test(FLAG_NEW_MISSION)) {
        if (mEvt != nullptr) {
            mEvt->endSeq();
            mEvt->mFlags &= ~CTaskGameEvt::FLAG_ENABLED;
        }
        mMoveFunc = &CTaskGame::moveEndScene;
        return 1;
    }
    return 0;
}

bool CTaskGame::hasLoadScreen() {
    return gLoadScreen != nullptr;
}
// Stop and delete the load screen.
void CTaskGame::deleteLoad() {
    if (gLoadScreen != nullptr) {
        gLoadStep = 0;
        gLoadScreen->term();
        if (gLoadScreen != nullptr) {
            delete gLoadScreen;
            gLoadScreen = nullptr;
        }
    }
}

// Before the scene is drawn: steps of the load screen, and the battery warning.
void CTaskGame::cbRenderBefore(CScn* scene) {
    CView::getCurrentView();   // the result is not used
    if (!cf::CfGameManager::isManagerInitialized()) {
        return;
    }

    if (!CLibHbm::isHbmActive()) {
        if (gLoadScreen != nullptr) {
            gLoadScreen->mDrawEnabled = (gCSaveLoadInstance == nullptr);
            if (gLoadStep == 0 && gLoadScreen->isLoaded()) {
                gLoadStep++;
                gLoadScreen->fadeIn();
            } else if (gLoadStep == 1 && gLoadScreen->isIdle()) {
                if (scene->getFadeColor()->a < 0.9f) {
                    gLoadStep++;
                    gLoadScreen->fadeOut();
                }
            } else if (gLoadStep == 2 && gLoadScreen->isIdle()) {
                gLoadStep++;
            } else if (gLoadStep == 3) {
                gLoadScreen->term();
                gLoadStep++;
            } else if (gLoadStep == 4) {
                if (gLoadScreen != nullptr) {
                    delete gLoadScreen;
                    gLoadScreen = nullptr;
                }
            }
            mBlackFrames = 0;
        } else {
            // A scene that stays black for more than 30 frames brings up the battery display.
            if (scene->isFadeOutDone()) {
                if (gmGameFlags & GAME_MASK_BUSY) {
                    mBlackFrames = 0;
                }
                mBlackFrames++;
                if (!(gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) && !(gmGameFlags & GAME_MASK_BUSY)) {
                    if (mBlackFrames > 0x1e) {
                        if (scene->getFadeColor()->r == scene->getFadeColor()->g &&
                            scene->getFadeColor()->g == scene->getFadeColor()->b &&
                            scene->getFadeColor()->r == 0.0f) {
                            gBatteryShownFrames = 1;
                        }
                    }
                }
            } else {
                mBlackFrames = 0;
            }
        }
    }
    // Draw the load screen, unless the scene is faded to white or gray.
    if (gLoadScreen != nullptr && gLoadStep <= 2) {
        if (!CLibHbm::isHbmActive() && !cf::CfGameManager::isSceneStopped()) {
            if (CGame::getInstance() == nullptr ||
                !CGame::getInstance()->isStopped()) {
                gLoadScreen->update();
            }
        }
        if (!(scene->getFadeColor()->r == scene->getFadeColor()->g &&
              scene->getFadeColor()->g == scene->getFadeColor()->b && scene->getFadeColor()->r != 0.0f) &&
                  !cf::CTaskREvtSequence::isStarted() && !CMenuGCItem::isCreated()) {
            nw4r::lyt::DrawInfo drawInfo;
            SetWideLocAdjust(&drawInfo);
            gLoadScreen->draw(&drawInfo);
            gBatteryShownFrames = 1;
        }
    }

    // An empty battery is shown for 10 seconds every 10 minutes.
    if (!CLibHbm::isHbmActive()) {
        if ((int)cf::CfPadTask::getWiimoteBattery() == 1 &&
            (gmGameFlags & (GAME_FLAG_EVENT_STARTED | GAME_FLAG_REALTIME_EVENT)) == 0) {
            gBatteryWarnWait++;
            if (gBatteryWarnWait >= CDeviceVI::getTargetFramerate() * 0x258) {
                gBatteryWarnFrames = CDeviceVI::getTargetFramerate() * 0xa;
                gBatteryWarnWait = 0;
            }
        }
        if (gBatteryWarnFrames > 0) {
            gBatteryWarnFrames--;
        }
        if ((int)cf::CfPadTask::getWiimoteBattery() > 1) {
            gBatteryWarnFrames = 0;
        }
    }

    // It is also shown during loading and black scenes.
    if ((int)cf::CfPadTask::getWiimoteBattery() == 1 &&
        (gBatteryShownFrames > 0 || gLoadScreen != nullptr || gBatteryWarnFrames != 0)) {
        bool deleted = false;
        if (gLoadScreen == nullptr && gBatteryWarnFrames == 0) {
            if (!scene->isFadeOutDone()) {
                if (gBatteryDisplay != nullptr) {
                    gBatteryDisplay->releaseLayout();
                }
                if (gBatteryDisplay != nullptr) {
                    delete gBatteryDisplay;
                    gBatteryDisplay = nullptr;
                }
                deleted = true;
            } else if (gLoadStep >= 3 && gLoadScreen != nullptr) {
                if (gBatteryDisplay != nullptr) {
                    gBatteryDisplay->releaseLayout();
                }
                if (gBatteryDisplay != nullptr) {
                    delete gBatteryDisplay;
                    gBatteryDisplay = nullptr;
                }
                deleted = true;
            }
        }
        if (gBatteryWarnFrames == 0 && gLoadScreen == nullptr) {
            u32 fps3 = CDeviceVI::getTargetFramerate() * 3;
            gBatteryShownFrames++;
            if (gBatteryShownFrames >= fps3 || CMainMenu::isOpen() || CMenuArtsSelect::isCreated()) {
                gBatteryShownFrames = 0;
                if (gBatteryDisplay != nullptr) {
                    gBatteryDisplay->releaseLayout();
                    if (gBatteryDisplay != nullptr) {
                        delete gBatteryDisplay;
                        gBatteryDisplay = nullptr;
                    }
                    deleted = true;
                }
            }
        }
        if (gBatteryDisplay != nullptr) {
            gBatteryDisplay->setBatteryLevel(cf::CfPadTask::getWiimoteBattery());
            if (!CLibHbm::isHbmActive() && !cf::CfGameManager::isSceneStopped()) {
                if (CGame::getInstance() == nullptr ||
                    !CGame::getInstance()->isStopped()) {
                    gBatteryDisplay->updateLayout();
                }
            }
            gBatteryDisplay->mLayoutReady = (gCSaveLoadInstance == nullptr);
            if ((!(scene->getFadeColor()->r == scene->getFadeColor()->g &&
              scene->getFadeColor()->g == scene->getFadeColor()->b && scene->getFadeColor()->r != 0.0f) &&
                  !cf::CTaskREvtSequence::isStarted() && !CMenuGCItem::isCreated()) ||
                gBatteryWarnFrames != 0) {
                nw4r::lyt::DrawInfo drawInfo;
                SetWideLocAdjust(&drawInfo);
                gBatteryDisplay->drawBattery(&drawInfo);
            }
        } else if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) == 0 && !deleted) {
            CBattery* battery = new (CWorkThreadSystem::getWorkMem()) CBattery(0);
            gBatteryDisplay = battery;
            battery->loadBatteryArchive();
        }
    } else if (gBatteryWarnFrames == 0) {
        if (gBatteryDisplay != nullptr) {
            gBatteryDisplay->releaseLayout();
            if (gBatteryDisplay != nullptr) {
                delete gBatteryDisplay;
                gBatteryDisplay = nullptr;
            }
        }
    }
}
bool CTaskGame::OnFileEvent(CEventFile* pEventFile) { return false; }
// Show or remove the load screen. `atHeapEnd` puts it at the end of MEM1; while the pause mode is on
// only such calls count.
void CTaskGame::setLoadScreen(int isShown, int atHeapEnd) {
    if (gTaskGameInstance == nullptr) {
        return;
    }
    if (gTaskGameInstance->mScene == nullptr) {
        return;
    }
    if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0 && atHeapEnd == 0) {
        return;
    }
    if (isShown != 0) {
        if (gLoadScreen == nullptr) {
            if (atHeapEnd == 0) {
                mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
                gLoadScreen = new (handle) CLoad(0);
            } else {
                mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM1();
                gLoadScreen = new (handle, -0x20) CLoad(0);
            }
            gLoadScreen->load();
            gLoadStep = 0;
        }
    } else {
        // Teardown path.
        if (gLoadScreen != nullptr) {
            gLoadScreen->term();
            // stop may already have released it.
            if (gLoadScreen != nullptr) {
                delete gLoadScreen;
                gLoadScreen = nullptr;
            }
        }
    }
}

// Every frame: close streams that ended, end the ducking of the music, pause the stream while the scene stands still,
// and start the voice that waits in mVoiceReq.
void CTaskGame::updateStream() {
    if (mStreamHandle != 0xFFFFFFFFu) {
        if (!CLibCri::isStreamActive(mStreamHandle)) {
            closeStream();
        } else {
            if (cf::CfGameManager::isManagerInitialized()) {
                if (mFlags.test(FLAG_STREAM_DUCKS_BGM)) {
                    mDuckFrames--;
                    if (mDuckFrames <= 0) {
                        MenuSndManager::endDuck();
                        mFlags.reset(FLAG_STREAM_DUCKS_BGM);
                    }
                }
            }
        }
    }
    if (mVoiceHandle != 0xFFFFFFFFu) {
        if (!CLibCri::isStreamActive(mVoiceHandle)) {
            mVoiceHandle = -1;
            mVoiceId = 0;
        }
    }
    if (isStreamOpen()) {
        if (cf::CfGameManager::isManagerInitialized()) {
            if (!gTaskGameInstance->mFlags.test(FLAG_STREAM_NO_PAUSE)) {
                // The operands are evaluated from right to left.
                CLibCri::setStreamPause(mStreamHandle,
                                          (cf::CfGameManager::isSceneStopped() | cf::CTaskREvtSequence::isWaitingForStep()) != 0);
            }
        }
    }
    if (mVoiceReq.mVoiceNo != 0) {
        if (playVoice(mVoiceReq.mVoiceId, mVoiceReq.mVoiceNo,
                                 mVoiceReq.mVolume,
                                 static_cast<u32>(mVoiceReq.mHeap),
                                 mVoiceReq.mPriority, mVoiceReq.mKeepOnPause) != 0) {
            mVoiceReq.set(0, 1.0f, -1, 2, 0, 0, 0);
        }
    }
    if (mScene == nullptr) {
        CLibHbm::setHbmForbidden(false);
    }
}

CTaskGame* CTaskGame::create(CView* pView, CProc* pThread, int initFlag){
    mtl::ALLOC_HANDLE handle = CWorkThreadSystem::getWorkMem();
    CTaskGame* taskGame = new (handle) CTaskGame(pView, pThread, initFlag);
    CProcess* gameProcess = CTaskManager::GetRootProcGame();
    taskGame->Regist(gameProcess, false);
    return taskGame;
}
// Take a free enumeration list; null when all four are in use.
cf::CfObjEnumList* CTaskGame::allocEnumList() {
    for (u32 i = 0; i < 4; i++) {
        if (gTaskGameInstance->mEnumListBusy[i] == 0) {
            gTaskGameInstance->mEnumListBusy[i] = 1;
            return gTaskGameInstance->mEnumLists[i];
        }
    }
    return nullptr;
}
// Give a list back.
void CTaskGame::freeEnumList(cf::CfObjEnumList* list) {
    if (list == nullptr) return;
    for (u32 i = 0; i < 4; i++) {
        if (gTaskGameInstance->mEnumLists[i] == list) {
            gTaskGameInstance->mEnumListBusy[i] = 0;
            return;
        }
    }
}
// Called through IGameException.
bool CTaskGame::gameExceptionCB(u32 exceptionCode) { return true; }
void CTaskGame::onSpaceChecked(u32 ok, u32 result) {
    mFlags.reset(FLAG_NAND_BUSY);
    mFlags.set(FLAG_SPACE_OK, ok);
    if (ok == 0) {
        if (result == NAND_RESULT_NO_BLOCKS) {
            mFlags.set(FLAG_NO_BLOCKS);
        } else if (result == NAND_RESULT_NO_FILES) {
            mFlags.set(FLAG_NO_FILES);
        }
    }
}
void CTaskGame::onSlotsChecked(u32 ok, u32 result, u32 slot) {
    mFlags.reset(FLAG_NAND_BUSY);
    mFlags.set(FLAG_SLOTS_OK, ok);
    if (ok == 0) {
        if (result == NAND_RESULT_NONE) {
            mFlags.set(FLAG_NO_SLOT_FILE);
        } else if (result == NAND_RESULT_READ_FAILED || result == NAND_RESULT_BROKEN) {
            mNandFileNo = slot;
            mFlags.set(FLAG_SLOT_DAMAGED);
        }
    }
}

void CTaskGame::onSlotRemoved(u32 ok, u32 result, u32 slot) {
    mFlags.reset(FLAG_NAND_BUSY);
    mFlags.set(FLAG_SLOT_REMOVED, ok);
    mNandFileNo = slot;
}
void CTaskGame::onSlotsCreated(u32 ok, u32 result, u32 slot) {
    mFlags.reset(FLAG_NAND_BUSY);
    mFlags.set(FLAG_SLOTS_CREATED, ok);
    mNandFileNo = slot;
}
void CTaskGame::onSlotCleared(u32 ok, u32 result, u32 slot) {
    mFlags.reset(FLAG_NAND_BUSY);
    mFlags.set(FLAG_SLOT_CLEARED, ok);
    mNandFileNo = slot;
}
void CTaskGame::onBannerLoaded(int ok) {
    mFlags.reset(FLAG_NAND_BUSY);
    mFlags.set(FLAG_BANNER_LOADED, ok);
}
void CTaskGame::onBannerSaved(u32 ok) {
    mFlags.reset(FLAG_NAND_BUSY);
    mFlags.set(FLAG_BANNER_SAVED, ok);
}
// Result of a NAND job, passed on by its number.
void CTaskGame::nandCallback(u32 type, u32 slot, u32 ok, s32 result, void* payload) {
    if (gTaskGameInstance == nullptr) {
        return;
    }
    if (type == NAND_REQ_CHECK_ALL_SPACE) {
        return gTaskGameInstance->onSpaceChecked(ok, result);
    }
    if (type == NAND_REQ_CHECK_SLOT) {
        return gTaskGameInstance->onSlotsChecked(ok, result, slot);
    }
    if (type == NAND_REQ_CREATE_SLOT) {
        return gTaskGameInstance->onSlotsCreated(ok, result, slot);
    }
    if (type == NAND_REQ_CLEAR_SLOT) {
        return gTaskGameInstance->onSlotCleared(ok, result, slot);
    }
    if (type == NAND_REQ_REMOVE) {
        return gTaskGameInstance->onSlotRemoved(ok, result, slot);
    }
    if (type == NAND_REQ_LOAD_BANNER) {
        return gTaskGameInstance->onBannerLoaded(ok);
    }
    if (type == NAND_REQ_SAVE_BANNER) {
        return gTaskGameInstance->onBannerSaved(ok);
    }
}

// Back to the title screen: CGame starts again.
void CTaskGame::restartGame() {
    CGame::initGameState();
}
// Whether a button was pressed: any except HOME and the ones a classic controller adds.
int CTaskGame::isAnyButtonPressed() {
    CPad* pad = cf::CfGameManager::getCurrentPad();
    if (cf::CfGameManager::isClassicController(-1)) {
        u32 pressed = pad->mPressedButtonFlags;
        u32 v = (pressed & PAD_INPUT_FLAG_CLASSIC_ALL) | (pressed & PAD_INPUT_FLAG_DPAD);
        return v != 0;
    }
    return (pad->mPressedButtonFlags & PAD_INPUT_FLAG_CORE_ALL) != 0;
}

bool CTaskGame::isTitleRunning() {
    if (gTaskGameInstance == nullptr) {
        return false;
    }
    return gTaskGameInstance->isInTitle();
}

// Whether the title screen is up, without a menu over it.
bool CTaskGame::isInTitle() {
    return isMoveFunc(&CTaskGame::moveTitle);
}

void CTaskGame::onTitleMenuSelect(int entry) {
    if (mFlags.test(FLAG_NO_SAVING) && entry == TITLE_ENTRY_LOAD) {
        return;
    }
    mTitleSelect = static_cast<u32>(entry);
    mFlags.set(FLAG_TITLE_SELECTED);
    if (mMenuTitle != nullptr) {
        mMenuTitle->setInputLock(1);
    }
}
void CTaskGame::onErrMesWinSelect(int sel) {
    mErrWinSelect = sel;
}
// Open a music or voice stream, unless one of higher priority plays.
void CTaskGame::openStream(u32 fileHandle, const char* path, float volume, u32 heap, u32 priority, u32 noPause, u32 duckFrames) {
    if (gTaskGameInstance == nullptr) {
        return;
    }
    if (isStreamOpen()) {
        if ((s32)gTaskGameInstance->mStreamPriority < (s32)priority) {
            return;
        }
    }
    int found = 0;
    const char* ext = ml::CPathUtil::getFileExtPtr(path);
    if (ext == nullptr) {
        return;
    }
    if (CWorkSystemPack::hasPackFile(ext)) {
        const char* pkbPath;
        u32 partition, fileId, sectors;
        if (CWorkSystemPack::findPackFile(ext, path, &pkbPath, &partition, &fileId, &sectors)) {
            found = 1;
        }
    }
    if (found == 0) {
        if (CDeviceFile::getFileSize(path, 1) < 0) {
            return;
        }
    }
    closeStream();
    if (heap == mtl::INVALID_HANDLE) {
        heap = gmScene->getBaseHandle();
    }
    ml::FixStr<256> filename(false);
    filename.mLength = static_cast<int>(strlen(path));
    strcpy(filename.mString, path);
    if (found == 0) {
        CDeviceFile::substLangPath(filename.mString);
    }
    gTaskGameInstance->mStreamHandle = CLibCri::dispatchFilePlayback(filename.mString, heap, fileHandle);
    {
        CTaskGame* inst = gTaskGameInstance;
        if (noPause != 0) {
            inst->mFlags.set(FLAG_STREAM_NO_PAUSE);
        } else {
            inst->mFlags.reset(FLAG_STREAM_NO_PAUSE);
        }
    }
    {
        CTaskGame* inst = gTaskGameInstance;
        if (duckFrames != 0) {
            inst->mFlags.set(FLAG_STREAM_DUCKS_BGM);
        } else {
            inst->mFlags.reset(FLAG_STREAM_DUCKS_BGM);
        }
    }
    if (!isStreamOpen()) {
        closeStream();
        return;
    }
    gTaskGameInstance->mStreamPath = path;
    gTaskGameInstance->mStreamPriority = priority;
    if (cf::CfGameManager::isManagerInitialized()) {
        if (!gTaskGameInstance->mFlags.test(FLAG_STREAM_NO_PAUSE)) {
            CLibCri::setStreamPause(gTaskGameInstance->mStreamHandle, cf::CfGameManager::isSceneStopped());
        }
        if (gTaskGameInstance->mFlags.test(FLAG_STREAM_DUCKS_BGM)) {
            MenuSndManager::startDuck();
            gTaskGameInstance->mDuckFrames = static_cast<s16>(duckFrames);
        }
    }
    setStreamVolume(volume);
}
// Play a voice file. When a stream is open it is played beside it; when a second voice already plays, the
// request waits in mVoiceReq.
int CTaskGame::playVoice(u32 voiceId, u32 voiceNo, float volume, u32 heap, u32 priority, u32 noPause) {
    if (gTaskGameInstance == nullptr) {
        return 0;
    }
    ml::FixStr<32> filename;
    if (!formatVoiceFilePath(filename, voiceId, voiceNo)) {
        return 0;
    }
    if ((s32)gTaskGameInstance->mStreamVoiceId == (s32)voiceId || (s32)gTaskGameInstance->mVoiceId == (s32)voiceId) {
        if ((s32)gTaskGameInstance->mStreamVoiceId == (s32)voiceId) {
            closeStream();
        } else if (gTaskGameInstance->mVoiceHandle != 0xFFFFFFFFu) {
            CLibCri::stopStream(gTaskGameInstance->mVoiceHandle);
            gTaskGameInstance->mVoiceHandle = -1;
            gTaskGameInstance->mVoiceId = 0;
        }
    }
    if (isStreamOpen()) {
        if (gTaskGameInstance->mVoiceHandle == 0xFFFFFFFFu) {
            if (heap == mtl::INVALID_HANDLE) {
                heap = static_cast<u32>(mtl::MemManager::getHandleMEM2());
            }
            u32 budget = static_cast<u32>(CLibCri::calcStreamBufferSize(1)) + 0x800;
            if (mtl::MemManager::getMaxAllocSize(heap) < budget) {
                heap = static_cast<u32>(mtl::MemManager::getHandleMEM1());
            }
            gTaskGameInstance->mVoiceHandle = CLibCri::dispatchFilePlayback(filename.mString, heap, 0);
            if (gTaskGameInstance->mVoiceHandle != 0xFFFFFFFFu) {
                gTaskGameInstance->mVoiceId = voiceId;
                return 1;
            }
        } else {
            gTaskGameInstance->mVoiceReq.set(0, volume, static_cast<int>(heap), priority, noPause, voiceId, voiceNo);
        }
        return 0;
    }
    openStream(0, filename.mString, volume, heap, priority, noPause, 0);
    if (isStreamOpen()) {
        gTaskGameInstance->mStreamVoiceId = voiceId;
        return 1;
    }
    return 0;
}

void CTaskGame::setStreamVolume(float volume) {
    if (gTaskGameInstance != nullptr && isStreamOpen()) {
        CLibCri::setStreamVolume(gTaskGameInstance->mStreamHandle, volume);
    }
}
// Seconds the stream has played, -1 when there is none.
s32 CTaskGame::getStreamPos() {
    if (gTaskGameInstance == nullptr) {
        return -1;
    }
    if (isStreamOpen()) {
        return CLibCri::getStreamPosition(gTaskGameInstance->mStreamHandle);
    }
    return -1;
}
bool CTaskGame::isStreamPaused() {
    if (gTaskGameInstance == nullptr) return false;
    return CLibCri::isStreamPaused(static_cast<unsigned int>(gTaskGameInstance->mStreamHandle));
}
// Close the music stream and forget its path and priority.
void CTaskGame::closeStream() {
    if (gTaskGameInstance != nullptr) {
        if ((u32)(gTaskGameInstance->mStreamHandle + 0x10000) != 0xFFFF) {
            CLibCri::stopStream(gTaskGameInstance->mStreamHandle);
            gTaskGameInstance->mStreamHandle = -1;
        }
        if (cf::CfGameManager::isManagerInitialized()) {
            if (gTaskGameInstance->mFlags.test(FLAG_STREAM_DUCKS_BGM)) {
                MenuSndManager::endDuck();
            }
        }
        gTaskGameInstance->mStreamPriority = 2;
        gTaskGameInstance->mFlags.reset(FLAG_STREAM_NO_PAUSE | FLAG_STREAM_DUCKS_BGM);
        gTaskGameInstance->mStreamVoiceId = 0;
        gTaskGameInstance->mStreamPath = "";
    }
}
// Close the music stream and the voice.
void CTaskGame::stopVoice() {
    closeStream();
    int handle = gTaskGameInstance->mVoiceHandle;
    if (handle != 0xFFFFFFFFu) {
        CLibCri::stopStream(handle);
        gTaskGameInstance->mVoiceHandle = -1;
        gTaskGameInstance->mVoiceId = 0;
    }
}
// Change the volume of the stream over a number of frames.
void CTaskGame::fadeStream(int frames, float volume) {
    if (gTaskGameInstance != nullptr && gTaskGameInstance->mStreamHandle != 0xFFFFFFFFu) {
        CLibCri::fadeStreamVolume(gTaskGameInstance->mStreamHandle, volume,
                                  (float)frames * CDeviceVI::getSecPerFrame(), 2);
    }
}
bool CTaskGame::isStreamOpen() {
    if (gTaskGameInstance == nullptr) return false;
    return (gTaskGameInstance->mStreamHandle + 1) != 0;
}
// Take a list from the task, or a new one when all are in use.
CfEnumListHolder::CfEnumListHolder() {
    handle = -1;
    list = CTaskGame::allocEnumList();
    if (list == nullptr) {
        handle = mtl::MemManager::getHandleMEM2();
        list = new (handle) cf::CfObjEnumList;
    }
    cf::CfObjEnumList* list = this->list;
    list->mObjList.mCount = 0;
    list->mObjInfo.mCount = 0;
}
// Same, and fill it with the objects of a type.
CfEnumListHolder::CfEnumListHolder(u32 type, u32 filter) {
    handle = -1;
    list = CTaskGame::allocEnumList();
    if (list == nullptr) {
        handle = mtl::MemManager::getHandleMEM2();
        list = new (handle) cf::CfObjEnumList;
    }
    list->startEnumObjects(type, filter);
}
// Give the list back, or delete it when it was a new one.
CfEnumListHolder::~CfEnumListHolder() {
    if (handle != 0xFFFFFFFFu) {
        if (list != nullptr) {
            delete list;
            list = nullptr;
        }
    } else {
        CTaskGame::freeEnumList(list);
    }
}
cf::CfObjEnumList* CfEnumListHolder::get() { return list; }
void CProcess::Tail() {}
