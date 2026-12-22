#include "kyoshin/cf/CfBdat.hpp"
#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include <nw4r/lyt.h>
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/makecrystal/CMCCrystalSupport.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

CMCCrystalSupport::CMCCrystalSupport(nw4r::lyt::ArcResourceAccessor* accessor)
    : mAccessor(accessor), mLayout(nullptr), mAnimTransform(nullptr), mLoaded(0), mState(0), mFinished(1) {}

CMCCrystalSupport::~CMCCrystalSupport() {}

#pragma push
#pragma optimize_for_size on
void CMCCrystalSupport::BuildLayout() {
    buildLayout(&mLayout, mAccessor, "mf10_cry02_sup.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimTransform, mAccessor, "mf10_cry02_sup_in.brlan");
    mLayout->SetAnimationEnable(mAnimTransform, true);
    mLayout->Animate(0);
    mLoaded = 1;
}
#pragma pop

void CMCCrystalSupport::TickAnim() {
    if (mLoaded != 0) {
        if (mState == 1) {
            AdvanceAnim();
        }
        mLayout->Animate(0);
    }
}

void CMCCrystalSupport::DrawLayout(nw4r::lyt::DrawInfo* drawInfo) {
    if (mLoaded == 0) {
        return;
    }
    drawLayout(
        mLayout, drawInfo, 0, 1);
}

void CMCCrystalSupport::UnloadLayout() {
    mLoaded = 0;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
}

void CMCCrystalSupport::StartState() {
    mState = 1;
    mAnimTransform->SetFrame(0.0f);
    mFinished = 0;
    playUISound(0x8e);
}

#pragma push
#pragma optimize_for_size on
void CMCCrystalSupport::SetTexByIndex(u16 index) {
    u16 key = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type3", index);
    char* name = MakeTplNameSysFile(key);
    TPLPalette* palette = (TPLPalette*)mAccessor->GetResource('timg', name, nullptr);
    if (palette != nullptr) {
        PaneSetTexPaletteByName(mLayout, "pic_pcface01", palette);
    }
}
#pragma pop

// noinline: retail calls this via a real `bl` from TickAnim (sibling in this
// TU); without it MWCC inlines the body into the caller and the bl disappears.
__declspec(noinline) void CMCCrystalSupport::AdvanceAnim() {
    if (advanceAnimTransform(mAnimTransform, 1.0f) != 0) {
        mState = 0;
        mFinished = 1;
    }
}
