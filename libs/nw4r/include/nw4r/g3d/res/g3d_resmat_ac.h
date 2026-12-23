#ifndef NW4R_G3D_RES_RES_MAT_AC_H
#define NW4R_G3D_RES_RES_MAT_AC_H
// ResMat accessors (debug "_ac" header). Included at the end of
// g3d_resmat.h. Game code builds without NDEBUG, so the assertions below are
// live there and report this file name and their line. Retail lines: the
// ResGenMode resource macro 175 (0xAF) and its GXGetCullMode check 223 (0xDF),
// ResMatMisc's macro 243 (0xF3), ResMatPix's macro 340 (0x154) and ResMat's
// macro 621 (0x26D), with ResTexPlttInfo's macro on 560 (0x230). Retail also
// keeps the other material classes (ResMatChan, ...) here; they still live in g3d_resmat.h without their checks.

namespace nw4r {
namespace g3d {

class ResGenMode : public ResCommon<ResGenModeData> {
public:































































































































































    NW4R_G3D_RESOURCE_FUNC_DEF_AC(ResGenMode, 0x3);

    ResGenMode CopyTo(void* pDst) const;

    void GXSetNumTexGens(u8 num);
    void GXSetNumChans(u8 num);
    void GXSetNumTevStages(u8 num);
    void GXSetNumIndStages(u8 num);
    void GXSetCullMode(GXCullMode mode);

    u8 GXGetNumTexGens() const {
        return IsValid() ? ptr()->nTexGens : 0;
    }

    u8 GXGetNumChans() const {
        return IsValid() ? ptr()->nChans : 0;
    }

    u8 GXGetNumTevStages() const {
        return IsValid() ? ptr()->nTevs : 0;
    }

    u8 GXGetNumIndStages() const {
        return IsValid() ? ptr()->nInds : 0;
    }

    GXCullMode GXGetCullMode() const {





















        NW4R_ASSERT(IsValid());
        return IsValid() ? ptr()->cullMode : GX_CULL_ALL;
    }

    void EndEdit() {}
};

class ResMatMisc : public ResCommon<ResMatMiscData> {
public:











    NW4R_G3D_RESOURCE_FUNC_DEF_AC(ResMatMisc, 0x3);

    ResMatMisc CopyTo(void* pDst) const;

    GXBool GXGetZCompLoc() const;
    int GetLightSetIdx() const;
    int GetFogIdx() const;

    void GetIndirectTexMtxCalcMethod(GXIndTexMtxID id,
                                     ResMatMiscData::IndirectMethod* pMethod,
                                     s8* pLightRef);

    void EndEdit() {}
};

class ResMatPix : public ResCommon<ResPixDL> {
public:
















































































    NW4R_G3D_RESOURCE_FUNC_DEF_AC_IMPL(ResMatPix, ResPixDL, 0x1f);

    void DCStore(bool sync);
    ResMatPix CopyTo(void* pDst) const;

    void CallDisplayList(bool sync) const;

    bool GXGetAlphaCompare(GXCompare* pComp0, u8* pRef0, GXAlphaOp* pLogic,
                           GXCompare* pComp1, u8* pRef1) const;
    void GXSetAlphaCompare(GXCompare comp0, u8 ref0, GXAlphaOp logic,
                           GXCompare comp1, u8 ref1);

    bool GXGetZMode(GXBool* pTest, GXCompare* pCompare, GXBool* pUpdate) const;
    void GXSetZMode(GXBool test, GXCompare compare, GXBool update);

    bool GXGetBlendMode(GXBlendMode* pMode, GXBlendFactor* pSrcFactor,
                        GXBlendFactor* pDstFactor, GXLogicOp* pLogic) const;
    void GXSetBlendMode(GXBlendMode mode, GXBlendFactor srcFactor,
                        GXBlendFactor dstFactor, GXLogicOp logic);

    bool GXGetDstAlpha(GXBool* pEnable, u8* pAlpha) const;
    void GXSetDstAlpha(GXBool enable, u8 alpha);

    void EndEdit() {
        DCStore(false);
    }
};































































































































































































class ResTexPlttInfo : public ResCommon<ResTexPlttInfoData> {
public:
    NW4R_G3D_RESOURCE_FUNC_DEF_AC(ResTexPlttInfo, 0x3);

    bool Bind(const ResFile file, ResTexObj texObj, ResTlutObj tlutObj);
    void Release(ResTexObj texObj, ResTlutObj tlutObj);

    ResName GetTexResName() const {
        const ResTexPlttInfoData& r = ref();

        if (r.nameTex != 0) {
            return NW4R_G3D_OFS_TO_RESNAME(&r, r.nameTex);
        }

        return ResName(NULL);
    }

    // name-guess: the texture name as a plain string.
    const char* GetName() const {
        const ResTexPlttInfoData& r = ref();

        return ofs_to_ptr<char>(r.nameTex);
    }

    ResTex GetResTex() const;

    ResName GetPlttResName() const {
        const ResTexPlttInfoData& r = ref();

        if (r.namePltt != 0) {
            return NW4R_G3D_OFS_TO_RESNAME(&r, r.namePltt);
        }

        return ResName(NULL);
    }

    bool IsCIFmt() const {
        return ref().namePltt != 0;
    }

private:
    void BindTex_(const ResTex tex, ResTexObj texObj);
    void BindPltt_(const ResPltt pltt, ResTlutObj tlutObj);
};

class ResMat : public ResCommon<ResMatData> {
public:
















    NW4R_G3D_RESOURCE_FUNC_DEF_AC(ResMat, 0x3);

    void Init();

    bool Bind(const ResFile file);
    void Release();

    ResMdl GetParent();

    u32 GetID() const {
        return ref().id;
    }

    ResGenMode GetResGenMode() {
        return ResGenMode(&ref().genMode);
    }

    ResMatMisc GetResMatMisc() {
        return ResMatMisc(&ref().misc);
    }

    ResTev GetResTev();
    ResTev GetResTev() const;

    u32 GetNumResTexPlttInfo() const {
        return ref().numResTexPlttInfo;
    }

    ResTexPlttInfo GetResTexPlttInfo(u32 id) {
        ResTexPlttInfoData* pData =
            ofs_to_ptr<ResTexPlttInfoData>(ref().toResTexPlttInfo);

        return ResTexPlttInfo(&pData[id]);
    }

    ResMatDLData* GetResMatDLData() {
        return ofs_to_ptr<ResMatDLData>(ref().toResMatDLData);
    }
    const ResMatDLData* GetResMatDLData() const {
        return ofs_to_ptr<ResMatDLData>(ref().toResMatDLData);
    }

    ResMatPix GetResMatPix() {
        return ResMatPix(&GetResMatDLData()->dlPix);
    }
    const ResMatPix GetResMatPix() const {
        return ResMatPix(const_cast<ResPixDL*>(&GetResMatDLData()->dlPix));
    }

    ResMatTevColor GetResMatTevColor() {
        return ResMatTevColor(&GetResMatDLData()->dlTevColor);
    }

    ResMatIndMtxAndScale GetResMatIndMtxAndScale() {
        return ResMatIndMtxAndScale(&GetResMatDLData()->dlIndMtxAndScale);
    }

    ResMatTexCoordGen GetResMatTexCoordGen() {
        return ResMatTexCoordGen(&GetResMatDLData()->dlTexCoordGen);
    }

    ResTlutObj GetResTlutObj() {
        return ResTlutObj(&ref().tlutObjData);
    }

    ResTexObj GetResTexObj() {
        return ResTexObj(&ref().texObjData);
    }

    ResTexSrt GetResTexSrt() {
        return ResTexSrt(&ref().texSrtData);
    }

    ResMatChan GetResMatChan() {
        return ResMatChan(&ref().chan);
    }

    ResMatFur GetResMatFur();
    ResUserData GetResUserData();
};

} // namespace g3d
} // namespace nw4r

#endif
