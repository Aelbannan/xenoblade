#pragma once

#include "monolib/work/CWorkThread.hpp"
#include "monolib/core/CException.hpp"
#include <criware/cri_adxf.h>

class CDeviceFileJobReadDvd;
class CFileHandle;
class CDeviceFileJob;
class CException;
class IException;

// The IException interface is a private base: the RTTI lists only IWorkEvent and
// CWorkThread.
class CDeviceFileCri : public CWorkThread, IException {
public:
    CDeviceFileCri(const char* pName, CWorkThread* pParent);
    virtual ~CDeviceFileCri();
    static CDeviceFileCri* getInstance();

    DECL_WORKTHREAD_CREATE(CDeviceFileCri);

    virtual void wkUpdate();
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();
    virtual bool wkStandbyExceptionRetry(u32 wid);

    // IException: stops and closes the ADXF stream before the fatal-error
    // screen takes over.
    virtual void onException();

    bool checkDriveStatus();
    static void closeAdxfHandle();
    static int getFileSize(const char* pPath, int substLang);
    static void cancelJobsForPath(const char* pPath);
    static void cancel(CFileHandle* pHandle);
    static void abortRead();
    bool beginRead();
    bool copyHead();
    bool waitSectors();
    bool copyTail();

    // name-guess: after the drive states the messages are shown for.
    static void setNoDiscMessage(const char* pMessage);
    static void setReadErrorMessage(const char* pMessage);
    static void setRetryMessage(const char* pMessage);

private:
    // name-guess: mState, a step of wkUpdate
    enum FileState {
        FILE_STATE_OPEN,
        FILE_STATE_BEGIN_READ,
        FILE_STATE_SEEK,
        FILE_STATE_COPY_HEAD,
        FILE_STATE_READ_SECTORS,
        FILE_STATE_WAIT_SECTORS,
        FILE_STATE_COPY_TAIL,
        FILE_STATE_READ_TAIL,
        FILE_STATE_WAIT_JOB_END
    };

    CDeviceFileJobReadDvd* getFirstJob();
    bool openFile();
    bool seekToOffset();
    void readSectors();
    void readTail();
    void waitForJobEnd();

    u32 mState;                         //0x1C8 FileState
    WORK_ID mActiveWorkID;              //0x1CC
    u32 unk1D0;                         //0x1D0
    ADXF* mADXFHandle;                  //0x1D4
    u8* mBuffer;                        //0x1D8 (one sector)
    s32 mIdleCounter;                   //0x1DC
    u32 mRetryFrames;                   //0x1E0 frames since the drive works again
    u8 mIsRetrying;                     //0x1E4 the retry message is shown
    s32 mWaitFrames;                    //0x1E8 frames to wait before a seek or read; always 0
    u32 pad_1EC;                        //0x1EC (class size is 0x1F0 from its operator new)

    static CDeviceFileCri* spInstance;
    static const char* sNoDiscMessage;
    static const char* sReadErrorMessage;
    static const char* sRetryMessage;
};
