#include "monolib/work.hpp"
#include "monolib/lib.hpp"
#include "monolib/core.hpp"
#include "monolib/util/MemManager.hpp"

CProcRoot* CProcRoot::spInstance;

CProcRoot::~CProcRoot() {
    spInstance = nullptr;
}

CProcRoot* CProcRoot::getInstance() {
    return spInstance;
}

bool CProcRoot::wkStandbyLogin() {
    const char* name;

    if (isNoEvent()) {
        return CWorkThread::wkStandbyLogin();
    }

    if (CLib::isInitialized() && CViewRoot::isInitialized()) {
        // CREATE_WORKTHREAD(CDesktop, this).
        // Materialize name before create so MWCC homes it in r31 / this in r30.
        name = "CDesktop";
        CDesktop::create(name, this);
        return CWorkThread::wkStandbyLogin();
    }

    return false;
}

bool CProcRoot::wkStandbyLogout() {
    // TODO: maybe this should be an inline
    return !mChildren.empty() ? false : CWorkThread::wkStandbyLogout();
}

CProcRoot* CProcRoot::create(CWorkThread* pParent) {
    return create("CProcRoot", pParent);
}
