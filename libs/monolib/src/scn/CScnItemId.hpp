#pragma once

#include <types.h>
#include <monolib/scn/CScnItem.hpp>
#include <monolib/util/FixStr.hpp>

// Scene-resource helpers (scn/code_804BC9EC.cpp).
void* getScnHandle();
void resetScnData(void* p);
int Coli_ParseChunks(void* outStruct, void* data);

// Host scene-object accessors (unmangled C-linkage retail names).
extern "C" void* CScnItemPool_lookupSubPool(void* pool, int kind); // sub-pool slot accessor

// Node in the scene-id circular list (single link at +0x00).
struct CScnItemIdNode {
    CScnItemIdNode* next; // +0x00
};

// Sub-pool slot returned by CScnItemPool_lookupSubPool(kind 5): circular-list
// sentinel at +0x04.
struct CScnItemIdListSlot {
    u32 field_0x0;           // +0x00
    CScnItemIdNode* mAnchor; // +0x04 list sentinel
};

/**
 * CScnItemId - scene id item (kind 5, 0x54 bytes): a named handle on a loaded
 * scene resource. Constructing it parses the resource's chunks; destroying it
 * resets the active scene data.
 */
class CScnItemId : public CScnItem {
public:
    CScnItemId(CScn* pParent, const char* name, void* data)
        : CScnItem(pParent, 5), mName(name), mResData(data) {
        Coli_ParseChunks(getScnHandle(), data);
    }
    virtual ~CScnItemId();

    virtual const char* getName() { return mName.c_str(); } // 0x18
    virtual void* getResData() { return mResData; }         // 0x1C

    ml::FixStr<64> mName; // 0x0C
    void* mResData;       // 0x50 - chunked map data ("WPOI"-wrapped "IDDE" file)
}; // 0x54

// Scene-id item factory (retail placeholder name, C linkage).
extern "C" CScnItemId* __ct__804820F8(CScn* self, void* data, const char* name);
