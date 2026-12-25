// CDeviceFontLoader - Font file loading work thread

#include <string.h>
#include <types.h>

#include "monolib/work.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceFontLoader.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/util/MemManager.hpp"

CDeviceFontLoader::CDeviceFontLoader(const char* pName, CWorkThread* pParent)
    : CWorkThread(pName, pParent, 0) {
    mFileName[0] = '\0';
    mFileNameLen = 0;
    mFileHandle = nullptr;
    mType = CWorkThread::THREAD_CDEVICEFONTLOADER;
}

CDeviceFontLoader::~CDeviceFontLoader() {}

void CDeviceFontLoader::setFontPath(u32 fontArg, const char* pPath) {
    mFontArg = fontArg;
    mFileNameLen = strlen(pPath);
    strcpy(mFileName, pPath);
}

bool CDeviceFontLoader::wkStandbyLogin() {
    if (!CWorkSystemPack::arePacksLoaded()) {
        return false;
    }

    if (CDeviceFile::getInstance() != nullptr && CDeviceFile::isInitialized()) {
        mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM1(), mFileName, this, 0, 0);
        CDeviceFile::tryUpdateJobPriority(mFileHandle, 0);
        CDeviceFile::setHandleTailAlloc(mFileHandle);
        return CWorkThread::wkStandbyLogin();
    }

    return false;
}

bool CDeviceFontLoader::wkStandbyLogout() {
    if (mFileHandle != nullptr) {
        CDeviceFile::cancel(mFileHandle);
        mFileHandle = nullptr;
    }

    if (mChildren.empty()) {
        return CWorkThread::wkStandbyLogout();
    }

    return false;
}

bool CDeviceFontLoader::OnFileEvent(CEventFile* pEventFile) {
    if (pEventFile->mFileHandle == mFileHandle) {
        if (pEventFile->mResult == CBM_DONE) {
            u8* pData = mFileHandle->mData;
            mFileHandle->mData = nullptr;
            CDeviceFont::createFontInfo(mFontArg, pData);
            wkSetEvent(EVT_NONE);
        }

        mFileHandle = nullptr;
    }

    return true;
}
