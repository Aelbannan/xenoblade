#pragma once

#include <types.h>

namespace cf {

class CfObjectObj;

// The objects of the map from the table MapObjList, and the last state that each one was given.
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
    static CfObjectObj* getEntry(int id);
    static void notifyAll(int enable);

    static CfMapObjList* spInstance;

    CfObjectObj* mObjects[64]; // 0x000
    u16 mStates[64];        // 0x100
};

} // namespace cf
