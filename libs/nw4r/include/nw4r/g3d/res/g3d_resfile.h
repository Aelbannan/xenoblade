#ifndef NW4R_G3D_RES_RES_FILE_H
#define NW4R_G3D_RES_RES_FILE_H
#include <nw4r/types_nw4r.h>

#include <nw4r/g3d/res/g3d_rescommon.h>
#include <nw4r/g3d/res/g3d_resdict.h>

#include <nw4r/ut.h>

namespace nw4r {
namespace g3d {

// Forward declarations. Retail's string order shows that the ResFile accessors are parsed
// right after ResDic's, before the headers of the resources a file holds.
class ResMdl;
class ResPltt;
class ResTex;
class ResAnmChr;
class ResAnmClr;
class ResAnmScn;
class ResAnmShp;
class ResAnmTexPat;
class ResAnmTexSrt;
class ResAnmVis;

struct ResTopLevelDictData {
    ut::BinaryBlockHeader header; // at 0x0
    ResDicData topLevel;          // at 0x8
};

struct ResFileData {
    ut::BinaryFileHeader fileHeader; // at 0x0
    ResTopLevelDictData dict;        // at 0x10
};

} // namespace g3d
} // namespace nw4r

#include <nw4r/g3d/res/g3d_resfile_ac.h>

#endif
