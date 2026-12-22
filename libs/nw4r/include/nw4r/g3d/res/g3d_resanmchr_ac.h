#ifndef NW4R_G3D_RES_RES_ANM_CHR_AC_H
#define NW4R_G3D_RES_RES_ANM_CHR_AC_H
// ResAnmChr accessors (debug "_ac" header). Included at the end of
// g3d_resanmchr.h. Game code builds without NDEBUG, so the ref() checks are
// live there and report this file name and their line: retail places the
// resource macro on line 39, so the line layout below is kept to that number.
// The constructor's alignment mask is not attested (no game unit builds a
// ResAnmChr from a raw pointer); 0x3 is what the other sub-resources use.

namespace nw4r {
namespace g3d {

class ResAnmChr : public ResCommon<ResAnmChrData> {
public:
    static const u32 SIGNATURE = FOURCC('C', 'H', 'R', '0');
    static const int REVISION = 5;

public:




















    NW4R_G3D_RESOURCE_FUNC_DEF_AC(ResAnmChr, 0x3);

    u32 GetRevision() const {
        return ref().revision;
    }

    bool CheckRevision() const {
        return GetRevision() == REVISION;
    }

    void GetAnmResult(ChrAnmResult* pResult, u32 idx, f32 frame) const;

    const ResAnmChrNodeData* GetNodeAnm(int idx) const {
        return static_cast<ResAnmChrNodeData*>(
            ofs_to_obj<ResDic>(ref().toChrDataDic)[idx]);
    }
    const ResAnmChrNodeData* GetNodeAnm(u32 idx) const {
        return static_cast<ResAnmChrNodeData*>(
            ofs_to_obj<ResDic>(ref().toChrDataDic)[idx]);
    }

    s32 GetNodeAnmIndex(const char* pName) const {
        return ofs_to_obj<ResDic>(ref().toChrDataDic).GetIndex(pName);
    }
    s32 GetNodeAnmIndex(const ResName name) const {
        return ofs_to_obj<ResDic>(ref().toChrDataDic).GetIndex(name);
    }

    int GetNumFrame() const {
        return ref().info.numFrame;
    }

    int GetNumNode() const {
        return ref().info.numNode;
    }

    AnmPolicy GetAnmPolicy() const {
        return ref().info.policy;
    }

    ResUserData GetResUserData();
};

} // namespace g3d
} // namespace nw4r

#endif
