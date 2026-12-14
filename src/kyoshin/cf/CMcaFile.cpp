// CMcaFile - MCA file container

#define CMCAFILE_OUTLINE_DTOR
#include "kyoshin/harness_catalog.hpp"
#include "monolib/util/CPathUtil.hpp"
#include "kyoshin/cf/CMcaFile.hpp"
#include "monolib/scn/CScn.hpp"

struct McaHeadView { u8 magic[4]; u32 dataOff; };
CMcaFile::CMcaFile(u8* data) {
    mFlag = 0;
    mData = data;
    mDataAdj = data;

    if ((s8)data[0] == 0x6D && (s8)data[1] == 0x63 && (s8)data[2] == 0x61 && (s8)data[3] == 0) {
        mFlag = 1;
        mDataAdj = data + ((McaHeadView*)data)->dataOff;
    }
}

CMcaFile::~CMcaFile() {}

extern "C" CScnItemAnim* initMcaFile(CScn* scene, u8* data, const char* name) {
    s32 hasMagic = 0;
    u8* dataAdj = data;

    if ((s8)data[0] == 0x6D && (s8)data[1] == 0x63 && (s8)data[2] == 0x61 && (s8)data[3] == 0) {
        hasMagic = 1;
        dataAdj = data + ((McaHeadView*)data)->dataOff;
    }

    if (hasMagic != 0) {
        u8 buf[68];
        ml::CPathUtil::getNoPathExtName(*(ml::FixStr<64>*)buf, name);
        return scene->createItemAnim((nw4r::g3d::ResFileData*)dataAdj, ((ml::FixStr<64>*)buf)->c_str());
    } else {
        u8 buf[68];
        ml::CPathUtil::getNoPathExtName(*(ml::FixStr<64>*)buf, name);
        return scene->createItemAnim((nw4r::g3d::ResFileData*)data, ((ml::FixStr<64>*)buf)->c_str());
    }
}
