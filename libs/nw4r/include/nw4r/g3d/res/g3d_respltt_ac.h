#ifndef NW4R_G3D_RES_RES_PLTT_AC_H
#define NW4R_G3D_RES_RES_PLTT_AC_H
// ResPltt accessors (debug "_ac" header). Included at the end of g3d_respltt.h. Game
// code builds without NDEBUG, so the checks are live there and report this
// file name and the line of the resource macro: retail 42 (0x2A).

namespace nw4r {
namespace g3d {

class ResPltt : public ResCommon<ResPlttData> {
public:
    static const u32 SIGNATURE = FOURCC('P', 'L', 'T', '0');
    static const int REVISION = 1;

public:


























    NW4R_G3D_RESOURCE_FUNC_DEF_AC(ResPltt, 0x1f);

    void Init() {
        DCStore(false);
    }

    u32 GetRevision() const {
        return ref().revision;
    }

    bool CheckRevision() const;

    void DCStore(bool sync);

    u16* GetPlttData() {
        ResPlttData& r = ref();

        // clang-format off
        return r.toPlttData != 0
            ? reinterpret_cast<u16*>(reinterpret_cast<u8*>(&r) + r.toPlttData)
            : NULL;
        // clang-format on
    }

    const u16* GetPlttData() const {
        const ResPlttData& r = ref();

        // clang-format off
        return r.toPlttData != 0
            ? reinterpret_cast<const u16*>(reinterpret_cast<const u8*>(&r) + r.toPlttData)
            : NULL;
        // clang-format on
    }

    GXTlutFmt GetFmt() const {
        return ref().fmt;
    }

    u32 GetNumEntries() const {
        return ref().numEntries;
    }
};

} // namespace g3d
} // namespace nw4r

#endif
