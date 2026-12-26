#pragma once

#include <types.h>

#include "monolib/device/CDeviceBase.hpp"
#include "monolib/monolib_types.hpp"
#include "monolib/util.hpp"
#include "monolib/util/reslist.hpp"

class CDeviceFileJobReadDvd;

//size: 0x1f0
class CDeviceFile : public CDeviceBase {
public:
    CDeviceFile(const char* pName, CWorkThread* pParent);
    virtual ~CDeviceFile();
    static CDeviceFile* getInstance();

    DECL_WORKTHREAD_CREATE(CDeviceFile);

    static int setParent(CWorkThread* parent);
    static bool clearParent(CWorkThread* parent);
    static void cancelJobsForPath(const char* pPath);
    static bool isInitialized();
    static bool usesCri(); // name-guess: whether files are read with CDeviceFileCri; always true
    static bool tryUpdateJobPriority(CFileHandle* pFileHandle, int priority);
    static bool updateJobPriority(CWorkThread* pDevice, CFileHandle* pFileHandle, int priority);
    // Another region to allocate from when the first one is full.
    static void addHandleFallback(CFileHandle* pHandle, unsigned long allocHandle);
    static int getFileSize(const char* pPath, int substLang);
    static CFileHandle* readFile(mtl::ALLOC_HANDLE allocHandle, const char* pPath, IWorkEvent* pWorkEvent, int offset, int size);
    // name-guess: like readFile, but into the caller's buffer.
    static CFileHandle* readFileToBuffer(void* pBuffer, const char* pPath, IWorkEvent* pWorkEvent, int offset, int size);
    static bool removeFileJob(CDeviceFileJob* pJob);
    static CDeviceFileJobReadDvd* createReadJob(const char* pPath);
    static void registerHandle(CFileHandle* pHandle);
    void addHandle(CFileHandle* pHandle);
    void destroyHandle(CFileHandle* pHandle);
    bool removeHandle(CFileHandle* pHandle);
    static void cancel(CFileHandle* pFileHandle);
    // Where the buffer is taken from: the tail of the region, or the best fitting block.
    static void setHandleTailAlloc(CFileHandle* pFileHandle);
    static void setHandleOptimalAlloc(CFileHandle* pFileHandle);
#if !defined(VERSION_JP)
    // name-guess: registers a null-terminated table of paths that exist once per language.
    static void addLanguagePathTable(const char* const* paths);
#endif
    // Puts the language's directory into a path that is in one of those tables.
    static void substLangPath(char* pPath);
    static void setLangOverride(u8 lang);
    static void clearLangOverride();
    // name-guess: whether CDeviceFileCri stops and shows a message when the disc is
    // missing or unreadable. Off while the game saves, on while it reads a save banner.
    static void setDriveCheck(bool enable);
    static bool isDriveCheck();

    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();

    //0x0: vtable
    //0x0-1c8: CDeviceBase
    CWorkThread* mParentThread; // 0x1C8 set by setParent; never read
    reslist<CFileHandle*> mFileList;      //0x1CC
    u8 pad_1EC[0x1F0 - 0x1EC];           //0x1EC

    static CDeviceFile* spInstance;
};
