#define IWORK_EVENT_INLINE_DTOR
#include "kyoshin/cf/CfBdat.hpp"
#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include <nw4r/lyt.h>
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/makecrystal/CMCCrystalSupport.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
extern "C" void func_8022EB0C(CMCCrystalSupport* support);

extern "C" {
extern char lbl_eu_8050AA3C[];

}

CMCCrystalSupport::CMCCrystalSupport(nw4r::lyt::ArcResourceAccessor* accessor)
    : mAccessor(accessor), mLayout(nullptr), mAnimTransform(nullptr), mLoaded(0), mState(0), mFinished(1) {}

CMCCrystalSupport::~CMCCrystalSupport() {}

#pragma push
#pragma optimize_for_size on
extern "C" void CrySupBuildLayout(CMCCrystalSupport* support) {
    buildLayout(&support->mLayout, support->mAccessor, lbl_eu_8050AA3C);
    bindLayoutAnimTransform(support->mLayout, &support->mAnimTransform, support->mAccessor, lbl_eu_8050AA3C + 0x15);
    support->mLayout->SetAnimationEnable(support->mAnimTransform, true);
    support->mLayout->Animate(0);
    support->mLoaded = 1;
}
#pragma pop

void CrySupAdvanceAnim(CMCCrystalSupport* support);

extern "C" void CrySupTickAnim(CMCCrystalSupport* support) {
    if (support->mLoaded != 0) {
        if (support->mState == 1) {
            CrySupAdvanceAnim(support);
        }
        support->mLayout->Animate(0);
    }
}

extern "C" void CrySupDrawLayout(CMCCrystalSupport* support,
                              nw4r::lyt::DrawInfo* drawInfo) {
    if (support->mLoaded == 0) {
        return;
    }
    drawLayout(
        support->mLayout, drawInfo, 0, 1);
}

extern "C" void CrySupUnloadLayout(CMCCrystalSupport* support) {
    support->mLoaded = 0;
    if (support->mLayout != nullptr) {
        delete support->mLayout;
        support->mLayout = nullptr;
    }
}

extern "C" void CrySupStartState(CMCCrystalSupport* support) {
    support->mState = 1;
    support->mAnimTransform->SetFrame(0.0f);
    support->mFinished = 0;
    playUISound(0x8e);
}

#pragma push
#pragma optimize_for_size on
extern "C" void CrySupSetTexByIndex(CMCCrystalSupport* support, u16 index) {
    const char* base = lbl_eu_8050AA3C;
    u16 key = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, base + 0x2d, index);
    char* name = MakeTplNameSysFile(key);
    TPLPalette* palette = (TPLPalette*)support->mAccessor->GetResource('timg', name, nullptr);
    if (palette != nullptr) {
        PaneSetTexPaletteByName(support->mLayout, lbl_eu_8050AA3C + 0x38, palette);
    }
}
#pragma pop

// noinline: retail calls this via a real `bl` from CrySupTickAnim (sibling in this
// TU); without it MWCC inlines the body into the caller and the bl disappears.
__declspec(noinline) void CrySupAdvanceAnim(CMCCrystalSupport* support) {
    if (advanceAnimTransform(support->mAnimTransform, 1.0f) != 0) {
        support->mState = 0;
        support->mFinished = 1;
    }
}
