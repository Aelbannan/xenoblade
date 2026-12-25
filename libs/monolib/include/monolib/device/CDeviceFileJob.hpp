#pragma once

#include <types.h>
#include "monolib/work/CWorkThread.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/util/FixStr.hpp"

// cancel(CFileHandle*) overload: retail cancel__14CDeviceFileJobFP11CFileHandle
// (overridden by CDeviceFileJobReadDvd::cancel(CFileHandle*)).

//Base class for jobs carried out by CDeviceFile.
class CDeviceFileJob : public CWorkThread {
public:
    CDeviceFileJob(const char* pName, CWorkThread* pParent);

    static CDeviceFileJob* convertToFileJob(CWorkThread* pThread) {
        if (pThread == nullptr) {
            return nullptr;
        }

        int type = pThread->mType;

        //Check if the thread's type is in the CDeviceFileJob range
        if (THREAD_CDEVICEFILEJOB > type || type >= THREAD_CDEVICEFILEJOB_MAX) return nullptr;
        return static_cast<CDeviceFileJob*>(pThread);
    }

    virtual ~CDeviceFileJob(){}
    virtual bool CDeviceFileJob_UnkVirtualFunc1(){ return false; }
    virtual bool cancel(const char* pFilename);
    virtual bool cancel(CFileHandle* pHandle);

    inline const char* getFilename() const {
        return mHandle->mName.c_str();
    }

    inline void call(CBM cbm){
        mHandle->call(cbm);
    }

    //0x0: vtable
    //0x0-1C4: CWorkThread (parent class)
    CFileHandle* mHandle; //0x1C4 -- file handle for the current job
    ml::FixStr<64> mErrorText; //0x1C8 -- drive error message set by CDeviceFileDvd
    u32 unk20C; // 0x20C only cleared
    u8 mIsStarted; // 0x210 the drive or CRI device opens the file; never read
};
