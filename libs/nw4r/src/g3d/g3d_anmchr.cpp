// Auto-scaffolded catalog TU for nw4r/src/g3d/g3d_anmchr
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>

#include <nw4r/g3d.h>

namespace nw4r {
namespace g3d {

void AnmObjChrBlend::SetWeight(int idx, f32 weight) {
    mpWeightArray[idx] = weight;
}

f32 AnmObjChrBlend::GetWeight(int idx) const {
    return mpWeightArray[idx];
}

NW4R_G3D_RTTI_DEF(AnmObjChr);
NW4R_G3D_RTTI_DEF(AnmObjChrNode);
NW4R_G3D_RTTI_DEF(AnmObjChrBlend);
NW4R_G3D_RTTI_DEF(AnmObjChrRes);





} // namespace g3d
} // namespace nw4r

namespace nw4r {
namespace g3d {

void AnmObjChr::Release() {
    for (int i = 0; i < mNumBinding; i++) {
        mpBinding[i] = BINDING_UNDEFINED;
    }

    SetAnmFlag(FLAG_ANM_BOUND, false);
}

AnmObjChrRes* AnmObjChr::Attach(int idx, AnmObjChrRes* pRes) {
    return NULL;
}

AnmObjChrRes* AnmObjChr::Detach(int idx) {
    return NULL;
}

void AnmObjChr::SetWeight(int idx, f32 weight) {}

f32 AnmObjChr::GetWeight(int idx) const {
    return 0.0f;
}

void AnmObjChr::DetachAll() {}

} // namespace g3d
} // namespace nw4r


namespace nw4r {
namespace g3d {

AnmObjChrNode::~AnmObjChrNode() {
    DetachAll();
}

} // namespace g3d
} // namespace nw4r



namespace nw4r {
namespace g3d {

// Branch order mirrors retail: ATTACH stores the parent; CHILD_DETACHED
// detaches the matching child; DETACH_PARENT clears the parent.
void AnmObjChrNode::G3dProc(u32 task, u32 param, void* pInfo) {
    switch ((int)task) {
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

AnmObjChrRes* AnmObjChrNode::Attach(int idx, AnmObjChrRes* pRes) {
    AnmObjChrRes* pOld = Detach(idx);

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

} // namespace g3d
} // namespace nw4r



namespace nw4r {
namespace g3d {

AnmObjChrRes* AnmObjChrNode::Detach(int index) {
    AnmObjChrRes* pOld = mpChildrenArray[index];

    if (pOld != NULL) {
        pOld->G3dProc(G3DPROC_DETACH_PARENT, 0, this);
        mpChildrenArray[index] = NULL;

        bool bFound = false;

        // Unsigned compare against mNumBinding matches retail cmplw.
        for (u32 j = 0; j < static_cast<u32>(mNumBinding); j++) {
            u16 binding = BINDING_UNDEFINED;

            for (int i = 0; i < mChildrenArraySize; i++) {
                AnmObjChrRes* p = mpChildrenArray[i];

                if (p != NULL && p->TestDefined(j)) {
                    bFound = true;
                    binding = 0;
                    break;
                }
            }

            mpBinding[j] = binding;
        }

        if (!bFound) {
            SetAnmFlag(FLAG_ANM_BOUND, false);
        }
    }

    return pOld;
}

} // namespace g3d
} // namespace nw4r




namespace nw4r {
namespace g3d {

void AnmObjChrNode::SetFrame(f32 frame) {
    for (int i = 0; i < mChildrenArraySize; i++) {
        if (mpChildrenArray[i] != NULL) {
            mpChildrenArray[i]->SetFrame(frame);
        }
    }
}

f32 AnmObjChrNode::GetFrame() const {
    for (int i = 0; i < mChildrenArraySize; i++) {
        if (mpChildrenArray[i] != NULL) {
            return mpChildrenArray[i]->GetFrame();
        }
    }
    return 0.0f;
}

void AnmObjChrNode::SetUpdateRate(f32 rate) {
    for (int i = 0; i < mChildrenArraySize; i++) {
        if (mpChildrenArray[i] != NULL) {
            mpChildrenArray[i]->SetUpdateRate(rate);
        }
    }
}

f32 AnmObjChrNode::GetUpdateRate() const {
    for (int i = 0; i < mChildrenArraySize; i++) {
        if (mpChildrenArray[i] != NULL) {
            return mpChildrenArray[i]->GetUpdateRate();
        }
    }
    return 1.0f;
}

void AnmObjChrNode::DetachAll() {
    for (int i = 0; i < mChildrenArraySize; i++) {
        Detach(i);
    }
}

void AnmObjChrNode::UpdateFrame() {
    for (int i = 0; i < mChildrenArraySize; i++) {
        if (mpChildrenArray[i] != NULL) {
            mpChildrenArray[i]->UpdateFrame();
        }
    }
}

} // namespace g3d
} // namespace nw4r

// Propagate Bind down every attached child; we are bound if any child is.
// The byte-offset induction variables mirror retail's strength reduction.
namespace nw4r {
namespace g3d {

bool AnmObjChrNode::Bind(const ResMdl mdl) {
    bool bound = false;

    for (int i = 0; i < mChildrenArraySize; i++) {
        AnmObjChrRes* pRes = mpChildrenArray[i];

        if (pRes != NULL) {
            bool result = pRes->Bind(mdl);
            bound = bound || result;

            // Merge the child's defined bindings into our table.
            for (u32 j = 0; j < (u32)mNumBinding; j++) {
                if (pRes->TestDefined(j)) {
                    mpBinding[j] = 0;
                }
            }
        }
    }

    SetAnmFlag(FLAG_ANM_BOUND, true);
    return bound;
}

// Two-target variant: identical propagation, forwarding mdl/target/option.
bool AnmObjChrNode::Bind(const ResMdl mdl, u32 target, BindOption option) {
    bool bound = false;

    for (int i = 0; i < mChildrenArraySize; i++) {
        AnmObjChrRes* pRes = mpChildrenArray[i];

        if (pRes != NULL) {
            bool result = pRes->Bind(mdl, target, option);
            bound = bound || result;

            for (u32 j = 0; j < (u32)mNumBinding; j++) {
                if (pRes->TestDefined(j)) {
                    mpBinding[j] = 0;
                }
            }
        }
    }

    SetAnmFlag(FLAG_ANM_BOUND, true);
    return bound;
}

} // namespace g3d
} // namespace nw4r

namespace nw4r {
namespace g3d {

void AnmObjChrNode::Release() {
    // Release every bound child, clear all bindings to UNDEFINED, drop the
    // bound flag.
    for (int i = 0; i < mChildrenArraySize; i++) {
        if (mpChildrenArray[i] != NULL) {
            mpChildrenArray[i]->Release();
        }
    }

    // Explicit byte-offset IV keeps MWCC from deriving its own temp,
    // which would swap the counter/offset registers vs retail.
    for (int i = 0, ofs = 0; i < mNumBinding; ofs += (int)sizeof(u16), i++) {
        *(u16*)(reinterpret_cast<u8*>(mpBinding) + ofs) = BINDING_UNDEFINED;
    }

    SetAnmFlag(FLAG_ANM_BOUND, false);
}

} // namespace g3d
} // namespace nw4r

// Release every child, mark everything UNDEFINED, then re-mark entries
// whose children still define their own bindings.
namespace nw4r {
namespace g3d {

void AnmObjChrNode::Release(const ResMdl mdl, u32 target, BindOption option) {
    for (int i = 0; i < mChildrenArraySize; i++) {
        AnmObjChrRes* pRes = mpChildrenArray[i];

        if (pRes != NULL) {
            pRes->Release(mdl, target, option);
        }
    }

    for (int j = 0, ofs = 0; j < mNumBinding; j++, ofs += (int)sizeof(u16)) {
        *(u16*)(reinterpret_cast<u8*>(mpBinding) + ofs) = BINDING_UNDEFINED;
    }

    SetAnmFlag(FLAG_ANM_BOUND, false);

    for (int i = 0; i < mChildrenArraySize; i++) {
        AnmObjChrRes* pRes = mpChildrenArray[i];

        if (pRes != NULL) {
            for (u32 j = 0; j < (u32)mNumBinding; j++) {
                if (pRes->TestDefined(j)) {
                    mpBinding[j] = 0;
                }
            }
        }
    }
}

} // namespace g3d
} // namespace nw4r

namespace nw4r {
namespace g3d {

// Constructor chain for AnmObjChrBlend. Defined inline in this TU so MWCC
// inlines the whole chain into Construct below, matching retail's expansion:
// base fields, then a *virtual* Release() during AnmObjChr construction
// (initializes every binding to UNDEFINED), then zeroing the child
// pointer array, then filling the weight array with 1.0f.
inline AnmObjChr::AnmObjChr(MEMAllocator* pAllocator, u16* pBindingBuf,
                            int numBinding)
    : AnmObj(pAllocator, NULL), mNumBinding(numBinding),
      mpBinding(pBindingBuf) {
    Release();
}

inline AnmObjChrNode::AnmObjChrNode(MEMAllocator* pAllocator, u16* pBindingBuf,
                                    int numBinding,
                                    AnmObjChrRes** ppChildrenBuf,
                                    int numChildren)
    : AnmObjChr(pAllocator, pBindingBuf, numBinding),
      mChildrenArraySize(numChildren), mpChildrenArray(ppChildrenBuf) {
    for (int i = 0; i < mChildrenArraySize; i++) {
        mpChildrenArray[i] = NULL;
    }
}

inline AnmObjChrBlend::AnmObjChrBlend(MEMAllocator* pAllocator,
                                      u16* pBindingBuf, int numBinding,
                                      AnmObjChrRes** ppChildrenBuf,
                                      int numChildren, f32* pWeightBuf)
    : AnmObjChrNode(pAllocator, pBindingBuf, numBinding, ppChildrenBuf,
                    numChildren),
      mpWeightArray(pWeightBuf) {
    // All weights start fully bound (1.0f).
    for (int i = 0; i < mChildrenArraySize; i++) {
        mpWeightArray[i] = 1.0f;
    }
}

AnmObjChrBlend* AnmObjChrBlend::Construct(MEMAllocator* pAllocator,
                                          u32* pSize, ResMdl mdl,
                                          int numChildren) {
    if (!mdl.IsValid()) {
        return NULL;
    }

    int numBinding = mdl.GetResNodeNumEntries();

    // Layout: [object][u16 bindings][child ptrs][f32 weights], each region
    // 4-byte aligned after the previous one.
    u32 childrenOfs =
        (sizeof(AnmObjChrBlend) + numBinding * sizeof(u16) + 3) & ~3u;
    u32 childSpan = numChildren * (u32)sizeof(AnmObjChrRes*);
    u32 weightOfs = (childrenOfs + childSpan + 3) & ~3u;
    u32 totalSize = (weightOfs + childSpan + 3) & ~3u;

    if (pSize != NULL) {
        *pSize = totalSize;
    }

    if (pAllocator == NULL) {
        return NULL;
    }

    void* pMem = MEMAllocFromAllocator(pAllocator, totalSize);

    if (pMem == NULL) {
        return NULL;
    }

    return new (pMem) AnmObjChrBlend(
        pAllocator,
        reinterpret_cast<u16*>(static_cast<char*>(pMem) + sizeof(AnmObjChrBlend)),
        numBinding,
        reinterpret_cast<AnmObjChrRes**>(static_cast<char*>(pMem) + childrenOfs),
        numChildren,
        reinterpret_cast<f32*>(static_cast<char*>(pMem) + weightOfs));
}

} // namespace g3d
} // namespace nw4r

namespace nw4r {
namespace g3d {

// Blended GetResult: weights every attached child's ChrAnmResult by
// mpWeightArray[idx]. One contributing child forwards directly; none clears
// the result. Scale blending uses logs/exps under FLAG_USE_ACCURATE_SCALE_BLEND,
// rotation blends via quaternions under FLAG_USE_QUATERNION_ROTATION_BLEND,
// otherwise rotation rows and the translation column blend linearly.
const ChrAnmResult* AnmObjChrBlend::GetResult(ChrAnmResult* pResult, u32 idx) {
    AnmObjChrRes* pFirstChild = NULL;
    int blendNum = 0;
    f32 weightSum = 0.0f;

    for (u32 i = 0; static_cast<int>(i) < mChildrenArraySize; i++) {
        f32 weight = mpWeightArray[i];
        AnmObjChrRes* pChild = mpChildrenArray[i];

        if (pChild == NULL) {
            continue;
        }

        if (weight == 0.0f || !pChild->TestExistence(idx)) {
            continue;
        }

        blendNum++;
        weightSum += weight;

        if (pFirstChild == NULL) {
            pFirstChild = pChild;
        }
    }

    if (blendNum == 0) {
        pResult->flags = 0;
        return pResult;
    }

    if (blendNum == 1) {
        return pFirstChild->GetResult(pResult, idx);
    }

    bool useQuat = TestAnmFlag(FLAG_USE_QUATERNION_ROTATION_BLEND);
    bool useAccScale = TestAnmFlag(FLAG_USE_ACCURATE_SCALE_BLEND);

    f32 esx = 0.0f;
    f32 esy = 0.0f;
    f32 esz = 0.0f;
    math::QUAT rot(0.0f, 0.0f, 0.0f, 1.0f);

    f32 addedWeight = 0.0f;
    math::MTX33 firstRot;
    f32 invWeightSum = math::FInv(weightSum);

    pResult->flags = 0xFFFFFFFF;
    pResult->s.x = 0.0f;
    pResult->s.y = 0.0f;
    pResult->s.z = 0.0f;
    math::MTX34Zero(&pResult->rt);

    for (int i = 0; i < mChildrenArraySize; i++) {
        ChrAnmResult resultBuf;

        AnmObjChrRes* pChild = mpChildrenArray[i];
        f32 weight = mpWeightArray[i];

        if (pChild == NULL || weight == 0.0f || !pChild->TestExistence(idx)) {
            continue;
        }

        const ChrAnmResult* pMyResult = pChild->GetResult(&resultBuf, idx);

        f32 ratio = weight * invWeightSum;
        u32 flags = pMyResult->flags;

        if (useAccScale) {
            if (!(flags & ChrAnmResult::FLAG_SCALE_ONE)) {
                esx += ratio * math::FLog(pMyResult->s.x);
                esy += ratio * math::FLog(pMyResult->s.y);
                esz += ratio * math::FLog(pMyResult->s.z);
            }
        } else if (!(flags & ChrAnmResult::FLAG_SCALE_ONE)) {
            pResult->s.x += pMyResult->s.x * ratio;
            pResult->s.y += pMyResult->s.y * ratio;
            pResult->s.z += pMyResult->s.z * ratio;
        } else {
            pResult->s.x += ratio;
            pResult->s.y += ratio;
            pResult->s.z += ratio;
        }

        if (useQuat) {
            math::QUAT q;

            if (!(flags & ChrAnmResult::FLAG_ROT_ZERO)) {
                math::MTX34ToQUAT(&q, &pMyResult->rt);
            } else {
                q.x = 0.0f;
                q.y = 0.0f;
                q.z = 0.0f;
                q.w = 1.0f;
            }

            addedWeight += weight;
            f32 invAddedWeight = math::FInv(addedWeight);

            f32 t = weight * invAddedWeight;
            math::C_QUATSlerp(&rot, &rot, &q, t);
        } else if (!(flags & ChrAnmResult::FLAG_ROT_ZERO)) {
            if (i == 0) {
                firstRot._00 = pMyResult->rt._00;
                firstRot._01 = pMyResult->rt._01;
                firstRot._02 = pMyResult->rt._02;
                firstRot._10 = pMyResult->rt._10;
                firstRot._11 = pMyResult->rt._11;
                firstRot._12 = pMyResult->rt._12;
                firstRot._20 = pMyResult->rt._20;
                firstRot._21 = pMyResult->rt._21;
                firstRot._22 = pMyResult->rt._22;
            }
            pResult->rt._00 += pMyResult->rt._00 * ratio;
            pResult->rt._01 += pMyResult->rt._01 * ratio;
            pResult->rt._02 += pMyResult->rt._02 * ratio;

            pResult->rt._10 += pMyResult->rt._10 * ratio;
            pResult->rt._11 += pMyResult->rt._11 * ratio;
            pResult->rt._12 += pMyResult->rt._12 * ratio;
        } else {
            if (i == 0) {
                math::MTX33Identity(&firstRot);
            }
            pResult->rt._00 += ratio;
            pResult->rt._11 += ratio;
        }

        if (!(flags & ChrAnmResult::FLAG_TRANS_ZERO)) {
            pResult->rt._03 += pMyResult->rt._03 * ratio;
            pResult->rt._13 += pMyResult->rt._13 * ratio;
            pResult->rt._23 += pMyResult->rt._23 * ratio;
        }

        pResult->flags &= flags;
    }

    if (useAccScale) {
        pResult->s.x = math::FExp(esx);
        pResult->s.y = math::FExp(esy);
        pResult->s.z = math::FExp(esz);
    }

    if (useQuat) {
        Vec t;
        t.x = pResult->rt._03;
        t.y = pResult->rt._13;
        t.z = pResult->rt._23;

        math::QUATToMTX34(&pResult->rt, &rot);

        pResult->rt._03 = t.x;
        pResult->rt._13 = t.y;
        pResult->rt._23 = t.z;
    } else {
        math::VEC3* pV0 = reinterpret_cast<math::VEC3* >(&pResult->rt._00);
        math::VEC3* pV1 = reinterpret_cast<math::VEC3* >(&pResult->rt._10);
        math::VEC3* pV2 = reinterpret_cast<math::VEC3* >(&pResult->rt._20);
        math::VEC3Cross(pV2, pV0, pV1);

        if (math::VEC3LenSq(pV0) == 0.f || math::VEC3LenSq(pV2) == 0.f) {
            pResult->rt._00 = firstRot._00;
            pResult->rt._01 = firstRot._01;
            pResult->rt._02 = firstRot._02;
            pResult->rt._10 = firstRot._10;
            pResult->rt._11 = firstRot._11;
            pResult->rt._12 = firstRot._12;
            pResult->rt._20 = firstRot._20;
            pResult->rt._21 = firstRot._21;
            pResult->rt._22 = firstRot._22;
        } else {
            math::VEC3Normalize(pV0, pV0);
            math::VEC3Normalize(pV2, pV2);
            math::VEC3Cross(pV1, pV2, pV0);
        }
    }

    pResult->flags &= ~ChrAnmResult::FLAG_ROT_RAW_FMT;
    return pResult;
}

} // namespace g3d
} // namespace nw4r


namespace nw4r {
namespace g3d {

// Retail-stripped (always inlined); defined ahead of its callers.
inline void AnmObjChrRes::UpdateCache() {
    f32 frame = GetFrm();

    for (u32 i = 0; i < mNumBinding; i++) {
        u16 bind = mpBinding[i];

        if (!(bind & BINDING_UNDEFINED)) {
            u32 id = bind & BINDING_ID_MASK;
            mRes.GetAnmResult(&mpResultCache[id], id, frame);
        }
    }
}

inline AnmObjChrRes::AnmObjChrRes(MEMAllocator* pAllocator, ResAnmChr chr,
                                  u16* pBindingBuf, int numBinding,
                                  ChrAnmResult* pCacheBuf)
    : AnmObjChr(pAllocator, pBindingBuf, numBinding),
      FrameCtrl(0.0f, chr.GetNumFrame(), GetAnmPlayPolicy(chr.GetAnmPolicy())),
      mRes(chr), mpResultCache(pCacheBuf) {
    if (mpResultCache != NULL) {
        UpdateCache();
    }
}

AnmObjChrRes* AnmObjChrRes::Construct(MEMAllocator* pAllocator, u32* pSize,
                                      ResAnmChr chr, ResMdl mdl, bool cache) {
    if (!chr.IsValid() || !mdl.IsValid()) {
        return NULL;
    }

    int numAnim = chr.GetNumNode();
    int numMat = mdl.GetResNodeNumEntries();

    int bindNum = numMat;
    int cacheNum = cache ? numAnim : 0;

    u32 bindSize = bindNum * sizeof(u16);
    u32 cacheSize = cacheNum * sizeof(ChrAnmResult);

    u32 size = bindSize + cacheSize + sizeof(AnmObjChrRes);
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

    ChrAnmResult* pCacheBuf =
        cache ? reinterpret_cast<ChrAnmResult*>(pBuffer + sizeof(AnmObjChrRes))
              : NULL;

    u16* pBindingBuf = reinterpret_cast<u16*>(
        cacheSize + (pBuffer + sizeof(AnmObjChrRes)));

    return new (pBuffer)
        AnmObjChrRes(pAllocator, chr, pBindingBuf, bindNum, pCacheBuf);
}

} // namespace g3d
} // namespace nw4r

namespace nw4r {
namespace g3d {

void AnmObjChrRes::SetFrame(f32 frame) {
    SetFrm(frame);

    if (mpResultCache != NULL) {
        UpdateCache();
    }
}

f32 AnmObjChrRes::GetFrame() const {
    return GetFrm();
}

void AnmObjChrRes::SetUpdateRate(f32 rate) {
    SetRate(rate);

    if (rate == 0.0f && mpResultCache != NULL) {
        UpdateCache();
    }
}

f32 AnmObjChrRes::GetUpdateRate() const {
    return GetRate();
}

void AnmObjChrRes::UpdateFrame() {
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

bool AnmObjChrRes::Bind(ResMdl mdl) {
    int numNode = mRes.ref().info.numNode;
    bool bound = false;
    u16 i = 0;

    // Map chr-anm node i to the model node sharing its name; the model
    // node's id becomes our binding entry.
    if (numNode > 0) {
    for (; i < numNode; i++) {
        const ResDic dic = mRes.ofs_to_obj<ResDic>(mRes.ref().toChrDataDic);
        const ResAnmChrNodeData* pData = static_cast<const ResAnmChrNodeData*>(dic[i]);

        // Operand order in this add matters for byte-identity: retail emits
        // add r5, r0, r5 (offset term first).
        ResName name((char*)(pData->name + (s32)pData - sizeof(u32)));

        ResNode node = mdl.GetResNode(name);

        if (node.IsValid()) {
            mpBinding[node.GetID()] = i;
            bound = true;
        }
    }
    }

    SetAnmFlag(FLAG_ANM_BOUND, true);
    return bound;
}

} // namespace g3d
} // namespace nw4r



namespace nw4r {
namespace g3d {

namespace {

u32 GetPartialNodeEndId(const ResMdl mdl, u32 target) {
    ResNode targetNode = mdl.GetResNode(target);
    ResNode node = targetNode;

    ResNode endNode = node.GetNextSibling();
    while (!endNode.IsValid()) {
        node = node.GetParentNode();
        if (!node.IsValid()) {
            break;
        }

        endNode = node.GetNextSibling();
    }

    if (endNode.IsValid()) {
        return endNode.GetID();
    }

    return mdl.GetResNodeNumEntries();
}

} // namespace

bool AnmObjChrRes::Bind(const ResMdl mdl, u32 target, BindOption option) {
    bool success = false;

    switch (option) {
    case BIND_PARTIAL: {
        u32 bindBegin = target;
        u32 bindEnd = GetPartialNodeEndId(mdl, bindBegin);

        for (u32 i = bindBegin; i < bindEnd; i++) {
            ResNode node = mdl.GetResNode(i);
            ResName name = node.GetResName();

            int id = mRes.GetNodeAnmIndex(name);
            if (id != ResDic::NOT_FOUND) {
                mpBinding[i] = static_cast<u16>(id);
                success = true;
            }
        }

        break;
    }

    case BIND_ONE: {
        ResNode node = mdl.GetResNode(target);
        ResName name = node.GetResName();

        int id = mRes.GetNodeAnmIndex(name);
        if (id != ResDic::NOT_FOUND) {
            mpBinding[target] = static_cast<u16>(id);
            success = true;
        }
        break;
    }

    default: {
        break;
    }
    }

    SetAnmFlag(FLAG_ANM_BOUND, true);
    return success;
}

// BIND_ONE clears the single entry `target`; BIND_PARTIAL clears every entry
// from `target` up to (excluding) the depth-first successor of node `target`
// in the model hierarchy. The successor is found by walking up the parent
// chain until some ancestor has a next sibling.
void AnmObjChrRes::Release(const ResMdl mdl, u32 target, BindOption option) {
    switch (option) {
    case AnmObjChr::BIND_PARTIAL: {
        const ResMdl res = mdl;

        ResNode node = res.GetResNode(target);
        ResNode next = node.ofs_to_obj<ResNode>(node.ref().toNextSibling);

        while (!next.IsValid()) {
            node = node.ofs_to_obj<ResNode>(node.ref().toParentNode);

            if (!node.IsValid()) {
                break;
            }

            next = node.ofs_to_obj<ResNode>(node.ref().toNextSibling);
        }

        u32 num = next.IsValid() ? next.GetID() : res.GetResNodeNumEntries();

        for (u32 i = target; i < num; i++) {
            mpBinding[i] = BINDING_UNDEFINED;
        }
        break;
    }

    case AnmObjChr::BIND_ONE:
        mpBinding[target] = BINDING_UNDEFINED;
        break;
    }
}

} // namespace g3d
} // namespace nw4r

namespace nw4r {
namespace g3d {

const ChrAnmResult* AnmObjChrRes::GetResult(ChrAnmResult* pResult,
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

void AnmObjChrRes::G3dProc(u32 task, u32 param, void* pInfo) {
    switch (task) {
    case G3DPROC_UPDATEFRAME:
        UpdateFrame();
        break;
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

} // namespace g3d
} // namespace nw4r
