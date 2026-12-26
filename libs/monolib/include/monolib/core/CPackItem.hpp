#pragma once

#include <types.h>
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/util/FixStr.hpp"
#include <criware/cri_adxf.h>

struct PackHeader {
    u32 mMagic;                   // 0x00 - always 0x00FE1200
    u32 mVersion;                 // 0x04 - always 0x00000002
    u32 mFileHashTableOffset;     // 0x08
    u32 mPkhFilesize;             // 0x0C - total pkh file size
    u32 mFiles;                   // 0x10 - number of files in pack
    char mFilename[32];           // 0x14 - pack filename
    u32 mHashValTableLength;      // 0x34 - length of hash value table
    u8 mHashValTable[0x40];       // 0x38 - bit-position table for hash calculation
    // Hash table: array of u64 pairs (lower, upper) at 0x78
    // Followed by the size of each file in sectors (u16), then optionally its first sector in the pkb file (u32)
    u64 mFileHashTable[];         // 0x78
};

//size: 0x8C
class CPackItem : IWorkEvent {
public:
    CPackItem(const char* name, int partitionId, int langOverride);
    virtual ~CPackItem();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    void update();
    bool lookupFile(const char* filename, const char** outPkbPath, u32* outSector, u32* outIndex, u32* outSectorCount);
    int findHashIndex(int startIndex, int endIndex);
    bool isNotLoaded();
    bool calculatePackFileHash(const char* filename);
    void setupHashTable();

    enum LoadState {
        LOAD_STATE_NOT_LOADED,
        LOAD_STATE_OPENED_PKH_FILE,
        LOAD_STATE_LOADING_AHX_ADX_FILE,
        LOAD_STATE_LOADED
    };

public:
    //0x0: vtable
    //0x0-4: IWorkEvent

    ml::FixStr<32> mBaseName;       // 0x04 - filename without path or extension
    ml::FixStr<32> mPkbFilename;     // 0x28 - pkb archive path
    CFileHandle* mFileHandle;        // 0x4C
    PackHeader* mPackHeader;         // 0x50
    const char* mArchiveName;        // 0x54 - archive name from constructor
    u64* mFileHashTable;             // 0x58
    u16* mFileSectorCounts;          // 0x5C - size of each file in sectors (indexed by hash entry)
    u32* mFileSectors;               // 0x60 - first sector of each file; null in an ADX pack
    int mAdxPartitionId;             // 0x64
    s32 mLangOverride;               // 0x68 - name-guess: language the pack is read in (-1 = the console's)
    ADXF_PTINFO* mAhxAdxBuffer;      // 0x6C - work buffer for ADX/AHX load
    u32 mHashLowerHalf;              // 0x70
    u32 mHashUpperHalf;              // 0x74
    LoadState mLoadState;            // 0x78
    bool mFileReadFailed;            // 0x7C
    bool mPackHeaderExternal;        // 0x7D - the header lies in an arc file
    bool mIsAhxAdxFile;              // 0x7E
    u8 pad_7F;                       // 0x7F - padding
    void* mWorkPackDataPtr;          // 0x80 - the pkh file in the arc
    u32 mWorkPackDataSize;           // 0x84 - its size
    const char* mFilePath;           // 0x88 - full path to the pack file
};
