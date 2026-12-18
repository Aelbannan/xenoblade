#include "monolib/work.hpp"
#include "monolib/device/CDevice.hpp"

// Retail CWorkControl defined setFlowTvMode/ShutdownAll/WiiMenu/WiiReset/
// WiiPowerOff alongside setFlowSetup; mwldeppc dead-stripped those five
// methods but kept their string literals in this TU's @stringBase0 pool.
void CWorkControl_flowNames(const char** out) {
    out[0] = "CWorkFlowTvMode";
    out[1] = "CWorkFlowSetup";
    out[2] = "CWorkFlowShutdownAll";
    out[3] = "CWorkFlowWiiMenu";
    out[4] = "CWorkFlowWiiReset";
    out[5] = "CWorkFlowWiiPowerOff";
}

CWorkControl* CWorkControl::spInstance;
CWorkControl::CWorkControl(const char* pName, CWorkThread* pParent) : CWorkThread(pName, pParent, MAX_CHILD){
    spInstance = this;
    mType = THREAD_CWORKCONTROL;
}
CWorkControl::~CWorkControl(){
    spInstance = nullptr;
}

CWorkControl* CWorkControl::getInstance(){
    return spInstance;
}
bool CWorkControl::setFlowSetup(){
    const char* name;
    CWorkThread* pControl;

    if(CWorkFlowSetup::getInstance() != nullptr){
        return true;
    }

    name = "CWorkFlowSetup";
    pControl = CWorkControl::getInstance();
    CWorkFlowSetup::create(name, pControl);
    return true;
}

void CWorkControl::pause(bool paused){
    getInstance()->wkSetEventChild(paused ? EVT_PAUSE : EVT_UNPAUSE);
}
bool CWorkControl::hasFlow(){
    if(CWorkFlowWiiMenu::getInstance() != nullptr){
        return true;
    }

    if(CWorkFlowShutdownAll::getInstance() != nullptr){
        return true;
    }

    if(CWorkFlowWiiReset::getInstance() != nullptr){
        return true;
    }

    if(CWorkFlowWiiPowerOff::getInstance() != nullptr){
        return true;
    }

    // Last flow: single getInstance call whose nonzero result is the return
    // (retail emits the subic/subfe bool-idiom on this one call).
    return CWorkFlowSetup::getInstance() != nullptr;
}

bool CWorkControl::wkStandbyLogin(){
    setFlowSetup();
    return CWorkThread::wkStandbyLogin();
}

bool CWorkControl::wkStandbyLogout(){
    if(mChildren.empty() && CDevice::getInstance() == nullptr){
        return CWorkThread::wkStandbyLogout();
    }

    return false;
}

// Factory: allocate from the work heap, construct in place, register.
// The two-argument overload (declared in the header) is defined inline here
// and folds into the one-argument entry, matching retail: the "CWorkControl"
// name pointer is live in r31 and the constructed object in r30.
inline CWorkControl* CWorkControl::create(const char* pName, CWorkThread* pParent){
    CWorkControl* pWorkControl = new (CWorkThreadSystem::getWorkMem()) CWorkControl(pName, pParent);
    CWorkUtil::entryWork(pWorkControl, pParent, false);
    return pWorkControl;
}
CWorkControl* CWorkControl::create(CWorkThread* pParent){
    return create("CWorkControl", pParent);
}
