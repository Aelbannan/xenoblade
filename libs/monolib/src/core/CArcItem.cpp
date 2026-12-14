#define IWORK_EVENT_INLINE_DTOR
#include "monolib/core.hpp"
#include "monolib/device.hpp"
#include "monolib/util.hpp"
#include <revolution/ARC.h>
#include <cstring>

// Retail prologue saves r30+r31 via stmw (-O4,s unit).
CArcItem::CArcItem(const char* pFilename) :
mBaseName(),
mFileHandle(nullptr),
unk2C(0),
mFileReadFailed(0),
mFilePath(pFilename),
mFileBuffer(nullptr){
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), pFilename, this, 0, 0);
    ml::FixStr<64> string = ml::FixStr<64>(false);
    ml::CPathUtil::getNoPathExtName(string, pFilename);
    //This line gets included in the DESTROYBASE extab PC action range
    mBaseName = string.c_str();
}

CArcItem::~CArcItem() {
    CFileHandle* h = mFileHandle;
    if (h != nullptr) {
        CDeviceFile::cancel(h);
    }
    if (mFileBuffer != nullptr) {
        mtl::MemManager::deallocate(mFileBuffer);
        mFileBuffer = nullptr;
    }
}

void CArcItem::updateLoadState(){
    if(unk2C == 0){
        //Won't match with ||. Why do it like this?
        if(mFileReadFailed != 0) unk2C = 2;
        else if(mFileBuffer != nullptr) unk2C = 2;
    }
}

bool CArcItem::findFileEntry(const char* pPath, void** pOutStartAddr, u32* pOutLength){
    if(mFileBuffer == 0 || mFileReadFailed != 0) return false;
    s32 entryNum = ARCConvertPathToEntrynum(&mArcHandle, pPath);
    //Return if the entry number is invalid
    if(entryNum < 0) return false;

    ARCFileInfo fileInfo;
    if(ARCFastOpen(&mArcHandle, entryNum, &fileInfo) != false){
        *pOutStartAddr = ARCGetStartAddrInMem(&fileInfo);
        *pOutLength = ARCGetLength(&fileInfo);
        ARCClose(&fileInfo);
        return true;
    }
    
    return false;
}

bool CArcItem::OnFileEvent(CEventFile* pEventFile){
    if(pEventFile->mFileHandle == mFileHandle){
        if(pEventFile->unk0 == true){
            mFileBuffer = mFileHandle->getData();
            if(!ARCInitHandle(mFileBuffer, &mArcHandle)){
                mFileReadFailed = 1;
            }
        }else{
            mFileReadFailed = 1;
        }

        mFileHandle = 0;
        return true;
    }

    return false;
}

// [.rodata] 0x80524714 (0x1C): sound archive extension strings
extern "C" __declspec(align(4)) const char lbl_eu_80524714[0x1C] = {
    0x41,0x48,0x58,0x5F,0x50,0x4B,0x48,0x00,0x61,0x64,0x78,0x00,
    0x61,0x68,0x78,0x00,0x2E,0x70,0x6B,0x62,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00
};
