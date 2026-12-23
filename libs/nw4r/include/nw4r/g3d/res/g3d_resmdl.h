#ifndef NW4R_G3D_RES_RES_MDL_H
#define NW4R_G3D_RES_RES_MDL_H
#include <nw4r/types_nw4r.h>

#include <nw4r/g3d/res/g3d_rescommon.h>
#include <nw4r/g3d/res/g3d_resdict.h>
#include <nw4r/g3d/res/g3d_resnode.h>
#include <nw4r/g3d/res/g3d_resshp.h>
#include <nw4r/g3d/res/g3d_resvtx.h>

#include <nw4r/math.h>

namespace nw4r {
namespace g3d {

// Forward declarations. Retail's string order shows that ResMdl is parsed before ResTev and
// ResMat.
class ResFile;
class ResMat;
class ResTev;
class ResTexPlttInfoOffset;

/******************************************************************************
 *
 * ResMdlInfo
 *
 ******************************************************************************/
struct ResMdlInfoDataTypedef {
    enum TexMatrixMode {
        TEXMATRIXMODE_MAYA,
        TEXMATRIXMODE_XSI,
        TEXMATRIXMODE_3DSMAX
    };

    enum EnvelopeMatrixMode {
        EVPMATRIXMODE_NORMAL,
        EVPMATRIXMODE_APPROX,
        EVPMATRIXMODE_EXACT
    };
};

struct ResMtxIDToNodeIDData {
    u32 numMtxID; // at 0x0
};

struct ResMdlInfoData : ResMdlInfoDataTypedef {
    u32 size;                   // at 0x0
    s32 toResMdlData;           // at 0x4
    ScalingRule scaling_rule;   // at 0x8
    TexMatrixMode tex_mtx_mode; // at 0xC
    s32 vertex_size;            // at 0x10
    s32 triangle_size;          // at 0x14
    s32 original_path;          // at 0x18
    u32 numViewMtx;             // at 0x1C
    bool need_nrm_mtx_array;    // at 0x20
    bool need_tex_mtx_array;    // at 0x21
    bool is_valid_volume;       // at 0x22
    u8 envelope_mtx_mode;       // at 0x23
    s32 toMtxIDToNodeID;        // at 0x24
    math::_VEC3 volume_min;     // at 0x28
    math::_VEC3 volume_max;     // at 0x34
};

/******************************************************************************
 *
 * ResMdl
 *
 ******************************************************************************/
struct ResMdlData {
    ResBlockHeaderData header;         // at 0x0
    u32 revision;                      // at 0x8
    s32 toResFileData;                 // at 0xC
    s32 toResByteCodeDic;              // at 0x10
    s32 toResNodeDic;                  // at 0x14
    s32 toResVtxPosDic;                // at 0x18
    s32 toResVtxNrmDic;                // at 0x1C
    s32 toResVtxClrDic;                // at 0x20
    s32 toResVtxTexCoordDic;           // at 0x24
    s32 toResVtxFurVecDic;             // at 0x28
    s32 toResVtxFurPosDic;             // at 0x2C
    s32 toResMatDic;                   // at 0x30 
    s32 toResTevDic;                   // at 0x34 
    s32 toResShpDic;                   // at 0x38 
    s32 toResTexNameToTexPlttInfoDic;  // at 0x3C 
    s32 toResPlttNameToTexPlttInfoDic; // at 0x40
    s32 toResUserData;                 // at 0x44 
    s32 name;                          // at 0x48
    ResMdlInfoData info;               // at 0x4C
};

} // namespace g3d
} // namespace nw4r

// ResMdlInfo and ResMdl (with their debug accessor checks) live in the "_ac"
// header, as in retail.
#include <nw4r/g3d/res/g3d_resmdl_ac.h>

#endif
