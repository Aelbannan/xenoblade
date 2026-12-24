// Owner of the map part files of one field map: loads them, keeps their draw buffer
// and queues the draw callback.
#include "monolib/mpfsys/code_8047BB54.hpp"
#include "monolib/mpfsys/UnkClass_80471EC8.hpp"
#include "monolib/mpfsys/code_8047C034.hpp"
#include "monolib/mpfsys/MPFDrawDisplayList.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/scn/CScnRootNw4r.hpp"
#include "monolib/scn/CScnNw4r.hpp"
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

MPFDrawSlot* UnkClass_8047BB54::spInstance;

// Attaches a map part file and adds its draw callback to the scene.
int UnkClass_8047BB54::initMpfSystem(UnkDesc8047BB54* desc, CScn* cscn, CView* view) {
    clear();
    if (mSub.tryAttach(
            desc, &mResFile, cscn, view)) {
        mDesc = desc;
        mFlags = FLAG_LOADED | FLAG_VISIBLE | FLAG_PAINT_MODE;
        allocMpfBuffer(0x96000, 0x64000);
        mSub.setLayerScale(4.0);
        u32 size;
        nw4r::g3d::ScnProc* proc = nw4r::g3d::ScnProc::Construct(
            getScnRoot45C(cscn), &size,
            &UnkClass_8047BB54::initMpfDrawBuffer, true, true, 0);
        mScnProc = proc;
        proc->SetUserData(this);
        nw4r::g3d::ScnObj* procCopy =
            (nw4r::g3d::ScnObj*)mScnProc;
        nw4r::g3d::ScnGroup* group = getScnGroupChild(cscn, 8);
        group->PushBack(procCopy);
        return 1;
    }
    return 0;
}

// Moves the swinging parts while the map is visible.
void UnkClass_8047BB54::checkMpfFlags(ml::CMat34* viewMtx) {
    u32 flags = mFlags;
    if ((flags & FLAG_LOADED) == 0) return;
    if ((flags & FLAG_VISIBLE) == 0) return;
    mSub.update();
}

// Lays the draw buffer out: `sizeA` bytes of slots, with the mark lists at their end, and `sizeB` bytes of
// display lists.
void UnkClass_8047BB54::allocMpfBuffer(u32 sizeA, u32 sizeB) {
    if (spInstance) {
        mSlots = spInstance;
    } else {
        if (mSlots) {
            if (mSlots) {
                operator delete(mSlots);
                mSlots = NULL;
            }
        }
        mSlots = (MPFDrawSlot*)::operator new[](
            sizeA + sizeB, mtl::MemManager::getHandleMEM1(), 0x20);
    }
    if (!mSlots) {
        clear();
    } else {
        mFlags |= FLAG_BUFFER;
        memset(mSlots, 0, offsetof(MPFDrawSlot, probes));
        // One list of 256 words for every layer and one for its fading elements, and the size word.
        u32 markSize = ((mDesc->field_0xC << 8) + 1) << 2;
        mSlots->size = sizeA - markSize;
        mMarks = (u32*)((u8*)mSlots + (sizeA - markSize));
        mMarks[0] = 0x80;
        mDrawCfg = (u8*)mSlots + sizeA;
        mSub.buildDisplayList(mDesc, (MPFDrawCfg*)((u8*)mSlots + sizeA), sizeB);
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

void UnkClass_8047BB54::clear() {
    mPos = ml::CVec3::zero;
    mDesc = 0;
    if (mFlags & FLAG_LOADED) {
        mResFile.Terminate();
    }
    mFlags = 0;
    if (spInstance == NULL) {
        if (mSlots) {
            if (mSlots) {
                operator delete(mSlots);
                mSlots = NULL;
            }
        }
    }
    mSlots = NULL;
    if (mScnProc != NULL) {
        nw4r::g3d::ScnObj* scnObj = getScnGroupChild(mSub.mCamera, 8);
        if (((nw4r::g3d::ScnGroup*)scnObj)->Size() != 0) {
            ((nw4r::g3d::ScnGroup*)scnObj)->Remove(
                (nw4r::g3d::ScnObj*)mScnProc);
            mScnProc->Destroy();
        }
        mScnProc = NULL;
    }
}

// Draw callback of the scene node.
void UnkClass_8047BB54::initMpfDrawBuffer(
    nw4r::g3d::ScnProc* proc, bool opa) {
    CView* view;
    CScnItemCamera* cam;
    UnkClass_8047BB54* self =
        (UnkClass_8047BB54*)proc->GetUserData();
    if ((self->mFlags & FLAG_LOADED) == 0) return;
    if ((self->mFlags & FLAG_VISIBLE) == 0) return;
    if (getScnRootPtr(self->mSub.mCamera)->mInBloomPass != 0) return;
    view = CView::getCurrentView();
    cam = Scn_GetCurrentScene()->findViewCamera(view);
    sMpfsysDrawState = &self->mSub;
    if (opa) {
        self->mSub.submitDraw(
            self->mDesc,
            self->mSlots, self->mDrawCfg, (self->mFlags >> 4) & 1);
        f32 f = cam->mFovY;
        UnkDrawObj::getInstance()->mpfDrawLayerOpa(
            self->mDesc, self->mSlots,
            self->mDrawCfg, self->mMarks, &self->mResFile,
            cam->mTransform.mLocalMat, self->mFlags & FLAG_GREY, f);
    } else {
        f32 f = cam->mFovY;
        UnkDrawObj::getInstance()->mpfDrawLayerXlu(
            self->mDesc, self->mSlots,
            self->mDrawCfg, self->mMarks, &self->mResFile,
            cam->mTransform.mLocalMat, self->mFlags & FLAG_GREY, f);
    }
}

// Creates the draw buffer that all maps share.
void UnkClass_8047BB54::createMpfInstance() {
    if (spInstance) {
        if (spInstance) {
            operator delete(spInstance);
            spInstance = NULL;
        }
    }
    spInstance = (MPFDrawSlot*)::operator new[](
        0xFA000, mtl::MemManager::getHandleMEM1(), 0x20);
}

void UnkClass_8047BB54::destroyMpfInstance() {
    if (spInstance) {
        delete spInstance;
    }
    spInstance = NULL;
}
