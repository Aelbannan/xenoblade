// Owner of the map part files of one field map: loads them, keeps their draw buffer
// and queues the draw callback.
#include "monolib/mpfsys/code_8047BB54.hpp"
#include "monolib/mpfsys/UnkClass_80471EC8.hpp"
#include "monolib/mpfsys/code_8047C034.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/scn/CScnRootNw4r.hpp"
#include "monolib/scn/CScnMem.hpp"
#include "monolib/util/MemManager.hpp"
#include <cstring>
#include <nw4r/math.h>
#include <nw4r/g3d/g3d_obj.h>
#include <nw4r/g3d/g3d_scnobj.h>
#include <nw4r/g3d/g3d_scnproc.h>
#include <nw4r/g3d/res/g3d_resfile.h>
#include "monolib/core/CView.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"

// Opaque scene-data object held by the global singleton slot
// (UnkClass_8047BB54::spInstance) and by field_0x14 of the class below. The singleton slot
// is (re)allocated as a 0xFA000-byte, 32-aligned block by createMpfInstance;
// only pointer identity is used in this TU.
struct UnkSceneDataObj {
    u32 field_0x0;
    ~UnkSceneDataObj() {}
};

// Buffer header written by allocMpfBuffer at field_0x14.
struct UnkBuf8047BB54 {
    u32 field_0x0;        // +0x00 (a - headerSize)
};

// The singleton slot.
UnkSceneDataObj* UnkClass_8047BB54::spInstance;

// Map-attach entry: tear down the previous state, ask the embedded
// UnkClass_80471EC8 to (re)attach the descriptor + ResFile, and on success
// allocate the draw buffer, create the ScnProc callback node and append it
// to the scene root group.
int UnkClass_8047BB54::initMpfSystem(UnkDesc8047BB54* desc, CScn* cscn, CView* view) {
    clear();
    if (mSub.tryAttach(
            desc, (MpfsysResFileHandle*)&mResFile, cscn, (u32)view) != 0) {
        field_0xC = desc;
        field_0x10 = 0x15;
        allocMpfBuffer(0x96000, 0x64000);
        mSub.setLayerScale(4.0);
        u32 size;
        nw4r::g3d::ScnProc* proc = nw4r::g3d::ScnProc::Construct(
            getScnRoot45C(cscn), &size,
            &UnkClass_8047BB54::initMpfDrawBuffer, true, true, 0);
        field_0x2E38 = proc;
        proc->SetUserData(this);
        nw4r::g3d::ScnObj* procCopy =
            (nw4r::g3d::ScnObj*)field_0x2E38;
        nw4r::g3d::ScnGroup* group = getScnGroupChild(cscn, 8);
        group->PushBack(procCopy);
        return 1;
    }
    return 0;
}

// Gate on two flag bits; when both are set, forward into the embedded
// subobject at +0x24 (tail call).
// The view matrix is passed through untouched (update ignores it).
void UnkClass_8047BB54::checkMpfFlags(ml::CMat34* viewMtx) {
    u32 flags = field_0x10;
    if ((flags & 1) == 0) return;
    if ((flags & 4) == 0) return;
    mSub.update();
}

// Buffer (re)allocation for the map draw: reuse the global scene-data slot
// when present, otherwise allocate a fresh sizeA+sizeB block and lay out the
// header. A failed allocation falls back to the full destructor.
void UnkClass_8047BB54::allocMpfBuffer(u32 sizeA, u32 sizeB) {
    if (spInstance) {
        field_0x14 = spInstance;
    } else {
        if (field_0x14) {
            if (field_0x14) {
                operator delete(field_0x14);
                field_0x14 = NULL;
            }
        }
        field_0x14 = (UnkSceneDataObj*)::operator new[](
            sizeA + sizeB, mtl::MemManager::getHandleMEM1(), 0x20);
    }
    if (!field_0x14) {
        clear();
    } else {
        field_0x10 |= 2;
        memset(field_0x14, 0, 0x2c);
        u32 headerSize = ((field_0xC->field_0xC << 8) + 1) << 2;
        ((UnkBuf8047BB54*)field_0x14)->field_0x0 = sizeA - headerSize;
        field_0x1C = (u8*)field_0x14 + (sizeA - headerSize);
        ((UnkBuf8047BB54*)field_0x1C)->field_0x0 = 0x80;
        field_0x18 = (u8*)field_0x14 + sizeA;
        mSub.buildDisplayList((MpfsysMapHead*)field_0xC,
            (MpfsysDlBuf*)((u8*)field_0x14 + sizeA), sizeB);
    }
}

void UnkClass_8047BB54::setMpfFloatParam(float value) {
    mSub.field_0x2DF0 = value;
}

void UnkClass_8047BB54::forwardMpfCallA(int mode) {
    mSub.setColorMode(mode);
}

void UnkClass_8047BB54::forwardMpfCallB(int index) {
    mSub.clearFlag(index);
}

void UnkClass_8047BB54::forwardMpfCallC(int index) {
    mSub.setFlag(index);
}

void UnkClass_8047BB54::resetMpfInstance(void) { clear(); }

void UnkClass_8047BB54::flushMpfBuffer() {
    mSub.markDirty();
}

// Clear: reset the position, tear down the embedded ResFile
// when its flag is set, free the scratch buffer unless the global scene is
// present, then detach + destroy the G3D object held at +0x2E38.
void UnkClass_8047BB54::clear() {
    mPos = ml::CVec3::zero;
    field_0xC = 0;
    if (field_0x10 & 1) {
        mResFile.Terminate();
    }
    field_0x10 = 0;
    if (spInstance == NULL) {
        if (field_0x14) {
            if (field_0x14) {
                operator delete(field_0x14);
                field_0x14 = NULL;
            }
        }
    }
    field_0x14 = NULL;
    if (field_0x2E38 != NULL) {
        nw4r::g3d::ScnObj* scnObj = getScnGroupChild(mSub.mCamera, 8);
        if (((nw4r::g3d::ScnGroup*)scnObj)->Size() != 0) {
            ((nw4r::g3d::ScnGroup*)scnObj)->Remove(
                (nw4r::g3d::ScnObj*)field_0x2E38);
            field_0x2E38->Destroy();
        }
        field_0x2E38 = NULL;
    }
}

// ScnProc draw callback: gate on the ResFile/active flag bits and the scene
// gate byte, then forward into the per-layer draws (mpfDrawLayerOpa for opa,
// mpfDrawLayerXlu for xlu).
void UnkClass_8047BB54::initMpfDrawBuffer(
    nw4r::g3d::ScnProc* proc, bool opa) {
    CView* view;
    CScnItemCamera* cam;
    UnkClass_8047BB54* self =
        (UnkClass_8047BB54*)proc->GetUserData();
    if ((self->field_0x10 & 1) == 0) return;
    if ((self->field_0x10 & 4) == 0) return;
    if (getScnRootPtr(self->mSub.mCamera)->mInBloomPass != 0) return;
    view = CView::getCurrentView();
    cam = Scn_GetCurrentScene()->findViewCamera(view);
    sMpfsysDrawState = &self->mSub;
    if (opa) {
        self->mSub.submitDraw(
            self->field_0xC,
            self->field_0x14, self->field_0x18, (self->field_0x10 >> 4) & 1);
        f32 f = cam->mFovY;
        UnkDrawObj::getInstance()->mpfDrawLayerOpa(
            self->field_0xC, self->field_0x14,
            self->field_0x18, self->field_0x1C, &self->mResFile,
            cam->mTransform.mLocalMat, self->field_0x10 & 0x8, f);
    } else {
        f32 f = cam->mFovY;
        UnkDrawObj::getInstance()->mpfDrawLayerXlu(
            self->field_0xC, self->field_0x14,
            self->field_0x18, self->field_0x1C, &self->mResFile,
            cam->mTransform.mLocalMat, self->field_0x10 & 0x8, f);
    }
}

// Global singleton re-init: free the old slot object, then allocate a fresh
// 0xFA000-byte, 32-aligned block from the MEM1 region. The double null check
// mirrors retail's delete-expansion shape (MWCC emits the freeing call under
// two guards so the slot store stays inside the conditional).
void UnkClass_8047BB54::createMpfInstance() {
    if (spInstance) {
        if (spInstance) {
            operator delete(spInstance);
            spInstance = NULL;
        }
    }
    spInstance = (UnkSceneDataObj*)::operator new[](
        0xFA000, mtl::MemManager::getHandleMEM1(), 0x20);
}

// Global singleton cleanup: free the slot object and clear the pointer.
void UnkClass_8047BB54::destroyMpfInstance() {
    if (UnkClass_8047BB54::spInstance) {
        delete UnkClass_8047BB54::spInstance;
    }
    UnkClass_8047BB54::spInstance = NULL;
}
