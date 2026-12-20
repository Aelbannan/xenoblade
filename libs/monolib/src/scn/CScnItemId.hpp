#pragma once

#include <types.h>
#include <monolib/scn/CScnItem.hpp>
#include <monolib/util/FixStr.hpp>

// Scene-resource helpers (scn/code_804BC9EC.cpp).
void* getScnHandle();
void resetScnData(void* p);
int Coli_ParseChunks(void* outStruct, void* data);


/**
 * CScnItemId - scene id item (kind 5, 0x54 bytes): a named handle on a loaded
 * scene resource. Constructing it parses the resource's chunks; destroying it
 * resets the active scene data.
 */
class CScnItemId : public CScnItem {
public:
    CScnItemId(CScn* pParent, const char* name, UNKTYPE* data);
    virtual ~CScnItemId();

    virtual const char* getName() { return mName.c_str(); } // 0x18
    virtual void* getResData() { return mResData; }         // 0x1C

    ml::FixStr<64> mName; // 0x0C
    void* mResData;       // 0x50 - chunked map data ("WPOI"-wrapped "IDDE" file)
}; // 0x54

// Scene-id item factory (retail placeholder name, C linkage).
extern "C" CScnItemId* __ct__804820F8(CScn* self, void* data, const char* name);
