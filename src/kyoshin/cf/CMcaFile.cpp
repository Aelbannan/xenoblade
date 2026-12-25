// CMcaFile - MCA file container

#define CMCAFILE_OUTLINE_DTOR
#include "kyoshin/harness_catalog.hpp"
#include "monolib/util/CPathUtil.hpp"
#include "kyoshin/cf/CMcaFile.hpp"
#include "monolib/scn/CScn.hpp"

// Header of an .mca file (name-guess).
struct McaFileHeader { u8 magic[4]; u32 dataOff; };
CMcaFile::CMcaFile(u8* data) {
    mFlag = 0;
    mData = data;
    mDataAdj = data;

    if ((s8)data[0] == 0x6D && (s8)data[1] == 0x63 && (s8)data[2] == 0x61 && (s8)data[3] == 0) {
        mFlag = 1;
        mDataAdj = data + ((McaFileHeader*)data)->dataOff;
    }
}

CMcaFile::~CMcaFile() {}

// name-guess, stripped. Evidence: the first copy of the alignment assert texts of ResFile stands in this file, right
// behind the vtable, though no function here creates a ResFile; mDataAdj is the BRRES file inside.
nw4r::g3d::ResFile CMcaFile::getResFile() const { return nw4r::g3d::ResFile(mDataAdj); }

CScnItemAnim* initMcaFile(CScn* scene, u8* data, const char* name) {
    s32 hasMagic = 0;
    u8* dataAdj = data;

    if ((s8)data[0] == 0x6D && (s8)data[1] == 0x63 && (s8)data[2] == 0x61 && (s8)data[3] == 0) {
        hasMagic = 1;
        dataAdj = data + ((McaFileHeader*)data)->dataOff;
    }

    if (hasMagic != 0) {
        return scene->createItemAnim((nw4r::g3d::ResFileData*)dataAdj, ml::CPathUtil::getNoPathExtName(name).c_str());
    } else {
        return scene->createItemAnim((nw4r::g3d::ResFileData*)data, ml::CPathUtil::getNoPathExtName(name).c_str());
    }
}
