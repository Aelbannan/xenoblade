#ifndef NW4R_G3D_RES_RES_DICT_AC_H
#define NW4R_G3D_RES_RES_DICT_AC_H
// ResDic accessors (debug "_ac" header). Included at the end of
// g3d_resdict.h. Game code builds without NDEBUG, so the checks below are
// live there and report this file name and their line: retail places the
// index bounds check of operator[](int) on line 42 and the resource macro
// (alignment assert and the ref() validity checks) on line 84.

namespace nw4r {
namespace g3d {

class ResDic : public ResCommon<ResDicData> {
public:
    static const s32 NOT_FOUND = -1;

public:
    void* operator[](const char* pName) const;
    void* operator[](const ResName name) const;

















    void* operator[](int idx) const {
        if (IsValid()) {




            NW4R_ASSERT_MINMAX(idx, 0, (s32)ref().numData - 1);
            return const_cast<void*>(
                ofs_to_ptr<void>(ref().data[idx + 1].ofsData));
        }

        return NULL;
    }

    s32 GetIndex(const char* s) const;
    s32 GetIndex(const ResName name) const;

    u32 GetNumData() const {
        if (IsValid()) {
            return ptr()->numData;
        }

        return 0;
    }

private:
    const ResDicNodeData* Get(const ResName name) const;
    const ResDicNodeData* Get(const char* pName, u32 len) const;

public:


















    NW4R_G3D_RESOURCE_FUNC_DEF_AC(ResDic, 0x3);
};

} // namespace g3d
} // namespace nw4r

#endif
