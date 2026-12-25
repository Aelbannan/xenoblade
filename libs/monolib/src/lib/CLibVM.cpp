#include "monolib/lib/CLibVM.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/core/CProcRoot.hpp"

CLibVM::CLibVM(const char* pName, CWorkThread* pParent) : CWorkThread(pName, pParent, 0) {
    spInstance = this;
    mType = THREAD_CLIBVM;
}

CLibVM::~CLibVM() {
    spInstance = nullptr;
}

CLibVM* CLibVM::spInstance;

CLibVM* CLibVM::getInstance() {
    return spInstance;
}

bool CLibVM::isInitialized() {
    return spInstance->isRunning();
}

void CLibVM::setCallbacks(void (*pLogin)(), void (*pLogout)()) {
    sLibVmLoginCallback = pLogin;
    sCLibVMLogoutCallback = pLogout;
}

bool CLibVM::wkStandbyLogin() {
    if (CDeviceGX::isInitialized()) {
        if (sLibVmLoginCallback) sLibVmLoginCallback();
        return CWorkThread::wkStandbyLogin();
    }
    return false;
}

bool CLibVM::wkStandbyLogout() {
    if (mChildren.empty() && CProcRoot::getInstance() == nullptr) {
        if (sCLibVMLogoutCallback) sCLibVMLogoutCallback();
        return CWorkThread::wkStandbyLogout();
    }
    return false;
}
void (*sLibVmLoginCallback)();   // +4
void (*sCLibVMLogoutCallback)();   // +8
