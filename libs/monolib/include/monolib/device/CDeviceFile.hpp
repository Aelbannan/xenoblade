#pragma once

#include <types.h>

#include "monolib/device/CDeviceBase.hpp"
#include "monolib/monolib_types.hpp"
#include "monolib/util.hpp"
#include "monolib/util/reslist.hpp"

class CFileHandle;
class CDeviceFileJob;

//size: 0x1f0
class CDeviceFileJobReadDvd;

class CDeviceFile : public CDeviceBase {
public:
    CDeviceFile(const char* pName, CWorkThread* pParent);
    virtual ~CDeviceFile();
    static CDeviceFile* getInstance();

    DECL_WORKTHREAD_CREATE(CDeviceFile);

    static int setParent(CWorkThread* parent);
    bool clearParent();
    static void cancelJobsForPath(const char* pPath);
    static int isInitialized();
    static bool isStandbyReady();
    static bool tryUpdateJobPriority(CFileHandle* pFileHandle, int param);
    static bool updateJobPriority(CWorkThread* pDevice, CFileHandle* pFileHandle, int param);
    static void setHandleParam(CFileHandle* pHandle, unsigned long param);
    static int getFileSize(const char* pPath, int param);
    static CFileHandle* readFile(mtl::ALLOC_HANDLE allocHandle, const char* pPath, IWorkEvent* pWorkEvent, int offsetUnits, int sizeUnits);
    static CFileHandle* readCommonArchiveFile(void* pBuffer, const char* pPath, IWorkEvent* pWorkEvent, int offsetUnits, int sizeUnits);
    static bool removeFileJob(CDeviceFileJob* pJob);
    static CDeviceFileJobReadDvd* createReadJob(const char* pPath);
    static void registerHandle(CFileHandle* pHandle);
    void addHandle(CFileHandle* pHandle);
    void destroyHandle(CFileHandle* pHandle);
    bool removeHandle(CFileHandle* pHandle);
    static void cancel(CFileHandle* pFileHandle);
    static void setHandleFlag1(CFileHandle* pFileHandle);
    static void setHandleFlag2(CFileHandle* pFileHandle);
#if !defined(VERSION_JP)
    // name-guess: registers a null-terminated table of paths that exist once per language.
    static void addLanguagePathTable(const char* const* paths);
#endif

    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();

    //0x0: vtable
    //0x0-1c8: CDeviceBase
    CWorkThread* field_0x1C8;             //0x1C8
    reslist<CFileHandle*> mFileList;      //0x1CC
    u8 field_0x1EC[0x1F0 - 0x1EC];       //0x1EC

    static CDeviceFile* spInstance;
};

extern s8 sLanguageOverride;
extern u8 sStandbyLoginDoneFlag;
int DevFile_GetByteA9();
