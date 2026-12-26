// Owner of the map part files of one field map: loads them, keeps their draw buffer
// and queues the draw callback.
#include "monolib/mpfsys/MpfMapPart.hpp"
#include "monolib/mpfsys/MpfDrawState.hpp"
#include "monolib/mpfsys/MpfLayerDrawer.hpp"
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

MPFDrawSlot* MpfMapPart::spSharedBuffer;

// Attaches a map part file and adds its draw callback to the scene.
int MpfMapPart::attach(MpfFileHeader* desc, CScn* cscn, CView* view) {
    clear();
    if (mDrawState.tryAttach(
            desc, &mResFile, cscn, view)) {
        mDesc = desc;
        mFlags = FLAG_LOADED | FLAG_VISIBLE | FLAG_PLACE;
        allocBuffer(0x96000, 0x64000);
        mDrawState.setLayerScale(4.0);
        u32 size;
        nw4r::g3d::ScnProc* proc = nw4r::g3d::ScnProc::Construct(
            getScnAllocP(cscn), &size,
            &MpfMapPart::drawCallback, true, true, 0);
        mScnProc = proc;
        proc->SetUserData(this);
        nw4r::g3d::ScnObj* procCopy = mScnProc;
        nw4r::g3d::ScnGroup* group = getScnGroupChild(cscn, 8);
        group->PushBack(procCopy);
        return 1;
    }
    return 0;
}

// Moves the swinging parts while the map is visible.
void MpfMapPart::update(ml::CMat34* viewMtx) {
    u32 flags = mFlags;
    if ((flags & FLAG_LOADED) == 0) return;
    if ((flags & FLAG_VISIBLE) == 0) return;
    mDrawState.update();
}

// Lays the draw buffer out: `slotSize` bytes of slots, with the mark lists at their end, and `listSize` bytes of
// display lists.
void MpfMapPart::allocBuffer(u32 slotSize, u32 listSize) {
    if (spSharedBuffer) {
        mSlots = spSharedBuffer;
    } else {
        if (mSlots) {
            if (mSlots) {
                operator delete(mSlots);
                mSlots = nullptr;
            }
        }
        mSlots = (MPFDrawSlot*)::operator new[](
            slotSize + listSize, mtl::MemManager::getHandleMEM1(), 0x20);
    }
    if (!mSlots) {
        clear();
    } else {
        mFlags |= FLAG_BUFFER;
        memset(mSlots, 0, offsetof(MPFDrawSlot, probes));
        // One list of 256 words for every layer and one for its fading elements, and the size word.
        u32 markSize = ((mDesc->layerCount << 8) + 1) << 2;
        mSlots->size = slotSize - markSize;
        mMarks = (u32*)((u8*)mSlots + (slotSize - markSize));
        mMarks[0] = 0x80;
        mDrawCfg = (u8*)mSlots + slotSize;
        mDrawState.buildDisplayList(mDesc, (MPFDrawCfg*)mDrawCfg, listSize);
    }
}

void MpfMapPart::setTimeScale(float value) {
    mDrawState.mTimeScale = value;
}

void MpfMapPart::setColorMode(int mode) {
    mDrawState.setColorMode(mode);
}

void MpfMapPart::showPart(int index) {
    mDrawState.clearFlag(index);
}

void MpfMapPart::hidePart(int index) {
    mDrawState.setFlag(index);
}

void MpfMapPart::detach() { clear(); }

void MpfMapPart::markDirty() {
    mDrawState.markDirty();
}

void MpfMapPart::clear() {
    mPos = ml::CVec3::zero;
    mDesc = nullptr;
    if (mFlags & FLAG_LOADED) {
        mResFile.Terminate();
    }
    mFlags = 0;
    if (spSharedBuffer == nullptr) {
        if (mSlots) {
            if (mSlots) {
                operator delete(mSlots);
                mSlots = nullptr;
            }
        }
    }
    mSlots = nullptr;
    if (mScnProc != nullptr) {
        nw4r::g3d::ScnGroup* group = getScnGroupChild(mDrawState.mScene, 8);
        if (group->Size() != 0) {
            group->Remove(mScnProc);
            mScnProc->Destroy();
        }
        mScnProc = nullptr;
    }
}

// Draw callback of the scene node.
void MpfMapPart::drawCallback(
    nw4r::g3d::ScnProc* proc, bool opa) {
    CView* view;
    CScnItemCamera* cam;
    MpfMapPart* part =
        (MpfMapPart*)proc->GetUserData();
    if ((part->mFlags & FLAG_LOADED) == 0) return;
    if ((part->mFlags & FLAG_VISIBLE) == 0) return;
    if (getScnRootPtr(part->mDrawState.mScene)->mInBloomPass != 0) return;
    view = CView::getCurrentView();
    cam = CScn::getCurrentScene()->findViewCamera(view);
    sMpfsysDrawState = &part->mDrawState;
    if (opa) {
        part->mDrawState.submitDraw(
            part->mDesc,
            part->mSlots, part->mDrawCfg, (part->mFlags & FLAG_PLACE) != 0);
        f32 f = cam->mFovY;
        MpfLayerDrawer::getInstance()->mpfDrawLayerOpa(
            part->mDesc, part->mSlots,
            part->mDrawCfg, part->mMarks, &part->mResFile,
            cam->mTransform.mLocalMat, part->mFlags & FLAG_GREY, f);
    } else {
        f32 f = cam->mFovY;
        MpfLayerDrawer::getInstance()->mpfDrawLayerXlu(
            part->mDesc, part->mSlots,
            part->mDrawCfg, part->mMarks, &part->mResFile,
            cam->mTransform.mLocalMat, part->mFlags & FLAG_GREY, f);
    }
}

// Creates the draw buffer that all maps share.
void MpfMapPart::createSharedBuffer() {
    if (spSharedBuffer) {
        if (spSharedBuffer) {
            operator delete(spSharedBuffer);
            spSharedBuffer = nullptr;
        }
    }
    spSharedBuffer = (MPFDrawSlot*)::operator new[](
        0xFA000, mtl::MemManager::getHandleMEM1(), 0x20);
}

void MpfMapPart::destroySharedBuffer() {
    if (spSharedBuffer) {
        delete spSharedBuffer;
    }
    spSharedBuffer = nullptr;
}
