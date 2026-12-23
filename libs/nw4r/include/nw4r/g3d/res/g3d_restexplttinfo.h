#ifndef NW4R_G3D_RES_RES_TEX_PLTT_INFO_H
#define NW4R_G3D_RES_RES_TEX_PLTT_INFO_H
#include <nw4r/types_nw4r.h>

#include <nw4r/g3d/res/g3d_rescommon.h>
#include <nw4r/g3d/res/g3d_resmat.h>

namespace nw4r {
namespace g3d {

// One use of a texture name: the material and its texture/palette block.
struct TexPlttInfoOffset {
    s32 toResMatData;         // at 0x0
    s32 toResTexPlttInfoData; // at 0x4
};

// All uses of one texture name in a model (entry of the model's
// texture-name dictionary).
struct ResTexPlttInfoOffsetData {
    u32 numOffset;               // at 0x0
    TexPlttInfoOffset offset[1]; // at 0x4
};

} // namespace g3d
} // namespace nw4r

#include <nw4r/g3d/res/g3d_restexplttinfo_ac.h>

#endif
