#ifndef NW4R_G3D_RES_RES_COMMON_AC_H
#define NW4R_G3D_RES_RES_COMMON_AC_H
// ResName accessors (debug "_ac" header), included from g3d_rescommon.h right
// after ResNameData. Game code builds without NDEBUG, so the pointer check in
// ref() is live there and reports this file name and line 143, which is where
// the line layout below keeps it.

namespace nw4r {
namespace g3d {

class ResName : public ResCommon<const ResNameData> {
public:
    explicit ResName(const void* pData) : ResCommon(pData) {}
































































































































    const ResNameData& ref() const {
        NW4R_ASSERT_PTR(mpData);
        return *mpData;
    }

    u32 GetLength() const {
        return ref().len;
    }

    const char* GetName() const {
        return ref().str;
    }

    bool operator==(const ResName rhs) const;
};

} // namespace g3d
} // namespace nw4r

#endif
