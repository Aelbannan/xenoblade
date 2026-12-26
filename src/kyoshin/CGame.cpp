#include "kyoshin/CGame.hpp"
#include "kyoshin/cf/CTaskREvent.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/lib.hpp"
#include "monolib/core.hpp"
#include "monolib/device.hpp"
#include "monolib/work.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/lib/CLibStaticData.hpp"
#include "decomp.h"
#include <cstring>
#include <revolution/GX.h>
#include <revolution/VI.h>
#include <revolution/WPAD.h>
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CTaskGameEff.hpp"

using namespace ml;


CGame* CGame::spInstance;
static FixStr<64> lbl_80573C80;
nw4r::lyt::Layout* CGame::sLayout43Mode;
nw4r::lyt::ArcResourceAccessor* CGame::sArcResourceAccessor;
const char* CGame::scViewName = "XENOBLADE";
CGameRestart* CGameRestart::spInstance;

CGame::CGame(const char* pName, CWorkThread* pParent) :
    CProc(pName, pParent, MAX_CHILD),
    mView(nullptr),
    mShutdownState(SHUTDOWN_RUNNING),
    mReqMapId(-1),
    mReqMapSub(-1),
    mReqScriptNameIndex(0),
    mReqScriptName(),
    mTaskManUpdateCount(1),
    mPrevVolume(1.0f),
    mPauseRefCount(0) {
    spInstance = this;
    CLibHbm::setHomeIgnored(1);
    CWorkSystem::setExitFunc(&onExit);
    wkSetEvent(EVT_PAUSABLE);
    CDeviceVI::isTvFormatPal();
    mLetterboxBorder = 57;
}

inline void CWorkThread::wkRender() {}
inline void CWorkThread::wkRenderAfter() {}
inline bool CWorkThread::wkStandbyExceptionRetry(WORK_ID wid) { return true; }

CGame::~CGame() {
    CWorkSystem::setExitFunc(nullptr);
    CLibHbm::setHomeIgnored(0);
    spInstance = nullptr;
}

CGame* CGame::getInstance() {
    return spInstance;
}

bool CGame::isEventReady() {
    return !isEventPending();
}

// Starts the game, or ends the running one and starts it again.
void CGame::initGameState() {
    if (spInstance == nullptr) {
        GameMain();
    } else if (CGameRestart::spInstance == nullptr) {
        CGameRestart* gameRestart = CGameRestart::create("CGameRestart", CDesktop::getInstance());

        if (gameRestart != nullptr) {
            gameRestart->mHandle = spInstance->mWorkID;
            spInstance->wkSetEvent(EVT_EXIT);
        }
    }
}

void CGame::setTaskManagerUpdateCount(u32 count) {
    if (spInstance != nullptr) {
        spInstance->mTaskManUpdateCount = count;
    }
}

// Starts a requested mission, then steps the tasks, more than once a frame when asked.
void CGame::wkUpdate() {
    if (mReqMapId >= 0 && CTaskGame::getInstance() != nullptr) {
        if (mReqScriptName.size() == 0) {
            CTaskGame::getInstance()->reqMission(mReqMapId, mReqMapSub, nullptr, mReqScriptNameIndex);
        } else {
            CTaskGame::getInstance()->reqMission(mReqMapId, mReqMapSub, mReqScriptName.c_str(), mReqScriptNameIndex);
        }

        mReqMapId = -1;
        mReqMapSub = -1;
        mReqScriptName = "";
        mReqScriptNameIndex = 0;
    }

    if (isExiting() && CTaskGame::getInstance() != nullptr) {
        // The result is not used.
        (void)CTaskGame::getInstance();
        if (!CTaskGame::isExiting()) {
            CTaskGame::getInstance()->endMission();
        }
    }

    for (u32 i = 0; i < mTaskManUpdateCount; i++) {
        CTaskManager::Move();
    }
}

// Draws the borders of a 4:3 picture, then the tasks.
void CGame::wkRender() {
    if (sLayout43Mode != nullptr) {
        sLayout43Mode->Animate(0);
    }

    if (sLayout43Mode != nullptr) {
        if (!CDeviceSC::isWideAspectRatio()) {
            CDeviceGX::getCacheInstance()->resetGXStateA();
            GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
            nw4r::lyt::DrawInfo drawInfo;
            SetWideLocAdjust(&drawInfo);
            drawLayout(sLayout43Mode, &drawInfo, 0, 1);
            CViewRoot::updateViewRoot();
        }
    }

    CTaskManager::Draw();
}

// Sets the view for the shape of the screen: the whole frame for 16:9, without a border above and below for 4:3.
void CGame::setLetterbox(bool wide) {
    CGame* game = spInstance;
    if (game == nullptr) {
        return;
    }
    if (game->mView == nullptr) {
        return;
    }

    s32 height;
    if (!wide) {
        height = (s16)(CDeviceVI::getRenderModeObj()->efbHeight
            - ((u16)spInstance->mLetterboxBorder << 1));
        setViewRect(game->mView, 0, (u16)game->mLetterboxBorder - 1,
            CDeviceVI::getRenderModeObj()->fbWidth, height);
    } else {
        height = (s16)CDeviceVI::getRenderModeObj()->efbHeight;
        setViewRect(spInstance->mView, 0, 0,
            CDeviceVI::getRenderModeObj()->fbWidth, height);
    }
}

void CGame::setViewRect(CView* view, s16 x, s16 y, s16 width, s16 height) {
    view->setRect(ml::CRect16(x, y, width, height));
}

// Creates the view and the game task, and loads the picture of the 4:3 borders. False while the static files are
// not loaded.
bool CGame::wkStandbyLogin() {
    if (!CLibStaticData::isInitialized()) {
        return false;
    }

    {
        CView* view = pssCreateView(scViewName, CDesktop::getView(), 0);
        mView = view;
        const char* viewName = scViewName;
        view->mName = viewName;
        if (static_cast<CWorkThread*>(view)->mName.size() == 0) {
            static_cast<CWorkThread*>(view)->mName = viewName;
        }
    }

    if (CDeviceSC::isWideAspectRatio()) {
        setViewRect(mView, 0, 0,
            CDeviceVI::getRenderModeObj()->fbWidth,
            CDeviceVI::getRenderModeObj()->efbHeight);
    } else {
        setViewRect(mView, 0,
            ((u16)mLetterboxBorder - 1),
            CDeviceVI::getRenderModeObj()->fbWidth,
            (CDeviceVI::getRenderModeObj()->efbHeight
                - ((u16)mLetterboxBorder << 1)));
    }

    mView->mClearColor = ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f);

    setLetterbox(CDeviceSC::isWideAspectRatio());
    CDeviceGX::updateVerticalFilter(VFILTER_NONE);
    CTaskManager::Reset();
    CTaskGame::create(mView, this, 1);
    WPADSetAutoSleepTime(5); // auto-sleep after 5 min of inactivity
    VIEnableDimming(1); // enable VI dimming for controller disconnect
    VISetTimeToDimming(VI_DM_10M); // dim after 10 min without input

    StaticDataHandle handle;
    if (CLibStaticData::getStaticFileData("43", &handle, nullptr)) {
        sArcResourceAccessor = CLibLayout::createArcResourceAccessor();
        sArcResourceAccessor->Attach(handle.data, "arc");
        buildLayout(&sLayout43Mode, sArcResourceAccessor, "4_3mode.brlyt");
    }

    return CProc::wkStandbyLogin();
}

// Ends the game task, waits for it, then releases the rest. True when all is gone.
bool CGame::wkStandbyLogout() {
    if (mShutdownState == SHUTDOWN_RUNNING) {
        CTaskGame::getInstance()->requestExit();
        mShutdownState = SHUTDOWN_WAIT_GAME;
    }

    if (mShutdownState == SHUTDOWN_WAIT_GAME) {
        if (!CTaskGame::getInstance()->mFlags.test(CTaskGame::FLAG_FINISHED)) {
            return false;
        }
        mShutdownState = SHUTDOWN_WAIT_CHILDREN;
    }

    // All child work threads must have exited before freeing resources.
    if (mChildren.empty()) {
        CTaskManager::Reset();

        if (sArcResourceAccessor != nullptr) {
            delete sArcResourceAccessor;
            sArcResourceAccessor = nullptr;
        }

        if (sLayout43Mode != nullptr) {
            delete sLayout43Mode;
            sLayout43Mode = nullptr;
        }

        return CProc::wkStandbyLogout();
    }

    return false;
}

void CGame::GameMain() {
    if (spInstance != nullptr) {
        spInstance->pssSetFocus();
    } else {
        create("CGame", CDesktop::getInstance(), CDesktop::getView()->mWorkID);
    }
}

// Shows a message of the controller; the handler is asked again until it is solved.
void CGame::registerControllerErrorEntry(const char* message, IGameException* handler, u32 callbackParam) {
    if (spInstance != nullptr && !CTaskGame::isExiting() && !spInstance->isExiting()) {
        CException* exception = CException::createException(spInstance, message, 5);
        if (exception != nullptr) {
            exception->mException = handler;
            exception->mCallbackParam = callbackParam;
        }
    }
}

// Whether the message of a thread is settled.
bool CGame::wkStandbyExceptionRetry(u32 wid) {
    if (isExiting()) {
        return true;
    }
    if (CLibHbm::isHbmActive()) {
        return false;
    }

    CWorkThread* workThread = CWorkThread::getWorkThread(wid);
    CException* exception = CException::convertToException(workThread);

    if (exception == nullptr) {
        return true;
    }
    if (!exception->isFadedIn()) {
        return false;
    }
    if (exception->mException == nullptr) {
        return true;
    }

    return exception->mException->gameExceptionCB(exception->mCallbackParam);
}

// Pauses or resumes the sound and the battle vision. Pauses are counted, so only the first and the last one act.
void CGame::OnPauseTrigger(bool paused) {
    if (cf::CfGameManager::isManagerInitialized()) {
        if (paused) {
            if (mPauseRefCount == 0) {
                mPrevVolume = cf::CfSoundMan::getMasterVolume();
                cf::CfSoundMan::setMasterVolume(0, 0);
                setAutoSleep(1);

                if (cf::CBattleManager::getInstance() != nullptr) {
                    cf::CBattleManager* battleManager = cf::CBattleManager::getInstance();
                    battleManager->mVision.setEffectsPaused(1);
                }

                CTaskGameEff::setStopped(1);
            }

            mPauseRefCount++;
        } else {
            // <=1 catches the last resume (count drops to 0 after decrement)
            if (mPauseRefCount <= 1) {
                cf::CfSoundMan::setMasterVolume(mPrevVolume, 0);
                setAutoSleep(0);

                if (cf::CBattleManager::getInstance() != nullptr) {
                    cf::CBattleManager* battleManager = cf::CBattleManager::getInstance();
                    battleManager->mVision.setEffectsPaused(0);
                }

                CTaskGameEff::setStopped(0);
            }

            mPauseRefCount--;
            if (mPauseRefCount < 0) {
                mPauseRefCount = 0;
            }
        }
    }
}

void CGame::onExit() {
    if (spInstance != nullptr) {
        if (cf::CfGameManager::isManagerInitialized()) {
            cf::CfSoundMan::destroy();
        }
    }
}
