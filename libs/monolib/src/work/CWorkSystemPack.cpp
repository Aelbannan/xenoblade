// Pack / arc file registry: CWorkSystemPack and the two item classes it lists.
// One retail TU: all three share one string pool (retail @stringBase0, after the
// typestrs of CArcItem) and the pack work-memory handle.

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
#include "monolib/device/CDeviceFileCri.hpp" // DevFile_SubstLangPath

// Pack work-memory region handle.
static u32 sWorkPackMemHandle = 0xFFFFFFFF;

CWorkSystemPack* sWorkSystemPackInstance;
const char* const* spPkhFilenamesArray;
const char* const* spStaticArcFilenames[2];

extern "C" bool func_804DDD54(const char* pName, const char* pPath, char** outPkbPath,
                   u32* outEntryId, u32* outIndex, u32* outFileId);
extern "C" void registerPackFile(const char* pName, int pPartitionId);
extern "C" void registerArcFile(const char* pPath);

// Base ctor runs in the init list (retail emits the plain __ct__11CWorkThread
// bl with capacity 0); the class is novtable so the retail vtable is stored
// manually (CWorkSystemCache pattern).
CWorkSystemPack::CWorkSystemPack(const char* pName, CWorkThread* pParent)
    : CWorkThread(pName, pParent, 0) {
    // The polymorphic class's vptr is installed by the compiler-generated
    // prologue; the reslist member ctors then run in declaration order.
    sWorkSystemPackInstance = this;
    mType = CWorkThread::THREAD_CWORKSYSTEMPACK;

    // Node arrays: the arc list starts with one free slot, the pack list with 16.
    mArcList.reserve(CWorkThreadSystem::getWorkMem(), 1);
    mPackList.reserve(CWorkThreadSystem::getWorkMem(), 16);

    // Register the static arc / pkh filename tables (both NULL-terminated).
    // 'it = p - 1; while (*++it)' reproduces retail's subi/lwzu walk rotation.
    const char* const* p = spStaticArcFilenames[0];
    if (p != 0) {
        const char* const* it = p - 1;
        while (*++it != 0) {
            registerArcFile(*it);
        }
    }
    const char* const* q = spPkhFilenamesArray;
    if (q != 0) {
        const char* const* jt = q - 1;
        while (*++jt != 0) {
            registerPackFile(*jt, -1);
        }
    }
}

CWorkSystemPack::~CWorkSystemPack() {
    sWorkSystemPackInstance = 0;
}

// Resolve a pack file id for pPath: first via the static lookup, then via the
// item search (returns the file id << 11). Returns -1 if neither matched.
// Static lookup: walk the singleton's circular pack-item list (head at
// +0x1E8, nodes link via +0, item pointer at +8) and forward to the first
// item's findFileEntry when the list is non-empty (retail unmangled reloc).
s32 findPackFileId(const char* pName, const char* pPath) {
    // Declared last-to-first: MWCC assigns stack slots in reverse declaration
    // order, so this yields retail's 0x8/0xc/0x10/0x14/0x18 slot layout.
    u32 v18;  // 0x18
    u32 v14;  // 0x14
    u32 v10;  // 0x10
    u32 vC;   // 0xc - file id
    u32 v8;   // 0x8

    if (CWorkSystemPack::findPackResource(pPath, &v8, &vC)) {
        return (s32)vC;
    }
    if (func_804DDD54(pName, pPath, (char**)&v18, &v14, &v10, &vC)) {
        return (s32)(vC << 11);
    }
    return -1;
}

// Walk the pack list, comparing each item's base name against pName. Returns
// the lookupFile() result (found flag) for the matching item, or 0 if no item
// matches.
// Retail symbol is unmangled - this helper has C linkage in the original.
// Retail's addic/subfe setnz bool tail is the -O4,s (unit flag) signature.
extern "C" bool func_804DDD54(const char* pName, const char* pPath, char** outPkbPath,
                   u32* outEntryId, u32* outIndex, u32* outFileId) {
    PackItemListNode* sentinel;
    CPackItem* item;
    PackItemListNode* node;
    const char* pFile = ml::CPathUtil::getFilePtrFromPath(pPath);
    sentinel = sWorkSystemPackInstance->mPackList.mStartNodePtr;
    node = sentinel->mNext;
    while (node != sentinel) {
        item = node->mItem;
        bool diff = strcmp(item->mBaseName.c_str(), pName) != 0;
        if (!diff) {
            return item->lookupFile(pFile, outPkbPath, outEntryId,
                                    outIndex, outFileId);
        }
        node = node->mNext;
    }
    return false;
}

// Static lookup: walk the singleton's circular pack-item list (head at
// +0x1E8, nodes link via +0, item pointer at +8) and forward to the first
// item's findFileEntry when the list is non-empty.
// keeps retail's out-of-line bl - without it -inline auto
// folds this small helper into findPackFileId below.
bool CWorkSystemPack::findPackResource(const char* pName, void* pOut, u32* pFileId) {
    CWorkSystemPack* sys = sWorkSystemPackInstance;
    ArcItemList::iterator it = sys->mArcList.begin();
    if (it != sys->mArcList.end()) {
        return (*it)->findFileEntry(pName, (void**)pOut, pFileId);
    }
    return false;
}

// Store the PKH filenames array pointer for later retrieval by the work system.
void CWorkSystemPack::SavePkhFilenamesArrayPtr(const char* const* pArray) {
    spPkhFilenamesArray = pArray;
}

// Store the static arc filename string pointer for later retrieval by the work system.
void CWorkSystemPack::SaveStaticArcFilenameStringPtr(const char* const* pFilenameStr) {
    spStaticArcFilenames[0] = pFilenameStr;
}

// Register one static pkh filename: pick the lowest partition index not yet
// used by any pack item, construct the CPackItem (CRI partition id from the
// caller), and push it onto the singleton's pack list (first free slot).
extern "C" void registerPackFile(const char* pName, int pPartitionId) {
    // No local singleton copy: retail reloads sWorkSystemPackInstance (SDA) at each
    // use site, keeping only pName/pPartitionId/i/newItem in callee-saved regs.
    int i = 0;
    PackItemListNode* sentinel = sWorkSystemPackInstance->mPackList.mStartNodePtr;
    while (true) {
        PackItemListNode* node = sentinel->mNext;
        bool found = false;
        while (node != sentinel) {
            if (i == node->mItem->mAdxPartitionId) {
                found = true;
                break;
            }
            node = node->mNext;
        }
        if (!found) break;
        i++;
    }

    CPackItem* newItem = new (CWorkThreadSystem::getWorkMem()) CPackItem(pName, i, pPartitionId);

    sWorkSystemPackInstance->mPackList.push_back(newItem);
}

// Register one static arc filename: normalize the path through DevFile_SubstLangPath,
// construct a CArcItem from the work region, and push it onto the singleton's
// arc list.
extern "C" void registerArcFile(const char* pPath) {
    ml::FixStr<0x100> str = pPath;
    DevFile_SubstLangPath(str.mString);

    const char* pStr = str.c_str();
    sWorkSystemPackInstance->mArcList.push_back(new (CWorkThreadSystem::getWorkMem()) CArcItem(pStr));
}

// Remove the pack item whose base name matches pName from the pack list,
// destroying the item (vtable+8 call) and unlinking its node.
extern "C" void removePackFile(const char* pName) {
    PackItemList::iterator it = sWorkSystemPackInstance->mPackList.begin();
    PackItemList::iterator end = sWorkSystemPackInstance->mPackList.end();
    while (it != end) {
        bool neq = strcmp((*it)->mBaseName.c_str(), pName) != 0;
        if (!neq) {
            if ((*it) != 0) {
                delete *it;
                (*it) = 0;
            }
            sWorkSystemPackInstance->mPackList.erase(it);
            break;
        }
        ++it;
    }
}

// Returns false if any pack item other than pExcept is currently mid-load
// (LOAD_STATE_LOADING_AHX_ADX_FILE == 2).
bool CWorkSystemPack::isPackLoadIdle(CPackItem* pExcept) {
    CPackItem* item;
    PackItemListNode* sentinel;
    PackItemListNode* node;
    if (sWorkSystemPackInstance == 0) return false;
    sentinel = sWorkSystemPackInstance->mPackList.mStartNodePtr;
    node = sentinel->mNext;
    while (node != sentinel) {
        item = node->mItem;
        if (item != pExcept && item->mLoadState == 2) return false;
        node = node->mNext;
    }
    return true;
}

// Search the pack list for an item whose base name matches pName.
int hasPackFile(const char* pName) {
    CWorkSystemPack* sys = sWorkSystemPackInstance;
    PackItemListNode* sentinel;
    PackItemListNode* node;
    if (sys == 0) return 0;
    sentinel = sys->mPackList.mStartNodePtr;
    node = sentinel->mNext;
    while (node != sentinel) {
        bool match = strcmp(node->mItem->mBaseName.c_str(), pName) == 0;
        if (match) {
            return 1;
        }
        node = node->mNext;
    }
    return 0;
}

// Returns false while any pack item is still not loaded.
bool CWorkSystemPack::arePacksLoaded() {
    CWorkSystemPack* sys = sWorkSystemPackInstance;
    if (sys == 0) return false;
    PackItemListNode* node = sys->mPackList.mStartNodePtr->mNext;
    while (node != sWorkSystemPackInstance->mPackList.mStartNodePtr) {
        if (node->mItem->isNotLoaded()) return false;
        node = node->mNext;
    }
    return true;
}

// Login gate: walk the circular pack-item list (head at +0x1E8, nodes link
// via +0, data pointer at +8) and require every item's field_0x2C == 2.
bool CWorkSystemPack::areArcsReady() {
    CWorkSystemPack* sys = sWorkSystemPackInstance;
    if (sys == 0) return false;
    for (ArcItemList::iterator it = sys->mArcList.begin(); it != sys->mArcList.end(); it++) {
        if ((*it)->unk2C != 2) return false;
    }
    return true;
}

// Update the arc-item list, then the pack-item list.
void CWorkSystemPack::wkUpdate() {
    ArcItemListNode* node = sWorkSystemPackInstance->mArcList.mStartNodePtr->mNext;
    while (node != sWorkSystemPackInstance->mArcList.mStartNodePtr) {
        node->mItem->updateLoadState();
        node = node->mNext;
    }
    PackItemListNode* pnode = sWorkSystemPackInstance->mPackList.mStartNodePtr->mNext;
    while (pnode != sWorkSystemPackInstance->mPackList.mStartNodePtr) {
        pnode->mItem->update();
        pnode = pnode->mNext;
    }
}

// Login gate: every arc item must be in load-state 2 (ready); if one isn't,
// try to advance it (updateLoadState) and abort the login. Then ensure the pack
// work-memory region exists, and make sure every pack item is loaded
// (advancing with update() if not).
bool CWorkSystemPack::wkStandbyLogin() {
    ArcItemListNode* sentinel = mArcList.mStartNodePtr;
    ArcItemListNode* node = sentinel->mNext;
    while (node != sentinel) {
        CArcItem* item = node->mItem;
        if (item->unk2C != 2) {
            item->updateLoadState();
            return false;
        }
        node = node->mNext;
    }

    if (sWorkPackMemHandle == 0xFFFFFFFF) {
        sWorkPackMemHandle = mtl::MemManager::create(mtl::MemManager::getHandleMEM2(), 0x12000, "AHX_PKH");
    }

    PackItemListNode* pnode = mPackList.mStartNodePtr->mNext;
    while (pnode != mPackList.mStartNodePtr) {
        if (pnode->mItem->isNotLoaded()) {
            pnode->mItem->update();
            return false;
        }
        pnode = pnode->mNext;
    }

    return ((CWorkThread*)this)->CWorkThread::wkStandbyLogin();
}

// Logout gate: notify every pack/arc item via its vtable+8 destroy hook (the
// nested double null-check mirrors the retail source shape), then clear both
// lists, release their node arrays and the pack work-memory region.
bool CWorkSystemPack::wkStandbyLogout() {
    PackItemListNode* node = mPackList.mStartNodePtr->mNext;
    while (node != mPackList.mStartNodePtr) {
        CPackItem* item = node->mItem;
        if (item != 0) {
            delete item;
            node->mItem = 0;
        }
        node = node->mNext;
    }

    ArcItemListNode* anode = mArcList.mStartNodePtr->mNext;
    while (anode != mArcList.mStartNodePtr) {
        CArcItem* aitem = anode->mItem;
        if (aitem != 0) {
            delete aitem;
            anode->mItem = 0;
        }
        anode = anode->mNext;
    }

    mArcList.destroy();
    mPackList.destroy();

    mtl::MemManager::erase(sWorkPackMemHandle);
    return ((CWorkThread*)this)->CWorkThread::wkStandbyLogout();
}

// optimize_for_size on: retail prologue saves r29-r31 via stmw, not stw
CPackItem::CPackItem(const char* name, int partitionId, int langOverride) :
mBaseName(),
mPkbFilename(),
mFileHandle(nullptr),
mPackHeader(nullptr),
mArchiveName(name),
mFilePath(name),
mFileHashTable(nullptr),
mFileIds(nullptr),
mFileDataOffsets(nullptr),
mAdxPartitionId(partitionId),
field_0x68(langOverride),
mAhxAdxBuffer(nullptr),
mLoadState(LOAD_STATE_NOT_LOADED),
mFileReadFailed(0),
mPackHeaderExternal(0),
mIsAhxAdxFile(false),
mWorkPackDataPtr(0),
mWorkPackDataSize(0) {
    // Check if the file is an adx/ahx pack file from the filename.
    if(std::strstr(name, "adx") != nullptr || std::strstr(name, "ahx") != nullptr){
        mIsAhxAdxFile = true;
    }
}
// Compiler supplies the deleting-variant flag param and operator-delete tail;
// externally-owned pack headers are dropped without freeing.
CPackItem::~CPackItem(){
    if(mFileHandle != nullptr){
        CDeviceFile::cancel(mFileHandle);
    }

    if(mPackHeaderExternal != 0){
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
        if(CWorkSystemPack::areArcsReady() == 0) return;

        if(CWorkSystemPack::findPackResource(mFilePath, &mWorkPackDataPtr, &mWorkPackDataSize) != 0){
            mPackHeaderExternal = 1;
            mPackHeader = (PackHeader*)mWorkPackDataPtr;
            setupHashTable();
        }else{
            if((s32)field_0x68 >= 0){
                DevFile_SetLangOverride(field_0x68);
            }
            
            mFileHandle = CDeviceFile::readFile(sWorkPackMemHandle, mFilePath, this, 0, 0);
            CDeviceFile::setHandleParam(mFileHandle, mtl::MemManager::getHandleMEM2());
            
            if((s32)field_0x68 >= 0){
                func_eu_804521B0();
            }
        }

        // Extract base name (without path or extension)
        ml::FixStr<64> tempString(false);
        ml::CPathUtil::getNoPathExtName(tempString, mFilePath);
        mBaseName = tempString.c_str();

        mPkbFilename = mFilePath;
        ml::CPathUtil::removeExt(mPkbFilename);
        mPkbFilename += ".pkb";
        DevFile_SubstLangPath(mPkbFilename.mString);

        mLoadState = LOAD_STATE_OPENED_PKH_FILE;
    }else if(mLoadState == LOAD_STATE_OPENED_PKH_FILE){
        if(mFileReadFailed != 0){
            mLoadState = LOAD_STATE_LOADED;
            return;
        }

        if(mPackHeader == nullptr) return;

        if(mIsAhxAdxFile){
            if(CWorkSystemPack::isPackLoadIdle(this) == 0) return;
            u32 bufferSize = ((mPackHeader->mFiles + 1) * 2 + 0x11a) & ~3;
            mAhxAdxBuffer = (u8*)mtl::MemManager::allocate_head(CWorkThreadSystem::getWorkMem(), bufferSize, 4);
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
   On success, returns true and fills outPkbPath, outEntryId, outIndex, and outFileId. */
bool CPackItem::lookupFile(const char* filename, char** outPkbPath, u32* outEntryId, u32* outIndex, u32* outFileId){
    if(mPackHeader == nullptr){
        return false;
    }

    if(calculatePackFileHash(filename) == false){
        return false;
    }

    int hashIndex = findHashIndex(0, mPackHeader->mFiles);
    
    if(hashIndex < 0){
        return false;
    }

    *outPkbPath = (char*)mPkbFilename.c_str();

    if(mFileDataOffsets != nullptr){
        *outEntryId = mFileDataOffsets[hashIndex];
    }else{
        *outEntryId = mAdxPartitionId;
    }

    *outIndex = hashIndex;
    *outFileId = mFileIds[hashIndex];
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

/* Builds the hash / file-id tables and optionally wires
   mFileDataOffsets (u32 per file) if the pkh file is large enough. */
void CPackItem::setupHashTable() {
    if(mPackHeader != nullptr){
        mFileHashTable = mPackHeader->mFileHashTable;
        // mFileIds starts right after the hash table entries
        mFileIds = (u16*)&mFileHashTable[mPackHeader->mFiles];

        // Check if there is room for mFileDataOffsets after mFileIds
        u32 fileIdsEnd = (u32)(mFileIds + mPackHeader->mFiles);
        if(mPackHeader->mPkhFilesize > fileIdsEnd - (u32)mPackHeader){
            mFileDataOffsets = (u32*)(mFileIds + mPackHeader->mFiles);
        }
    }
}

/* Handles async file read completion events.
   On success, takes ownership of the file data as a PackHeader and sets up the hash table.
   On failure, sets mFileReadFailed to move the state machine past the file-open phase. */
bool CPackItem::OnFileEvent(CEventFile* pEventFile){
    if(pEventFile->mFileHandle == mFileHandle){
        if(pEventFile->unk0 == 1){
            // Local void* is required for matching (R7 overrides R1/R3)
            void* data = mFileHandle->mData;
            mFileHandle->mData = nullptr;
            mPackHeader = static_cast<PackHeader*>(data);
            setupHashTable();
        }else{
            mFileReadFailed = 1;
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
