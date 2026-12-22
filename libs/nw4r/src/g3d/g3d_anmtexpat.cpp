// Auto-scaffolded catalog TU for nw4r/src/g3d/g3d_anmtexpat
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include <nw4r/g3d.h>
#include <nw4r/g3d/g3d_anmtexpat.h>

namespace nw4r {
namespace g3d {

NW4R_G3D_RTTI_DEF(AnmObjTexPat);
NW4R_G3D_RTTI_DEF(AnmObjTexPatNode);
NW4R_G3D_RTTI_DEF(AnmObjTexPatRes);

AnmObjTexPat::AnmObjTexPat(MEMAllocator* pAllocator, u16* pBindingBuf,
                           int numBinding)
    : AnmObj(pAllocator, NULL), mNumBinding(numBinding),
      mpBinding(pBindingBuf) {
    Release();
}

bool AnmObjTexPat::TestExistence(u32 idx) const {
    return (mpBinding[idx] & (BINDING_INVALID | BINDING_UNDEFINED)) == 0;
}

bool AnmObjTexPat::TestDefined(u32 idx) const {
    return (mpBinding[idx] & BINDING_UNDEFINED) == 0;
}

void AnmObjTexPat::Release() {
    for (int i = 0; i < mNumBinding; i++) {
        mpBinding[i] = BINDING_UNDEFINED;
    }

    SetAnmFlag(FLAG_ANM_BOUND, false);
}

AnmObjTexPatRes* AnmObjTexPat::Attach(int idx, AnmObjTexPatRes* pRes) {
    return NULL;
}

AnmObjTexPatRes* AnmObjTexPat::Detach(int idx) {
    return NULL;
}

void AnmObjTexPat::DetachAll() {}

/******************************************************************************
 *
 * AnmObjTexPatNode
 *
 * dead-stripped: AnmObjTexPatNode is declared in g3d_anmtexpat.h, and Skyward Sword's
 * symbols place its functions here. Bodies follow the matched AnmObjChrNode.
 * The constructor is the first user of the inline base destructor, which retail
 * keeps right after DetachAll.
 *
 ******************************************************************************/
AnmObjTexPatNode::AnmObjTexPatNode(MEMAllocator* pAllocator, u16* pBindingBuf,
                                   int numBinding,
                                   AnmObjTexPatRes** ppChildrenBuf,
                                   int numChildren)
    : AnmObjTexPat(pAllocator, pBindingBuf, numBinding),
      mChildrenArraySize(numChildren), mpChildrenArray(ppChildrenBuf) {
    for (int i = 0; i < mChildrenArraySize; i++) {
        mpChildrenArray[i] = NULL;
    }
}

AnmObjTexPatNode::~AnmObjTexPatNode() {
    DetachAll();
}

AnmObjTexPatRes* AnmObjTexPatNode::Attach(int idx, AnmObjTexPatRes* pRes) {
    AnmObjTexPatRes* pOld = Detach(idx);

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

AnmObjTexPatRes* AnmObjTexPatNode::Detach(int idx) {
    AnmObjTexPatRes* pOld = mpChildrenArray[idx];

    if (pOld != NULL) {
        pOld->G3dProc(G3DPROC_DETACH_PARENT, 0, this);
        mpChildrenArray[idx] = NULL;

        bool found = false;

        for (u32 i = 0; i < static_cast<u32>(mNumBinding); i++) {
            u16 binding = BINDING_UNDEFINED;

            for (int j = 0; j < mChildrenArraySize; j++) {
                AnmObjTexPatRes* pChild = mpChildrenArray[j];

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

void AnmObjTexPatNode::DetachAll() {
    for (int i = 0; i < mChildrenArraySize; i++) {
        Detach(i);
    }
}

void AnmObjTexPatNode::UpdateFrame() {
    for (int i = 0; i < mChildrenArraySize; i++) {
        if (mpChildrenArray[i] != NULL) {
            mpChildrenArray[i]->UpdateFrame();
        }
    }
}

void AnmObjTexPatNode::SetFrame(f32 frame) {
    for (int i = 0; i < mChildrenArraySize; i++) {
        if (mpChildrenArray[i] != NULL) {
            mpChildrenArray[i]->SetFrame(frame);
        }
    }
}

f32 AnmObjTexPatNode::GetFrame() const {
    for (int i = 0; i < mChildrenArraySize; i++) {
        if (mpChildrenArray[i] != NULL) {
            return mpChildrenArray[i]->GetFrame();
        }
    }

    return 0.0f;
}

void AnmObjTexPatNode::SetUpdateRate(f32 rate) {
    for (int i = 0; i < mChildrenArraySize; i++) {
        if (mpChildrenArray[i] != NULL) {
            mpChildrenArray[i]->SetUpdateRate(rate);
        }
    }
}

f32 AnmObjTexPatNode::GetUpdateRate() const {
    for (int i = 0; i < mChildrenArraySize; i++) {
        if (mpChildrenArray[i] != NULL) {
            return mpChildrenArray[i]->GetUpdateRate();
        }
    }

    return 1.0f;
}

bool AnmObjTexPatNode::Bind(const ResMdl mdl) {
    bool bound = false;

    for (int i = 0; i < mChildrenArraySize; i++) {
        AnmObjTexPatRes* pChild = mpChildrenArray[i];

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

void AnmObjTexPatNode::Release() {
    for (int i = 0; i < mChildrenArraySize; i++) {
        if (mpChildrenArray[i] != NULL) {
            mpChildrenArray[i]->Release();
        }
    }

    AnmObjTexPat::Release();
}

void AnmObjTexPatNode::G3dProc(u32 task, u32 param, void* pInfo) {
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
 * AnmObjTexPatRes
 *
 ******************************************************************************/
// Retail-stripped (always inlined); defined ahead of its callers.
inline void AnmObjTexPatRes::UpdateCache() {
    f32 frame = GetFrm();

    for (u32 i = 0; i < mNumBinding; i++) {
        u16 bind = mpBinding[i];

        if (!(bind & BINDING_UNDEFINED)) {
            u32 id = bind & BINDING_ID_MASK;
            mRes.GetAnmResult(&mpResultCache[id], id, frame);
        }
    }
}

inline AnmObjTexPatRes::AnmObjTexPatRes(MEMAllocator* pAllocator,
                                        ResAnmTexPat pat, u16* pBindingBuf,
                                        int numBinding,
                                        TexPatAnmResult* pCacheBuf)
    : AnmObjTexPat(pAllocator, pBindingBuf, numBinding),
      FrameCtrl(0.0f, pat.GetNumFrame(), GetAnmPlayPolicy(pat.GetAnmPolicy())),
      mRes(pat), mpResultCache(pCacheBuf) {
    if (mpResultCache != NULL) {
        UpdateCache();
    }
}

AnmObjTexPatRes* AnmObjTexPatRes::Construct(MEMAllocator* pAllocator,
                                            u32* pSize, ResAnmTexPat pat,
                                            ResMdl mdl, bool cache) {
    if (!pat.IsValid() || !mdl.IsValid()) {
        return NULL;
    }

    int numAnim = pat.GetNumMaterial();
    int numMat = mdl.GetResMatNumEntries();

    int bindNum = numMat;
    int cacheNum = cache ? numAnim : 0;

    u32 bindSize = bindNum * sizeof(u16);
    u32 cacheSize = cacheNum * sizeof(TexPatAnmResult);

    u32 size = bindSize + cacheSize + sizeof(AnmObjTexPatRes);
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

    TexPatAnmResult* pCacheBuf =
        cache ? reinterpret_cast<TexPatAnmResult*>(pBuffer +
                                                   sizeof(AnmObjTexPatRes))
              : NULL;

    u16* pBindingBuf = reinterpret_cast<u16*>(
        cacheSize + (pBuffer + sizeof(AnmObjTexPatRes)));

    return new (pBuffer)
        AnmObjTexPatRes(pAllocator, pat, pBindingBuf, bindNum, pCacheBuf);
}

void AnmObjTexPatRes::SetFrame(f32 frame) {
    SetFrm(frame);

    if (mpResultCache != NULL) {
        UpdateCache();
    }
}

f32 AnmObjTexPatRes::GetFrame() const {
    return GetFrm();
}

void AnmObjTexPatRes::SetUpdateRate(f32 rate) {
    SetRate(rate);

    if (rate == 0.0f && mpResultCache != NULL) {
        UpdateCache();
    }
}

f32 AnmObjTexPatRes::GetUpdateRate() const {
    return GetRate();
}

void AnmObjTexPatRes::UpdateFrame() {
    if (GetRate() != 0.0f) {
        UpdateFrm();

        if (mpResultCache != NULL) {
            UpdateCache();
        }
    }
}

bool AnmObjTexPatRes::Bind(ResMdl mdl) {
    int numMat = mRes.ref().info.numMaterial;
    bool bound = false;

    for (u16 i = 0; i < numMat; i++) {
        // Inlined GetMatAnm(): dictionary lookup may fail at every offset
        // level, hence the nested null checks in retail.
        const char* pName;
        const ResAnmTexPatMatData* pData = mRes.GetMatAnm(i);
        const char* pName2 = reinterpret_cast<const char*>(
            static_cast<ptrdiff_t>(pData->name) +
            reinterpret_cast<ptrdiff_t>(pData));

        ResName name(reinterpret_cast<const ResNameData*>(pName2 - sizeof(u32)));
        ResMat mat = mdl.GetResMat(name);

        if (mat.IsValid()) {
            mpBinding[mat.ref().id] = i;
            bound = true;
        }
    }

    SetAnmFlag(FLAG_ANM_BOUND, true);
    return bound;
}

const TexPatAnmResult* AnmObjTexPatRes::GetResult(TexPatAnmResult* pResult,
                                                  u32 idx) {
    u16 binding = mpBinding[idx];

    if (binding & (BINDING_UNDEFINED | BINDING_INVALID)) {
        pResult->bTexExist = 0;
        pResult->bPlttExist = 0;
        return pResult;
    }

    if (mpResultCache != NULL) {
        return &mpResultCache[binding];
    }

    mRes.GetAnmResult(pResult, binding, GetFrm());
    return pResult;
}

void AnmObjTexPatRes::G3dProc(u32 task, u32 arg, void* pArg) {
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

void ApplyTexPatAnmResult(ResTexObj texObj, ResTlutObj tlutObj,
                          const TexPatAnmResult* pResult) {
    u32 texExist = pResult->bTexExist;
    u32 i;

    for (i = 0; texExist != 0; texExist >>= 1, i++) {
        if (!(texExist & 1)) {
            continue;
        }

        ResTex tex = pResult->tex[i];
        GXTexObj* pGXObj = texObj.GetTexObj(static_cast<GXTexMapID>(i));

        GXTexFilter minFilt, magFilt;
        f32 minLod, maxLod, lodBias;
        GXBool biasClamp, edgeLod, mipmap;
        GXAnisotropy maxAniso;

        void* pTexData;
        u16 width, height;
        GXTexFmt fmt;
        GXCITexFmt cifmt;

        GXGetTexObjLODAll(pGXObj, &minFilt, &magFilt, &minLod, &maxLod,
                          &lodBias, &biasClamp, &edgeLod, &maxAniso);

        GXTexWrapMode wrapS = GXGetTexObjWrapS(pGXObj);
        GXTexWrapMode wrapT = GXGetTexObjWrapT(pGXObj);

        if (tex.IsCIFmt()) {
            tex.GetTexObjCIParam(&pTexData, &width, &height, &cifmt, &minLod,
                                 &maxLod, &mipmap);

            GXInitTexObjCI(pGXObj, pTexData, width, height,
                           static_cast<GXTexFmt>(cifmt), wrapS, wrapT, mipmap,
                           i);
        } else {
            tex.GetTexObjParam(&pTexData, &width, &height, &fmt, &minLod,
                               &maxLod, &mipmap);

            GXInitTexObj(pGXObj, pTexData, width, height, fmt, wrapS, wrapT,
                         mipmap);
        }

        GXInitTexObjLOD(pGXObj, minFilt, magFilt, minLod, maxLod, lodBias,
                        biasClamp, edgeLod, maxAniso);
    }

    u32 plttExist = pResult->bPlttExist;

    for (i = 0; plttExist != 0; plttExist >>= 1, i++) {
        if (!(plttExist & 1)) {
            continue;
        }

        ResPltt pltt = pResult->pltt[i];

        void* pLUT = pltt.GetPlttData();
        GXTlutFmt fmt = pltt.GetFmt();
        u16 numEntries = pltt.GetNumEntries();
        GXTlutObj* pGXObj = tlutObj.GetTlut(static_cast<GXTlut>(i));

        GXInitTlutObj(pGXObj, pLUT, fmt, numEntries);
    }
}

} // namespace g3d
} // namespace nw4r

