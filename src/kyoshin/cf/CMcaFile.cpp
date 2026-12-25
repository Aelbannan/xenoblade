// CMcaFile - MCA file container

#define CMCAFILE_OUTLINE_DTOR
#include "kyoshin/harness_catalog.hpp"
#include "monolib/util/CPathUtil.hpp"
#include "kyoshin/cf/CMcaFile.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/action/CActParamData.hpp"

// name-guess: the BRRES file behind the header.
static inline nw4r::g3d::ResFileData* getMcaResFile(ActParamStream* data) {
    return (nw4r::g3d::ResFileData*)((u8*)data + data->mSize);
}

CMcaFile::CMcaFile(ActParamStream* data) {
    mHasHeader = 0;
    mData = data;
    mResFile = (nw4r::g3d::ResFileData*)data;

    if (data->mMagic[0] == 'm' && data->mMagic[1] == 'c' && data->mMagic[2] == 'a' && data->mMagic[3] == 0) {
        mHasHeader = 1;
        mResFile = getMcaResFile(data);
    }
}

CMcaFile::~CMcaFile() {}

// name-guess, stripped. Evidence: the first copy of the alignment assert texts of ResFile stands in this file, right
// behind the vtable, though no function here creates a ResFile; mResFile is what it would take.
nw4r::g3d::ResFile CMcaFile::getResFile() const { return nw4r::g3d::ResFile(mResFile); }

CScnItemAnim* initMcaFile(CScn* scene, ActParamStream* data, const char* name) {
    s32 hasMagic = 0;
    nw4r::g3d::ResFileData* file = (nw4r::g3d::ResFileData*)data;

    if (data->mMagic[0] == 'm' && data->mMagic[1] == 'c' && data->mMagic[2] == 'a' && data->mMagic[3] == 0) {
        hasMagic = 1;
        file = getMcaResFile(data);
    }

    if (hasMagic != 0) {
        return scene->createItemAnim(file, ml::CPathUtil::getNoPathExtName(name).c_str());
    } else {
        return scene->createItemAnim((nw4r::g3d::ResFileData*)data, ml::CPathUtil::getNoPathExtName(name).c_str());
    }
}
