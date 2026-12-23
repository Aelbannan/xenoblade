#ifndef NW4R_G3D_RES_RES_MDL_AC_H
#define NW4R_G3D_RES_RES_MDL_AC_H
// ResMdlInfo and ResMdl accessors (debug "_ac" header). Included at the end of
// g3d_resmdl.h. Game code builds without NDEBUG, so the checks are live there
// and report this file name and their line: ResMdlInfo's resource macro 57
// (0x39) and ResMdl's 120 (0x78), where the line layout below keeps them.

namespace nw4r {
namespace g3d {

// Forward declaration to avoid circular dependency with g3d_resfile.h
class ResFile;

class ResMdlInfo : public ResCommon<ResMdlInfoData>,
                   public ResMdlInfoDataTypedef {
public:








































    NW4R_G3D_RESOURCE_FUNC_DEF_AC(ResMdlInfo, 0x3);

    ScalingRule GetScalingRule() const {
        return ref().scaling_rule;
    }

    u32 GetNumViewMtx() const {
        return ref().numViewMtx;
    }

    EnvelopeMatrixMode GetEnvelopeMatrixMode() const {
        return static_cast<EnvelopeMatrixMode>(ref().envelope_mtx_mode);
    }

    u32 GetNumPosNrmMtx() const {
        const ResMtxIDToNodeIDData* pData =
            reinterpret_cast<const ResMtxIDToNodeIDData*>(
                reinterpret_cast<const u8*>(&ref()) + ref().toMtxIDToNodeID);

        return pData->numMtxID;
    }

    s32 GetNodeIDFromMtxID(u32 id) const {
        const s32* pArray = reinterpret_cast<const s32*>(
            reinterpret_cast<const u8*>(&ref()) + ref().toMtxIDToNodeID +
            sizeof(ResMtxIDToNodeIDData));

        return pArray[id];
    }
};

class ResMdl : public ResCommon<ResMdlData> {
public:
    static const u32 SIGNATURE = FOURCC('M', 'D', 'L', '0');
    static const int REVISION = 11;

public:


























    NW4R_G3D_RESOURCE_FUNC_DEF_AC(ResMdl, 0x3);

    void Init();
    void Terminate();

    bool Bind(const ResFile file);
    void Release();

    const char* GetName() const {
        return ofs_to_ptr<char>(ref().name);
    }

    u32 GetRevision() const {
        return ref().revision;
    }

    bool CheckRevision() const {
        return GetRevision() == REVISION;
    }

    const u8* GetResByteCode(const char* pName) const;

    ResNode GetResNode(const char* pName) const;
    ResNode GetResNode(const ResName name) const;
    ResNode GetResNode(int idx) const;
    ResNode GetResNode(u32 idx) const;
    u32 GetResNodeNumEntries() const;

    ResVtxPos GetResVtxPos(const ResName name) const;
    ResVtxPos GetResVtxPos(int idx) const;
    ResVtxPos GetResVtxPos(u32 idx) const;
    u32 GetResVtxPosNumEntries() const;

    ResVtxNrm GetResVtxNrm(const ResName name) const;
    ResVtxNrm GetResVtxNrm(int idx) const;
    ResVtxNrm GetResVtxNrm(u32 idx) const;
    u32 GetResVtxNrmNumEntries() const;

    ResVtxClr GetResVtxClr(const ResName name) const;
    ResVtxClr GetResVtxClr(int idx) const;
    ResVtxClr GetResVtxClr(u32 idx) const;
    u32 GetResVtxClrNumEntries() const;

    ResVtxTexCoord GetResVtxTexCoord(int idx) const;
    u32 GetResVtxTexCoordNumEntries() const;

    ResFile GetParent();

    ResVtxFurPos GetResVtxFurPos(int idx) const;
    ResVtxFurVec GetResVtxFurVec(int idx) const;
    u32 GetResVtxFurPosNumEntries() const;
    u32 GetResVtxFurVecNumEntries() const;
    ResTev GetResTev(u32 idx) const;

    ResMat GetResMat(const char* pName) const;
    ResMat GetResMat(const ResName name) const;
    ResMat GetResMat(int idx) const;
    ResMat GetResMat(u32 idx) const;
    u32 GetResMatNumEntries() const;

    ResShp GetResShp(const char* pName) const;
    ResShp GetResShp(int idx) const;
    ResShp GetResShp(u32 idx) const;
    u32 GetResShpNumEntries() const;

    ResTexPlttInfoOffset GetResTexPlttInfoOffsetFromTexName(int idx) const;
    ResTexPlttInfoOffset GetResTexPlttInfoOffsetFromTexName(unsigned long idx) const;
    u32 GetResTexPlttInfoOffsetFromTexNameNumEntries() const;

    ResMdlInfo GetResMdlInfo() {
        return ResMdlInfo(&ref().info);
    }
    ResMdlInfo GetResMdlInfo() const {
        return ResMdlInfo(const_cast<ResMdlInfoData*>(&ref().info));
    }
};

} // namespace g3d
} // namespace nw4r

#endif
