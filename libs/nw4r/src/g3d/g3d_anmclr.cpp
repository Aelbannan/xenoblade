#include <harness_catalog.h>
#include <nw4r/g3d.h>
#include <nw4r/g3d/g3d_anmclr.h>
#include <nw4r/ut.h>

namespace nw4r {
namespace g3d {

NW4R_G3D_RTTI_DEF(AnmObjMatClr);
NW4R_G3D_RTTI_DEF(AnmObjMatClrNode);
NW4R_G3D_RTTI_DEF(AnmObjMatClrRes);

AnmObjMatClr::AnmObjMatClr(MEMAllocator* pAllocator, u16* pBindingBuf,
                           int numBinding)
    : AnmObj(pAllocator, NULL), mNumBinding(numBinding),
      mpBinding(pBindingBuf) {
    Release();
}

bool AnmObjMatClr::TestExistence(u32 idx) const {
    return (mpBinding[idx] & (BINDING_INVALID | BINDING_UNDEFINED)) == 0;
}

bool AnmObjMatClr::TestDefined(u32 idx) const {
    return (mpBinding[idx] & BINDING_UNDEFINED) == 0;
}

void AnmObjMatClr::Release() {
    for (int i = 0; i < mNumBinding; i++) {
        mpBinding[i] = BINDING_UNDEFINED;
    }

    SetAnmFlag(FLAG_ANM_BOUND, false);
}

AnmObjMatClrRes* AnmObjMatClr::Attach(int idx, AnmObjMatClrRes* pRes) {
    return NULL;
}

AnmObjMatClrRes* AnmObjMatClr::Detach(int idx) {
    return NULL;
}

void AnmObjMatClr::DetachAll() {}

/******************************************************************************
 *
 * AnmObjMatClrNode
 *
 * dead-stripped: AnmObjMatClrNode is declared in g3d_anmclr.h, and Skyward Sword's
 * symbols place its functions here. Bodies follow the matched AnmObjChrNode.
 * The constructor is the first user of the inline base destructor, which retail
 * keeps right after DetachAll.
 *
 ******************************************************************************/
AnmObjMatClrNode::AnmObjMatClrNode(MEMAllocator* pAllocator, u16* pBindingBuf,
                                   int numBinding,
                                   AnmObjMatClrRes** ppChildrenBuf,
                                   int numChildren)
    : AnmObjMatClr(pAllocator, pBindingBuf, numBinding),
      mChildrenArraySize(numChildren), mpChildrenArray(ppChildrenBuf) {
    for (int i = 0; i < mChildrenArraySize; i++) {
        mpChildrenArray[i] = NULL;
    }
}

AnmObjMatClrNode::~AnmObjMatClrNode() {
    DetachAll();
}

AnmObjMatClrRes* AnmObjMatClrNode::Attach(int idx, AnmObjMatClrRes* pRes) {
    AnmObjMatClrRes* pOld = Detach(idx);

    bool found = false;

    for (u32 i = 0; i < static_cast<u32>(mNumBinding); i++) {
        if (pRes->TestDefined(i)) {
            found = true;
            mpBinding[i] = 0;
        }
    }

    if (found) {
        SetAnmFlag(FLAG_ANM_BOUND, true);
    }

    mpChildrenArray[idx] = pRes;
    pRes->G3dProc(G3DPROC_ATTACH_PARENT, 0, this);

    return pOld;
}

AnmObjMatClrRes* AnmObjMatClrNode::Detach(int idx) {
    AnmObjMatClrRes* pOld = mpChildrenArray[idx];

    if (pOld != NULL) {
        pOld->G3dProc(G3DPROC_DETACH_PARENT, 0, this);
        mpChildrenArray[idx] = NULL;

        bool found = false;

        for (u32 i = 0; i < static_cast<u32>(mNumBinding); i++) {
            u16 binding = BINDING_UNDEFINED;

            for (int j = 0; j < mChildrenArraySize; j++) {
                AnmObjMatClrRes* pChild = mpChildrenArray[j];

                if (pChild != NULL && pChild->TestDefined(i)) {
                    found = true;
                    binding = 0;
                    break;
                }
            }

            mpBinding[i] = binding;
        }

        if (!found) {
            SetAnmFlag(FLAG_ANM_BOUND, false);
        }
    }

    return pOld;
}

void AnmObjMatClrNode::DetachAll() {
    for (int i = 0; i < mChildrenArraySize; i++) {
        Detach(i);
    }
}

void AnmObjMatClrNode::UpdateFrame() {
    for (int i = 0; i < mChildrenArraySize; i++) {
        if (mpChildrenArray[i] != NULL) {
            mpChildrenArray[i]->UpdateFrame();
        }
    }
}

void AnmObjMatClrNode::SetFrame(f32 frame) {
    for (int i = 0; i < mChildrenArraySize; i++) {
        if (mpChildrenArray[i] != NULL) {
            mpChildrenArray[i]->SetFrame(frame);
        }
    }
}

f32 AnmObjMatClrNode::GetFrame() const {
    for (int i = 0; i < mChildrenArraySize; i++) {
        if (mpChildrenArray[i] != NULL) {
            return mpChildrenArray[i]->GetFrame();
        }
    }

    return 0.0f;
}

void AnmObjMatClrNode::SetUpdateRate(f32 rate) {
    for (int i = 0; i < mChildrenArraySize; i++) {
        if (mpChildrenArray[i] != NULL) {
            mpChildrenArray[i]->SetUpdateRate(rate);
        }
    }
}

f32 AnmObjMatClrNode::GetUpdateRate() const {
    for (int i = 0; i < mChildrenArraySize; i++) {
        if (mpChildrenArray[i] != NULL) {
            return mpChildrenArray[i]->GetUpdateRate();
        }
    }

    return 1.0f;
}

bool AnmObjMatClrNode::Bind(const ResMdl mdl) {
    bool bound = false;

    for (int i = 0; i < mChildrenArraySize; i++) {
        AnmObjMatClrRes* pChild = mpChildrenArray[i];

        if (pChild != NULL) {
            bool result = pChild->Bind(mdl);
            bound = bound || result;

            for (u32 j = 0; j < static_cast<u32>(mNumBinding); j++) {
                if (pChild->TestDefined(j)) {
                    mpBinding[j] = 0;
                }
            }
        }
    }

    SetAnmFlag(FLAG_ANM_BOUND, true);
    return bound;
}

void AnmObjMatClrNode::Release() {
    for (int i = 0; i < mChildrenArraySize; i++) {
        if (mpChildrenArray[i] != NULL) {
            mpChildrenArray[i]->Release();
        }
    }

    AnmObjMatClr::Release();
}

void AnmObjMatClrNode::G3dProc(u32 task, u32 param, void* pInfo) {
    switch (task) {
    case G3DPROC_CHILD_DETACHED:
        for (int i = 0; i < mChildrenArraySize; i++) {
            if (mpChildrenArray[i] == pInfo) {
                Detach(i);
                return;
            }
        }
        return;
    case G3DPROC_DETACH_PARENT:
        SetParent(NULL);
        break;
    case G3DPROC_ATTACH_PARENT:
        SetParent(static_cast<G3dObj*>(pInfo));
        break;
    default:
        break;
    }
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
