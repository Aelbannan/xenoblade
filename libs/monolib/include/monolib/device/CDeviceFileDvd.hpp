#pragma once

#include <types.h>
#include <revolution/dvd/dvd.h>
#include "monolib/util/reslist.hpp"
#include "monolib/work/CWorkThread.hpp"

// Missing from the SDK headers; defined in revolution/dvd/dvdfs.c.
extern "C" u32 DVDGetTransferredSize(DVDCommandBlock* block);

#include "monolib/lib/CLib.hpp"
#include "monolib/work/CWorkSystem.hpp"

class CFileHandle;
class CDeviceFileJobReadDvd;

//size: 0x1D8
class CDeviceFileDvd : public CWorkThread {
public:
    CDeviceFileDvd(const char* pName, CWorkThread* pParent);
    virtual ~CDeviceFileDvd();
    static CDeviceFileDvd* getInstance();

    DECL_WORKTHREAD_CREATE(CDeviceFileDvd);

    // name-guess: mState, a step of wkUpdate
    enum FileState {
        FILE_STATE_OPEN,
        FILE_STATE_START_READ,
        FILE_STATE_POLL_DRIVE,
        FILE_STATE_FINISH_READ,
        FILE_STATE_WAIT_JOB_END
    };

    static void isRequestFile(const char* pPath);
    static void cancel(CFileHandle* pHandle);
    static void cancelCurrent();
    CDeviceFileJobReadDvd* getFirstJob();
    bool startRead();
    bool pollDrive();
    bool openFirstFile();  // name-guess
    bool finishRead();  // name-guess
    virtual void wkUpdate();
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();
    virtual bool wkStandbyExceptionRetry(WORK_ID wid);

    static int getFileSize(const char* pPath, int substLang);

    //0x0: vtable (compiler-emitted)
    //0x0-0x1C4: CWorkThread
    int mState;              //0x1C4 FileState
    WORK_ID mActiveWorkID;   //0x1C8 (job whose file was just read)
    u32 mTransferredSize;    //0x1CC
    u8 mFileOpen;            //0x1D0
    s32 mRetryCounter;       //0x1D4 (frames to wait for the drive)

    static CDeviceFileDvd* spInstance; // retail .sbss symbol spInstance__14CDeviceFileDvd
};
