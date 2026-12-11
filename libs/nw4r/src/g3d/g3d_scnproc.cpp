#include <nw4r/g3d.h>
#include <nw4r/g3d/g3d_scnproc.h>

namespace nw4r {
namespace g3d {

// Allocates a ScnProc (plus an optional caller-owned user-data area) out of
// the given MEM allocator. The user-data area follows the object header:
// both the object size and the user-data size are rounded up to 4 bytes, and
// the layout is size-aligned so `pSize` reports the exact allocation size.
ScnProc* ScnProc::Construct(MEMAllocator* pAllocator, u32* pSize,
                            DrawProc pProc, bool opa, bool xlu,
                            u32 userDataSize) {
    ScnProc* pScnProc = NULL;
    u32 scnProcSize = sizeof(ScnProc);

    userDataSize = align4(userDataSize);
    u32 userDataOfs = align4(scnProcSize);

    u32 size = align4(userDataOfs + userDataSize);
    if (pSize != NULL) {
        *pSize = size;
    }

    if (pAllocator != NULL) {
        u8* pBuffer = reinterpret_cast<u8*>(Alloc(pAllocator, size));

        if (pBuffer != NULL) {
            u8* pUserData = userDataSize != 0 ? pBuffer + userDataOfs : NULL;

            pScnProc =
                new (pBuffer) ScnProc(pAllocator, pProc, pUserData, opa, xlu);
        }
    }

    return pScnProc;
}

// Scene-graph message dispatch. Callback tasks (GATHER_SCNOBJ / DRAW_OPA /
// DRAW_XLU) are serviced directly; everything else falls through to the
// ScnLeaf default handler.
void ScnProc::G3dProc(u32 task, u32 param, void* pInfo) {
    if (IsG3dProcDisabled(task)) {
        return;
    }

    switch (task) {
    case G3DPROC_GATHER_SCNOBJ: {
        IScnObjGather* pCollection = static_cast<IScnObjGather*>(pInfo);
        pCollection->Add(this, (mFlag & SCNPROCFLAG_DRAW_OPA) ? true : false,
                         (mFlag & SCNPROCFLAG_DRAW_XLU) ? true : false);
        break;
    }

    case G3DPROC_DRAW_OPA: {
        if (mpDrawProc != NULL) {
            G3DState::Invalidate();
            mpDrawProc(this, true);
        }
        break;
    }

    case G3DPROC_DRAW_XLU: {
        if (mpDrawProc != NULL) {
            G3DState::Invalidate();
            mpDrawProc(this, false);
        }
        break;
    }

    default: {
        DefG3dProcScnLeaf(task, param, pInfo);
    }
    }
}

// Empty body: ScnProc owns no resources of its own. The compiler still emits
// the implicit ScnLeaf base destruction, which devirtualises straight to
// ScnObj::~ScnObj (retail's double `this`-null-check + `li r4,0; bl` shape).
ScnProc::~ScnProc() {}

NW4R_G3D_RTTI_DEF(ScnProc);

} // namespace g3d
} // namespace nw4r
