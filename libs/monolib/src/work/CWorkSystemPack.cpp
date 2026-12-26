// CWorkSystemPack, the registry of pack and arc files, and its two item classes.

#include <harness_catalog.h>
#include <cstring>
#include <criware/cri_adxf.h>
#include <revolution/ARC.h>
#include "monolib/core/CArcItem.hpp"
#include "monolib/core/CPackItem.hpp"
#include "monolib/core.hpp"
#include "monolib/device.hpp"
#include "monolib/util.hpp"
#include "monolib/work.hpp"
#include "monolib/util/CPathUtil.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkSystemPack.hpp"

// Pack work-memory region handle.
static mtl::ALLOC_HANDLE sWorkPackMemHandle = mtl::INVALID_HANDLE;

CWorkSystemPack* CWorkSystemPack::spInstance;
const char* const* CWorkSystemPack::spPkhFilenames;
const char* const* CWorkSystemPack::spStaticArcFilenames;

CWorkSystemPack::CWorkSystemPack(const char* pName, CWorkThread* pParent)
    : CWorkThread(pName, pParent, 0) {
    spInstance = this;
    mType = CWorkThread::THREAD_CWORKSYSTEMPACK;

    // Node arrays: the arc list starts with one free slot, the pack list with 16.
    mArcList.reserve(CWorkThreadSystem::getWorkMem(), 1);
    mPackList.reserve(CWorkThreadSystem::getWorkMem(), 16);

    // Files that are always registered.
    const char* const* p = spStaticArcFilenames;
    if (p != nullptr) {
        const char* const* it = p - 1;
        while (*++it != nullptr) {
            registerArcFile(*it);
        }
    }
    const char* const* q = spPkhFilenames;
    if (q != nullptr) {
        const char* const* jt = q - 1;
        while (*++jt != nullptr) {
            registerPackFile(*jt, -1);
        }
    }
}

CWorkSystemPack::~CWorkSystemPack() {
    spInstance = nullptr;
}

// name-guess: CDeviceFileCri::getFileSize() returns the result. Size in bytes of
// the file pPath, from the arcs or from the pack pName; -1 if neither holds it.
s32 CWorkSystemPack::getPackFileSize(const char* pName, const char* pPath) {
    const char* pkbPath;
    u32 sector;
    u32 index;
    u32 size; // bytes in an arc, sectors in a pack
    void* data;

    if (findPackResource(pPath, &data, &size)) {
        return (s32)size;
    }
    if (findPackFile(pName, pPath, &pkbPath, &sector, &index, &size)) {
        return (s32)(size << 11);
    }
    return -1;
}

bool CWorkSystemPack::findPackFile(const char* pName, const char* pPath, const char** outPkbPath,
                                   u32* outSector, u32* outIndex, u32* outSectorCount) {
    const char* pFile = ml::CPathUtil::getFilePtrFromPath(pPath);
    PackItemList::iterator it = spInstance->mPackList.begin();
    PackItemList::iterator end = spInstance->mPackList.end();
    for (; it != end; ++it) {
        bool diff = strcmp((*it)->mBaseName.c_str(), pName) != 0;
        if (!diff) {
            return (*it)->lookupFile(pFile, outPkbPath, outSector,
                                     outIndex, outSectorCount);
        }
    }
    return false;
}

bool CWorkSystemPack::findPackResource(const char* pPath, void** pOutData, u32* pOutSize) {
    CWorkSystemPack* sys = spInstance;
    ArcItemList::iterator it = sys->mArcList.begin();
    if (it != sys->mArcList.end()) {
        return (*it)->findFileEntry(pPath, pOutData, pOutSize);
    }
    return false;
}

// Store the PKH filenames array pointer for later retrieval by the work system.
void CWorkSystemPack::SavePkhFilenamesArrayPtr(const char* const* pArray) {
    spPkhFilenames = pArray;
}

// Store the static arc filename string pointer for later retrieval by the work system.
void CWorkSystemPack::SaveStaticArcFilenameStringPtr(const char* const* pFilenameStr) {
    spStaticArcFilenames = pFilenameStr;
}

// The item gets the lowest partition index not in use.
void CWorkSystemPack::registerPackFile(const char* pName, int langOverride) {
    int i = 0;
    PackItemList::iterator end = spInstance->mPackList.end();
    while (true) {
        bool found = false;
        for (PackItemList::iterator it = spInstance->mPackList.begin(); it != end; ++it) {
            if (i == (*it)->mAdxPartitionId) {
                found = true;
                break;
            }
        }
        if (!found) break;
        i++;
    }

    CPackItem* newItem = new (CWorkThreadSystem::getWorkMem()) CPackItem(pName, i, langOverride);

    spInstance->mPackList.push_back(newItem);
}

void CWorkSystemPack::registerArcFile(const char* pPath) {
    ml::FixStr<0x100> str = pPath;
    CDeviceFile::substLangPath(str.mString);

    const char* pStr = str.c_str();
    spInstance->mArcList.push_back(new (CWorkThreadSystem::getWorkMem()) CArcItem(pStr));
}

void CWorkSystemPack::removePackFile(const char* pName) {
    PackItemList::iterator it = spInstance->mPackList.begin();
    PackItemList::iterator end = spInstance->mPackList.end();
    while (it != end) {
        bool neq = strcmp((*it)->mBaseName.c_str(), pName) != 0;
        if (!neq) {
            if ((*it) != nullptr) {
                delete *it;
                (*it) = nullptr;
            }
            spInstance->mPackList.erase(it);
            break;
        }
        ++it;
    }
}

// Returns false while CRI loads the partition of a pack other than pExcept.
bool CWorkSystemPack::isPackLoadIdle(CPackItem* pExcept) {
    if (spInstance == nullptr) return false;
    PackItemList::iterator it = spInstance->mPackList.begin();
    PackItemList::iterator end = spInstance->mPackList.end();
    for (; it != end; ++it) {
        if (*it != pExcept && (*it)->mLoadState == CPackItem::LOAD_STATE_LOADING_AHX_ADX_FILE) return false;
    }
    return true;
}

// Search the pack list for an item whose base name matches pName.
bool CWorkSystemPack::hasPackFile(const char* pName) {
    CWorkSystemPack* sys = spInstance;
    if (sys == nullptr) return false;
    PackItemList::iterator it = sys->mPackList.begin();
    PackItemList::iterator end = sys->mPackList.end();
    for (; it != end; ++it) {
        bool match = strcmp((*it)->mBaseName.c_str(), pName) == 0;
        if (match) {
            return true;
        }
    }
    return false;
}

// Returns false while any pack item is still not loaded.
bool CWorkSystemPack::arePacksLoaded() {
    CWorkSystemPack* sys = spInstance;
    if (sys == nullptr) return false;
    for (PackItemList::iterator it = sys->mPackList.begin(); it != spInstance->mPackList.end(); ++it) {
        if ((*it)->isNotLoaded()) return false;
    }
    return true;
}

// Whether every arc file has been read.
bool CWorkSystemPack::areArcsReady() {
    CWorkSystemPack* sys = spInstance;
    if (sys == nullptr) return false;
    for (ArcItemList::iterator it = sys->mArcList.begin(); it != sys->mArcList.end(); it++) {
        if ((*it)->mLoadState != CArcItem::LOAD_STATE_LOADED) return false;
    }
    return true;
}

// Update the arc-item list, then the pack-item list.
void CWorkSystemPack::wkUpdate() {
    for (ArcItemList::iterator it = spInstance->mArcList.begin(); it != spInstance->mArcList.end(); ++it) {
        (*it)->updateLoadState();
    }
    for (PackItemList::iterator it = spInstance->mPackList.begin(); it != spInstance->mPackList.end(); ++it) {
        (*it)->update();
    }
}

// Waits until every arc file and then the header of every pack is loaded.
bool CWorkSystemPack::wkStandbyLogin() {
    for (ArcItemList::iterator it = mArcList.begin(), end = mArcList.end(); it != end; ++it) {
        CArcItem* item = *it;
        if (item->mLoadState != CArcItem::LOAD_STATE_LOADED) {
            item->updateLoadState();
            return false;
        }
    }

    if (sWorkPackMemHandle == mtl::INVALID_HANDLE) {
        sWorkPackMemHandle = mtl::MemManager::create(mtl::MemManager::getHandleMEM2(), 0x12000, "AHX_PKH");
    }

    for (PackItemList::iterator it = mPackList.begin(); it != mPackList.end(); ++it) {
        if ((*it)->isNotLoaded()) {
            (*it)->update();
            return false;
        }
    }

    return CWorkThread::wkStandbyLogin();
}

bool CWorkSystemPack::wkStandbyLogout() {
    for (PackItemList::iterator it = mPackList.begin(); it != mPackList.end(); ++it) {
        CPackItem* item = *it;
        if (item != nullptr) {
            delete item;
            *it = nullptr;
        }
    }

    for (ArcItemList::iterator it = mArcList.begin(); it != mArcList.end(); ++it) {
        CArcItem* aitem = *it;
        if (aitem != nullptr) {
            delete aitem;
            *it = nullptr;
        }
    }

    mArcList.destroy();
    mPackList.destroy();

    mtl::MemManager::erase(sWorkPackMemHandle);
    return CWorkThread::wkStandbyLogout();
}

CPackItem::CPackItem(const char* name, int partitionId, int langOverride) :
mBaseName(),
mPkbFilename(),
mFileHandle(nullptr),
mPackHeader(nullptr),
mArchiveName(name),
mFileHashTable(nullptr),
mFilePath(name),
mFileSectorCounts(nullptr),
mFileSectors(nullptr),
mAdxPartitionId(partitionId),
mLangOverride(langOverride),
mAhxAdxBuffer(nullptr),
mLoadState(LOAD_STATE_NOT_LOADED),
mFileReadFailed(false),
mPackHeaderExternal(false),
mIsAhxAdxFile(false),
mWorkPackDataPtr(nullptr),
mWorkPackDataSize(0) {
    // Check if the file is an adx/ahx pack file from the filename.
    if(std::strstr(name, "adx") != nullptr || std::strstr(name, "ahx") != nullptr){
        mIsAhxAdxFile = true;
    }
}

// A header that lies in an arc file is not freed.
CPackItem::~CPackItem(){
    if(mFileHandle != nullptr){
        CDeviceFile::cancel(mFileHandle);
    }

    if(mPackHeaderExternal){
        mPackHeader = nullptr;
    }

    if(mPackHeader != nullptr){
        mtl::MemManager::deallocate(mPackHeader);
        mPackHeader = nullptr;
    }

    if(mAhxAdxBuffer != nullptr){
        mtl::MemManager::deallocate(mAhxAdxBuffer);
        mAhxAdxBuffer = nullptr;
    }
}

/* Main update tick for pack file loading state machine.
   Transitions through: NOT_LOADED → OPENED_PKH_FILE → (LOADING_AHX_ADX_FILE) → LOADED */
void CPackItem::update(){
    if(mLoadState == LOAD_STATE_NOT_LOADED){
        if(!CWorkSystemPack::areArcsReady()) return;

        if(CWorkSystemPack::findPackResource(mFilePath, &mWorkPackDataPtr, &mWorkPackDataSize)){
            mPackHeaderExternal = true;
            mPackHeader = static_cast<PackHeader*>(mWorkPackDataPtr);
            setupHashTable();
        }else{
            if(mLangOverride >= 0){
                CDeviceFile::setLangOverride(mLangOverride);
            }
            
            mFileHandle = CDeviceFile::readFile(sWorkPackMemHandle, mFilePath, this, 0, 0);
            CDeviceFile::addHandleFallback(mFileHandle, mtl::MemManager::getHandleMEM2());
            
            if(mLangOverride >= 0){
                CDeviceFile::clearLangOverride();
            }
        }

        // Extract base name (without path or extension)
        ml::FixStr<64> tempString = ml::CPathUtil::getNoPathExtName(mFilePath);
        mBaseName = tempString.c_str();

        mPkbFilename = mFilePath;
        ml::CPathUtil::removeExt(mPkbFilename);
        mPkbFilename += ".pkb";
        CDeviceFile::substLangPath(mPkbFilename.mString);

        mLoadState = LOAD_STATE_OPENED_PKH_FILE;
    }else if(mLoadState == LOAD_STATE_OPENED_PKH_FILE){
        if(mFileReadFailed){
            mLoadState = LOAD_STATE_LOADED;
            return;
        }

        if(mPackHeader == nullptr) return;

        if(mIsAhxAdxFile){
            if(!CWorkSystemPack::isPackLoadIdle(this)) return;
            u32 bufferSize = ((mPackHeader->mFiles + 1) * 2 + 0x11a) & ~3;
            mAhxAdxBuffer = (ADXF_PTINFO*)mtl::MemManager::allocate_head(CWorkThreadSystem::getWorkMem(), bufferSize, 4);
            ADXF_LoadPartitionNw(mAdxPartitionId, mPkbFilename.c_str(), nullptr, mAhxAdxBuffer);
            mLoadState = LOAD_STATE_LOADING_AHX_ADX_FILE;
        }else{
            mLoadState = LOAD_STATE_LOADED;
        }
    }else if(mLoadState == LOAD_STATE_LOADING_AHX_ADX_FILE){
        if(ADXF_GetPtStat(mAdxPartitionId) == ADXF_STAT_READEND){
            mLoadState = LOAD_STATE_LOADED;
        }
    }
}

/* Looks up a file by name in the pack's hash table.
   On success, returns true. outSector is the first sector of the file in the pack, or the ADX partition id. */
bool CPackItem::lookupFile(const char* filename, const char** outPkbPath, u32* outSector, u32* outIndex, u32* outSectorCount){
    if(mPackHeader == nullptr){
        return false;
    }

    if(!calculatePackFileHash(filename)){
        return false;
    }

    int hashIndex = findHashIndex(0, mPackHeader->mFiles);
    
    if(hashIndex < 0){
        return false;
    }

    *outPkbPath = mPkbFilename.c_str();

    if(mFileSectors != nullptr){
        *outSector = mFileSectors[hashIndex];
    }else{
        *outSector = mAdxPartitionId;
    }

    *outIndex = hashIndex;
    *outSectorCount = mFileSectorCounts[hashIndex];
    return true;
}

/* Tries to locate the hash of this item in the hash table. If successful,
returns the corresponding index. If not successful, returns -1.

   Each hash table entry is two 32-bit words (hash lower half, then upper
   half) packed into one 8-byte slot, so the table is walked as u32 pairs.
   If the table is small (< 16 entries) a linear scan is used; otherwise a
   binary search descending from the mid index. */
int CPackItem::findHashIndex(int startIndex, int endIndex){
    int length = endIndex - startIndex;

    if(length < 16){
        // Linear scan over the small range.
        u32* entry = (u32*)(mFileHashTable + startIndex);
        int i;
        for(i = startIndex; i < endIndex; i++, entry += 2){
            if(entry[0] == mHashLowerHalf && entry[1] == mHashUpperHalf){
                return i;
            }
        }

        //If the hash couldn't be found, return -1
        return -1;
    }

    // Binary search: narrow down the search space toward the mid index.
    int midIndex = (endIndex + startIndex) / 2;
    u32* entry = (u32*)(mFileHashTable + midIndex);

    /* If the entry at the middle index happens to be the right one, return the index. If not,
    call the function again, choosing the left portion if the value is larger,
    and the right portion otherwise. */
    if(entry[1] == mHashUpperHalf){
        if(entry[0] == mHashLowerHalf){
            //The middle entry matches the values of this item, return the index
            return midIndex;
        }
        if(entry[0] > mHashLowerHalf){
            return findHashIndex(startIndex, midIndex);
        }
        return findHashIndex(midIndex, endIndex);
    }else if(entry[1] > mHashUpperHalf){
        return findHashIndex(startIndex, midIndex);
    }else{
        return findHashIndex(midIndex, endIndex);
    }
}

bool CPackItem::isNotLoaded(){
    return mLoadState != LOAD_STATE_LOADED && !mIsAhxAdxFile;
}

/* Finds the tables behind the pack header. Only a pkh file that is large enough has the
   last one, the first sector of each file. */
void CPackItem::setupHashTable() {
    if(mPackHeader != nullptr){
        mFileHashTable = mPackHeader->mFileHashTable;
        // mFileSectorCounts starts right after the hash table entries
        mFileSectorCounts = (u16*)&mFileHashTable[mPackHeader->mFiles];

        // Check if there is room for mFileSectors after mFileSectorCounts
        u32 sectorCountsEnd = (u32)(mFileSectorCounts + mPackHeader->mFiles);
        if(mPackHeader->mPkhFilesize > sectorCountsEnd - (u32)mPackHeader){
            mFileSectors = (u32*)(mFileSectorCounts + mPackHeader->mFiles);
        }
    }
}

/* Handles async file read completion events.
   On success, takes ownership of the file data as a PackHeader and sets up the hash table.
   On failure, sets mFileReadFailed to move the state machine past the file-open phase. */
bool CPackItem::OnFileEvent(CEventFile* pEventFile){
    if(pEventFile->mFileHandle == mFileHandle){
        if(pEventFile->mResult == CBM_DONE){
            void* data = mFileHandle->mData;
            mFileHandle->mData = nullptr;
            mPackHeader = static_cast<PackHeader*>(data);
            setupHashTable();
        }else{
            mFileReadFailed = true;
        }

        mFileHandle = nullptr;
        return true;
    }

    return false;
}

/* Calculates the hash of the given file name string. This is used to
find where the file is located in the pkb archive using the hash table
in the pkh file. */
bool CPackItem::calculatePackFileHash(const char* filename){
    if(mPackHeader == nullptr){
        return false;
    }

    mHashLowerHalf = 0;
    mHashUpperHalf = 0;

    int length = std::strlen(filename);

    //Return if the string is empty
    if(length == 0){
        return false;
    }

    int revIndex = length - 1;
    u32 count = mPackHeader->mHashValTableLength;

    for(u32 i = 0; i < count; i++){
        u8 val = mPackHeader->mHashValTable[i];
        u32 byteIndex = val / 8;         // which byte of the filename this bit tests
        u8 mask = (u8)(1 << (val % 8)); // bit position within that byte
        if(revIndex >= byteIndex){
            u8 ch = (u8)filename[revIndex - byteIndex];
            u32 bit = (mask & ch) ? 1 : 0;
            if(i >= 32){
                //The index is more than 32, write to the high 32 bit variable
                mHashUpperHalf |= (1 << (i - 32)) * bit;
            }else{
                mHashLowerHalf |= (1 << i) * bit;
            }
        }
    }

    return true;
}

CArcItem::CArcItem(const char* pFilename) :
mBaseName(),
mFileHandle(nullptr),
mLoadState(LOAD_STATE_LOADING),
mFileReadFailed(false),
mFilePath(pFilename),
mFileBuffer(nullptr){
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), pFilename, this, 0, 0);
    ml::FixStr<64> string = ml::CPathUtil::getNoPathExtName(pFilename);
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
    if(mLoadState == LOAD_STATE_LOADING){
        if(mFileReadFailed) mLoadState = LOAD_STATE_LOADED;
        else if(mFileBuffer != nullptr) mLoadState = LOAD_STATE_LOADED;
    }
}

bool CArcItem::findFileEntry(const char* pPath, void** pOutStartAddr, u32* pOutLength){
    if(mFileBuffer == nullptr || mFileReadFailed) return false;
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
        if(pEventFile->mResult == CBM_DONE){
            mFileBuffer = mFileHandle->getData();
            if(!ARCInitHandle(mFileBuffer, &mArcHandle)){
                mFileReadFailed = true;
            }
        }else{
            mFileReadFailed = true;
        }

        mFileHandle = nullptr;
        return true;
    }

    return false;
}
