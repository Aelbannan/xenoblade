#include "monolib/lib/CLibG3d.hpp"
#include <nw4r/g3d/g3d_init.h>
#include <nw4r/g3d/g3d_state.h>
#include "monolib/core/CProcRoot.hpp"

#include "monolib/device/CDeviceGX.hpp"
#include "monolib/device/CDeviceVI.hpp"

CLibG3d::CLibG3d(const char* pName, CWorkThread* pParent) : CWorkThread(pName, pParent, 4) {
    spInstance = this;
    mType = THREAD_CLIBG3D;
}

CLibG3d::~CLibG3d() {
    spInstance = nullptr;
}

CLibG3d* CLibG3d::getInstance() {
    return spInstance;
}

bool CLibG3d::isInitialized() {
    return spInstance->isRunning();
}

bool CLibG3d::wkStandbyLogin() {
    if (CDeviceGX::isInitialized()) {
        nw4r::g3d::G3dInit(true);
        nw4r::g3d::G3DState::SetRenderModeObj(*CDeviceVI::getRenderModeObj());
        return CWorkThread::wkStandbyLogin();
    }
    return false;
}

bool CLibG3d::wkStandbyLogout() {
    if (mChildren.empty()) {
        CProcRoot* root = CProcRoot::getInstance();
        if (root == nullptr) {
            return CWorkThread::wkStandbyLogout();
        }
    }
    return false;
}

// [.sbss] 0x806656F0-0x806656F8: the singleton (8-byte retail slot).
CLibG3d* CLibG3d::spInstance;
