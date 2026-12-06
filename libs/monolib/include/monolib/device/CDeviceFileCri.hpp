#pragma once

#include "monolib/work/CWorkThread.hpp"
#include "monolib/core/CException.hpp"

class CDeviceFileJobReadDvd;
class CFileHandle;
class CDeviceFileJob;
class CException;
class IException;

// The IException interface is a private base: MWCC leaves non-public bases
// out of the RTTI base list, which is why retail's list names only
// IWorkEvent and CWorkThread.
class CDeviceFileCri : public CWorkThread, IException {
public:
    CDeviceFileCri(const char* pName, CWorkThread* pParent, int capacity = 0x100);
    virtual ~CDeviceFileCri();
    static CDeviceFileCri* getInstance();

    DECL_WORKTHREAD_CREATE(CDeviceFileCri);

    virtual void wkUpdate();
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();
    virtual bool wkStandbyExceptionRetry(u32 wid);

    // IException: stops and closes the ADXF stream before the fatal-error
    // screen takes over. MWCC appends it after the IException group, so the
    // vtable carries the this-adjust thunk and then the function itself.
    virtual void onException();

    bool checkDriveStatus();
    static void closeAdxfHandle();
    static int getFileSize(const char* pPath, int arg1);
    static void cancelJobsForPath(const char* pPath);
    static void cancel(CFileHandle* pHandle);
    static void abortRead();
    bool beginRead();
    bool readChunk();
    bool advanceSector();
    bool copyTail();

    static void setCriFilePathA(const wchar_t*);
    static void setCriFilePathB(const wchar_t*);
    static void setCriFilePathC(const wchar_t*);

private:
    CDeviceFileJobReadDvd* getFirstCDeviceFileJobReadDvd();
    void closeADXFAndCleanup();

    u32 mState;                         //0x1C8
    WORK_ID mActiveWorkID;              //0x1CC
    u32 unk1D0;                         //0x1D0
    void* mADXFHandle;                  //0x1D4 (opaque CRI ADXF handle)
    void* mBuffer;                      //0x1D8 (written from allocate_head void*)
    u32 mIdleCounter;                   //0x1DC
    u32 mRetryCounter;                  //0x1E0
    u8 mExceptionPending;               //0x1E4
    u32 mTimeoutCounter;                //0x1E8

    static CDeviceFileCri* sInstance;
};


// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
extern "C" {

    extern const wchar_t* sCriFilePathA;
    extern const wchar_t* sCriFilePathB;
    extern const wchar_t* sCriFilePathC[2];
    extern u8 sFileCriState[];
}
int DevFile_GetByteA9();

// Defined in monolib/src/device/CDeviceFile.cpp with C++ linkage.
void DevFile_SubstLangPath(char* pPath);

// Defined in monolib/src/work/CWorkSystemPack.cpp with C++ linkage.
s32 findPackFileId(const char* pName, const char* pPath);








extern "C" {
    void ADXF_Stop(void* adxf);
    int ADXF_GetNumReqSct(void* adxf);
    void ADXF_Close(void* adxf);
    int ADXF_IsOpened(void* adxf);
    int ADXF_GetFsizeByte(void* adxf);
    int ADXF_GetFsizeSct(void* adxf);
    void ADXF_ReadNw(void* adxf, int sectors, void* buffer);
    void* ADXF_OpenNw(const char* filename, int arg);
    // Used by CDeviceFileCri::wkUpdate state-1 (sector-boundary seek before
    // the 1-sector read; retail .text 0x804534D8).
    void ADXF_Seek(void* adxf, u32 sectors, const void* buffer);
}




extern "C" int advanceReadProgress__11CFileHandleFi(CFileHandle* handle, int param);
extern "C" void destroy__11CFileHandleFv(CFileHandle* handle, u32 size, u32 allocParam, u32 blockSize);




