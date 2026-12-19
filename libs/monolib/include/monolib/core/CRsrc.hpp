#pragma once

#include <types.h>

#include "monolib/work/CWorkThread.hpp"

class CRsrcData;

// Resource container thread: owns CRsrcData children and is registered in
// sRsrcPointerList (searched by id in getRsrc).
class CRsrc : public CWorkThread {
public:
    static CRsrcData* convertToRsrcData(CWorkThread* pThread);
    bool releaseCacheLocal(const void* data);
    static bool entry(void* parent, const char* name, void* arg2, void* data, u32 length, bool flag);
    bool isExistFile(const char* name, void** outData, unsigned int* outLength);
    static CRsrc* getRsrc(u32 id);
    static bool releaseCache(const void* data);
    static bool isExistData(const void* data);
    bool isExistDataLocal(const void* data);

    u32 mId;             // 0x1C4
    char mName[0x100];   // 0x1C8
    u32 mNameLength;     // 0x2C8

    static s16 sRsrcCount;
    static CRsrc* sRsrcPointerList[16];
};
