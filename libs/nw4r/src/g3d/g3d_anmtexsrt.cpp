// Auto-scaffolded catalog TU for nw4r/src/g3d/g3d_anmtexsrt
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include <nw4r/g3d.h>
#include <nw4r/g3d/g3d_anmtexsrt.h>

namespace nw4r {
namespace g3d {

bool AnmObjTexSrt::TestExistence(u32 idx) const {
    return (mpBinding[idx] & (BINDING_INVALID | BINDING_UNDEFINED)) == 0;
}


NW4R_G3D_RTTI_DEF(AnmObjTexSrt);
NW4R_G3D_RTTI_DEF(AnmObjTexSrtRes);


} // namespace g3d
} // namespace nw4r

namespace nw4r {
namespace g3d {

void AnmObjTexSrt::Release() {
    for (int i = 0; i < mNumBinding; i++) {
        mpBinding[i] = BINDING_UNDEFINED;
    }

    SetAnmFlag(FLAG_ANM_BOUND, false);
}

AnmObjTexSrtRes* AnmObjTexSrt::Attach(int idx, AnmObjTexSrtRes* pRes) {
    return NULL;
}

AnmObjTexSrtRes* AnmObjTexSrt::Detach(int idx) {
    return NULL;
}

void AnmObjTexSrt::DetachAll() {}

} // namespace g3d
} // namespace nw4r



namespace nw4r {
namespace g3d {

/******************************************************************************
 *
 * AnmObjTexSrt
 *
 ******************************************************************************/
// Retail has no out-of-line ctor: it is expanded inside Construct.
inline AnmObjTexSrt::AnmObjTexSrt(MEMAllocator* pAllocator, u16* pBindingBuf,
                                  int numBinding)
    : AnmObj(pAllocator, NULL), mNumBinding(numBinding),
      mpBinding(pBindingBuf) {
    Release();
}

/******************************************************************************
 *
 * AnmObjTexSrtRes
 *
 ******************************************************************************/
// Retail-stripped (always inlined); defined ahead of its callers.
inline void AnmObjTexSrtRes::UpdateCache() {
    f32 frame = GetFrm();

    for (u32 i = 0; i < mNumBinding; i++) {
        u16 bind = mpBinding[i];

        if (!(bind & BINDING_UNDEFINED)) {
            u32 id = bind & BINDING_ID_MASK;
            mRes.GetAnmResult(&mpResultCache[id], id, frame);
        }
    }
}

inline AnmObjTexSrtRes::AnmObjTexSrtRes(MEMAllocator* pAllocator,
                                        ResAnmTexSrt pat, u16* pBindingBuf,
                                        int numBinding,
                                        TexSrtAnmResult* pCacheBuf)
    : AnmObjTexSrt(pAllocator, pBindingBuf, numBinding),
      FrameCtrl(0.0f, pat.GetNumFrame(), GetAnmPlayPolicy(pat.GetAnmPolicy())),
      mRes(pat), mpResultCache(pCacheBuf) {
    if (mpResultCache != NULL) {
        UpdateCache();
    }
}

AnmObjTexSrtRes* AnmObjTexSrtRes::Construct(MEMAllocator* pAllocator,
                                            u32* pSize, ResAnmTexSrt pat,
                                            ResMdl mdl, bool cache) {
    if (!pat.IsValid() || !mdl.IsValid()) {
        return NULL;
    }

    int numAnim = pat.GetNumMaterial();
    int numMat = mdl.GetResMatNumEntries();

    int bindNum = numMat;
    int cacheNum = cache ? numAnim : 0;

    u32 bindSize = bindNum * sizeof(u16);
    u32 cacheSize = cacheNum * sizeof(TexSrtAnmResult);

    u32 size = bindSize + cacheSize + sizeof(AnmObjTexSrtRes);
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

    TexSrtAnmResult* pCacheBuf =
        cache ? reinterpret_cast<TexSrtAnmResult*>(pBuffer +
                                                   sizeof(AnmObjTexSrtRes))
              : NULL;

    u16* pBindingBuf = reinterpret_cast<u16*>(
        cacheSize + (pBuffer + sizeof(AnmObjTexSrtRes)));

    return new (pBuffer)
        AnmObjTexSrtRes(pAllocator, pat, pBindingBuf, bindNum, pCacheBuf);
}

void AnmObjTexSrtRes::SetFrame(f32 frame) {
    SetFrm(frame);

    if (mpResultCache != NULL) {
        UpdateCache();
    }
}

f32 AnmObjTexSrtRes::GetFrame() const {
    return GetFrm();
}

void AnmObjTexSrtRes::SetUpdateRate(f32 rate) {
    SetRate(rate);

    if (rate == 0.0f && mpResultCache != NULL) {
        UpdateCache();
    }
}

f32 AnmObjTexSrtRes::GetUpdateRate() const {
    return GetRate();
}

void AnmObjTexSrtRes::UpdateFrame() {
    if (GetRate() != 0.0f) {
        UpdateFrm();

        if (mpResultCache != NULL) {
            UpdateCache();
        }
    }
}
} // namespace g3d
} // namespace nw4r

namespace nw4r {
namespace g3d {

bool AnmObjTexSrtRes::Bind(ResMdl mdl) {
    int numMat = mRes.ref().info.numMaterial;
    bool bound = false;

    for (u16 i = 0; i < numMat; i++) {
        // Inlined GetMatAnm(): dictionary lookup may fail at every offset
        // level, hence the nested null checks in retail.
        const ResAnmTexSrtMatData* pData = mRes.GetMatAnm(i);
        const char* pName = reinterpret_cast<const char*>(
            static_cast<ptrdiff_t>(pData->name) +
            reinterpret_cast<ptrdiff_t>(pData));

        ResMat mat = mdl.GetResMat(ResName(
            reinterpret_cast<const ResNameData*>(
                reinterpret_cast<const char*>(pName) - 4)));

        if (mat.IsValid()) {
            mpBinding[mat.ref().id] = i;
            bound = true;
        }
    }

    SetAnmFlag(FLAG_ANM_BOUND, true);
    return bound;
}

} // namespace g3d
} // namespace nw4r



namespace nw4r {
namespace g3d {

const TexSrtAnmResult* AnmObjTexSrtRes::GetResult(TexSrtAnmResult* pResult,
                                                  u32 idx) {
    u16 binding = mpBinding[idx];

    if (binding & (BINDING_UNDEFINED | BINDING_INVALID)) {
        pResult->flags = 0;
        return pResult;
    }

    if (mpResultCache != NULL) {
        return &mpResultCache[binding];
    }

    mRes.GetAnmResult(pResult, binding, GetFrm());
    return pResult;
}

} // namespace g3d
} // namespace nw4r



namespace nw4r {
namespace g3d {

void AnmObjTexSrtRes::G3dProc(u32 task, u32 arg, void* pArg) {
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
namespace g3d {

void ApplyTexSrtAnmResult(ResTexSrt texSrt, const TexSrtAnmResult* pResult) {
    ResTexSrtData& data = texSrt.ref();
    u32 texSrtFlags = data.flag;
    u32 resultFlags = pResult->flags;
    u32 mask = 0xF;

    for (u32 i = 0; texSrtFlags != 0 && resultFlags != 0; i++) {
        if ((texSrtFlags & 1) != 0 && (resultFlags & 1) != 0) {
            data.texMtxMode = pResult->texMtxMode;

            data.texSrt[i] = pResult->srt[i];

            data.flag =
                (data.flag & ~mask) | (pResult->flags & mask);
        }

        texSrtFlags >>= 4;
        resultFlags >>= 4;
        mask <<= 4;
    }
}

} // namespace g3d
} // namespace nw4r



namespace nw4r {
namespace g3d {

void ApplyTexSrtAnmResult(ResTexSrt texSrt, ResMatIndMtxAndScale indMtxAndScale,
                          const TexSrtAnmResult* pResult) {
    ApplyTexSrtAnmResult(texSrt, pResult);

    u32 flags = pResult->indFlags;

    for (int i = TexSrtAnmResult::NUM_OF_MAT_TEX_MTX; flags != 0;
         i++, flags >>= TexSrt::NUM_OF_FLAGS) {
        if (!(flags & 1)) {
            continue;
        }

        math::MTX34 mtx;

        CalcTexMtx(&mtx, true, pResult->srt[i],
                   static_cast<TexSrt::Flag>(flags & TexSrt::FLAGSET_IDENTITY));

        s8 scaleExp;

        f32 maxElem = 0.000000000000000001f;
        maxElem = ut::Max(maxElem, ut::Abs(mtx._00));
        maxElem = ut::Max(maxElem, ut::Abs(mtx._01));
        maxElem = ut::Max(maxElem, ut::Abs(mtx._03));
        maxElem = ut::Max(maxElem, ut::Abs(mtx._10));
        maxElem = ut::Max(maxElem, ut::Abs(mtx._11));
        maxElem = ut::Max(maxElem, ut::Abs(mtx._13));

        scaleExp = static_cast<s8>(math::FGetExpPart(maxElem) + 1);
        f32 invScale = static_cast<f32>(std::ldexp(1.0f, -scaleExp));

        mtx._00 *= invScale;
        mtx._01 *= invScale;
        mtx._02 = mtx._03 * invScale;
        mtx._10 *= invScale;
        mtx._11 *= invScale;
        mtx._12 = mtx._13 * invScale;

        GXIndTexMtxID id = static_cast<GXIndTexMtxID>(
            i - TexSrtAnmResult::NUM_OF_MAT_TEX_MTX + 1);

        indMtxAndScale.GXSetIndTexMtx(id, mtx, scaleExp);
    }
}

} // namespace g3d
} // namespace nw4r



namespace nw4r {
namespace g3d {

} // namespace g3d
} // namespace nw4r
