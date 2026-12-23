#include "monolib/device/CDeviceFileDvd.hpp"
#include "monolib/core/CRsrc.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFileJobReadDvd.hpp"
#include "monolib/device/CFileHandle.hpp"

#include <revolution/DVD.h>
#include <string.h>

inline bool CWorkThread::isRunning() const {
    return !isException() && (mState == THREAD_STATE_LOGIN || mState == THREAD_STATE_RUN);
}

CDeviceFileDvd::CDeviceFileDvd(const char* pName, CWorkThread* pParent)
    : CWorkThread(pName, pParent, 0x100) {
    mState = 0;
    mActiveWorkID = (WORK_ID)-1;
    mTransferredSize = 0;
    mFileOpen = false;
    mRetryCounter = 0;
    spInstance = this;
}

CDeviceFileDvd::~CDeviceFileDvd() {
    spInstance = nullptr;
}

CDeviceFileDvd* CDeviceFileDvd::getInstance() { return spInstance; }

int CDeviceFileDvd::getFileSize(const char* pPath, int param) {
    DVDFileInfo fileInfo;

    int entrynum = DVDConvertPathToEntrynum(pPath);
    if (entrynum < 0) return -1;

    if (!DVDFastOpen(entrynum, &fileInfo)) return -1;

    int size = fileInfo.size;
    DVDClose(&fileInfo);
    return size;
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

inline CDeviceFileJobReadDvd* CDeviceFileDvd::getFirstJob() {
    return toReadDvdJob(mChildren.front());
}

void CDeviceFileDvd::isRequestFile(const char* pPath) {
    for (reslist<CWorkThread*>::iterator it = spInstance->mChildren.begin();
         it != spInstance->mChildren.end(); it++) {
        CDeviceFileJobReadDvd* job = toReadDvdJob(*it);
        if (job != nullptr) {
            job->cancel(pPath);
        }
    }
}

void CDeviceFileDvd::cancel(CFileHandle* pHandle) {
    for (reslist<CWorkThread*>::iterator it = spInstance->mChildren.begin();
         it != spInstance->mChildren.end(); it++) {
        CDeviceFileJobReadDvd* job = toReadDvdJob(*it);
        if (job != nullptr) {
            job->cancel(pHandle);
        }
    }
}

// Drops the job being read.
void CDeviceFileDvd::cancelCurrent() {
    CDeviceFileJobReadDvd* job = spInstance->getFirstJob();
    if (spInstance->mFileOpen) {
        DVDClose(&job->mDvdFileInfo);
    }
    CDeviceFile::removeFileJob(job);
    spInstance->mState = 4;
}

// State 0: opens the file of the first job once that job is running.
bool CDeviceFileDvd::transState0() {
    if (mChildren.empty()) {
        return false;
    }
    if (!mChildren.front()->isRunning() || mChildren.front()->isNoEvent()) {
        return false;
    }

    CDeviceFileJobReadDvd* job = getFirstJob();
    job->unk210 = 1;
    CFileHandle* handle = job->mHandle;

    int entrynum = DVDConvertPathToEntrynum(job->getFilename());
    if (entrynum < 0) {
        handle->call(CBM_3);
        cancelCurrent();
        return false;
    }
    if (!DVDFastOpen(entrynum, &job->mDvdFileInfo)) {
        handle->call(CBM_3);
        cancelCurrent();
        return false;
    }
    mFileOpen = true;

    // Without a requested length read the whole file; never read past its end.
    u32 length = job->mDvdFileInfo.size;
    u32 fileSize = length;
    if (handle->mLength != 0) {
        length = handle->mLength;
    }
    u32 end = length + handle->mReadOffset;
    if (end > fileSize) {
        length -= end - fileSize;
    }
    handle->destroy(length, 32, 32);
    mState = 1;
    return true;
}

// State 3: follows the read until it is done, canceled or failed.
bool CDeviceFileDvd::transState3() {
    CDeviceFileJobReadDvd* job = getFirstJob();
    s32 status = DVDGetCommandBlockStatus(&job->mDvdFileInfo.block);

    if (status >= DVD_STATE_IDLE && status <= DVD_STATE_WAITING) {
        CFileHandle* handle = job->mHandle;
        u32 transferred = DVDGetTransferredSize(&job->mDvdFileInfo.block);
        // Never report more than was asked for: reads are rounded up.
        u32 progress = transferred - mTransferredSize;
        u32 remaining = handle->mLength - handle->unk10;
        handle->advanceReadProgress(remaining < progress ? remaining : progress);
        mTransferredSize = transferred;

        if (!handle->unkInline2() && !job->isNoEvent()) {
            return false;
        }

        DVDClose(&job->mDvdFileInfo);
        mFileOpen = false;
        if (status != DVD_STATE_IDLE) {
            handle->unk10 = 0;
            handle->call(CBM_3);
            cancelCurrent();
            return false;
        }
        mActiveWorkID = job->mWorkID;
    } else {
        DVDClose(&job->mDvdFileInfo);
        mFileOpen = false;

        switch (status) {
        case DVD_STATE_FATAL:
            // An error occurred.
            job->mErrorText = "\x83\x47\x83\x89\x81\x5b\x82\xaa\x94\xad\x90\xb6\x82\xb5\x82\xdc\x82\xb5\x82\xbd\x81\x42";
            break;
        case DVD_STATE_NO_DISK:
            // Please insert the correct disc.
            job->mErrorText = "\x8b\x90\x90\x5f\x82\xcc\x83\x66\x83\x42\x83\x58\x83\x4e\x82\xf0\x83\x5a\x83\x62\x83\x67\x82\xb5\x82\xc4\x82\xad\x82\xbe\x82\xb3\x82\xa2\x81\x42";
            break;
        case DVD_STATE_WRONG_DISK_ID:
            job->mErrorText = "\x8b\x90\x90\x5f\x82\xcc\x83\x66\x83\x42\x83\x58\x83\x4e\x82\xf0\x83\x5a\x83\x62\x83\x67\x82\xb5\x82\xc4\x82\xad\x82\xbe\x82\xb3\x82\xa2\x81\x42";
            break;
        case DVD_STATE_7:
            // The motor has stopped.
            job->mErrorText = "\x83\x82\x81\x5b\x83\x5e\x81\x5b\x82\xaa\x8e\x7e\x82\xdc\x82\xc1\x82\xc4\x82\xa2\x82\xdc\x82\xb7\x81\x42";
            break;
        case DVD_STATE_DISK_ERROR:
            // The disc could not be read.
            job->mErrorText = "\x83\x66\x83\x42\x83\x58\x83\x4e\x82\xf0\x93\xc7\x82\xdf\x82\xdc\x82\xb9\x82\xf1\x82\xc5\x82\xb5\x82\xbd\x81\x42\x8f\xda\x82\xb5\x82\xad\x82\xcd\x81\x45\x81\x45\x81\x45";
            break;
        }

        job->mHandle->unk10 = 0;
        if (status != DVD_STATE_FATAL) {
            job->mHandle->call(CBM_3);
            cancelCurrent();
        } else {
            job->mHandle->call(CBM_3);
            cancelCurrent();
        }
        return false;
    }

    mState = 4;
    return true;
}

// State 1: starts the asynchronous read into the handle's buffer.
inline bool CDeviceFileDvd::startRead() {
    CDeviceFileJobReadDvd* job = getFirstJob();
    CFileHandle* handle = job->mHandle;

    // The DVD library reads multiples of 32 bytes.
    u32 size = handle->mLength;
    if (!DVDReadAsyncPrio(&job->mDvdFileInfo, handle->mData + handle->unk10,
                          size % 32 != 0 ? size + 32 - size % 32 : size,
                          handle->mReadOffset, nullptr, 2)) {
        DVDClose(&job->mDvdFileInfo);
        mFileOpen = false;
        handle->call(CBM_3);
        cancelCurrent();
        return false;
    }
    mRetryCounter = 10;
    mTransferredSize = 0;
    mState = 2;
    return true;
}

// State 2: waits a few frames for the drive to get ready.
inline bool CDeviceFileDvd::pollDrive() {
    s32 status = DVDGetDriveStatus();
    if (status >= DVD_STATE_IDLE && status <= DVD_STATE_WAITING) {
        mState = 3;
        return true;
    }
    if (--mRetryCounter <= 0) {
        mState = 3;
        return true;
    }
    return false;
}

void CDeviceFileDvd::wkUpdate() {
    switch (mState) {
    case 0:
        if (!transState0()) {
            break;
        }
    case 1:
        if (!startRead()) {
            break;
        }
    case 2:
        if (!pollDrive()) {
            break;
        }
    case 3:
        if (!transState3()) {
            break;
        }
    case 4:
        // Wait until the finished job is gone.
        if (mChildren.empty() || mActiveWorkID != mChildren.front()->mWorkID ||
            mChildren.front()->isNoEvent()) {
            mState = 0;
        }
        break;
    }
}

bool CDeviceFileDvd::wkStandbyLogin() {
    DVDInit();
    return CWorkThread::wkStandbyLogin();
}

bool CDeviceFileDvd::wkStandbyLogout() {
    // Log out only when there are no pending file jobs and the work/CLib
    // systems are already gone.
    if (mChildren.empty() && CWorkSystem::getInstance() == nullptr &&
        CLib::getInstance() == nullptr) {
        return CWorkThread::wkStandbyLogout();
    }
    return false;
}

bool CDeviceFileDvd::wkStandbyExceptionRetry(WORK_ID param) {
    if (mState == 3) {
        getFirstJob()->mHandle->unk10 = 0;
        mState = 4;
    }
    return true;
}

CDeviceFileDvd* CDeviceFileDvd::spInstance;
