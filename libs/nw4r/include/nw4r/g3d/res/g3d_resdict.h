#ifndef NW4R_G3D_RES_RES_DICT_H
#define NW4R_G3D_RES_RES_DICT_H
#include <nw4r/types_nw4r.h>

#include <nw4r/g3d/res/g3d_rescommon.h>

namespace nw4r {
namespace g3d {

struct ResDicNodeData {
    u16 ref;       // at 0x0
    u16 flag;      // at 0x2
    u16 idxLeft;   // at 0x4
    u16 idxRight;  // at 0x6
    s32 ofsString; // at 0x8
    s32 ofsData;   // at 0xC
};

struct ResDicData {
    u32 size;               // at 0x0
    u32 numData;            // at 0x4
    ResDicNodeData data[1]; // at 0x8
};

} // namespace g3d
} // namespace nw4r

#include <nw4r/g3d/res/g3d_resdict_ac.h>

#endif
