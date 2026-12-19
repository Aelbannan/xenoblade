// Decompiled for monolib/src/scn/CScnTexWorkMan
//
// Texture-work manager: owns a texture-work memory pool (MemManager region),
// VI callback registration, cursor snap/restore, and camera perspective setup.

#include "monolib/scn/CScn.hpp"
#include <revolution/gx.h>
#include "monolib/util.hpp"
#include "monolib/core/CDrawGX.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "libs/monolib/src/scn/ExtendedTexObj.hpp"

class CScnTexWorkMan : public CDeviceVICb {
public:
    CScnTexWorkMan(u32 param1, u32 param2, u32 param3);
    virtual ~CScnTexWorkMan();
    virtual void viAfterDrawDone();

    /* 0x04 */ u32 field_0x4;
};

extern "C" ExtendedTexObj* TexObj_InitExt(ExtendedTexObj* obj, u8* image, u16 w, u16 h, u32 fmt,
                                          u8* p6);

// Texture-work memory-pool state (retail .sdata/.sbss).
extern u32 sScnTexWorkMemHandle;       // memory handle (owned by auto_09 .sdata split)
extern u32 sTexWorkMemPoolSize;   // memory-pool size (owned by auto_09 .sdata split)
s32 sTexWorkInstanceCount = 0;    // live-instance count (retail bgt: signed)
u32 sTexWorkRegionBase = 0;       // allocatable-region base
u32 sTexWorkAllocCursor = 0;      // allocation cursor
u32 sTexWorkMaxAllocSize = 0;     // max allocatable size
u32 sScnTexWorkBusyCount = 0;          // busy/reference counter
u32 sTexWorkLastObject = 0;       // last allocated texture-work object

CScnTexWorkMan::CScnTexWorkMan(u32 param1, u32 param2, u32 param3) {
    this->field_0x4 = param1;
    sTexWorkInstanceCount++;
    if (sScnTexWorkMemHandle == mtl::INVALID_HANDLE) {
        sScnTexWorkMemHandle = mtl::MemManager::create(param2, param3, "CScnTexWorkMan");
        sTexWorkMemPoolSize = param2;
        sTexWorkMaxAllocSize = mtl::MemManager::getMaxAllocSize(sScnTexWorkMemHandle);
        sTexWorkRegionBase = (u32)mtl::MemManager::getMaxAllocData(sScnTexWorkMemHandle);
        sTexWorkAllocCursor = sTexWorkRegionBase;
        CDeviceVI::entryCb(this);
    }
}

CScnTexWorkMan::~CScnTexWorkMan() {
    sTexWorkInstanceCount--;
    if (sTexWorkInstanceCount <= 0) {
        mtl::MemManager::erase(sScnTexWorkMemHandle);
        sScnTexWorkMemHandle = mtl::INVALID_HANDLE;
        CDeviceVI::removeCb(this);
    }
}

// Reserve texture-work memory from the pool and build a texture-work object.
extern "C" u8* TexMan_AllocBuffer_0208(CScnTexWorkMan* work, u16 w, u16 h, u32 fmt) {
    if (sScnTexWorkBusyCount != 0) {
        return 0;
    }
    u32 size = GXGetTexBufferSize(w, h, fmt, 0, 0);
    u32 cursor = sTexWorkAllocCursor;
    u32 mask = cursor & 0x1F;
    u32 aligned = mask != 0 ? cursor + 0x20 - mask : cursor;
    u32 newCursor = aligned + size;
    sTexWorkAllocCursor = newCursor;
    if (newCursor > sTexWorkRegionBase + sTexWorkMaxAllocSize) {
        sTexWorkAllocCursor = cursor;
        return 0;
    }
    ExtendedTexObj* obj = (ExtendedTexObj*)mtl::MemManager::allocate(
        0x2c, CWorkThreadSystem::getWorkMem());
    if (obj != 0) {
        // TexObj_InitExt returns its first argument, so r3 keeps the object
        // across the call in both paths.
        obj = TexObj_InitExt(obj, (u8*)aligned, w, h, fmt, (u8*)cursor);
    }
    sTexWorkLastObject = (u32)obj;
    return (u8*)obj;
}

// Release path: while the busy counter is clear, if the object matches the
// last allocated work object, publish its +0x28 word into the allocation
// cursor; then delete the object when non-null (retail tail-calls
// ~ExtendedTexObj). Object is the second parameter (r4; r3 work unused).
extern "C" void TexMan_ReleaseArg_02D8(CScnTexWorkMan* work, ExtendedTexObj* obj) {
    if (sScnTexWorkBusyCount != 0) return;
    if (sTexWorkLastObject == (u32)obj) {
        sTexWorkAllocCursor = obj->mField28;
    }
    if (obj != 0) {
        delete obj;
    }
}

void CScnTexWorkMan::viAfterDrawDone() {}

int sTexWorkSavedCursor;

extern "C" void TexMan_SnapCursor_0314() {
    if (sScnTexWorkBusyCount == 0) {
        sTexWorkSavedCursor = sTexWorkAllocCursor;
    }
}

extern "C" void TexMan_RestoreCursor_032C() {
    if (sScnTexWorkBusyCount != 0) return;
    sTexWorkAllocCursor = sTexWorkSavedCursor;
    sTexWorkSavedCursor = 0;
}

// Camera perspective payload read by TexMan_ApplyCamPersp_034C: view matrix
// at +0x9c, near/mid/far planes at +0x1e0/+0x1ec/+0x1f0.
struct CScnTexWorkManCamPersp {
    u8 field_0x00[0x9c];
    ml::CMat34 field_0x9c;
    u8 field_0xcc[0x1e0 - 0xcc];
    f32 field_0x1e0; // near
    u8 field_0x1e4[0x1ec - 0x1e4];
    f32 field_0x1ec; // mid
    f32 field_0x1f0; // far
};

extern "C" int TexMan_ApplyCamPersp_034C(CScn* scene, CDrawGX* gx, CView* view) {
    if (view == NULL) {
        view = CView::getCurrentView();
    }
    const CScnTexWorkManCamPersp* cam =
        (const CScnTexWorkManCamPersp*)scene->getViewCamera(view);
    // Sequenced to match retail's load order (far, mat addr, mid, near).
    const f32 valFar = cam->field_0x1f0;
    const ml::CMat34& mat = cam->field_0x9c;
    const f32 valMid = cam->field_0x1ec;
    const f32 valNear = cam->field_0x1e0;
    gx->setPerspective(mat, valNear, valMid, valFar);
    return 1;
}

// [.sbss] 0x806658E8-0x80665908 (32B) zero-fill. The live-count / region
// state labels (806658E8..80665900) are defined above; add the missing retail
// slot to reach the 32B block.
u32 lbl_eu_80665904;
