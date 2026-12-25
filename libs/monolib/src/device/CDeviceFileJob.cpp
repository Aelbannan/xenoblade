#include "monolib/device.hpp"

CDeviceFileJob::CDeviceFileJob(const char* pName, CWorkThread* pParent):
CWorkThread(pName, pParent, 0),
mHandle(nullptr),
mErrorText(true),
unk20C(0),
mIsStarted(0){
    mType = THREAD_CDEVICEFILEJOB;
}

bool CDeviceFileJob::cancel(const char* pFilename){
    return false;
}

bool CDeviceFileJob::cancel(CFileHandle* pHandle){
    return false;
}
