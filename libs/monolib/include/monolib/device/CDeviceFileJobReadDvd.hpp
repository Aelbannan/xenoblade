#pragma once

#include "monolib/monolib_types.hpp"
#include "monolib/device/CDeviceFileJob.hpp"
#include <revolution/DVD.h>

class CDeviceFileJobReadDvd : public CDeviceFileJob {
public:
    CDeviceFileJobReadDvd(const char* pName, CWorkThread* pParent);
    virtual ~CDeviceFileJobReadDvd();

    DECL_WORKTHREAD_CREATE(CDeviceFileJobReadDvd);

    virtual void wkUpdate();
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();
    virtual bool cancel(const char* pFilename);
    virtual bool cancel(CFileHandle* pHandle);
    // name-guess: reports a failure and drops the job.
    void fail();

    //0x0: vtable
    //0x0-214: CDeviceFileJob
    DVDFileInfo mDvdFileInfo;
};
