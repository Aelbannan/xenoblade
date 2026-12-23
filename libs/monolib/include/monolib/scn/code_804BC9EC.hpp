#pragma once

#include <harness_catalog.h>
#include "monolib/coli/code_804B59C8.hpp"
#include "monolib/coli/CColiMoverState.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CMat44.hpp"

// Scene id/collision handle (sScnHandleObj): an 8-byte global whose members
// forward to the shared CColiMoverState. Its ctor and dtor both clear the
// header word and reset the mover state; the dtor is emitted right after the
// TU's static initializer (first use: the destructor registration).
class CScnColiHandle {
public:
    CScnColiHandle() {
        field_0x00 = 0;
        sColiMoverState.initColiMover();
    }
    ~CScnColiHandle() {
        field_0x00 = 0;
        sColiMoverState.initColiMover();
    }

    int parseChunks(void* data);
    u32 hasTriTree();
    void reset();
    void clrSeenBit(int idx);
    void setSeenBit(int idx);
    void updateMover(int idx, const CColiMtx* data);
    CColiMtx* getOutMatrix(int idx);
    void clearOutFlag(int idx);
    int getMoverEntry(int idx);
    void render(const ml::CMat34& viewMtx, const ml::CMat44& projMtx);

    u32 field_0x00;
    u32 field_0x04;
};

extern CScnColiHandle sScnHandleObj;

// Scene-handle accessor (getScnHandle__Fv), defined in code_804BC9EC.cpp.
CScnColiHandle* getScnHandle();

