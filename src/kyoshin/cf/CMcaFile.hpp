#pragma once

#include <types.h>
#include "monolib/util/FixStr.hpp"
#include <nw4r/g3d/res/g3d_resfile.h>

class CScn;
class CScnItemAnim;

class CMcaFile {
public:
    CMcaFile(u8* data);
    // The files that delete one inline the destructor. CMcaFile.cpp has it as a function between the others: defined
    // here it would move behind initMcaFile.
#ifdef CMCAFILE_OUTLINE_DTOR
    virtual ~CMcaFile();
#else
    virtual ~CMcaFile() {}
#endif

    nw4r::g3d::ResFile getResFile() const;

    u8 mHasHeader;                    // 0x04 .mca header in front of the BRRES file
    u8* mData;                        // 0x08
    nw4r::g3d::ResFileData* mResFile; // 0x0C the BRRES file
};

// Wraps an MCA (or bare BRRES) buffer and creates the scene anim item named
// after the file stem.
CScnItemAnim* initMcaFile(CScn* scene, u8* data, const char* name);
