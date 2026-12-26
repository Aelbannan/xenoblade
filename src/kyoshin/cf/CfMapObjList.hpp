#pragma once

#include <types.h>

namespace cf {

class CfObjectObj;

// The objects of the map from the table MapObjList, and the last state that each one was given.
class CfMapObjList {
public:
    CfMapObjList();
    ~CfMapObjList();
    void removeAll();
    void spawnRow(int row);
    int isAvailable(s32 row, const char* questCol, const char* questMinCol, const char* questMaxCol,
                   const char* storyMin1Col, const char* storyMax1Col, const char* storyMin2Col,
                       const char* storyMax2Col);
    void updateRow(int row);
    void syncRows();
    static CfObjectObj* getEntry(int id);
    static void setHideWhenCulled(int enable);

    static CfMapObjList* spInstance;

    CfObjectObj* mObjects[64]; // 0x000
    u16 mStates[64];        // 0x100
};

} // namespace cf
