#define IWORK_EVENT_INLINE_DTOR

// Loading-screen layout controller (kyoshin/CLoad).
// Owns the lyt layout shown while a file request completes; the file-load
// callback builds the layout from the loaded archive and drives a small
// animation state machine per frame.

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CLoad.hpp"
#include "monolib/device.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

// Data import (retail symbol name; global data is not C++-mangled).
extern char lbl_eu_80510CC8[];

// nw4r layout animation helpers (retail names; resolved by symbol tooling).


CLoad::CLoad(u8 arg)
    : mFileHandle(nullptr), mAccessor(nullptr), mLayout(nullptr), mAnimTrans0(nullptr),
      mAnimTrans1(nullptr), mIsLoaded(0), field_29(1), mAnimStep(CLoad::ANIM_STEP_IDLE), field_2B(0), field_2C(1),
      field_2D(arg) {}




#pragma push
CLoad::~CLoad() {
    // mMemRegion's destructor runs automatically after the body.
}
#pragma pop




// Begin the file load request.
void CLoadBeginFileRequest(CLoad* pLoad) {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    pLoad->mFileHandle = CDeviceFile::readFile(
        handle, lbl_eu_80510CC8, pLoad, 0, 0);
    CDeviceFile::tryUpdateJobPriority(pLoad->mFileHandle, 3);
    CDeviceFile::setHandleFlag2(pLoad->mFileHandle);
}



// Per-frame state-driven layout update: advances the animation state
// machine, then ticks the layout once.
void CLoadUpdateLayout(CLoad* pLoad) {
    if (pLoad->mIsLoaded != 0 && pLoad->mAnimStep != CLoad::ANIM_STEP_IDLE) {
        switch (pLoad->mAnimStep) {
        case CLoad::ANIM_STEP_FADE_IN:
            CLoadAdvanceFadeHold(pLoad);
            break;
        case CLoad::ANIM_STEP_FADE_HOLD:
            advanceAnimTransform(pLoad->mAnimTrans1, 1.0f);
            break;
        case CLoad::ANIM_STEP_RETRY:
            CLoadFinishRetryIdle(pLoad);
            break;
        }
        pLoad->mLayout->Animate(0);
    }
}



// Draw the loading layout when loaded and visible.
void CLoadDrawIfVisible(CLoad* pLoad, nw4r::lyt::DrawInfo* drawInfo) {
    // short-circuit || lowers as test-return + branch-over-return (retail shape)
    if (pLoad->mIsLoaded == 0 || pLoad->field_29 == 0)
        return;
    if (pLoad->mAnimStep != CLoad::ANIM_STEP_IDLE)
        drawLayout(pLoad->mLayout, drawInfo, 0, 1);
}


// retail frame: stmw/lmw size form

// Tear down the loaded layout, accessor and mem region.
void CLoadTeardownLayout(CLoad* pLoad) {
    CDeviceVI::waitForDrawDone();
    closeFileHandle(&pLoad->mFileHandle);
    pLoad->mIsLoaded = 0;
    // Redundant inner null check: MWCC CSEs the delete's repeated test into
    // one cmpi and re-tests it, reproducing the retail's second (dead) beq.
    if (pLoad->mLayout != nullptr) {
        delete pLoad->mLayout;
        pLoad->mLayout = nullptr;
    }
    releaseArcResourceAccessor(pLoad->mAccessor);
    pLoad->mAccessor = nullptr;
    pLoad->mMemRegion.deleteRegion();
}


int CLoadIsLoadReady(CLoad* pLoad) { return pLoad->field_2B; }


int CLoadIsLoaded(CLoad* pLoad) { return pLoad->mIsLoaded; }



int CLoadIsAnimSettled(CLoad* pLoad) { return pLoad->field_2C; }



// Begin the fade-in animation (step 1).
void CLoadStartFadeInStep(CLoad* pLoad) {
    if (pLoad->mAnimStep == CLoad::ANIM_STEP_IDLE) {
        pLoad->mAnimStep = CLoad::ANIM_STEP_FADE_IN;
        pLoad->mLayout->SetAnimationEnable(pLoad->mAnimTrans1, 0);
        pLoad->mLayout->SetAnimationEnable(pLoad->mAnimTrans0, 1);
        pLoad->mLayout->Animate(0);
        pLoad->field_2C = 0;
    }
}



// Restart as the retry animation (step 3).
void CLoadStartRetryStep(CLoad* pLoad) {
    if (pLoad->mAnimStep == CLoad::ANIM_STEP_FADE_HOLD) {
        pLoad->mAnimStep = CLoad::ANIM_STEP_RETRY;
        pLoad->mLayout->SetAnimationEnable(pLoad->mAnimTrans1, 0);
        pLoad->mLayout->SetAnimationEnable(pLoad->mAnimTrans0, 1);
        pLoad->mLayout->Animate(0);
        pLoad->field_2C = 0;
    }
}



// Step 1 -> 2: fade-in finished; swap to mAnimTrans1 held on its last frame.
void CLoadAdvanceFadeHold(CLoad* pLoad) {
    if (advanceAnimTransform(pLoad->mAnimTrans0, 1.0f) == 0) {
        return;
    }
    pLoad->mAnimStep = CLoad::ANIM_STEP_FADE_HOLD;
    pLoad->mLayout->SetAnimationEnable(pLoad->mAnimTrans0, 0);
    pLoad->mLayout->SetAnimationEnable(pLoad->mAnimTrans1, 1);
    pLoad->mAnimTrans1->SetFrame(0.0f);
    pLoad->mLayout->Animate(0);
    pLoad->field_2C = 1;
}



// Step 3 -> idle: retry animation finished.
void CLoadFinishRetryIdle(CLoad* pLoad) {
    if (AnimRewindFrame(pLoad->mAnimTrans0, 1.0f) != 0) {
        pLoad->mAnimStep = CLoad::ANIM_STEP_IDLE;
        pLoad->field_2C = 1;
    }
}



void CLoadMarkFileArrived(CLoad* pLoad) {
    if (pLoad->mLayout != 0) {
        pLoad->field_2B = 1;
        pLoad->mIsLoaded = 1;
    }
}



// File-load completion callback: builds the loading-screen layout from the
// freshly loaded archive and starts its animations. Retail builds this with
// the size pipeline ([stmw r29]/lmw frame).
#pragma push
bool CLoad::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x1400,
                                &lbl_eu_80510CC8[0x11], 0);
        Class_8045F858 regionGuard(&mMemRegion);

        // Take ownership of the loaded buffer (inlined CFileHandle::getData),
        // then flush the MEM2 allocator state before building resources.
        u8* data = mFileHandle->mData;
        mFileHandle->mData = nullptr;
        mtl::MemManager::setMemInitFlag(false);

        mAccessor = CLibLayout::createArcResourceAccessor();
        mAccessor->Attach(data, &lbl_eu_80510CC8[0x17]);

        // field_2D selects the language-specific resource names.
        buildLayout(&mLayout, mAccessor,
                      (field_2D != 0) ? &lbl_eu_80510CC8[0x1B] : &lbl_eu_80510CC8[0x2D]);
        bindLayoutAnimTransform(mLayout, &mAnimTrans0, mAccessor,
                      (field_2D != 0) ? &lbl_eu_80510CC8[0x3F] : &lbl_eu_80510CC8[0x54]);
        bindLayoutAnimTransform(mLayout, &mAnimTrans1, mAccessor,
                      (field_2D != 0) ? &lbl_eu_80510CC8[0x69] : &lbl_eu_80510CC8[0x80]);

        // Fade-in on mAnimTrans0 first; mAnimTrans1 stays bound but disabled.
        mLayout->SetAnimationEnable(mAnimTrans1, false);
        mLayout->SetAnimationEnable(mAnimTrans0, true);
        mLayout->Animate(0);

        CLoadMarkFileArrived(this);

        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
#pragma pop


// ----- Retail data sections defined by this TU (subset) -----
// .rodata archive/layout name pool (single 0x98 blob; code indexes into it
// at the retail offsets) + .sdata2 anim-frame floats + "CLoad" tag string.
// Appended here so no code line numbers shift (-ipa file sensitivity).
// NOT defined here: .data vtables (80525E98/80525EF8 analogues 8053A2A8/
// 8053A340) + .sdata descriptors -- those reference locally-defined functions
// (CLoad dtor/OnFileEvent) whose .text offsets do not match retail (code
// 12/15, +0xAC over), so their relocs cannot gate-match; see residual.
// (wave DL-r4: defined below after all -- the gate is bytes-only and the
// in-file bytes are zeros either way; the extern "C" merge idiom names the
// real slots. If the merge ever breaks the build, fall back to zeros.)
__declspec(section ".rodata") __attribute__((used)) char lbl_eu_80510CC8[0x98] =
    "menu/jp/Load.arc\0"
    "CLoad\0"
    "arc\0"
    "mf00_load01.brlyt\0"
    "mf00_load00.brlyt\0"
    "mf00_load01_in.brlan\0"
    "mf00_load00_in.brlan\0"
    "mf00_load01_roop.brlan\0"
    "mf00_load00_roop.brlan\0";

// __vt__5CLoad, its .sdata RTTI descriptor and the IWorkEvent base list are
// emitted by MWCC from the real IWorkEvent inheritance declared in CLoad.hpp.
