#ifndef NW4R_G3D_RES_RES_TEX_PLTT_INFO_AC_H
#define NW4R_G3D_RES_RES_TEX_PLTT_INFO_AC_H
// ResTexPlttInfoOffset accessors (debug "_ac" header), included at the end of
// g3d_restexplttinfo.h. Game code builds without NDEBUG, so these checks are
// live there and report this file name and their line. Retail lines: the
// resource macro 32 and the index check of GetResTexPlttInfo 38. The
// constructor's alignment mask is not attested; 0x3 is what the other
// sub-resources use.

namespace nw4r {
namespace g3d {

class ResTexPlttInfoOffset : public ResCommon<ResTexPlttInfoOffsetData> {
public:

















    NW4R_G3D_RESOURCE_FUNC_DEF_AC(ResTexPlttInfoOffset, 0x3);

    u32 GetNumOffset() const { return ref().numOffset; }

    ResTexPlttInfo GetResTexPlttInfo(u32 idx)
    {
        NW4R_ASSERT(idx < GetNumOffset());
        s32 ofs = ref().offset[idx].toResTexPlttInfoData;
        if (ofs != 0) {
            return ResTexPlttInfo(ofs_to_ptr_raw<ResTexPlttInfoData>(ofs));
        }
        return ResTexPlttInfo(NULL);
    }
};

} // namespace g3d
} // namespace nw4r

#endif
