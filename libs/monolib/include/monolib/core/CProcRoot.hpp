#pragma once

#include "monolib/work/CWorkThread.hpp"

class CProcRoot : public CWorkThread {
public:
    CProcRoot(const char* pName, CWorkThread* pParent)
        : CWorkThread(pName, pParent, MAX_CHILD) {
        spInstance = this;
        mType = THREAD_CPROCROOT;
    }
    virtual ~CProcRoot();

    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();

    static CProcRoot* create(CWorkThread* pParent);
    static CProcRoot* getInstance();

    u32 pad_1C4; // 0x1C4

private:
    DECL_WORKTHREAD_CREATE(CProcRoot);
    static const int MAX_CHILD = 32;

    static CProcRoot* spInstance;
};
