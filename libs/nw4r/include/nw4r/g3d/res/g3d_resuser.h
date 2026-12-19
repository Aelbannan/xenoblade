#ifndef NW4R_G3D_RES_RES_USER_H
#define NW4R_G3D_RES_RES_USER_H
#include <nw4r/types_nw4r.h>

#include <nw4r/g3d/res/g3d_rescommon.h>
#include <nw4r/g3d/res/g3d_resdict.h>

namespace nw4r {
namespace g3d {

// One named user-data item: a typed value array and its name.
struct ResUserDataItemData {
    enum ValueType {
        S32,
        F32,
        STRING
    };

    u32 size;           // at 0x0
    s32 toData;         // at 0x4
    u32 numData;        // at 0x8
    ValueType type;     // at 0xC
    s32 toName;         // at 0x10
};

// User-data block: a dictionary of ResUserDataItemData.
struct ResUserDataData {
    u32 size;           // at 0x0
    ResDicData dict;    // at 0x4
};

} // namespace g3d
} // namespace nw4r

#include <nw4r/g3d/res/g3d_resuser_ac.h>

#endif
