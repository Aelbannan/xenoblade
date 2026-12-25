#include "kyoshin/CTaskGame.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/UnkClass_805764CC.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "monolib/effect/EffectRoot.hpp"
#include "monolib/scn/CScnNw4r.hpp"
#include "kyoshin/cf/CfNandManager.hpp"
#include "kyoshin/CTaskGameImports.hpp"
#include "monolib/mpfsys/code_8047BB54.hpp"
#include "monolib/scn/UnkClass_8047CD0C.hpp"
#include "kyoshin/CUIErrMesWin.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/lib/CLibCri.hpp"

#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"
#include "kyoshin/menu/MenuSndApi.hpp"
#include "kyoshin/cf/CTaskGameCf.hpp"
#include "kyoshin/CTaskGameEvt.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadTask.hpp"
#include "kyoshin/CGame.hpp"
// Declared BEFORE CLoad.hpp: retail references these helpers by their flat
// (non-mangled) symbol names, so they must carry C linkage. Declaring C
// linkage first makes CLoad.hpp's plain redeclarations inherit it.
class CLoad;
#include "kyoshin/CLoad.hpp"
#include "kyoshin/CBattery.hpp"
#include "kyoshin/CSaveLoad.hpp"
#include "kyoshin/CTaskGamePic.hpp"
#include "kyoshin/menu/CMenuTitle.hpp"
#include "kyoshin/menu/CMenuGCItem.hpp"
#include "kyoshin/menu/CMenuOption.hpp"
#include "kyoshin/menu/CMenuSave.hpp"
#include "kyoshin/CUICfManager.hpp"

// Name of the game scene.
static const char* sTaskGameSceneName = "GM";

CTaskGame* gTaskGameInstance;
CLoad* gLoadScreen;
CBattery* gBatteryDisplay;
s32 gLoadStep;
s32 gLoadIdleCounter;
u8 gMoveHookFlag;
s32 gLoadTimeoutCounter;
s32 gLoadDelayCounter;


CTaskGame::CTaskGame(CView* pView, CWorkThread* pThread, int initFlag) :
    mThread(pThread),
    mView(pView),
    mScene(0),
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
    mStrapPicA(0),
    mStrapPicB(0),
    mEvt(nullptr),
    mStreamHandle(-1),
    mStreamPriority(2),
    unkE0(1.0f),
    mStreamVoiceId(0),
    mVoiceHandle(-1),
    mVoiceId(0),
    mMenuTitle(0),
    mTitleSelect(0),
    mErrWinSelect(-1),
    unkFC(0),
    mBootFrames(0),
    mMissionName(true),
    mStartMode(0),
    mStreamPath(true),
    mWasFadeSettled(0) {
    mVoiceReq.set(0, 1.0f, -1, 2, 0, 0, 0);
    gTaskGameInstance = this;
    // Only these four are cleared here, as in retail.
    gLoadScreen = nullptr;
    gLoadStep = 0;
    gLoadTimeoutCounter = 0;
    gLoadDelayCounter = 0;
}

// The call of the empty IWorkEvent destructor disappears because its strong empty copy is in this unit.
CTaskGame::~CTaskGame(){
    gTaskGameInstance = nullptr;
}

CTaskGame* CTaskGame::getInstance(){
    return gTaskGameInstance;
}


u32 CTaskGame::isFlag2000Set() {
    CTaskGame* instance = gTaskGameInstance;
    if (instance == NULL) {
        return 0;
    }
    return instance->mFlags.bit(13);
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
    CfRes_setScene(mScene);
    CtrlObjectParam_CreateWork();
    createGameEffTask(this, mScene);
    mtl::ALLOC_HANDLE mem2 = mtl::MemManager::getHandleMEM2();
    CTaskLOD::create(this, mScene, mView, mem2, 0);
    CTaskColiManager::create(CTaskManager::GetRootProcGame(), mScene, mView);
    MpfMapPart::createMpfInstance();
    CWalkerSet::refreshPoolMemory();
    cf::CfNandManager::create(this, mScene);
    mScene->addRenderCB(this, 0x14, 1);

    EffCtl_StoreFlagAndParams(0, 0);

    mStrapLoops = 0;
    mScene->startFade(0, ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));

    cf::CTaskGameCf::create(this, 1);
    cf::CTaskGameCf* gameCf = cf::CTaskGameCf::getInstance();
    gameCf->startMission(
        0, 0, "abcd", 0);

    CTaskGameEvt* evt = CTaskGameEvt::create(this, mScene);
    mEvt = evt;
    evt->mFlags |= CTaskGameEvt::FLAG_ENABLED;

    if (gMoveHookFlag != 0) {
        CTaskGame_setLoadScreen(1, 1);
        mMoveFunc = &CTaskGame::moveTeardown;
    } else {
        CLibHbm::setHbmActiveFlag(true);

        CTaskGamePic* pic1 = CTaskGamePic::create(this, mScene);
        mStrapPicA = pic1;
        if (CDeviceSC::getLanguage() == 6) {
            mStrapPicA->startFileLoad("menu/jp/tpl/strap_a_ned.tpl");
        } else {
            mStrapPicA->startFileLoad("menu/jp/tpl/strap_a.tpl");
        }

        CTaskGamePic* pic2 = CTaskGamePic::create(this, mScene);
        mStrapPicB = pic2;
        if (CDeviceSC::getLanguage() == 6) {
            mStrapPicB->startFileLoad("menu/jp/tpl/strap_b_ned.tpl");
        } else {
            mStrapPicB->startFileLoad("menu/jp/tpl/strap_b.tpl");
        }

        mMoveFunc = &CTaskGame::moveWaitReady;
    }
}

// Stop the streams, take the scene callback out, and delete the lists and the load screen.
void CTaskGame::Term() {
    mStrapPicA = 0;
    mStrapPicB = 0;
    mMenuTitle = 0;
    CTaskGame_closeStream();
    if ((u32)(mVoiceHandle + 0x10000) != 0xFFFF) {
        CLibCri::stopStream(mVoiceHandle);
        mVoiceHandle = -1;
        mVoiceId = 0;
    }
    mScene->removeRenderCB(this);
    CtrlObjectParam_DestroyWork();
    // Two counters, as in retail.
    u32 i = 0;
    for (; i < 4; i++) {
        cf::CfObjEnumList* obj = mEnumLists[i];
        if (obj != nullptr) {
            // Virtual deleting-dtor dispatch (vt+8, flag 1); the delete
            // expansion supplies the redundant pointer test (two beq).
            delete obj;
            mEnumLists[i] = nullptr;
        }
    }
    if (gLoadScreen != nullptr) {
        gLoadScreen->teardownLayout();
        if (gLoadScreen != nullptr) {
            delete gLoadScreen;
            gLoadScreen = nullptr;
        }
    }
    MpfMapPart::destroyMpfInstance();
    CWalkerSet::releasePoolMemory();
    CLibHbm::setHbmStopFlag(false);
}

void CTaskGame::Draw() {
    this->updateStream();
}
// Ask for another mission. moveStartMission takes it over after the fade.
void CTaskGame::reqMission(u16 titleId, u16 textId, const char* caption, s16 capMode) {
    mReqMapId = titleId;
    mReqMapSub = textId;
    if (caption != nullptr) {
        mReqScriptName = caption;
    } else {
        mReqScriptName = "";
    }
    mReqScriptNameIndex = capMode;
    mFlags.set(2);
    mStartMode = 3;
    if (mEvt != nullptr) {
        mEvt->teardownSeq();
        mEvt->mFlags &= ~CTaskGameEvt::FLAG_ENABLED;
    }
}

void CTaskGame::moveWaitReady() {
    mBootFrames++;
    CTaskGamePic* pic = mStrapPicA;
    if (pic->field_64 != 0) {
        mWaitFrames = 1;
        mMoveFunc = &CTaskGame::moveFadeOut;
    }
}
// Fade the first wrist strap picture in when the waiting time is over.
void CTaskGame::moveFadeOut() {
    mBootFrames++;
    mWaitFrames--;
    if ((s32)mWaitFrames > 0) {
        return;
    }
    mStrapPicA->mRenderActive = 1;
    GamePicShiftTexParams(mStrapPicA, 0,
                          ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
    GamePicShiftTexParams(mStrapPicA,
                          CDeviceVI::getTargetFramerate() >> 1,
                          ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    mScene->startFade(0, ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    mMoveFunc = &CTaskGame::movePrepFade;
}
// Show the first strap picture for five seconds, or go to the title screen when gMoveHookFlag is set.
void CTaskGame::movePrepFade() {
    mBootFrames++;
    if (windowGate() == 0) {
        mWaitFrames = CDeviceVI::getTargetFramerate() * 5;
        mMoveFunc = &CTaskGame::moveFadeTick;
        mStrapPicB->mRenderActive = 0;
        if (gMoveHookFlag != 0) {
            mMoveFunc = &CTaskGame::moveShowTitle;
        } else {
            mStrapPicA->mRenderActive = 1;
        }
    }
}
// First strap picture: a button skips the rest once it has been shown for a second and a half; otherwise the
// second picture follows.
void CTaskGame::moveFadeTick() {
    mBootFrames++;
    if (windowGate() != 0) {
        return;
    }
    mWaitFrames--;
    if ((s32)mWaitFrames > 0) {
        if (mWaitFrames <= CDeviceVI::getTargetFramerate() * 4 - (CDeviceVI::getTargetFramerate() >> 1)) {
            if (padConfirm() != 0) {
                mWaitFrames = CDeviceVI::getTargetFramerate() >> 1;
                GamePicShiftTexParams(mStrapPicA,
                                      CDeviceVI::getTargetFramerate() >> 1,
                                      ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
                CTaskGame_setLoadScreen(1, 1);
                mMoveFunc = &CTaskGame::moveTeardown;
            }
        }
    } else {
        mMoveFunc = &CTaskGame::movePrepDual;
    }
}

// Fade the first strap picture out and the second one in.
void CTaskGame::movePrepDual() {
    mBootFrames++;
    if (windowGate() == 0) {
        mWaitFrames = CDeviceVI::getTargetFramerate() * 5;
        mMoveFunc = &CTaskGame::moveWaitPad;
        mStrapPicA->mRenderActive = 0;
        GamePicShiftTexParams(mStrapPicA, 0,
                              ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
        mStrapPicB->mRenderActive = 1;
        GamePicShiftTexParams(mStrapPicB, 0,
                              ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    }
}
// Second strap picture: a button ends it. Without one both pictures are shown twice.
void CTaskGame::moveWaitPad() {
    mBootFrames++;
    if (windowGate() != 0) {
        return;
    }
    mWaitFrames--;
    if ((s32)mWaitFrames > 0) {
        if (padConfirm() != 0) {
            mWaitFrames = CDeviceVI::getTargetFramerate() >> 1;
            GamePicShiftTexParams(mStrapPicB,
                                  CDeviceVI::getTargetFramerate() >> 1,
                                  ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
            CTaskGame_setLoadScreen(1, 1);
            mMoveFunc = &CTaskGame::moveTeardown;
        }
    } else {
        mStrapLoops++;
        if ((s32)mStrapLoops >= 2) {
            mWaitFrames = CDeviceVI::getTargetFramerate() >> 1;
            GamePicShiftTexParams(mStrapPicB,
                                  CDeviceVI::getTargetFramerate() >> 1,
                                  ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
            CTaskGame_setLoadScreen(1, 1);
            mMoveFunc = &CTaskGame::moveTeardown;
        } else {
            mMoveFunc = &CTaskGame::movePrepFade;
        }
    }
}
// Remove the strap pictures when their fade is over, then go to the title screen or, at the first start, to the
// save data checks.
void CTaskGame::moveTeardown() {
    mBootFrames++;
    if (windowGate() != 0) {
        return;
    }
    mWaitFrames--;
    if ((s32)mWaitFrames > 0) {
        return;
    }
    if (mStrapPicA != 0) {
        GamePicShiftTexParams(mStrapPicA, 0,
                              ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
    }
    if (mStrapPicB != 0) {
        GamePicShiftTexParams(mStrapPicB, 0,
                              ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
    }
    mScene->startFade(0, ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
    if (mStrapPicA != 0) {
        mStrapPicA->SetRemove();
        mStrapPicA = 0;
    }
    if (mStrapPicB != 0) {
        mStrapPicB->SetRemove();
        mStrapPicB = 0;
    }
    if (cf::CTaskGameCf::getInstance() != 0) {
        if (mBootFrames >= CDeviceVI::getTargetFramerate() * 8) {
            if (gMoveHookFlag != 0) {
                mMoveFunc = &CTaskGame::moveShowTitle;
            } else {
                mMoveFunc = &CTaskGame::moveNandReset;
            }
        }
    }
}
// Start the save data checks with the HOME menu locked.
void CTaskGame::moveNandReset() {
    CWorkSystem::setSaveLoadInvalidReset(true);
    CLibHbm::setHbmActiveFlag(false);
    CLibHbm::setHbmStopFlag(true);
    CDeviceFile::setDriveCheck(0);
    mFlags.set(0x200000);
    mFlags.reset(0x19FCF00);
    NandResetMode(0);
    if (NandQueueReset(&CTaskGame_nandCallback) != 0) {
        mFlags.set(0x100);
        mMoveFunc = &CTaskGame::moveSelectErrWin;
    } else {
        mFlags.set(0x2000);
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Result of the reset: go on, or show the error window that fits unkFC.
void CTaskGame::moveSelectErrWin() {
    if (!mFlags.test(0x100)) {
        if (!mFlags.test(0x400)) {
            if (mFlags.test(0x8000)) {
                mFlags.set(0x12000);
                int code = 0x5F;
                u32 fc = unkFC;
                if ((s32)fc == 2) {
                    code = 0x60;
                } else if ((s32)fc == 3) {
                    code = 0x61;
                }
                ErrWin_Create(this, mScene, code, 4);
                CWorkSystem::setSaveLoadInvalidReset(false);
                mMoveFunc = &CTaskGame::moveClrErrWin;
            } else {
                mMoveFunc = &CTaskGame::moveNandChkBA0;
            }
        } else {
            mMoveFunc = &CTaskGame::moveNandChkCCC;
        }
    }
}
// Error window closed: check again.
void CTaskGame::moveClrErrWin() {
    if (sErrMesWinActiveFlag == 0) {
        CWorkSystem::setSaveLoadInvalidReset(true);
        mFlags.reset(0x1A000);
        mMoveFunc = &CTaskGame::moveNandChkFc;
        mErrWinSelect = -1;
    }
}
// Queue the first repair step for the file unkFC (after error 0x5F to 0x61).
void CTaskGame::moveNandChkFc() {
    mFlags.reset(0x80100);
    if (NandQueueChkFc(unkFC, &CTaskGame_nandCallback) != 0) {
        mFlags.set(0x100);
        mMoveFunc = &CTaskGame::moveErrWin56;
    } else {
        mFlags.set(0x2000);
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Result of the check: go on, or show error window 0x56.
void CTaskGame::moveErrWin56() {
    if (mFlags.test(0x100)) {
        return;
    }
    if (!mFlags.test(0x80000)) {
        // The shorter branch stands last, as in retail.
        mFlags.set(0x2000);
        ErrWin_Create(this, mScene, 0x56, 3);
        CWorkSystem::setSaveLoadInvalidReset(false);
        mMoveFunc = &CTaskGame::moveClrErrWin2;
    } else {
        mMoveFunc = &CTaskGame::moveNandChk860;
    }
}
// Queue the second repair step.
void CTaskGame::moveNandChk860() {
    mFlags.reset(0x100100);
    if (NandQueueChk860(unkFC, &CTaskGame_nandCallback) != 0) {
        mFlags.set(0x100);
        mMoveFunc = &CTaskGame::moveErrWin56b;
    } else {
        mFlags.set(0x2000);
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Result: start again from the reset, or show error window 0x56.
void CTaskGame::moveErrWin56b() {
    if (mFlags.test(0x100)) {
        return;
    }
    if (!mFlags.test(0x100000)) {
        CScnNw4r* scene = mScene;
        mFlags.set(0x2000);
        ErrWin_Create(this, scene, 0x56, 3);
        CWorkSystem::setSaveLoadInvalidReset(false);
        mMoveFunc = &CTaskGame::moveClrErrWin2;
    } else {
        mMoveFunc = &CTaskGame::moveNandReset;
    }
}

// Queue the check that is made when no save data was found.
void CTaskGame::moveNandChkBA0() {
    mFlags.reset(0x60300);
    if (NandQueueChkBA0(&CTaskGame_nandCallback) != 0) {
        mFlags.set(0x100);
        mMoveFunc = &CTaskGame::moveErrWin54;
    } else {
        mFlags.set(0x2000);
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Result: go on, or show error window 0x54 or 0x55.
void CTaskGame::moveErrWin54() {
    if (mFlags.test(0x100)) {
        return;
    }
    if (!mFlags.test(0x200)) {
        mFlags.set(0x2000);
        if (mFlags.test(0x20000)) {
            ErrWin_Create(this, mScene, 0x54, 3);
            CWorkSystem::setSaveLoadInvalidReset(false);
        } else {
            ErrWin_Create(this, mScene, 0x55, 3);
            CWorkSystem::setSaveLoadInvalidReset(false);
        }
        mMoveFunc = &CTaskGame::moveClrErrWin2;
    } else {
        mMoveFunc = &CTaskGame::moveNandChk690;
    }
}
// Queue the next step after that check.
void CTaskGame::moveNandChk690() {
    mFlags.reset(0x900);
    if (NandQueueChk690(&CTaskGame_nandCallback) != 0) {
        mFlags.set(0x100);
        mMoveFunc = &CTaskGame::moveErrWin56c;
    } else {
        mFlags.set(0x2000);
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Result: go on, or show error window 0x56.
void CTaskGame::moveErrWin56c() {
    if (mFlags.test(0x100)) {
        return;
    }
    if (!mFlags.test(0x800)) {
        CScnNw4r* scene = mScene;
        mFlags.set(0x2000);
        ErrWin_Create(this, scene, 0x56, 3);
        CWorkSystem::setSaveLoadInvalidReset(false);
        mMoveFunc = &CTaskGame::moveClrErrWin2;
    } else {
        mMoveFunc = &CTaskGame::moveNandChkCCC;
    }
}
// Queue the check that follows once the save data is there.
void CTaskGame::moveNandChkCCC() {
    mFlags.reset(0x800100);
    if (NandQueueChkCCC(&CTaskGame_nandCallback) != 0) {
        mFlags.set(0x100);
        mMoveFunc = &CTaskGame::moveHook8M;
    } else {
        mFlags.set(0x2000);
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Result: queue the last step, or go to the title screen.
void CTaskGame::moveHook8M() {
    if (mFlags.test(0x100)) {
        return;
    }
    if (!mFlags.test(0x800000)) {
        mMoveFunc = &CTaskGame::moveNandChk5CC;
    } else {
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Queue the last step.
void CTaskGame::moveNandChk5CC() {
    mFlags.reset(0x1000100);
    if (NandQueueChk5CC(&CTaskGame_nandCallback) != 0) {
        mFlags.set(0x100);
        mMoveFunc = &CTaskGame::moveHook24;
    } else {
        mFlags.set(0x2000);
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Both results lead to the title screen; without the flag the error flag is set too.
void CTaskGame::moveHook24() {
    if (mFlags.test(0x100)) {
        return;
    }
    if (!mFlags.test(0x01000000)) {
        mFlags.set(0x2000);
        mMoveFunc = &CTaskGame::moveShowTitle;
    } else {
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Error window closed: go to the title screen.
void CTaskGame::moveClrErrWin2() {
    if (sErrMesWinActiveFlag == 0) {
        CWorkSystem::setSaveLoadInvalidReset(true);
        mMoveFunc = &CTaskGame::moveShowTitle;
    }
}
// Create the title menu once the strap pictures and the load screen are gone.
void CTaskGame::moveShowTitle() {
    CWorkSystem::setSaveLoadInvalidReset(false);
    CLibHbm::setHbmStopFlag(false);
    CLibHbm::setHbmActiveFlag(false);
    CDeviceFile::setDriveCheck(1);
    mFlags.reset(0x200000);
    gMoveHookFlag = 1;
    if (windowGate() == 0) {
        if (mStrapPicA != 0) {
            mStrapPicA->SetRemove();
            mStrapPicA = 0;
        }
        if (mStrapPicB != 0) {
            mStrapPicB->SetRemove();
            mStrapPicB = 0;
        }
        CTaskGame_deleteLoad();
        if (mMenuTitle != 0) {
            mMenuTitle->SetRemove();
        }
        mMenuTitle = CMenuTitle::create(this, mScene, this);
        if (mEvt != nullptr) {
            mEvt->clearSeqState();
        }
        mWaitFrames = 0;
        mMoveFunc = &CTaskGame::moveTitleTick;
    }
}
// Title screen: start its music, and leave when the menu has a selection.
void CTaskGame::moveTitleTick() {
    mFlags.set(0x400000);
    if (windowGate() == 0) {
        if (mReqMapId == 0 && CTaskGame_isStreamOpen() == 0 && EvtSeqGetStateBit10() != 0) {
            CTaskGame_openStream(0, "snd/adx/e02_loop.adx", 1.0f, mScene->getBaseHandle(), 0, 1, 0);
        }
        if (mEvt != nullptr) {
            mEvt->clearSeqState();
        }
        if (mFlags.test(0x1000)) {
            s32 f4 = mTitleSelect;
            mFlags.reset(0x1000);
            if (f4 == 0) {
                if (mMenuTitle != 0) {
                    mMenuTitle->SetRemove();
                    mMenuTitle = 0;
                }
            } else if (f4 == 1) {
                CUICfManager::openSaveMenu();
                mWasFadeSettled = static_cast<u8>(mScene->isFadeSettled());
            } else if (f4 == 2) {
                CUICfManager::queueOptionMenu(0);
                mWasFadeSettled = static_cast<u8>(mScene->isFadeSettled());
            }
            mScene->startFade(CDeviceVI::getTargetFramerate() >> 1,
                             ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
            mMoveFunc = &CTaskGame::moveLoadCaption;
        } else {
            if (mMenuTitle != 0) {
                mMenuTitle->setInputLock(0);
            }
        }
    }
}
// After the fade: start the game, or open the load or the option menu.
void CTaskGame::moveLoadCaption() {
    if (mScene->isFadeIdle() != 0) {
        if (mTitleSelect == 0) {
            reqMission(0, 0, "", 0);
            mMoveFunc = &CTaskGame::moveExitFade;
        } else if (mTitleSelect == 1) {
            if (mMenuTitle != 0) {
                mMenuTitle->setInputEnable(0);
            }
            mMoveFunc = &CTaskGame::moveAfterSave;
        } else if (mTitleSelect == 2) {
            if (mMenuTitle != 0) {
                mMenuTitle->setInputEnable(0);
            }
            mMoveFunc = &CTaskGame::moveAfterOpt;
        }
    }
}
// Load menu closed: fade back to the title screen.
void CTaskGame::moveAfterSave() {
    if (windowGate() != 0) {
        return;
    }
    if (CMenuSave::isCreated() != 0) {
        return;
    }
    mMoveFunc = &CTaskGame::moveTitleTick;
    if (mWasFadeSettled != 0) {
        mScene->startFade(0, ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
    } else {
        mScene->startFade(CDeviceVI::getTargetFramerate() >> 1,
                         ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    }
    mWasFadeSettled = 0;
    if (mMenuTitle != 0) {
        mMenuTitle->setInputEnable(1);
    }
    mFlags.reset(0x1000);
}
// Option menu closed: fade back to the title screen.
void CTaskGame::moveAfterOpt() {
    if (windowGate() != 0) {
        return;
    }
    if (CMenuOption::isCreated() != 0) {
        return;
    }
    mMoveFunc = &CTaskGame::moveTitleTick;
    if (mWasFadeSettled != 0) {
        mScene->startFade(0, ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
    } else {
        mScene->startFade(CDeviceVI::getTargetFramerate() >> 1,
                         ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    }
    mWasFadeSettled = 0;
    if (mMenuTitle != 0) {
        mMenuTitle->setInputEnable(1);
    }
    mFlags.reset(0x1000);
}
// Leave the title screen or the mission: remove what is on screen and fade out.
void CTaskGame::moveExitFade() {
    if (mStrapPicA != 0) {
        mStrapPicA->SetRemove();
        mStrapPicA = 0;
    }
    if (mStrapPicB != 0) {
        mStrapPicB->SetRemove();
        mStrapPicB = 0;
    }
    if (mMenuTitle != 0) {
        mMenuTitle->SetRemove();
        mMenuTitle = 0;
    }
    EffCtl_StoreFlagAndParams(1, 0);
    if (cf::CTaskGameCf::getInstance() != nullptr) {
        mFlags.set(0x8);
        cf::CTaskGameCf::getInstance()->reqExit();
        mMoveFunc = &CTaskGame::moveSetCaption;
    } else {
        mWaitFrames = CDeviceVI::getTargetFramerate() >> 1;
        CTaskGame_fadeStream(CDeviceVI::getTargetFramerate() >> 1, 0.0f);
        mScene->startFade(CDeviceVI::getTargetFramerate() >> 1,
                         ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f));
        mMoveFunc = &CTaskGame::moveStartMission;
    }
}
// After the fade: take over the requested mission and create its task.
void CTaskGame::moveStartMission() {
    if (mScene->isFadeIdle() == 0) {
        return;
    }
    CTaskGame_closeStream();
    mFlags.reset(0x2);
    mFlags.set(0x4);
    if ((int)mStartMode == 3) {
        mMapId = mReqMapId;
        mMapSub = mReqMapSub;
        mScriptName = mReqScriptName.c_str();
        mScriptNameIndex = mReqScriptNameIndex;

        // Caption: "<script>_[0]<index>", or the zero-padded ids without a script.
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
    CLibHbm::setHbmActiveFlag(false);
    cf::CTaskGameCf::create(this, 0);
    gmPauseFlags |= 0x10000000;
    if ((int)mStartMode == 1) {
        cf::CTaskGameCf::getInstance()->startMode1New();
    } else if ((int)mStartMode == 2) {
        cf::CTaskGameCf::getInstance()->startMode2Con();
    } else if ((int)mStartMode == 3) {
        cf::CTaskGameCf::getInstance()->startMission(mMapId, mMapSub, mScriptName.c_str(), mScriptNameIndex);
    }
    mMoveFunc = &CTaskGame::moveReqExit;
}
// While the mission runs: end it on a reset or when another mission is requested.
void CTaskGame::moveReqExit() {
    if (CTaskGame::isFlag01Set() || mFlags.test(0x2)) {
        mFlags.set(0x8);
        cf::CTaskGameCf::getInstance()->reqExit();
        if (mFlags.test(0x2)) {
            cf::CTaskGameCf* inst = cf::CTaskGameCf::getInstance();
            inst->mFlags |= 0x4;
        }
        mMoveFunc = &CTaskGame::moveSetCaption;
    }
}
// Wait for the mission task to end, then start the next one or go back to the title screen.
void CTaskGame::moveSetCaption() {
    if (cf::CTaskGameCf::getInstance() != nullptr) {
        if ((cf::CTaskGameCf::getInstance()->mFlags & 0x2) == 0) {
            return;
        }
        cf::CTaskGameCf* inst = cf::CTaskGameCf::getInstance();
        inst->SetRemove();
    }
    mMissionName = "";
    mFlags.reset(0xC);
    if (mFlags.test(0x2)) {
        mMoveFunc = &CTaskGame::moveExitFade;
    } else {
        mMoveFunc = &CTaskGame::moveResetFx;
    }
}
// Clear effects, selection and objects after the last mission.
void CTaskGame::moveResetFx() {
    if (getEffectTask() != 0) {
        getEffectTask();
        noopGameEffTask();
    }
    Selector_GetInstance()->resetState();
    ::getInstance()->termManager();
    mMoveFunc = &CTaskGame::moveIdle;
    mFlags.set(0x10);
}
void CTaskGame::moveIdle() {}
void CTaskGame_offerLoadCap() {
    if (getSaveLoadOp() == 2) {
        CTaskGame* taskGame = CTaskGame::getInstance();
        taskGame->reqMission(0, 0, "acbd", 1);
    }
}
bool CTaskGame::isFlag01Set() {
    extern CTaskGame* gTaskGameInstance;
    if (gTaskGameInstance == nullptr) return 1;
    return gTaskGameInstance->mFlags.bit(0);
}
// Retail CTaskGame::setInitFlag: set the mFlags bit 0x1.
void CTaskGame::setInitFlag() {
    mFlags.set(1);
}

// End the current mission.
void CTaskGame::requestGameExit() {
    mFlags.set(8);
    if (cf::CTaskGameCf::getInstance() != nullptr) {
        // Two separate calls of the getter, as in retail.
        cf::CTaskGameCf::getInstance()->reqExit();
    }
    mMoveFunc = &CTaskGame::moveSetCaption;
}
// Whether the game leaves the current step: a reset, or another mission was requested. Ends the mission task then.
u32 CTaskGame::windowGate() {
    if (CTaskGame::isFlag01Set() != 0) {
        if (mEvt != nullptr) {
            mEvt->teardownSeq();
            mEvt->mFlags &= ~CTaskGameEvt::FLAG_ENABLED;
        }
        if (cf::CTaskGameCf::getInstance() != 0) {
            cf::CTaskGameCf::getInstance()->reqExit();
        }
        mMoveFunc = &CTaskGame::moveSetCaption;
        return 1;
    }
    if (mFlags.test(0x2)) {
        if (mEvt != nullptr) {
            mEvt->teardownSeq();
            mEvt->mFlags &= ~CTaskGameEvt::FLAG_ENABLED;
        }
        mMoveFunc = &CTaskGame::moveExitFade;
        return 1;
    }
    return 0;
}

int CTaskGame_hasLoadScreen() {
    return gLoadScreen != 0;
}
// Stop and delete the load screen.
void CTaskGame_deleteLoad() {
    if (gLoadScreen != nullptr) {
        gLoadStep = 0;
        gLoadScreen->teardownLayout();
        // Virtual deleting-dtor dispatch (vt+8, flag 1); the delete expansion
        // supplies the redundant pointer test (two beq).
        if (gLoadScreen != nullptr) {
            delete gLoadScreen;
            gLoadScreen = nullptr;
        }
    }
}

// Before the scene is drawn: steps of the load screen, and the battery warning.
void CTaskGame::cbRenderBefore(CScn* scene) {
    CView::getCurrentView();   // retail bl getCurrentView__5CViewFv, result unused
    if (cf::CfGameManager::isManagerInitialized() == 0) {
        return;
    }

    if (CLibHbm::isHbmActive() == 0) {

    // ===== Hbm disabled: loading-screen state machine =====
    if (gLoadScreen != 0) {
        gLoadScreen->field_29 = (gCSaveLoadInstance == nullptr);
        if (gLoadStep == 0 && gLoadScreen->isLoaded() != 0) {
            gLoadStep++;
            gLoadScreen->startFadeInStep();
        } else if (gLoadStep == 1 && gLoadScreen->isAnimSettled() != 0) {
            if (scene->getFadeColor()->a < 0.9f) {
                gLoadStep++;
                gLoadScreen->startRetryStep();
            }
        } else if (gLoadStep == 2 && gLoadScreen->isAnimSettled() != 0) {
            gLoadStep++;
        } else if (gLoadStep == 3) {
            gLoadScreen->teardownLayout();
            gLoadStep++;
        } else if (gLoadStep == 4) {
            if (gLoadScreen != 0) {
                delete gLoadScreen;
                gLoadScreen = 0;
            }
        }
        this->mBlackFrames = 0;
    } else {
        // ===== D1C == 0: frame-counter / idle-pose gate =====
        if (scene->isFadeOutDone() != 0) {
            if (gmGameFlags & 0xafa40000) {
                this->mBlackFrames = 0;
            }
            this->mBlackFrames++;
            if (!(gmPauseFlags & 0x01000000) && !(gmGameFlags & 0xafa40000)) {
                if (this->mBlackFrames > 0x1e) {
                    if (scene->getFadeColor()->r == scene->getFadeColor()->g &&
                        scene->getFadeColor()->g == scene->getFadeColor()->b &&
                        scene->getFadeColor()->r == 0.0f) {
                        gLoadIdleCounter = 1;
                    }
                }
            }
        } else {
            this->mBlackFrames = 0;
        }
    }
    }
    // ===== loading-screen draw gate =====
    if (gLoadScreen != 0 && gLoadStep <= 2) {
        if (CLibHbm::isHbmActive() == 0 && cf::CfGameManager::isSceneLoading() == 0) {
            if (CGame::getInstance() == nullptr ||
                !CGame::getInstance()->isStopped()) {
                gLoadScreen->updateLayout();
            }
        }
        // Camera at idle pose with non-origin x -> skip the draw.
        if (scene->getFadeColor()->r == scene->getFadeColor()->g &&
            scene->getFadeColor()->g == scene->getFadeColor()->b &&
            scene->getFadeColor()->r != 0.0f) {
            goto L_8004316C;
        }
        if (EvtSeqGetStateBit10() != 0) {
            goto L_8004316C;
        }
        if (CMenuGCItem::isCreated() != 0) {
            goto L_8004316C;
        }
        {
            nw4r::lyt::DrawInfo drawInfo;
            SetWideLocAdjust(&drawInfo);
            gLoadScreen->drawIfVisible(&drawInfo);
            gLoadIdleCounter = 1;
        }
    }

L_8004316C:
    // ===== battery timer upkeep =====
    if (CLibHbm::isHbmActive() == 0) {
        if ((int)cf::CfPadTask::getWiimoteBattery() == 1 && (gmGameFlags & 0x02040000) == 0) {
            gLoadTimeoutCounter++;
            if (gLoadTimeoutCounter >= CDeviceVI::getTargetFramerate() * 0x258) {
                gLoadDelayCounter = CDeviceVI::getTargetFramerate() * 0xa;
                gLoadTimeoutCounter = 0;
            }
        }
        if (gLoadDelayCounter > 0) {
            gLoadDelayCounter--;
        }
        if ((int)cf::CfPadTask::getWiimoteBattery() > 1) {
            gLoadDelayCounter = 0;
        }
    }

    // ===== battery show/hide/create/delete =====
    if ((int)cf::CfPadTask::getWiimoteBattery() != 1) {
        goto L_800434CC;
    }
    if (gLoadIdleCounter > 0 || gLoadScreen != 0 || gLoadDelayCounter != 0) {
        goto L_8004321C;
    }
    goto L_800434CC;

L_8004321C:
    {
        bool flag = false;
        if (gLoadScreen == 0 && gLoadDelayCounter == 0) {
            if (scene->isFadeOutDone() == 0) {
                if (gBatteryDisplay != 0) {
                    gBatteryDisplay->releaseLayout();
                }
                if (gBatteryDisplay != 0) {
                    delete gBatteryDisplay;
                    gBatteryDisplay = 0;
                }
                flag = true;
            } else {
                if (gLoadStep >= 3 && gLoadScreen != 0) {
                    if (gBatteryDisplay != 0) {
                        gBatteryDisplay->releaseLayout();
                    }
                    if (gBatteryDisplay != 0) {
                        delete gBatteryDisplay;
                        gBatteryDisplay = 0;
                    }
                    flag = true;
                }
            }
        }
        if (gLoadDelayCounter == 0 && gLoadScreen == 0) {
            u32 fps3 = CDeviceVI::getTargetFramerate() * 3;
            gLoadIdleCounter++;
            if (gLoadIdleCounter >= fps3 || CMainMenu_IsOpen() != 0 || CMenuArtsSelect_isCreated() != 0) {
                gLoadIdleCounter = 0;
                if (gBatteryDisplay != 0) {
                    gBatteryDisplay->releaseLayout();
                    if (gBatteryDisplay != 0) {
                        delete gBatteryDisplay;
                        gBatteryDisplay = 0;
                    }
                    flag = true;
                }
            }
        }
        if (gBatteryDisplay != 0) {
            gBatteryDisplay->setBatteryLevel((u8)cf::CfPadTask::getWiimoteBattery());
            if (CLibHbm::isHbmActive() == 0 && cf::CfGameManager::isSceneLoading() == 0) {
                if (CGame::getInstance() == nullptr ||
                    !CGame::getInstance()->isStopped()) {
                    gBatteryDisplay->updateLayout();
                }
            }
            gBatteryDisplay->mLayoutReady = (gCSaveLoadInstance == nullptr);
            // Camera at idle pose with non-origin x -> D34-gated draw.
            if (scene->getFadeColor()->r == scene->getFadeColor()->g &&
                scene->getFadeColor()->g == scene->getFadeColor()->b &&
                scene->getFadeColor()->r != 0.0f) {
                goto L_80043454;
            }
            if (EvtSeqGetStateBit10() != 0) {
                goto L_80043454;
            }
            if (CMenuGCItem::isCreated() != 0) {
                goto L_80043454;
            }
            goto L_80043460;
L_80043454:
            if (gLoadDelayCounter == 0) {
                goto L_80043514;
            }
L_80043460:
            {
                nw4r::lyt::DrawInfo drawInfo;
                SetWideLocAdjust(&drawInfo);
                gBatteryDisplay->drawBattery(&drawInfo);
            }
            goto L_80043514;
        } else {
            // Create battery widget when idle pose + no delete flag this frame.
            if ((gmPauseFlags & 0x01000000) == 0 && flag == 0) {
                CBattery* battery = new (CWorkThreadSystem::getWorkMem()) CBattery(0);
                gBatteryDisplay = battery;
                battery->loadBatteryArchive();
            }
            goto L_80043514;
        }
    }

L_800434CC:
    if (gLoadDelayCounter != 0) {
        goto L_80043514;
    }
    if (gBatteryDisplay != 0) {
        gBatteryDisplay->releaseLayout();
        if (gBatteryDisplay != 0) {
            delete gBatteryDisplay;
            gBatteryDisplay = 0;
        }
    }

L_80043514:
    return;
}
// IWorkEvent::OnFileEvent override (li r3,0; blr). The compiler emits the
// this-adjusting thunk @84@OnFileEvent__9CTaskGameFP10CEventFile at the end of the TU.
bool CTaskGame::OnFileEvent(CEventFile* pEventFile) { return false; }
// Show (a != 0) or remove the load screen. b != 0 puts it at the end of MEM1; while gmPauseFlags has 0x1000000
// only such calls count.
void CTaskGame_setLoadScreen(int a, int b) {
    CTaskGame* game = gTaskGameInstance;
    if (game == nullptr) {
        return;
    }
    if (game->mScene == nullptr) {
        return;
    }
    if ((gmPauseFlags & 0x01000000) != 0 && b == 0) {
        return;
    }
    if (a != 0) {
        if (gLoadScreen == nullptr) {
            if (b == 0) {
                mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
                gLoadScreen = new (handle) CLoad(0);
            } else {
                mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM1();
                gLoadScreen = new (handle, -0x20) CLoad(0);
            }
            gLoadScreen->beginFileRequest();
            gLoadStep = 0;
        }
    } else {
        // Teardown path.
        if (gLoadScreen != nullptr) {
            gLoadScreen->teardownLayout();
            // stop may already have released it.
            if (gLoadScreen != nullptr) {
                delete gLoadScreen;
                gLoadScreen = nullptr;
            }
        }
    }
}

// Every frame: close streams that ended, end the ducking of the music, pause the stream during loading, and
// start the voice that waits in mVoiceReq.
void CTaskGame::updateStream() {
    if ((u32)(mStreamHandle + 0x10000) != 0xFFFF) {
        if (CLibCri::isStreamActive(mStreamHandle) == 0) {
            CTaskGame_closeStream();
        } else {
            if (cf::CfGameManager::isManagerInitialized() != 0) {
                if (mFlags.test(0x80)) {
                    mDuckFrames--;
                    if (mDuckFrames <= 0) {
                        MenuSnd_EndDuck();
                        mFlags.reset(0x80);
                    }
                }
            }
        }
    }
    if ((u32)(mVoiceHandle + 0x10000) != 0xFFFF) {
        if (CLibCri::isStreamActive(mVoiceHandle) == 0) {
            mVoiceHandle = -1;
            mVoiceId = 0;
        }
    }
    if (CTaskGame_isStreamOpen() != 0) {
        if (cf::CfGameManager::isManagerInitialized() != 0) {
            if (!gTaskGameInstance->mFlags.test(0x40)) {
                // The operands are evaluated from right to left.
                CLibCri::setStreamPause(mStreamHandle,
                                          (cf::CfGameManager::isSceneLoading() | EvtSeqGetStateBit19()) != 0);
            }
        }
    }
    if (mVoiceReq.mVoiceNo != 0) {
        if (CTaskGame_playVoice(mVoiceReq.mVoiceIndex, mVoiceReq.mVoiceNo,
                                 mVoiceReq.mVolume,
                                 static_cast<u32>(mVoiceReq.mHeap),
                                 mVoiceReq.mPriority, mVoiceReq.mKeepOnPause) != 0) {
            mVoiceReq.set(0, 1.0f, -1, 2, 0, 0, 0);
        }
    }
    if (mScene == 0) {
        CLibHbm::setHbmStopFlag(false);
    }
}

CTaskGame* CTaskGame::create(CView* pView, CWorkThread* pThread, int initFlag){
    mtl::ALLOC_HANDLE handle = CWorkThreadSystem::getWorkMem();
    CTaskGame* taskGame = new (handle) CTaskGame(pView, pThread, initFlag);
    //Register CTaskGame under the root game process
    CProcess* gameProcess = CTaskManager::GetRootProcGame();
    taskGame->Regist(gameProcess, false);
    return taskGame;
}
// Take a free enumeration list; null when all four are in use.
cf::CfObjEnumList* CTaskGame::allocEnumList() {
    CTaskGame* game = gTaskGameInstance;
    for (u32 i = 0; i < 4; i++) {
        if (game->mEnumListBusy[i] == 0) {
            game->mEnumListBusy[i] = 1;
            // Read again from the instance, as in retail.
            return gTaskGameInstance->mEnumLists[i];
        }
    }
    return nullptr;
}
// Give a list back.
void CTaskGame::freeEnumList(cf::CfObjEnumList* list) {
    if (list == 0) return;
    CTaskGame* game = gTaskGameInstance;
    for (u32 i = 0; i < 4; i++) {
        if (game->mEnumLists[i] == list) {
            game->mEnumListBusy[i] = 0;
            return;
        }
    }
}
// IGameException override; reached through the @92@ thunk.
bool CTaskGame::gameExceptionCB(u32 exceptionCode) { return true; }
void CTaskGame::setFlag200(u32 a, u32 b) {
    mFlags.reset(0x100);
    mFlags.set(0x200, a);
    if (a == 0) {
        if (b == 1) {
            mFlags.set(0x20000);
        } else if (b == 2) {
            mFlags.set(0x40000);
        }
    }
}
void CTaskGame::setFlag400(u32 a, u32 b, u32 c) {
    mFlags.reset(0x100);
    mFlags.set(0x400, a);
    if (a == 0) {
        if (b == 0) {
            mFlags.set(0x4000);
        } else if (b == 5 || b == 3) {
            unkFC = c;
            mFlags.set(0x8000);
        }
    }
}

void CTaskGame::setNandFlag80000(u32 a, u32 b, u32 c) {
    mFlags.reset(0x100);
    mFlags.set(0x80000, a);
    unkFC = c;
}
void CTaskGame::setNandFlag800(u32 a, u32 b, u32 c) {
    mFlags.reset(0x100);
    mFlags.set(0x800, a);
    unkFC = c;
}
void CTaskGame::setFlag100000(u32 a, u32 b, u32 c) {
    mFlags.reset(0x100);
    mFlags.set(0x100000, a);
    unkFC = c;
}
void CTaskGame::setFlag800000(int enabled) {
    mFlags.reset(0x100);
    mFlags.set(0x800000, enabled);
}
void CTaskGame::setFlag1000000(u32 enabled) {
    mFlags.reset(0x100);
    mFlags.set(0x1000000, enabled);
}
// Result of a NAND job, passed on by its number.
void CTaskGame_nandCallback(u32 mode, u32 a, u32 b, u32 c) {
    CTaskGame* inst = gTaskGameInstance;
    if (inst == nullptr) {
        return;
    }
    if (mode == 0x10) {
        return inst->setFlag200(b, c);
    }
    if (mode == 0x8) {
        return inst->setFlag400(b, c, a);
    }
    if (mode == 0xB) {
        return inst->setNandFlag800(b, c, a);
    }
    if (mode == 0xC) {
        return inst->setFlag100000(b, c, a);
    }
    if (mode == 0x6) {
        return inst->setNandFlag80000(b, c, a);
    }
    if (mode == 0x9) {
        return inst->setFlag800000(b);
    }
    if (mode == 0xD) {
        return inst->setFlag1000000(b);
    }
}
void CTaskGame_callCGameInit() {
    CGame::initGameState();
}
// Whether a button was pressed: any except HOME and the ones a classic controller adds.
int CTaskGame::padConfirm() {
    CPad* pad = cf::CfGameManager::getCurrentPad();
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 pressed = pad->mPressedButtonFlags;
        u32 v = (pressed & 0x1FE00000) | (pressed & 0xF);
        return v != 0;
    }
    return (pad->mPressedButtonFlags & 0x1eff) != 0;
}
// Defined after CTaskGame::isMoveHook so MWCC keeps the real call/tail-branch instead
// of inlining the helper body.
s32 CTaskGame::isMoveFuncActive() {
    if (gTaskGameInstance == nullptr) {
        return 0;
    }
    return gTaskGameInstance->isMoveHook();
}
// Whether the title screen is running.
s32 CTaskGame::isMoveHook() {
    return isMoveFunc(&CTaskGame::moveTitleTick);
}

void CTaskGame::onTitleMenuSelect(int value) {
    if (mFlags.test(0x2000) && value == 1) {
        return;
    }
    CMenuTitle* object = mMenuTitle;
    mTitleSelect = static_cast<u32>(value);
    mFlags.set(0x1000);
    if (object != nullptr) {
        object->setInputLock(1);
    }
}
void CTaskGame::onErrMesWinSelect(int sel) {
    mErrWinSelect = sel;
}
// Open a music or voice stream, unless one of higher priority plays.
void CTaskGame_openStream(u32 a1, const char* path, float volume, u32 a3, u32 a4, u32 a5, u32 a6) {
    if (gTaskGameInstance == 0) {
        return;
    }
    if (CTaskGame_isStreamOpen() != 0) {
        if ((s32)gTaskGameInstance->mStreamPriority < (s32)a4) {
            return;
        }
    }
    int found = 0;
    const char* ext = ml::CPathUtil::getFileExtPtr(path);
    if (ext == 0) {
        return;
    }
    if (CWorkSystemPack::hasPackFile(ext) != 0) {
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
    CTaskGame_closeStream();
    if ((a3 + 0x10000) == 0xFFFF) {
        a3 = gmScene->getBaseHandle();
    }
    ml::FixStr<256> filename(false);
    filename.mLength = static_cast<int>(strlen(path));
    strcpy(filename.mString, path);
    if (found == 0) {
        CDeviceFile::substLangPath(filename.mString);
    }
    gTaskGameInstance->mStreamHandle = CLibCri::dispatchFilePlayback(filename.mString, a3, a1);
    {
        CTaskGame* inst = gTaskGameInstance;
        if (a5 != 0) {
            inst->mFlags.set(0x40);
        } else {
            inst->mFlags.reset(0x40);
        }
    }
    {
        CTaskGame* inst = gTaskGameInstance;
        if (a6 != 0) {
            inst->mFlags.set(0x80);
        } else {
            inst->mFlags.reset(0x80);
        }
    }
    if (CTaskGame_isStreamOpen() == 0) {
        CTaskGame_closeStream();
        return;
    }
    gTaskGameInstance->mStreamPath = path;
    gTaskGameInstance->mStreamPriority = a4;
    if (cf::CfGameManager::isManagerInitialized() != 0) {
        if (!gTaskGameInstance->mFlags.test(0x40)) {
            CLibCri::setStreamPause(gTaskGameInstance->mStreamHandle, cf::CfGameManager::isSceneLoading());
        }
        if (gTaskGameInstance->mFlags.test(0x80)) {
            MenuSnd_StartDuck();
            gTaskGameInstance->mDuckFrames = static_cast<s16>(a6);
        }
    }
    CTaskGame_setStreamVol(volume);
}
// Play a voice file. When a stream is open it is played beside it; when a second voice already plays, the
// request waits in mVoiceReq.
int CTaskGame_playVoice(u32 a, u32 b, float f, u32 c, u32 d, u32 e) {
    if (gTaskGameInstance == 0) {
        return 0;
    }
    ml::FixStr<32> filename;
    if (formatVoiceFilePath(filename.mString, a, b) == 0) {
        return 0;
    }
    if ((s32)gTaskGameInstance->mStreamVoiceId == (s32)a || (s32)gTaskGameInstance->mVoiceId == (s32)a) {
        if ((s32)gTaskGameInstance->mStreamVoiceId == (s32)a) {
            CTaskGame_closeStream();
        } else if ((u32)(gTaskGameInstance->mVoiceHandle + 0x10000) != 0xFFFF) {
            CLibCri::stopStream(gTaskGameInstance->mVoiceHandle);
            gTaskGameInstance->mVoiceHandle = -1;
            gTaskGameInstance->mVoiceId = 0;
        }
    }
    if (CTaskGame_isStreamOpen() != 0) {
        // The case of a voice that already plays stands last, as in retail.
        if ((u32)(gTaskGameInstance->mVoiceHandle + 0x10000) == 0xFFFF) {
            if ((c + 0x10000) == 0xFFFF) {
                c = static_cast<u32>(mtl::MemManager::getHandleMEM2());
            }
            u32 budget = static_cast<u32>(CLibCri::calcStreamBufferSize(1)) + 0x800;
            if (mtl::MemManager::getMaxAllocSize(c) < budget) {
                c = static_cast<u32>(mtl::MemManager::getHandleMEM1());
            }
            gTaskGameInstance->mVoiceHandle = CLibCri::dispatchFilePlayback(filename.mString, c, 0);
            if ((u32)(gTaskGameInstance->mVoiceHandle + 0x10000) != 0xFFFF) {
                gTaskGameInstance->mVoiceId = a;
                return 1;
            }
        } else {
            gTaskGameInstance->mVoiceReq.set(0, f, static_cast<int>(c), d, e, a, b);
        }
        return 0;
    }
    CTaskGame_openStream(0, filename.mString, f, c, d, e, 0);
    if (CTaskGame_isStreamOpen() != 0) {
        gTaskGameInstance->mStreamVoiceId = a;
        return 1;
    }
    return 0;
}

// gate (CTaskGame_isStreamOpen) is open, forward (mStreamHandle handle, volume) to the CRI
// streaming-play setter. The global instance is re-read after the call.
void CTaskGame_setStreamVol(float f1) {
    if (gTaskGameInstance != nullptr && CTaskGame_isStreamOpen() != 0) {
        CLibCri::setStreamVolume(gTaskGameInstance->mStreamHandle, f1);
    }
}
// Play-time seconds getter: -1 when no instance / gate closed, else the CRI
// streaming-play query result for the instance's mStreamHandle handle.
s32 CTaskGame_getStreamPos() {
    if (gTaskGameInstance == nullptr) {
        return -1;
    }
    if (CTaskGame_isStreamOpen() != 0) {
        return CLibCri::getStreamPosition(gTaskGameInstance->mStreamHandle);
    }
    return -1;
}
int CTaskGame_isStreamPaused() {
    extern CTaskGame* gTaskGameInstance;
    if (gTaskGameInstance == nullptr) return 0;
    return CLibCri::isStreamPaused(static_cast<unsigned int>(gTaskGameInstance->mStreamHandle));
}
// Close the music stream and forget its path and priority.
void CTaskGame_closeStream() {
    if (gTaskGameInstance != nullptr) {
        if ((u32)(gTaskGameInstance->mStreamHandle + 0x10000) != 0xFFFF) {
            CLibCri::stopStream(gTaskGameInstance->mStreamHandle);
            gTaskGameInstance->mStreamHandle = -1;
        }
        if (cf::CfGameManager::isManagerInitialized() != 0) {
            if (gTaskGameInstance->mFlags.test(0x80)) {
                MenuSnd_EndDuck();
            }
        }
        gTaskGameInstance->mStreamPriority = 2;
        gTaskGameInstance->mFlags.reset(0xC0);
        gTaskGameInstance->mStreamVoiceId = 0;
        gTaskGameInstance->mStreamPath = "";
    }
}
// Close the music stream and the voice.
void CTaskGame_stopVoice() {
    CTaskGame_closeStream();
    int handle = gTaskGameInstance->mVoiceHandle;
    if ((u32)handle != 0xFFFFFFFFu) {
        CLibCri::stopStream(handle);
        gTaskGameInstance->mVoiceHandle = -1;
        gTaskGameInstance->mVoiceId = 0;
    }
}
// Change the volume of the stream over a number of frames.
void CTaskGame_fadeStream(int frames, float volume) {
    if (gTaskGameInstance != nullptr && (u32)gTaskGameInstance->mStreamHandle != 0xFFFFFFFFu) {
        CLibCri::fadeStreamVolume(gTaskGameInstance->mStreamHandle, volume,
                                  (float)frames * CDeviceVI::getSecPerFrame(), 2);
    }
}
int CTaskGame_isStreamOpen() {
    extern CTaskGame* gTaskGameInstance;
    if (gTaskGameInstance == nullptr) return 0;
    return (gTaskGameInstance->mStreamHandle + 1) != 0;
}
// Take a list from the task, or a new one when all are in use.
CfEnumListHolder::CfEnumListHolder() {
    this->handle = -1;
    this->list = CTaskGame::allocEnumList();
    if (this->list == nullptr) {
        this->handle = mtl::MemManager::getHandleMEM2();
        this->list = new (this->handle) cf::CfObjEnumList;
    }
    cf::CfObjEnumList* list = this->list;
    list->mObjList.mCount = 0;
    list->mObjInfo.mCount = 0;
}
// Same, and fill it with the objects of a type.
CfEnumListHolder::CfEnumListHolder(u32 type, u32 filter) {
    this->handle = -1;
    this->list = CTaskGame::allocEnumList();
    if (this->list == nullptr) {
        this->handle = mtl::MemManager::getHandleMEM2();
        this->list = new (this->handle) cf::CfObjEnumList;
    }
    this->list->startEnumObjects(type, filter);
}
// Give the list back, or delete it when it was a new one.
CfEnumListHolder::~CfEnumListHolder() {
    if (this->handle != 0xFFFFFFFFu) {
        if (this->list != nullptr) {
            delete this->list;
            this->list = nullptr;
        }
    } else {
        CTaskGame::freeEnumList(this->list);
    }
}
cf::CfObjEnumList* CfEnumListHolder::get() { return list; }
int CTaskGame_isStreamOpen();
void CProcess::Tail() {}
