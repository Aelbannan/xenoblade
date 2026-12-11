#include <harness_catalog.h>
#include <nw4r/g3d.h>
#include <nw4r/g3d/g3d_anmclr.h>
#include <nw4r/ut.h>

namespace nw4r {
namespace g3d {

NW4R_G3D_RTTI_DEF(AnmObjMatClr);
NW4R_G3D_RTTI_DEF(AnmObjMatClrRes);

bool AnmObjMatClr::TestExistence(u32 idx) const {
    return (mpBinding[idx] & (BINDING_INVALID | BINDING_UNDEFINED)) == 0;
}

AnmObjMatClrRes* AnmObjMatClr::Attach(int idx, AnmObjMatClrRes* pRes) {
    return NULL;
}

AnmObjMatClrRes* AnmObjMatClr::Detach(int idx) {
    return NULL;
}

void AnmObjMatClr::DetachAll() {}

void AnmObjMatClr::Release() {
    for (int i = 0; i < mNumBinding; i++) {
        mpBinding[i] = BINDING_UNDEFINED;
    }

    SetAnmFlag(FLAG_ANM_BOUND, false);
}

/******************************************************************************
 *
 * AnmObjMatClr
 *
 ******************************************************************************/
// Retail has no out-of-line ctor: it is expanded inside Construct.
inline AnmObjMatClr::AnmObjMatClr(MEMAllocator* pAllocator, u16* pBindingBuf,
                                  int numBinding)
    : AnmObj(pAllocator, NULL), mNumBinding(numBinding),
      mpBinding(pBindingBuf) {
    Release();
}

/******************************************************************************
 *
 * AnmObjMatClrRes
 *
 ******************************************************************************/
// Retail-stripped (always inlined); defined ahead of its callers.
inline void AnmObjMatClrRes::UpdateCache() {
    f32 frame = GetFrm();

    for (u32 i = 0; i < mNumBinding; i++) {
        u16 bind = mpBinding[i];

        if (!(bind & BINDING_UNDEFINED)) {
            u32 id = bind & BINDING_ID_MASK;
            mRes.GetAnmResult(&mpResultCache[id], id, frame);
        }
    }
}

inline AnmObjMatClrRes::AnmObjMatClrRes(MEMAllocator* pAllocator,
                                        ResAnmClr pat, u16* pBindingBuf,
                                        int numBinding,
                                        ClrAnmResult* pCacheBuf)
    : AnmObjMatClr(pAllocator, pBindingBuf, numBinding),
      FrameCtrl(0.0f, pat.GetNumFrame(), GetAnmPlayPolicy(pat.GetAnmPolicy())),
      mRes(pat), mpResultCache(pCacheBuf) {
    if (mpResultCache != NULL) {
        UpdateCache();
    }
}

AnmObjMatClrRes* AnmObjMatClrRes::Construct(MEMAllocator* pAllocator,
                                            u32* pSize, ResAnmClr pat,
                                            ResMdl mdl, bool cache) {
    if (!pat.IsValid() || !mdl.IsValid()) {
        return NULL;
    }

    int numAnim = pat.GetNumMaterial();
    int numMat = mdl.GetResMatNumEntries();

    int bindNum = numMat;
    int cacheNum = cache ? numAnim : 0;

    u32 bindSize = bindNum * sizeof(u16);
    u32 cacheSize = cacheNum * sizeof(ClrAnmResult);

    u32 size = bindSize + cacheSize + sizeof(AnmObjMatClrRes);
    if (pSize != NULL) {
        *pSize = size;
    }

    if (pAllocator == NULL) {
        return NULL;
    }

    u8* pBuffer = reinterpret_cast<u8*>(Alloc(pAllocator, size));
    if (pBuffer == NULL) {
        return NULL;
    }

    ClrAnmResult* pCacheBuf =
        cache ? reinterpret_cast<ClrAnmResult*>(pBuffer +
                                                   sizeof(AnmObjMatClrRes))
              : NULL;

    u16* pBindingBuf = reinterpret_cast<u16*>(
        cacheSize + (pBuffer + sizeof(AnmObjMatClrRes)));

    return new (pBuffer)
        AnmObjMatClrRes(pAllocator, pat, pBindingBuf, bindNum, pCacheBuf);
}

void AnmObjMatClrRes::SetFrame(f32 frame) {
    SetFrm(frame);

    if (mpResultCache != NULL) {
        UpdateCache();
    }
}

f32 AnmObjMatClrRes::GetFrame() const {
    return GetFrm();
}

void AnmObjMatClrRes::SetUpdateRate(f32 rate) {
    SetRate(rate);

    if (rate == 0.0f && mpResultCache != NULL) {
        UpdateCache();
    }
}

f32 AnmObjMatClrRes::GetUpdateRate() const {
    return GetRate();
}

void AnmObjMatClrRes::UpdateFrame() {
    if (GetRate() != 0.0f) {
        UpdateFrm();

        if (mpResultCache != NULL) {
            UpdateCache();
        }
    }
}

bool AnmObjMatClrRes::Bind(ResMdl mdl) {
    int numMat = mRes.ref().info.numMaterial;
    bool bound = false;

    for (u16 i = 0; i < numMat; i++) {
        // Inlined GetMatAnm(): dictionary lookup may fail at every offset
        // level, hence the nested null checks in retail.
        const ResAnmClrMatData* pData = mRes.GetMatAnm(i);
        const char* pName = reinterpret_cast<const char*>(
            static_cast<ptrdiff_t>(pData->name) +
            reinterpret_cast<ptrdiff_t>(pData));

        ResName name(reinterpret_cast<const ResNameData*>(pName - sizeof(u32)));
        ResMat mat = mdl.GetResMat(name);

        if (mat.IsValid()) {
            mpBinding[mat.ref().id] = i;
            bound = true;
        }
    }

    SetAnmFlag(FLAG_ANM_BOUND, true);
    return bound;
}

const ClrAnmResult* AnmObjMatClrRes::GetResult(ClrAnmResult* pResult,
                                               u32 idx) {
    u16 binding = mpBinding[idx];

    if (binding & (BINDING_UNDEFINED | BINDING_INVALID)) {
        pResult->bRgbaExist = 0;
        return pResult;
    }

    if (mpResultCache != NULL) {
        return &mpResultCache[binding];
    }

    mRes.GetAnmResult(pResult, binding, GetFrm());
    return pResult;
}

void AnmObjMatClrRes::G3dProc(u32 task, u32 arg, void* pArg) {
    switch (task) {
    case G3DPROC_UPDATEFRAME:
        UpdateFrame();
        break;
    case G3DPROC_DETACH_PARENT:
        SetParent(NULL);
        break;
    case G3DPROC_ATTACH_PARENT:
        SetParent(static_cast<G3dObj*>(pArg));
        break;
    default:
        break;
    }
}

} // namespace g3d
} // namespace nw4r

namespace nw4r {
namespace ut {

Color Color::operator&(u32 color) const {
    return Color(ToU32() & color);
}

Color Color::operator|(u32 color) const {
    return Color(ToU32() | color);
}

} // namespace ut
} // namespace nw4r

namespace nw4r {
namespace g3d {

void ApplyClrAnmResult(ResMatChan chan, ResMatTevColor tev,
                       const ClrAnmResult* pResult) {
    ut::Color color;

    if (pResult->bRgbaExist & 0x0000000F) {
        if (pResult->bRgbaExist & (1 << ClrAnmResult::CLA_CLR0)) {
            Chan& chanData = chan.ref().chan[0];
            color = chanData.matColor;
            chanData.matColor = (color & pResult->rgbaMask[ClrAnmResult::CLA_CLR0]) |
                          pResult->rgba[ClrAnmResult::CLA_CLR0];
        }

        if (pResult->bRgbaExist & (1 << ClrAnmResult::CLA_AMB0)) {
            Chan& chanData = chan.ref().chan[0];
            color = chanData.ambColor;
            chanData.ambColor = (color & pResult->rgbaMask[ClrAnmResult::CLA_AMB0]) |
                          pResult->rgba[ClrAnmResult::CLA_AMB0];
        }

        if (pResult->bRgbaExist & (1 << ClrAnmResult::CLA_CLR1)) {
            Chan& chanData = chan.ref().chan[1];
            color = chanData.matColor;
            chanData.matColor = (color & pResult->rgbaMask[ClrAnmResult::CLA_CLR1]) |
                          pResult->rgba[ClrAnmResult::CLA_CLR1];
        }

        if (pResult->bRgbaExist & (1 << ClrAnmResult::CLA_AMB1)) {
            Chan& chanData = chan.ref().chan[1];
            color = chanData.ambColor;
            chanData.ambColor = (color & pResult->rgbaMask[ClrAnmResult::CLA_AMB1]) |
                          pResult->rgba[ClrAnmResult::CLA_AMB1];
        }

    }

    if (pResult->bRgbaExist & 0x000007F0) {
        if (pResult->bRgbaExist & (1 << ClrAnmResult::CLA_TEV0)) {
            if (!tev.GXGetTevColor(GX_TEVREG0, &color)) {
                color = ut::Color::BLACK;
            }

            tev.GXSetTevColor(GX_TEVREG0, (color & pResult->rgbaMask[ClrAnmResult::CLA_TEV0]) |
                                 pResult->rgba[ClrAnmResult::CLA_TEV0]);
        }

        if (pResult->bRgbaExist & (1 << ClrAnmResult::CLA_TEV1)) {
            if (!tev.GXGetTevColor(GX_TEVREG1, &color)) {
                color = ut::Color::BLACK;
            }

            tev.GXSetTevColor(GX_TEVREG1, (color & pResult->rgbaMask[ClrAnmResult::CLA_TEV1]) |
                                 pResult->rgba[ClrAnmResult::CLA_TEV1]);
        }

        if (pResult->bRgbaExist & (1 << ClrAnmResult::CLA_TEV2)) {
            if (!tev.GXGetTevColor(GX_TEVREG2, &color)) {
                color = ut::Color::BLACK;
            }

            tev.GXSetTevColor(GX_TEVREG2, (color & pResult->rgbaMask[ClrAnmResult::CLA_TEV2]) |
                                 pResult->rgba[ClrAnmResult::CLA_TEV2]);
        }

        if (pResult->bRgbaExist & (1 << ClrAnmResult::CLA_TEVK0)) {
            if (!tev.GXGetTevKColor(GX_KCOLOR0, &color)) {
                color = ut::Color::BLACK;
            }

            tev.GXSetTevKColor(GX_KCOLOR0, (color & pResult->rgbaMask[ClrAnmResult::CLA_TEVK0]) |
                                 pResult->rgba[ClrAnmResult::CLA_TEVK0]);
        }

        if (pResult->bRgbaExist & (1 << ClrAnmResult::CLA_TEVK1)) {
            if (!tev.GXGetTevKColor(GX_KCOLOR1, &color)) {
                color = ut::Color::BLACK;
            }

            tev.GXSetTevKColor(GX_KCOLOR1, (color & pResult->rgbaMask[ClrAnmResult::CLA_TEVK1]) |
                                 pResult->rgba[ClrAnmResult::CLA_TEVK1]);
        }

        if (pResult->bRgbaExist & (1 << ClrAnmResult::CLA_TEVK2)) {
            if (!tev.GXGetTevKColor(GX_KCOLOR2, &color)) {
                color = ut::Color::BLACK;
            }

            tev.GXSetTevKColor(GX_KCOLOR2, (color & pResult->rgbaMask[ClrAnmResult::CLA_TEVK2]) |
                                 pResult->rgba[ClrAnmResult::CLA_TEVK2]);
        }

        if (pResult->bRgbaExist & (1 << ClrAnmResult::CLA_TEVK3)) {
            if (!tev.GXGetTevKColor(GX_KCOLOR3, &color)) {
                color = ut::Color::BLACK;
            }

            tev.GXSetTevKColor(GX_KCOLOR3, (color & pResult->rgbaMask[ClrAnmResult::CLA_TEVK3]) |
                                 pResult->rgba[ClrAnmResult::CLA_TEVK3]);
        }

        tev.DCStore(false);
    }
}

} // namespace g3d
} // namespace nw4r
