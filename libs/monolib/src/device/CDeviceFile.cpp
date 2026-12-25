#include <harness_catalog.h>
#include <string.h>

#include "monolib/core/CRsrc.hpp"
#include "monolib/device/CDevice.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFileCri.hpp"
#include "monolib/device/CDeviceFileDvd.hpp"
#include "monolib/device/CDeviceFileJobReadDvd.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/lib/CLib.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/work/CWorkSystem.hpp"

bool sStandbyReadyFlag = true;
u8 sDriveCheckFlag = 0x01;   // see setDriveCheck()
s8 sLanguageOverride = -1;     // language override (-1 = auto)
CDeviceFile* CDeviceFile::spInstance;
int sSubstLangPathCount;   // filename-substitution table entry count
const char* const* sSubstLangPathTable[16]; // filename-substitution table

CDeviceFile::CDeviceFile(const char* pName, CWorkThread* pParent)
    : CDeviceBase(pName, pParent, 8), mParentThread(NULL) {
    spInstance = this;
    sLanguageOverride = -1;
    mFileList.reserve(CWorkThreadSystem::getWorkMem(), 256);
}

CDeviceFile::~CDeviceFile() {
    spInstance = nullptr;
}

CDeviceFile* CDeviceFile::getInstance() { return spInstance; }

int CDeviceFile::isInitialized() {
    // All three devices (manager, DVD, CRI) must be ready.
    if (!spInstance->isRunning()) return false;

    if (CDeviceFileDvd::getInstance() == nullptr) return false;
    if (!CDeviceFileDvd::getInstance()->isRunning()) return false;

    if (CDeviceFileCri::getInstance() == nullptr) return false;
    return CDeviceFileCri::getInstance()->isRunning();
}

bool CDeviceFile::isStandbyReady() { return sStandbyReadyFlag; }

int CDeviceFile::setParent(CWorkThread* parent) {
    spInstance->mParentThread = parent;
    return 1;
}

bool CDeviceFile::clearParent(CWorkThread* parent) {
    spInstance->mParentThread = nullptr;
    return true;
}

inline void CDeviceFile::addHandle(CFileHandle* pHandle) {
    if (pHandle != nullptr) {
        mFileList.push_back(pHandle);
    }
}

inline void CDeviceFile::registerHandle(CFileHandle* pHandle) {
    spInstance->addHandle(pHandle);
}

// Whether the path names something outside the disc: a USB key or a drive.
static inline bool isAbsolutePath(const char* path) {
    int length = strlen(path);
    if (length > 6 && strstr(path, "USBKEY") == path) {
        return true;
    }
    if (length > 1 && path[1] == ':') {
        return true;
    }
    if (length > 0) {
        if (path[0] == '/') {
            return false;
        }
        if (path[0] == '\\') {
            return true;
        }
    }
    return false;
}

// dead-stripped: retail inlines this into both read functions and keeps no copy.
// Its strings come before readFile's own "/" in the string pool.
// Starts the job that reads the file, on the DVD device until the CRI device
// takes over. Null for a path outside the disc.
CDeviceFileJobReadDvd* CDeviceFile::createReadJob(const char* pPath) {
    CDeviceFileJobReadDvd* job = nullptr;
    if (!isAbsolutePath(pPath)) {
        if (!sStandbyReadyFlag) {
            job = CDeviceFileJobReadDvd::create("CDeviceFileJobReadDvd", CDeviceFileDvd::getInstance());
        } else {
            job = CDeviceFileJobReadDvd::create("CDeviceFileJobReadDvd", CDeviceFileCri::getInstance());
        }
    }
    return job;
}

CFileHandle* CDeviceFile::readFile(mtl::ALLOC_HANDLE allocHandle, const char* pPath,
                                   IWorkEvent* pWorkEvent, int offset, int size) {
    ml::FixStr<256> path(pPath);
    substLangPath(path.mString);

    // The first directory of the path may be a pack archive.
    ml::FixStr<128> packName;
    if (pPath[0] == '/') {
        packName = pPath + 1;
    } else {
        packName = pPath;
    }

    const char* pkbPath = nullptr;
    int index = packName.find("/");
    if (index != ml::FixStr<128>::npos) {
        packName.slice(index);
        if (CWorkSystemPack::hasPackFile(packName.c_str())) {
            u32 fileSector, unused, sectorCount;
            if (CWorkSystemPack::findPackFile(packName.c_str(), pPath, &pkbPath, &fileSector, &unused,
                              &sectorCount)) {
                if (size == 0) {
                    size = sectorCount << 11;
                }
                offset += fileSector << 11;
            }
        }
    }

    pPath = path.c_str();
    CFileHandle* handle = new (CWorkThreadSystem::getWorkMem())
        CFileHandle(pPath, allocHandle, pWorkEvent);
    registerHandle(handle);
    handle->setRange(offset, size);

    ml::FixStr<256> packPath;
    if (pkbPath != nullptr) {
        packPath = pkbPath;
        substLangPath(packPath.mString);
        pkbPath = packPath.mString;
    }
    if (pkbPath != nullptr) {
        handle->mPackPath = pkbPath;
    }

    CDeviceFileJobReadDvd* job = createReadJob(pPath);
    job->mHandle = handle;
    tryUpdateJobPriority(handle, handle->mPriority);
    return handle;
}

CFileHandle* CDeviceFile::readCommonArchiveFile(void* pBuffer, const char* pPath,
                                                IWorkEvent* pWorkEvent, int offset, int size) {
    ml::FixStr<256> path(pPath);
    substLangPath(path.mString);
    if (pBuffer == nullptr) {
        return nullptr;
    }

    // The first directory of the path may be a pack archive.
    ml::FixStr<128> packName;
    if (pPath[0] == '/') {
        packName = pPath + 1;
    } else {
        packName = pPath;
    }

    const char* pkbPath = nullptr;
    int index = packName.find("/");
    if (index != ml::FixStr<128>::npos) {
        packName.slice(index);
        if (CWorkSystemPack::hasPackFile(packName.c_str())) {
            u32 fileSector, unused, sectorCount;
            if (CWorkSystemPack::findPackFile(packName.c_str(), pPath, &pkbPath, &fileSector, &unused,
                              &sectorCount)) {
                if (size == 0) {
                    size = sectorCount << 11;
                }
                offset += fileSector << 11;
            }
        }
    }

    pPath = path.c_str();
    CFileHandle* handle = new (CWorkThreadSystem::getWorkMem())
        CFileHandle(pPath, pBuffer, pWorkEvent);
    registerHandle(handle);
    handle->setRange(offset, size);

    ml::FixStr<256> packPath;
    if (pkbPath != nullptr) {
        packPath = pkbPath;
        substLangPath(packPath.mString);
        pkbPath = packPath.mString;
    }
    if (pkbPath != nullptr) {
        handle->mPackPath = pkbPath;
    }

    CDeviceFileJobReadDvd* job = createReadJob(pPath);
    job->mHandle = handle;
    tryUpdateJobPriority(handle, handle->mPriority);
    return handle;
}

// Job-type name validation.  The shipped link has no caller, but the real
// function keeps these literals in this TU's compiled string pool (MWLD
// dead-strips the body from the linked view).
bool isDeviceFileJobName(const char* name) {
    return name == "CDeviceFileJobValidPathDvd" ||
           name == "CDeviceFileJobValidPathCri" ||
           name == "CDeviceFileJobValidFileDvd" ||
           name == "CDeviceFileJobValidFileCri";
}

// Size of a file on the disc, -1 for a path outside it.
int CDeviceFile::getFileSize(const char* pPath, int substLang) {
    int result = -1;
    if (!isAbsolutePath(pPath)) {
        if (sStandbyReadyFlag) {
            result = CDeviceFileCri::getFileSize(pPath, substLang);
        } else {
            result = CDeviceFileDvd::getFileSize(pPath, substLang);
        }
    }
    return result;
}

inline void CDeviceFile::destroyHandle(CFileHandle* pHandle) {
    mFileList.remove(pHandle);
    if (pHandle != nullptr) {
        delete pHandle;
    }
}

inline bool CDeviceFile::removeHandle(CFileHandle* pHandle) {
    if (pHandle == nullptr) {
        return false;
    }
    destroyHandle(pHandle);
    return true;
}

bool CDeviceFile::removeFileJob(CDeviceFileJob* pJob) {
    bool result = spInstance->removeHandle(pJob->mHandle);
    pJob->mHandle = nullptr;
    pJob->wkSetEvent(EVT_NONE);
    return result;
}

void CDeviceFile::cancelJobsForPath(const char* pPath) {
    CDeviceFileCri::cancelJobsForPath(pPath);
    CDeviceFileDvd::isRequestFile(pPath);
}

void CDeviceFile::cancel(CFileHandle* pFileHandle) {
    if (pFileHandle != nullptr) {
        CDeviceFileCri::cancel(pFileHandle);
        CDeviceFileDvd::cancel(pFileHandle);
    }
}

bool CDeviceFile::tryUpdateJobPriority(CFileHandle* pFileHandle, int priority) {
    if (updateJobPriority(CDeviceFileDvd::getInstance(), pFileHandle, priority)) {
        return true;
    }
    return updateJobPriority(CDeviceFileCri::getInstance(), pFileHandle, priority);
}

// Moves the device's job for this file in front of the first job with a higher
// priority value. False if the device has no job for the file.
bool CDeviceFile::updateJobPriority(CWorkThread* pDevice, CFileHandle* pFileHandle, int priority) {
    if (pDevice == nullptr) {
        return false;
    }

    for (reslist<CWorkThread*>::iterator it = pDevice->mChildren.begin();
         it != pDevice->mChildren.end(); it++) {
        CDeviceFileJob* job = CDeviceFileJob::convertToFileJob(*it);
        if (job->mHandle == pFileHandle) {
            if (pDevice->mChildren.size() == 1) {
                pFileHandle->mPriority = priority;
                return true;
            }

            pDevice->mChildren.erase(it);
            reslist<CWorkThread*>::iterator pos = pDevice->mChildren.begin();
            if (pos != pDevice->mChildren.end()) {
                for (++pos; pos != pDevice->mChildren.end(); pos++) {
                    CFileHandle* handle = CDeviceFileJob::convertToFileJob(*pos)->mHandle;
                    if (handle != nullptr && priority < (int)handle->mPriority) {
                        pFileHandle->mPriority = priority;
                        pDevice->mChildren.insert(pos, job);
                        return true;
                    }
                }
            }
            pFileHandle->mPriority = priority;
            pDevice->mChildren.push_back(job);
            return true;
        }
    }
    return false;
}

void CDeviceFile::addHandleFallback(CFileHandle* pHandle, unsigned long allocHandle) {
    pHandle->addFallbackHandle(allocHandle);
}

void CDeviceFile::setHandleTailAlloc(CFileHandle* pFileHandle) {
    pFileHandle->mFlags |= CFileHandle::FLAG_TAIL;
}

void CDeviceFile::setHandleOptimalAlloc(CFileHandle* pFileHandle) {
    pFileHandle->mFlags |= CFileHandle::FLAG_OPTIMAL;
}

bool CDeviceFile::wkStandbyLogin() {
    if (CDevice::isColdStartReady()) {
        CDeviceFileDvd::create("CDeviceFileDvd", this);
        CDeviceFileCri::create("CDeviceFileCri", this);

        sDriveCheckFlag = 1;
        return CWorkThread::wkStandbyLogin();
    }
    return false;
}

bool CDeviceFile::wkStandbyLogout() {
    // Log out only when the child list is empty and the work-system/lib
    // singletons have been released.
    if (mChildren.empty() && CWorkSystem::getInstance() == nullptr && CLib::getInstance() == nullptr) {
        return CWorkThread::wkStandbyLogout();
    }
    return false;
}

void CDeviceFile::addLanguagePathTable(const char* const* paths) {
    sSubstLangPathTable[sSubstLangPathCount++] = paths;
}

// Replaces a language dependent part of the path: the first string of a table entry is searched
// for, the others are its versions by language.
void CDeviceFile::substLangPath(char* pPath) {
    char* found;
    const char* const** pTable;
    int count;
    u8 lang;
    int i;
    const char* search;

    lang = CDeviceSC::getLanguage();
    s8 langOverride = sLanguageOverride;
    if (langOverride >= 0) {
        lang = langOverride;
    }
    if (lang == 0) return;

    if (CDeviceSC::getLanguage() > 5) {
        lang = 1;
    }

    count = sSubstLangPathCount;
    pTable = sSubstLangPathTable;
    for (i = 0; i < count; i++) {
        search = pTable[0][0];
        found = strstr(pPath, search);
        if (found != NULL) {
            memcpy(found, sSubstLangPathTable[i][lang + 1], strlen(search));
            return;
        }
        pTable++;
    }
}

void CDeviceFile::setLangOverride(u8 lang) {
    sLanguageOverride = lang;
}

void CDeviceFile::clearLangOverride() {
    sLanguageOverride = -1;
}

void CDeviceFile::setDriveCheck(u8 enable) {
    sDriveCheckFlag = enable;
}

int CDeviceFile::isDriveCheck() {
    return sDriveCheckFlag;
}

CEventFile::CEventFile(CBM cbm, CFileHandle* handle) {
    mResult = cbm;
    mFileHandle = handle;
    mAllocHandle = handle->mAllocHandle;
    mName = handle->mName.c_str();
    mData = handle->mDest;
    mLength = handle->mLength;
    field_18 = handle->unk2C;
    mRsrc = handle->getRsrc();
}

u8* CEventFile::getFileDataPtr() {
    return mFileHandle->getData();
}

// Not used.
ml::FixStr<256> sDeviceFileStaticState;
