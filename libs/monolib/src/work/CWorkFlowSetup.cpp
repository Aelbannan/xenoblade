#include "monolib/lib.hpp"
#include "monolib/work.hpp"
#include "monolib/work/CWorkFlowSetup.hpp"

CWorkFlowSetup* CWorkFlowSetup::spInstance;

CWorkFlowSetup::CWorkFlowSetup(const char* pName, CWorkThread* pParent) : CWorkThread(pName, pParent, 0){
    unk1C4 = 0;
    spInstance = this;
}

CWorkFlowSetup::~CWorkFlowSetup(){
    spInstance = nullptr;
}

CWorkFlowSetup* CWorkFlowSetup::getInstance(){
    return spInstance;
}

// Only stand by once the common library is fully initialized; otherwise refuse.
bool CWorkFlowSetup::wkStandbyLogin(){
    if(CLib::isInitialized()){
        wkSetEvent(EVT_EXIT);
        return CWorkThread::wkStandbyLogin();
    }

    return false;
}

// Cannot log out while child threads (flow stages) are still attached.
bool CWorkFlowSetup::wkStandbyLogout(){
    return !mChildren.empty() ? false : CWorkThread::wkStandbyLogout();
}
