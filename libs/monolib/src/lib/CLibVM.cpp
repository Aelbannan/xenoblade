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
    sLoginCallback = pLogin;
    sLogoutCallback = pLogout;
}

bool CLibVM::wkStandbyLogin() {
    if (CDeviceGX::isInitialized()) {
        if (sLoginCallback) sLoginCallback();
        return CWorkThread::wkStandbyLogin();
    }
    return false;
}

bool CLibVM::wkStandbyLogout() {
    if (mChildren.empty() && CProcRoot::getInstance() == nullptr) {
        if (sLogoutCallback) sLogoutCallback();
        return CWorkThread::wkStandbyLogout();
    }
    return false;
}
void (*CLibVM::sLoginCallback)();
void (*CLibVM::sLogoutCallback)();
