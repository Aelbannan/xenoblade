#pragma once

#include <types.h>
#include "monolib/util/FixStr.hpp"
#include <nw4r/g3d/res/g3d_resfile.h>

class CScn;
class CScnItemAnim;

class CMcaFile {
public:
    CMcaFile(u8* data);
#ifdef CMCAFILE_OUTLINE_DTOR
    virtual ~CMcaFile();
#else
    virtual ~CMcaFile() {}
#endif

    nw4r::g3d::ResFile getResFile() const;

    // 0x00: vtable
    u8 mFlag;       // 0x04
    void* mData;    // 0x08
    void* mDataAdj; // 0x0C
};

// Wraps an MCA (or bare BRRES) buffer and creates the scene anim item named
// after the file stem.
extern "C" CScnItemAnim* initMcaFile(CScn* scene, u8* data, const char* name);
