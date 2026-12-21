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
#include "monolib/scn/CScnTexWorkMan.hpp"
#include "monolib/scn/ExtendedTexObj.hpp"

// Texture-work memory-pool state (retail .sdata/.sbss).
extern u32 sScnTexWorkMemHandle;       // memory handle (owned by auto_09 .sdata split)
extern u32 sTexWorkMemPoolSize;   // memory-pool size (owned by auto_09 .sdata split)
s32 sTexWorkInstanceCount = 0;    // live-instance count (retail bgt: signed)
u32 sTexWorkRegionBase = 0;       // allocatable-region base
u32 sTexWorkAllocCursor = 0;      // allocation cursor
u32 sTexWorkMaxAllocSize = 0;     // max allocatable size
u32 sScnTexWorkBusyCount = 0;          // busy/reference counter
ExtendedTexObj* sTexWorkLastObject = 0; // last allocated texture-work object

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
ExtendedTexObj* CScnTexWorkMan::allocBuffer(u16 w, u16 h, u32 fmt) {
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
    ExtendedTexObj* obj = new (CWorkThreadSystem::getWorkMem())
        ExtendedTexObj((u8*)aligned, w, h, fmt, (u8*)cursor);
    sTexWorkLastObject = obj;
    return obj;
}

// Release path: while the busy counter is clear, if the object matches the
// last allocated work object, publish its +0x28 word into the allocation
// cursor; then delete the object when non-null (retail tail-calls
// ~ExtendedTexObj). The pool state is static: this is unused.
void CScnTexWorkMan::release(ExtendedTexObj* obj) {
    if (sScnTexWorkBusyCount != 0) return;
    if (sTexWorkLastObject == obj) {
        sTexWorkAllocCursor = obj->mField28;
    }
    if (obj != 0) {
        delete obj;
    }
}

void CScnTexWorkMan::viAfterDrawDone() {}

int sTexWorkSavedCursor;

void CScnTexWorkMan::snapCursor() {
    if (sScnTexWorkBusyCount == 0) {
        sTexWorkSavedCursor = sTexWorkAllocCursor;
    }
}

void CScnTexWorkMan::restoreCursor() {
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
    // Sequenced to match retail's load order (zfar, mat addr, znear, fovy).
    const f32 zfar = cam->field_0x1f0;
    const ml::CMat34& mat = cam->field_0x9c;
    const f32 znear = cam->field_0x1ec;
    const f32 fovy = cam->field_0x1e0;
    gx->setPerspective(mat, fovy, znear, zfar);
    return 1;
}

// [.sbss] 0x806658E8-0x80665908 (32B) zero-fill. The live-count / region
// state labels (806658E8..80665900) are defined above; add the missing retail
// slot to reach the 32B block.
u32 lbl_eu_80665904;
