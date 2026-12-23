#ifndef NW4R_G3D_RES_RES_TEV_AC_H
#define NW4R_G3D_RES_RES_TEV_AC_H
// ResTev accessors (debug "_ac" header). Included at the end of g3d_restev.h.
// Game code builds without NDEBUG, so ref()'s check is live there and reports
// this file name and line 37 (0x25), where the line layout below keeps the
// resource macro.

namespace nw4r {
namespace g3d {

class ResTev : public ResCommon<ResTevData> {
public:
























    NW4R_G3D_RESOURCE_FUNC_DEF_AC(ResTev, 0x3);

    bool GXGetTevSwapModeTable(GXTevSwapSel swap, GXTevColorChan* pR,
                               GXTevColorChan* pG, GXTevColorChan* pB,
                               GXTevColorChan* pA) const;
    void GXSetTevSwapModeTable(GXTevSwapSel swap, GXTevColorChan r,
                               GXTevColorChan g, GXTevColorChan b,
                               GXTevColorChan a);

    bool GXGetTevOrder(GXTevStageID stage, GXTexCoordID* pCoord,
                       GXTexMapID* pMap, GXChannelID* pChannel) const;

    void GXSetTevColorIn(GXTevStageID stage, GXTevColorArg a, GXTevColorArg b,
                         GXTevColorArg c, GXTevColorArg d);

    void GXSetTevAlphaIn(GXTevStageID stage, GXTevAlphaArg a, GXTevAlphaArg b,
                         GXTevAlphaArg c, GXTevAlphaArg d);
    void GXSetTevColorOp(GXTevStageID stage, GXTevOp op, GXTevBias bias,
                         GXTevScale scale, u8 clamp, GXTevRegID reg);
    void GXSetTevAlphaOp(GXTevStageID stage, GXTevOp op, GXTevBias bias,
                         GXTevScale scale, GXBool clamp, GXTevRegID reg);
    void GXSetTevKColorSel(GXTevStageID stage, GXTevKColorSel sel);
    void GXSetTevKAlphaSel(GXTevStageID stage, GXTevKAlphaSel sel);
    void GXSetTevOrder(GXTevStageID stage, GXTexCoordID coord, GXTexMapID map,
                       GXChannelID channel);
    void SetNumTevStages(u8 num);

    void CallDisplayList(bool sync) const;

    ResTev CopyTo(void* pDst);

    void DCStore(bool sync);

    u8 GetNumTevStages() const {
        return ref().nStages;
    }

    void EndEdit() {
        DCStore(false);
    }
};

} // namespace g3d
} // namespace nw4r

#endif
