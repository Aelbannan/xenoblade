#include "kyoshin/cf/CfBdat.hpp"
#include <types.h>
#include "kyoshin/MenuUtil.hpp"
#include <nw4r/lyt.h>
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/makecrystal/CMCCrystalSupport.hpp"

CMCCrystalSupport::CMCCrystalSupport(nw4r::lyt::ArcResourceAccessor* accessor)
    : mAccessor(accessor), mLayout(nullptr), mAnimTransform(nullptr), mLoaded(0), mState(0), mFinished(1) {}

CMCCrystalSupport::~CMCCrystalSupport() {}

void CMCCrystalSupport::BuildLayout() {
    buildLayout(&mLayout, mAccessor, "mf10_cry02_sup.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimTransform, mAccessor, "mf10_cry02_sup_in.brlan");
    mLayout->SetAnimationEnable(mAnimTransform, true);
    mLayout->Animate(0);
    mLoaded = 1;
}

void CMCCrystalSupport::Update() {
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

void CMCCrystalSupport::Unload() {
    mLoaded = 0;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
}

void CMCCrystalSupport::Play() {
    mState = 1;
    mAnimTransform->SetFrame(0.0f);
    mFinished = 0;
    playUISound(0x8e);
}

void CMCCrystalSupport::SetFace(u16 pcId) {
    u16 icon = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type3", pcId);
    char* name = MakeTplNameSysFile(icon);
    TPLPalette* palette = (TPLPalette*)mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr);
    if (palette != nullptr) {
        PaneSetTexPaletteByName(mLayout, "pic_pcface01", palette);
    }
}

void CMCCrystalSupport::AdvanceAnim() {
    if (advanceAnimTransform(mAnimTransform, 1.0f) != 0) {
        mState = 0;
        mFinished = 1;
    }
}
