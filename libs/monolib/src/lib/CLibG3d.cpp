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
    // G3D counts as "not initialized" while an exception is pending, or while
    // an EVT_EXCEPTION message is still queued waiting to be processed.
    CLibG3d* inst = spInstance;
    bool busy;
    if (inst->checkFlag(THREAD_FLAG_EXCEPTION)) {
        busy = true;
    } else {
        // Scan the message queue for a pending EVT_EXCEPTION. Written inline
        // (mirroring CMsgParam::find()) rather than as a member call so the
        // scan index stays a direct local - an inlined callee's index would
        // otherwise win the r6/r7 split and break the retail register layout.
        CMsgParam<8>* q = &inst->mMsgQueue;
        int i;
        int foundIndex;
        for (i = 0; i < q->mRing.mSize; i++) {
            if (q->mRing.mArrayPtr[(q->mRing.mFront + i) % q->mRing.mCapacity].command == EVT_EXCEPTION) {
                foundIndex = i;
                goto done;
            }
        }
        foundIndex = -1;  // not found
    done:
        busy = foundIndex >= 0;
    }
    return !busy
        && (inst->mState == THREAD_STATE_LOGIN
            || inst->mState == THREAD_STATE_RUN);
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
