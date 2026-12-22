#include "monolib/lib/CLibHbmControl.hpp"
#include "monolib/lib/CLibHbm.hpp"
#include "monolib/device.hpp"
#include "monolib/core.hpp"
#include "monolib/work.hpp"

CLibHbmControl* CLibHbmControl::spInstance;

CLibHbmControl::CLibHbmControl(const char* pName, CWorkThread* pParent) : CProc(pName, pParent, MAX_CHILD),
mHbmPhase(0),
mWaitTimer(0) {
    spInstance = this;
    mType = THREAD_CLIBHBMCONTROL;
    std::memset(&mHBMControllerData, 0, sizeof(HBMControllerData));
}

CLibHbmControl::~CLibHbmControl() {
    spInstance = nullptr;
}

CLibHbmControl* CLibHbmControl::getInstance(){
    return spInstance;
}

bool CLibHbmControl::isActive(){
    CLibHbmControl* hbmControl = spInstance;

    if(hbmControl == nullptr) return false;
    return hbmControl->mHbmPhase == 3;
}

// Advances the HBM (Home Button Menu) state machine each frame.
// Phase 0: load arc file   → 1
// Phase 1: wait for file I/O, countdown timer, then → 2 (or back to 0 on error)
// Phase 2: init HBM system  → 3
// Phase 3: active - polls WPAD controllers, processes HBM button selections
void CLibHbmControl::wkUpdate(){
    switch(mHbmPhase){
        case 0:
            CLibHbm::loadHbmArcFile();
            mWaitTimer = 0xD2;
            mHbmPhase++;
            break;
        case 1:
            if(!CDeviceFileCri::getInstance()->isException()){
                mWaitTimer--;
                if(mWaitTimer <= 0){
                    wkSetEvent(CWorkThread::EVT_NONE);
                }

                break;
            }

            wkSetEvent(CWorkThread::EVT_NONE);

            if(CLibHbm::checkFlag6()){
                mHbmPhase = 0;
            }else if(CLibHbm::isHbmMemPointerValid()){
                mHbmPhase++;
            }
            break;
        case 2:
            CLibHbm::initHbm();
            mHbmPhase++;
            break;
        case 3:
            for(int i = 0; i < WPAD_MAX_CONTROLLERS; i++){
                CWpadStatus* wpadStatus = CDeviceRemotePad::getWpadStatus(i);

            }
            break;
        default:
            break;
    }

    HBMUpdateSound();

    HBMSelectBtnNum selectBtnNum = HBMCalc(&mHBMControllerData);

    switch(selectBtnNum){
        case HBM_SELECT_HOMEBTN:
            wkSetEvent(CWorkThread::EVT_NONE);
            break;
        case HBM_SELECT_BTN1:
            CWorkSystem::callExitFunc();
            VIWaitForRetrace();
            VIWaitForRetrace();
            VIWaitForRetrace();
            VIWaitForRetrace();
            OSReturnToMenu();
            break;
        case HBM_SELECT_BTN2:
            CWorkSystem::callExitFunc();
            VISetBlack(1);
            VIFlush();
            VIWaitForRetrace();
            VIWaitForRetrace();
            OSRestart(0);
            break;
        default:
            break;
    }
}

void CLibHbmControl::wkRender(){
    
}



/* create disabled */

bool CLibHbmControl::wkStandbyLogin() {
    CView* view = pssCreateView(mName.c_str(), CDesktop::getView(), 0);
    view->mContextMsg.enqueue(4);
    view->unk278 |= 8;
    view->unk460 = 2;

    view->setName(mName.c_str());

    view->setRect(ml::CRect16(0, 0, CDeviceVI::getRenderModeObj()->fbWidth, CDeviceVI::getRenderModeObj()->efbHeight));
    view->mClearColor = ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f);

    CWorkControl::pause(true);
    return CProc::wkStandbyLogin();
}


bool CLibHbmControl::wkStandbyLogout() {
    if (mChildren.empty()) {
        CLibHbm::deleteHbm();
        CWorkControl::pause(false);
        return CProc::wkStandbyLogout();
    }
    return false;
}

CLibHbmControl* CLibHbmControl::create() {
    CLibHbmControl* control = CLibHbmControl::create("CLibHbmControl", CLibHbm::getInstance());
    control->unk1E4 = CDesktop::getView()->mWorkID;
    return control;
}
