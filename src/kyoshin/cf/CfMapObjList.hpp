#pragma once

#include <types.h>

namespace cf {

class CfObject;

// Map-object list (0x180, owned at CfGameManager +0xA4): one spawned object
// per MapObjList bdat row plus the state id last applied to it. The ctor
// publishes the singleton that the static lookups read.
class CfMapObjList {
public:
    CfMapObjList();
    ~CfMapObjList();
    void freeSlots();
    void spawnRow(int row);
    int checkAvail(s32 row, const char* c1, const char* c2, const char* c3,
                   const char* c4, const char* c5, const char* c6, const char* c7);
    void updateRow(int row);
    void syncRows();
    static CfObject* getEntry(int id);
    static void notifyAll(int enable);

    static CfMapObjList* spInstance;

    CfObject* mObjects[64]; // 0x000
    u16 mStates[64];        // 0x100
};

} // namespace cf
