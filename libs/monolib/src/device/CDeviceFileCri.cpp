#include "monolib/device.hpp"
#include "monolib/core.hpp"
#include <revolution/DVD.h>
#include <revolution/os/OSCache.h>
#include <string.h>

// Not used. (name-guess)
static ml::FixStr<128> sFileCriState;

CDeviceFileCri::CDeviceFileCri(const char* pName, CWorkThread* pParent)
    : CWorkThread(pName, pParent, 0x100) {
    mState = FILE_STATE_OPEN;
    mActiveWorkID = (WORK_ID)-1;
    unk1D0 = 0;
    mADXFHandle = nullptr;
    mIdleCounter = 0;
    mRetryCounter = 0;
    mExceptionPending = 0;
    mTimeoutCounter = 0;

    sInstance = this;

    mtl::ALLOC_HANDLE handle = CDevice::getDevSys2Handle();
    mBuffer = static_cast<u8*>(mtl::MemManager::allocate_head(handle, 0x800, 0x20));

    CException::AddToGlobalArray(this);
}

CDeviceFileCri::~CDeviceFileCri() {
    CException::RemoveFromGlobalArray(this);
    sInstance = nullptr;
    if (mBuffer != nullptr) {
        mtl::MemManager::deallocate(mBuffer);
        mBuffer = nullptr;
    }
}

bool CDeviceFileCri::checkDriveStatus() {
    if (CWorkSystem::isOff()) return true;
    if (!CDeviceFile::isDriveCheck()) return true;
    
    int status = DVDGetDriveStatus();

    if (status == DVD_STATE_FATAL) {
        // Fatal DVD error: raise the global exception handler, then fall
        // through to the shared "keep running" tail below.
        CException::logExceptionMessage("FATAL");
    } else if (status == DVD_STATE_WRONG_DISK_ID) {
        // The drive can recover from these errors: show the message, unless an exception is up
        // already, and stay busy.
        if (!isException()) {
            CException::createException(this, sNoDiscMessage, 4);
        }
        return false;
    } else if (status == DVD_STATE_DISK_ERROR) {
        if (!isException()) {
            CException::createException(this, sReadErrorMessage, 4);
        }
        return false;
    } else if (status == DVD_STATE_NO_DISK) {
        if (!isException()) {
            CException::createException(this, sNoDiscMessage, 4);
        }
        return false;
    }

    return true;
}

CDeviceFileCri* CDeviceFileCri::getInstance() { return sInstance; }

void CDeviceFileCri::closeAdxfHandle() {
    if (sInstance == nullptr) return;
    if (sInstance->mADXFHandle == nullptr) return;
    
    ADXF_Stop(sInstance->mADXFHandle);
    ADXF_Close(sInstance->mADXFHandle);
    sInstance->mADXFHandle = nullptr;
}

// Streams are read in whole sectors.
static inline int roundUpToSector(int size) {
    int rem = size % 0x800u;
    if (rem != 0) {
        return size + 0x800 - rem;
    }
    return size;
}

int CDeviceFileCri::getFileSize(const char* pPath, int substLang) {
    ml::FixStr<256> path(pPath);
    if (substLang != 0) {
        CDeviceFile::substLangPath(path.mString);
    }

    // The pack archive is named by the first directory of the path.
    ml::FixStr<128> name;
    if (pPath[0] == '/') {
        name = pPath + 1;
    } else {
        name = pPath;
    }
    int pos = name.find("/");
    if (pos != -1) {
        name.slice(pos);
    }

    int size = CWorkSystemPack::getPackFileSize(name.c_str(), pPath);
    if (size > -1) return size;

    int entrynum = DVDConvertPathToEntrynum(path.c_str());
    if (entrynum < 0) return size;

    DVDFileInfo fileInfo;
    if (!DVDFastOpen(entrynum, &fileInfo)) return size;

    int length = roundUpToSector(fileInfo.size);

    DVDClose(&fileInfo);
    return length;
}

// The child as a DVD read job, or null if it is some other thread.
static inline CDeviceFileJobReadDvd* toReadDvdJob(CWorkThread* child) {
    if (child == nullptr) {
        return nullptr;
    }
    if (child->mType != CWorkThread::THREAD_CDEVICEFILEJOBREADDVD) {
        return nullptr;
    }
    return static_cast<CDeviceFileJobReadDvd*>(child);
}

inline CDeviceFileJobReadDvd* CDeviceFileCri::getFirstJob() {
    return toReadDvdJob(mChildren.front());
}

void CDeviceFileCri::cancelJobsForPath(const char* pPath) {
    for (reslist<CWorkThread*>::iterator it = sInstance->mChildren.begin();
         it != sInstance->mChildren.end(); it++) {
        CDeviceFileJobReadDvd* job = toReadDvdJob(*it);
        if (job != nullptr) {
            job->cancel(pPath);
        }
    }
}

void CDeviceFileCri::cancel(CFileHandle* pHandle) {
    for (reslist<CWorkThread*>::iterator it = sInstance->mChildren.begin();
         it != sInstance->mChildren.end(); it++) {
        CDeviceFileJobReadDvd* job = toReadDvdJob(*it);
        if (job != nullptr && job->cancel(pHandle)) {
            break;
        }
    }
}

// Drops the job being read and closes its stream.
void CDeviceFileCri::abortRead() {
    if (sInstance->mChildren.size() == 0) {
        return;
    }
    CDeviceFileJobReadDvd* job = sInstance->getFirstJob();
    if (sInstance->mADXFHandle != nullptr) {
        ADXF_Stop(sInstance->mADXFHandle);
        ADXF_GetNumReqSct(sInstance->mADXFHandle);
        ADXF_Close(sInstance->mADXFHandle);
        sInstance->mADXFHandle = nullptr;
    }
    CDeviceFile::removeFileJob(job);
    sInstance->mState = FILE_STATE_OPEN;
}

// FILE_STATE_OPEN: opens the stream of the first job once that job is running.
inline bool CDeviceFileCri::openFile() {
    if (mChildren.empty()) {
        return false;
    }
    if (!mChildren.front()->isRunning() || mChildren.front()->isNoEvent()) {
        return false;
    }

    CDeviceFileJobReadDvd* job = getFirstJob();
    job->mIsStarted = 1;
    mADXFHandle = ADXF_OpenNw(job->mHandle->getReadPath(), nullptr);
    mState = FILE_STATE_BEGIN_READ;
    return true;
}

// FILE_STATE_BEGIN_READ: waits for the stream to open, then allocates the read buffer.
bool CDeviceFileCri::beginRead() {
    CDeviceFileJobReadDvd* job = getFirstJob();
    if (job == nullptr) return false;

    CFileHandle* handle = job->mHandle;
    if (ADXF_IsOpened(mADXFHandle) == 0) {
        if (ADXF_GetNumReqSct(mADXFHandle) == ADXF_STAT_ERROR) {
            handle->call(CBM_FAILED);
            abortRead();
        }
        return false;
    }

    int fileSize = roundUpToSector(ADXF_GetFsizeByte(mADXFHandle));
    u32 length = fileSize;
    ADXF_GetFsizeSct(mADXFHandle);
    if (fileSize <= 0) {
        handle->call(CBM_FAILED);
        abortRead();
        return false;
    }

    // Without a requested length read the whole file; never read past its end.
    if (handle->mLength != 0) {
        length = handle->mLength;
    }
    u32 end = length + handle->mReadOffset;
    if (end > (u32)fileSize) {
        length -= end - fileSize;
    }
    handle->prepareBuffer(length, 0x20, 0x800);
    if (handle->mFlags & CFileHandle::FLAG_ALLOC_FAILED) {
        // The buffer could not be allocated.
        handle->call(CBM_FAILED);
        abortRead();
        return false;
    }

    mTimeoutCounter = 0;
    if (handle->mReadOffset != 0) {
        mState = FILE_STATE_SEEK;
        return true;
    }
    mState = FILE_STATE_READ_SECTORS;
    return false;
}

// FILE_STATE_SEEK: seeks to the requested offset. An offset inside a sector goes
// through the scratch buffer.
inline bool CDeviceFileCri::seekToOffset() {
    if (--mTimeoutCounter > 0) {
        return false;
    }

    CFileHandle* handle = getFirstJob()->mHandle;
    u32 sectors = handle->mReadOffset / 0x800;
    if (sectors != 0) {
        ADXF_Seek(mADXFHandle, sectors, ADXF_SEEK_SET);
    }
    if (handle->mReadOffset % 0x800 != 0) {
        ADXF_ReadNw(mADXFHandle, 1, mBuffer);
        mState = FILE_STATE_COPY_HEAD;
    } else {
        mState = FILE_STATE_READ_SECTORS;
        return false;
    }
    return true;
}

// FILE_STATE_COPY_HEAD: copies the first, partly wanted sector out of the scratch buffer.
bool CDeviceFileCri::readChunk() {
    CDeviceFileJobReadDvd* job = getFirstJob();
    int status = ADXF_GetNumReqSct(mADXFHandle);
    if (status == ADXF_STAT_STOP || status == ADXF_STAT_READING) return false;

    if (status == ADXF_STAT_READEND) {
        CFileHandle* handle = job->mHandle;
        u32 offset = handle->mReadOffset % 0x800;
        u32 size = 0x800 - offset;
        if (size > handle->mLength) {
            size = handle->mLength;
        }
        memcpy(handle->mData + handle->mReadSize, mBuffer + offset, size);
        DCFlushRangeNoSync(handle->mData + handle->mReadSize, size);
        handle->advanceReadProgress(size);

        if (handle->isReadDone()) {
            ADXF_Stop(mADXFHandle);
            ADXF_Close(mADXFHandle);
            mADXFHandle = nullptr;
            mActiveWorkID = job->mWorkID;
            mIdleCounter = 0;
            mState = FILE_STATE_WAIT_JOB_END;
            return true;
        }
    } else {
        job->mHandle->call(CBM_FAILED);
        abortRead();
        return false;
    }

    mState = FILE_STATE_READ_SECTORS;
    return true;
}

// FILE_STATE_READ_SECTORS: reads all whole sectors straight into the handle's buffer.
inline void CDeviceFileCri::readSectors() {
    if (--mTimeoutCounter > 0) {
        return;
    }

    CFileHandle* handle = getFirstJob()->mHandle;
    u32 remaining = handle->getRemaining();
    if (remaining > 0x800) {
        ADXF_ReadNw(mADXFHandle, remaining / 0x800, handle->mData + handle->mReadSize);
        mState = FILE_STATE_WAIT_SECTORS;
    } else {
        mState = FILE_STATE_READ_TAIL;
    }
}

// FILE_STATE_WAIT_SECTORS: waits for the whole sectors.
bool CDeviceFileCri::advanceSector() {
    CDeviceFileJobReadDvd* job = getFirstJob();
    int status = ADXF_GetNumReqSct(mADXFHandle);
    if (status == ADXF_STAT_STOP || status == ADXF_STAT_READING) return false;

    if (status == ADXF_STAT_READEND) {
        CFileHandle* handle = job->mHandle;
        u32 remaining = handle->getRemaining();
        handle->advanceReadProgress(remaining / 0x800 * 0x800);

        if (handle->isReadDone()) {
            ADXF_Stop(mADXFHandle);
            ADXF_Close(mADXFHandle);
            mADXFHandle = nullptr;
            mActiveWorkID = job->mWorkID;
            mState = FILE_STATE_WAIT_JOB_END;
            mIdleCounter = 0;
            return true;
        }
    } else {
        job->mHandle->mReadSize = 0;
        job->mHandle->call(CBM_FAILED);
        abortRead();
        return false;
    }

    mState = FILE_STATE_READ_TAIL;
    return true;
}

// FILE_STATE_READ_TAIL: reads the last, partly wanted sector into the scratch buffer.
inline void CDeviceFileCri::readTail() {
    CFileHandle* handle = getFirstJob()->mHandle;
    if (handle->getRemaining() != 0) {
        ADXF_ReadNw(mADXFHandle, 1, mBuffer);
    }
    mState = FILE_STATE_COPY_TAIL;
}

// FILE_STATE_COPY_TAIL: copies the last sector out of the scratch buffer.
bool CDeviceFileCri::copyTail() {
    CDeviceFileJobReadDvd* job = getFirstJob();
    int status = ADXF_GetNumReqSct(mADXFHandle);
    if (status == ADXF_STAT_STOP || status == ADXF_STAT_READING) return false;

    if (status == ADXF_STAT_READEND) {
        CFileHandle* handle = job->mHandle;
        int remaining = handle->getRemaining();
        if (remaining > 0) {
            memcpy(handle->mData + handle->mReadSize, mBuffer, remaining);
            DCFlushRange(handle->mData + handle->mReadSize, remaining);
        }
        handle->advanceReadProgress(remaining);

        ADXF_Stop(mADXFHandle);
        ADXF_Close(mADXFHandle);
        mADXFHandle = nullptr;
        mActiveWorkID = job->mWorkID;
    } else {
        job->mHandle->call(CBM_FAILED);
        abortRead();
        return false;
    }

    mIdleCounter = 0;
    mState = FILE_STATE_WAIT_JOB_END;
    return true;
}

// FILE_STATE_WAIT_JOB_END: waits until the finished job is gone; reports a failure to a job
// that stays for 30 frames.
inline void CDeviceFileCri::waitForJobEnd() {
    if (!mChildren.empty() && mActiveWorkID == mChildren.front()->mWorkID &&
        !mChildren.front()->isNoEvent()) {
        if (++mIdleCounter < 30) {
            return;
        }
        getFirstJob()->callCBM3();
        mIdleCounter = 0;
    }
    mState = FILE_STATE_OPEN;
}

void CDeviceFileCri::wkUpdate() {
    if (!checkDriveStatus()) return;

    switch (mState) {
    case FILE_STATE_OPEN:
        if (!openFile()) {
            break;
        }
    case FILE_STATE_BEGIN_READ:
        if (!beginRead()) {
            break;
        }
    case FILE_STATE_SEEK:
        if (!seekToOffset()) {
            break;
        }
    case FILE_STATE_COPY_HEAD:
        if (!readChunk()) {
            break;
        }
    case FILE_STATE_READ_SECTORS:
        readSectors();
        break;
    case FILE_STATE_WAIT_SECTORS:
        advanceSector();
        break;
    case FILE_STATE_READ_TAIL:
        readTail();
        break;
    case FILE_STATE_COPY_TAIL:
        copyTail();
        break;
    case FILE_STATE_WAIT_JOB_END:
        waitForJobEnd();
        break;
    }
}

bool CDeviceFileCri::wkStandbyLogin() {
    return CWorkThread::wkStandbyLogin();
}

bool CDeviceFileCri::wkStandbyLogout() {
    if (mChildren.empty()) {
        CWorkSystem* ws = CWorkSystem::getInstance();
        if (ws == nullptr) {
            CLib* clib = CLib::getInstance();
            if (clib == nullptr) {
                return CWorkThread::wkStandbyLogout();
            }
        }
    }
    return false;
}

bool CDeviceFileCri::wkStandbyExceptionRetry(u32 wid) {
    bool result = checkDriveStatus();
    
    if (!result) {
        if (mExceptionPending) {
            mExceptionPending = false;
            return true;
        }
        mRetryCounter = 0;
        return false;
    }
    
    mExceptionPending = true;

    u32 maxRetries = CDeviceVI::getTargetFramerate() * 6;

    mRetryCounter++;
    if (mRetryCounter < maxRetries) {
        CException::setGlobalMessage(sRetryMessage[0]);
        return false;
    }
    
    mExceptionPending = false;
    return true;
}

// Stops and closes the ADXF stream.
void CDeviceFileCri::onException() {
    if (sInstance != nullptr && sInstance->mADXFHandle != nullptr) {
        ADXF_Stop(sInstance->mADXFHandle);
        ADXF_GetNumReqSct(sInstance->mADXFHandle);
        ADXF_Close(sInstance->mADXFHandle);
        sInstance->mADXFHandle = nullptr;
    }
}

void CDeviceFileCri::setNoDiscMessage(const char* pData) { sNoDiscMessage = pData; }
void CDeviceFileCri::setReadErrorMessage(const char* pData) { sReadErrorMessage = pData; }
void CDeviceFileCri::setRetryMessage(const char* pData) { sRetryMessage[0] = pData; }

// Shown for a missing or wrong disc, for a read error, and while
// wkStandbyExceptionRetry() waits; the game sets them (name-guesses).
const char* CDeviceFileCri::sNoDiscMessage = "";
const char* CDeviceFileCri::sReadErrorMessage = "";
const char* CDeviceFileCri::sRetryMessage[2] = { "", nullptr };

CDeviceFileCri* CDeviceFileCri::sInstance;
