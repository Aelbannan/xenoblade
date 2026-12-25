#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/makecrystal/CMCEffStart.hpp"
#include <nw4r/ut/ut_PackedFont.h>

// NOTE: CfBdat.hpp is intentionally NOT included. It declares
// `extern void* ::cf::CfBdat::spItmWpnListFileData;` while code_80135FDC.hpp declares the same
// symbol as `extern u32 ::cf::CfBdat::spItmWpnListFileData;` -- including both is a redeclaration
// error (10563). This TU uses none of CfBdat's declarations (all symbols
// below come from CMCEffStart.hpp / code_80135FDC.hpp / local externs), so
// the include is dropped to keep the two extern forms apart.
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device/CDeviceFont.hpp"

#include "nw4r/lyt/lyt_pane.h"
#include <types.h>
#include "kyoshin/CUICfManager.hpp"

// The effect classes are real classes: MWCC emits their vtables, typeinfo
// and base lists here. CMCCrystalList.cpp emits its own vtable and RTTI,
// so no hand-built data prefix or vtable extern belongs in this TU.



// Kept inline (not promoted to CMCEffStart.hpp): see the NOTE in the header.

// The effect classes are real classes: their constructors are the member
// constructors below and MWCC installs the class vtable (the retail labels
// __vt__11CMCEffStart / __vt__11CMCEffUpRed / ... own that store).

CMCEffStart::CMCEffStart(nw4r::lyt::ArcResourceAccessor* arcResourceAccessor)
    : mState(0),
      mIdle(1),
      mArcResourceAccessor(arcResourceAccessor),
      mLayout(nullptr),
      mAnimTrans(nullptr),
      mLoaded(0) {}

CMCEffStart::~CMCEffStart() {}

void CMCEffStart::init() {
    buildLayout(&mLayout, mArcResourceAccessor, "mf10_cry06_start.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimTrans, mArcResourceAccessor, "mf10_cry06_start_in.brlan");
    mLayout->SetAnimationEnable(mAnimTrans, true);
    mLayout->Animate(false);
    mLoaded = 1;
}

void CMCEffStart::update() {
    if(mLoaded) {
        if((s8)mState == 1) {
            updateInAnim();
        }
        mLayout->Animate(false);
    }
}

void draw(CMCEffStart* obj, nw4r::lyt::DrawInfo* drawInfo) {
    if (!obj->mLoaded) return;
    drawLayout(obj->mLayout, drawInfo, 0, 1);
}

void CMCEffStart::destroy() {
    mLoaded = 0;
    if(mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
}

int CMCEffStart::isFinished() {
    return mIdle;
}

void CMCEffStart::play() {
    mState = 1;
    mAnimTrans->SetFrame(0.0f);
    mIdle = 0;
}

void CMCEffStart::updateInAnim() {
    if(advanceAnimTransform(mAnimTrans, 1.0f)) {
        mState = 0;
        mIdle = 1;
    }
}
/******************************************************************************
 *
 * CMCEffUpRed
 *
 ******************************************************************************/
CMCEffUpRed::CMCEffUpRed(nw4r::lyt::ArcResourceAccessor* pArcResourceAccessor)
    : CMCEffStart(pArcResourceAccessor) {}

CMCEffUpRed::~CMCEffUpRed() {}

void CMCEffUpRed::init() {
    buildLayout(&mLayout, mArcResourceAccessor, "mf10_cry02_prt00.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimTrans, mArcResourceAccessor, "mf10_cry02_prt00_in.brlan");
    mLayout->SetAnimationEnable(mAnimTrans, true);
    mLayout->Animate(false);
    mLoaded = 1;
}

void CMCEffUpRed::play() {
    CMCEffStart::play();
    playUISound(0x8c); //140 Dec
}
/******************************************************************************
 *
 * CMCEffUpBlue
 *
 ******************************************************************************/
CMCEffUpBlue::CMCEffUpBlue(nw4r::lyt::ArcResourceAccessor* pArcResourceAccessor)
    : CMCEffStart(pArcResourceAccessor) {}

CMCEffUpBlue::~CMCEffUpBlue() {}

void CMCEffUpBlue::init() {
    buildLayout(&mLayout, mArcResourceAccessor, "mf10_cry02_prt01.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimTrans, mArcResourceAccessor, "mf10_cry02_prt01_in.brlan");
    mLayout->SetAnimationEnable(mAnimTrans, true);
    mLayout->Animate(false);
    mLoaded = 1;
}

void CMCEffUpBlue::play() {
    CMCEffStart::play();
    playUISound(0x8c); //140 Dec
}
/******************************************************************************
 *
 * CMCEffUpGreen
 *
 ******************************************************************************/
CMCEffUpGreen::CMCEffUpGreen(nw4r::lyt::ArcResourceAccessor* pArcResourceAccessor)
    : CMCEffStart(pArcResourceAccessor) {}

CMCEffUpGreen::~CMCEffUpGreen() {}

void CMCEffUpGreen::init() {
    buildLayout(&mLayout, mArcResourceAccessor, "mf10_cry02_prt02.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimTrans, mArcResourceAccessor, "mf10_cry02_prt02_in.brlan");
    mLayout->SetAnimationEnable(mAnimTrans, true);
    mLayout->Animate(false);
    mLoaded = 1;
}

void CMCEffUpGreen::play() {
    CMCEffStart::play();
    playUISound(0x8c); //140 Dec
}
/******************************************************************************
 *
 * CMCEffUpPrm
 *
 ******************************************************************************/
CMCEffUpPrm::CMCEffUpPrm(nw4r::lyt::ArcResourceAccessor* pArcResourceAccessor) : unk4(1), mArcResourceAccessor(pArcResourceAccessor) {
    CMCEffUpPrmSlot* i = mSlots;
    do {
        i->layout = nullptr;
        i->animTrans = nullptr;
        i->mState = 0;
        i += 1;
    } while(i < &mSlots[8]);
    mLoaded = 0;
}

CMCEffUpPrm::~CMCEffUpPrm() {}

void CMCEffUpPrm::init() {
    for(u8 i = 0; i < 8; ++i) {
        CMCEffUpPrmSlot* unkStructure = &mSlots[i];
        // String pool at 0xc4 / 0xdb.
        buildLayout(&unkStructure->layout, mArcResourceAccessor, "mf10_cry02_prt03.brlyt");
        bindLayoutAnimTransform(unkStructure->layout, &unkStructure->animTrans, mArcResourceAccessor, "mf10_cry02_prt03_in.brlan");
        nw4r::lyt::Pane* rootPane = unkStructure->layout->GetRootPane();
        ApplyFontToTxtPanes(rootPane, (const nw4r::ut::Font*)((u32)CUICfManager::getBattleFont02()));
        unkStructure->layout->SetAnimationEnable(unkStructure->animTrans, true);
        unkStructure->layout->Animate(0);
    }
    mLoaded = 1;
}

void CMCEffUpPrm::update() {
    if(mLoaded == 0) {
        return;
    }
    for(u8 i = 0; i < 8; ++i) {
        if((s8)mSlots[i].mState == 1 && advanceAnimTransform(mSlots[i].animTrans, 1.0f) != 0) {
            mSlots[i].mState = 0;
        }
        mSlots[i].layout->Animate(0);
    }
}

void CMCEffUpPrm::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if(mLoaded == 0) {
        return;
    }
    for(u16 i = 0; i < 8; ++i) {
        drawLayout(mSlots[(u8)i].layout, drawInfo, 0, 1);
    }
}

void CMCEffUpPrm::destroy() {
    mLoaded = 0;
    for(u8 i = 0; i < 8; i++) {
        CMCEffUpPrmSlot* unk_struct = &mSlots[i];
        if(unk_struct->layout != nullptr) {
            delete unk_struct->layout;
            unk_struct->layout = nullptr;
        }
    }
}

void CMCEffUpPrm::activateSlots(u32 arg) {
    for(u8 i = 0; i < 8; ++i) {
        mSlots[i].mState = 0;
        // Pooled 0.0f (not named): MWCC hoists the pool load out of the loop
        // into f31 (retail shape); a named extern load stays in the loop and
        // the function grows to 0xA0 (see postprocess pool_patterns rename).
        mSlots[i].animTrans->SetFrame(0.0f);
        mSlots[i].layout->Animate(0);
        if(i < arg) {
            mSlots[i].mState = 1;
        }
    }
}

void CMCEffUpPrm::setTranslate(u32 arg1, nw4r::math::VEC3 arg2) {
    if(arg1 >= 8) {
        return;
    }
    mSlots[arg1].layout->GetRootPane()->SetTranslate(arg2);
}

void CMCEffUpPrm::setNumber(u32 arg1, u16 arg2) {
    if(arg1 >= 8) {
        return;
    }
    setLayoutTextBoxNumber(mSlots[arg1].layout, "txt_bns", arg2);
}
/******************************************************************************
 *
 * CMCEffSuccess
 *
 ******************************************************************************/
CMCEffSuccess::CMCEffSuccess(nw4r::lyt::ArcResourceAccessor* pArcResourceAccessor)
    : mState(EFF_SUCCESS_CLOSED),
      mIdle(1),
      mArcResourceAccessor(pArcResourceAccessor),
      mLayout(nullptr),
      mAnimIn(nullptr),
      mAnimOut(nullptr),
      mLoaded(0) {}

CMCEffSuccess::~CMCEffSuccess() {}

void CMCEffSuccess::init() {
    buildLayout(&mLayout, mArcResourceAccessor, "mf10_cry06_comp.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimIn, mArcResourceAccessor, "mf10_cry06_comp_in.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimOut, mArcResourceAccessor, "mf10_cry06_comp_out.brlan");
    bindInAnim();
    mLayout->Animate(0);
    mLoaded = 1;
}

void CMCEffSuccess::update() {
    if(!mLoaded) {
        return;
    }
    switch(mState) {
        case EFF_SUCCESS_IN:
            updateIn();
            break;
        case EFF_SUCCESS_OUT:
            updateOut();
            break;
        default:
    }
    mLayout->Animate(0);
}

void CMCEffSuccess::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (!mLoaded) {
        return;
    }
    drawLayout(mLayout, drawInfo, 0, 1);
}

void CMCEffSuccess::destroy() {
    mLoaded = 0;
    if(mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
}

int CMCEffSuccess::isFinished() {
    return mIdle;
}

void CMCEffSuccess::startIn() {
    if(mState != EFF_SUCCESS_CLOSED) {
        return;
    }
    mState = EFF_SUCCESS_IN;
    bindInAnim();
    mAnimIn->SetFrame(0.0f);
    mIdle = 0;
    playUISound(0x91);
}

void CMCEffSuccess::startOut() {
    if(mState == EFF_SUCCESS_OPEN) {
        mState = EFF_SUCCESS_OUT;
        bindOutAnim();
        mAnimOut->SetFrame(0.0f);
        mIdle = 0;
    }
}

void CMCEffSuccess::updateIn() {
    if(advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mState = EFF_SUCCESS_OPEN;
        mIdle = 1;
    }
}

void CMCEffSuccess::updateOut() {
    if(advanceAnimTransform(mAnimOut, 1.0f) != 0) {
        mState = EFF_SUCCESS_CLOSED;
        mIdle = 1;
    }
}

void CMCEffSuccess::bindInAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimIn);
    mLayout->SetAnimationEnable(mAnimIn, true);
    mLayout->Animate(0);
}

void CMCEffSuccess::bindOutAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimOut);
    mLayout->SetAnimationEnable(mAnimOut, true);
    mLayout->Animate(0);
}
/******************************************************************************
 *
 * CMCEffFailure
 *
 ******************************************************************************/
CMCEffFailure::CMCEffFailure(nw4r::lyt::ArcResourceAccessor* pArcResourceAccessor)
    : CMCEffStart(pArcResourceAccessor) {}

CMCEffFailure::~CMCEffFailure() {}

void CMCEffFailure::init() {
    buildLayout(&mLayout, mArcResourceAccessor, "mf10_cry06_fail.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimTrans, mArcResourceAccessor, "mf10_cry06_fail_in.brlan");
    mLayout->SetAnimationEnable(mAnimTrans, true);
    mLayout->Animate(false);
    mLoaded = 1;
}
/******************************************************************************
 *
 * CMCEffCrystal
 *
 ******************************************************************************/
CMCEffCrystal::CMCEffCrystal(nw4r::lyt::ArcResourceAccessor* pArcResourceAccessor)
    : mState(CMCEffCrystal::CRYSTAL_STATE_CLOSED),
      mIdle(1),
      mArcResourceAccessor(pArcResourceAccessor),
      mTraceLayout(nullptr),
      mTraceAnimIn(nullptr),
      mTraceAnimOut(nullptr),
      mCrystalLayout(nullptr),
      mCrystalAnimIn(nullptr),
      mCrystalAnimChange(nullptr),
      mCrystalAnimSpecial(nullptr),
      mCrystalAnimOut(nullptr),
      mListLayout(nullptr),
      mListAnimLoop(nullptr),
      mLoaded(0),
      mSkillId(0),
      mRank(0) {}

CMCEffCrystal::~CMCEffCrystal() {}

void CMCEffCrystal::init(){
    // String pool: trace 0x175/0x18a/0x1a2, crystal 0x1bb/0x1d1/0x1ea/0x207/0x221, list 0x23b/0x250.
    buildLayout(&mTraceLayout, mArcResourceAccessor, "mf10_cry02_trc.brlyt");
    bindLayoutAnimTransform(mTraceLayout, &mTraceAnimIn, mArcResourceAccessor, "mf10_cry02_trc_in.brlan");
    bindLayoutAnimTransform(mTraceLayout, &mTraceAnimOut, mArcResourceAccessor, "mf10_cry02_trc_out.brlan");
    buildLayout(&mCrystalLayout, mArcResourceAccessor, "mf10_cry03_crys.brlyt");
    bindLayoutAnimTransform(mCrystalLayout, &mCrystalAnimIn, mArcResourceAccessor, "mf10_cry03_crys_in.brlan");
    bindLayoutAnimTransform(mCrystalLayout, &mCrystalAnimChange, mArcResourceAccessor, "mf10_cry03_crys_change.brlan");
    bindLayoutAnimTransform(mCrystalLayout, &mCrystalAnimSpecial, mArcResourceAccessor, "mf10_cry03_crys_spl.brlan");
    bindLayoutAnimTransform(mCrystalLayout, &mCrystalAnimOut, mArcResourceAccessor, "mf10_cry03_crys_out.brlan");

    nw4r::lyt::Pane* rootPane = mCrystalLayout->GetRootPane();
    ApplyFontToTxtPanes(rootPane, CDeviceFont::getFontInfo(1)->getFont());
    buildLayout(&mListLayout, mArcResourceAccessor, "mf10_cry04_lst.brlyt");
    bindLayoutAnimTransform(mListLayout, &mListAnimLoop, mArcResourceAccessor, "mf10_cry04_lst_roop.brlan");
    bindInAnimTrace();
    bindInAnimCrystal();
    bindLoopAnim();
    mLoaded = 1;
}

void CMCEffCrystal::update() {
    if(mLoaded == 0) return;
    switch(mState) {
        case CMCEffCrystal::CRYSTAL_STATE_OPENING:
            updateIn();
            break;
        case CMCEffCrystal::CRYSTAL_STATE_OPENING_WAIT:
            checkInDone();
            break;
        case CMCEffCrystal::CRYSTAL_STATE_CLOSING:
            updateOut();
            break;
        case CMCEffCrystal::CRYSTAL_STATE_CHANGING:
            updateChange();
            break;
        case CMCEffCrystal::CRYSTAL_STATE_SPECIAL:
            updateSpecial();
            break;
        default:
            break;
    }
    advanceAnimTransform(mListAnimLoop, 1.0f);
    mTraceLayout->Animate(0);
    mCrystalLayout->Animate(0);
    mListLayout->Animate(0);
}

void CMCEffCrystal::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if(mLoaded == 0) return;
    drawLayout(mTraceLayout, drawInfo, 0, 1);
    drawLayout(mCrystalLayout, drawInfo, 0, 1);
    if(mState == CMCEffCrystal::CRYSTAL_STATE_OPENING_WAIT ||
       mState == CMCEffCrystal::CRYSTAL_STATE_READY ||
       mState == CMCEffCrystal::CRYSTAL_STATE_CHANGING) {
        drawLayout(mListLayout, drawInfo, 0, 1);
    }
}

void CMCEffCrystal::destroy() {
    mLoaded = 0;
    if(mTraceLayout != nullptr) {
        delete mTraceLayout;
        mTraceLayout = nullptr;
    }
    if(mCrystalLayout != nullptr) {
        delete mCrystalLayout;
        mCrystalLayout = nullptr;
    }
    if(mListLayout != nullptr) {
        delete mListLayout;
        mListLayout = nullptr;
    }
}

int CMCEffCrystal::isFinished() {
    return mIdle;
}

void CMCEffCrystal::startIn() {
    if(mState == CMCEffCrystal::CRYSTAL_STATE_CLOSED) {
        mState = CMCEffCrystal::CRYSTAL_STATE_OPENING;
        bindInAnimTrace();
        mTraceAnimIn->SetFrame(0.0f);
        bindInAnimCrystal();
        mCrystalAnimIn->SetFrame(0.0f);
        mIdle = 0;
        mListLayout->GetRootPane()->SetVisible(true);
    }
}

void CMCEffCrystal::startOut() {
    if(mState == CMCEffCrystal::CRYSTAL_STATE_READY) {
        mState = CMCEffCrystal::CRYSTAL_STATE_CLOSING;
        bindOutAnimTrace();
        mTraceAnimOut->SetFrame(0.0f);
        bindOutAnim();
        if(mListLayout->GetRootPane()->IsVisible()) {
            mCrystalAnimOut->SetFrame(0.0f);
        } else {
            mCrystalAnimOut->SetFrame(mCrystalAnimOut->GetFrameSize() - 1);
        }
        mIdle = 0;
    }
}

void CMCEffCrystal::startChange() {
    if(mState == CMCEffCrystal::CRYSTAL_STATE_READY) {
        mState = CMCEffCrystal::CRYSTAL_STATE_CHANGING;
        bindChangeAnim();
        mCrystalAnimChange->SetFrame(0.0f);
        mIdle = 0;
    }
}

void CMCEffCrystal::startSpecial() {
    if(mState == CMCEffCrystal::CRYSTAL_STATE_READY) {
        mState = CMCEffCrystal::CRYSTAL_STATE_SPECIAL;
        bindSpecialAnim();
        mCrystalAnimSpecial->SetFrame(0.0f);
        mIdle = 0;
        mListLayout->GetRootPane()->SetVisible(false);
    }
}

void CMCEffCrystal::setTraceVisible(bool arg1) {
    mTraceLayout->GetRootPane()->FindPaneByName("nul_trc01", true)->SetVisible(arg1);
}

void CMCEffCrystal::setCrystalInfo(u16 arg1, u8 arg2) {
    mSkillId = arg1;
    mRank = arg2;
    char* name = BdatGetPtrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", arg1);
    char* itemName = BdatTouchStringCell("MNU_item", "name", 0x1e - (arg2 - 1));
    char buffer[0x20];
    sprintf(buffer, "%s%s", name, itemName);
    LayoutSetTextBoxText(mCrystalLayout, "txt_listname01", buffer, 0);
    void* resource = nullptr;
    u8 result = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "atr_type", arg1);
    switch(result) {
        case 0:
            resource = mArcResourceAccessor->GetResource(mArcResourceAccessor->RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0);
            break;
        case 4:
            resource = mArcResourceAccessor->GetResource(mArcResourceAccessor->RES_TYPE_TEXTURE, "mf10_cry00_crys01.tpl", 0);
            break;
        case 5:
            resource = mArcResourceAccessor->GetResource(mArcResourceAccessor->RES_TYPE_TEXTURE, "mf10_cry00_crys02.tpl", 0);
            break;
        case 6:
            resource = mArcResourceAccessor->GetResource(mArcResourceAccessor->RES_TYPE_TEXTURE, "mf10_cry00_crys03.tpl", 0);
            break;
        case 7:
            resource = mArcResourceAccessor->GetResource(mArcResourceAccessor->RES_TYPE_TEXTURE, "mf10_cry00_crys04.tpl", 0);
            break;
        case 8:
            resource = mArcResourceAccessor->GetResource(mArcResourceAccessor->RES_TYPE_TEXTURE, "mf10_cry00_crys05.tpl", 0);
            break;
        case 9:
            resource = mArcResourceAccessor->GetResource(mArcResourceAccessor->RES_TYPE_TEXTURE, "mf10_cry00_crys06.tpl", 0);
            break;
        default:
            break;
    }
    if(resource != nullptr) {
        PaneSetTexPaletteByName(mCrystalLayout, "pic_crs", (TPLPalette*)resource);
        PaneSetTexPaletteByName(mCrystalLayout, "pic_crs01", (TPLPalette*)resource);
    }
}

void CMCEffCrystal::updateIn() {
    advanceAnimTransform(mCrystalAnimIn, 1.0f);
    if(advanceAnimTransform(mTraceAnimIn, 1.0f) != 0) {
        mState = CMCEffCrystal::CRYSTAL_STATE_OPENING_WAIT;
    }
}

void CMCEffCrystal::checkInDone() {
    if(advanceAnimTransform(mCrystalAnimIn, 1.0f) != 0) {
        mState = CMCEffCrystal::CRYSTAL_STATE_READY;
        mIdle = 1;
    }
}

void CMCEffCrystal::updateOut() {
    u32 traceDone = advanceAnimTransform(mTraceAnimOut, 1.0f);
    u32 crystalDone = advanceAnimTransform(mCrystalAnimOut, 1.0f);
    if(traceDone != 0 && crystalDone != 0) {
        mState = CMCEffCrystal::CRYSTAL_STATE_CLOSED;
        mIdle = 1;
    }
}

void CMCEffCrystal::updateChange() {
    if(advanceAnimTransform(mCrystalAnimChange, 1.0f)) {
        mState = CMCEffCrystal::CRYSTAL_STATE_READY;
        mIdle = 1;
    }
    if(mCrystalAnimChange->GetFrame() >= 5.0f) {
        char* name = BdatGetPtrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", mSkillId);
        char* itemName = BdatTouchStringCell("MNU_item", "name", 0x1e - mRank);
        char buffer[0x20];
        sprintf(buffer, "%s%s", name, itemName);
        LayoutSetTextBoxText(mCrystalLayout, "txt_listname01", buffer, 0);
    }
}

void CMCEffCrystal::updateSpecial() {
    if(advanceAnimTransform(mCrystalAnimSpecial, 1.0f)) {
        mState = CMCEffCrystal::CRYSTAL_STATE_READY;
        mIdle = 1;
    }
}

void CMCEffCrystal::bindInAnimTrace() {
    mTraceLayout->UnbindAllAnimation();
    mTraceLayout->BindAnimation(mTraceAnimIn);
    mTraceLayout->SetAnimationEnable(mTraceAnimIn, true);
    mTraceLayout->Animate(0);
}

void CMCEffCrystal::bindOutAnimTrace() {
    mTraceLayout->UnbindAllAnimation();
    mTraceLayout->BindAnimation(mTraceAnimOut);
    mTraceLayout->SetAnimationEnable(mTraceAnimOut, true);
    mTraceLayout->Animate(0);
}

void CMCEffCrystal::bindInAnimCrystal() {
    mCrystalLayout->UnbindAllAnimation();
    mCrystalLayout->BindAnimation(mCrystalAnimIn);
    mCrystalLayout->SetAnimationEnable(mCrystalAnimIn, true);
    mCrystalLayout->Animate(0);
}

void CMCEffCrystal::bindChangeAnim() {
    mCrystalLayout->UnbindAllAnimation();
    mCrystalLayout->BindAnimation(mCrystalAnimChange);
    mCrystalLayout->SetAnimationEnable(mCrystalAnimChange, true);
    mCrystalLayout->Animate(0);
}

void CMCEffCrystal::bindSpecialAnim() {
    mCrystalLayout->UnbindAllAnimation();
    mCrystalLayout->BindAnimation(mCrystalAnimSpecial);
    mCrystalLayout->SetAnimationEnable(mCrystalAnimSpecial, true);
    mCrystalLayout->Animate(0);
}

void CMCEffCrystal::bindOutAnim() {
    mCrystalLayout->UnbindAllAnimation();
    mCrystalLayout->BindAnimation(mCrystalAnimOut);
    mCrystalLayout->SetAnimationEnable(mCrystalAnimOut, true);
    mCrystalLayout->Animate(0);
}

void CMCEffCrystal::bindLoopAnim() {
    mListLayout->UnbindAllAnimation();
    mListLayout->BindAnimation(mListAnimLoop);
    mListLayout->SetAnimationEnable(mListAnimLoop, true);
    mListLayout->Animate(0);
}
/******************************************************************************
 *
 * CMCEffUpRank
 *
 ******************************************************************************/
CMCEffUpRank::CMCEffUpRank(nw4r::lyt::ArcResourceAccessor* pArcResourceAccessor)
    : CMCEffStart(pArcResourceAccessor) {}

CMCEffUpRank::~CMCEffUpRank() {}

void CMCEffUpRank::init() {
    buildLayout(&mLayout, mArcResourceAccessor, "mf10_cry05_rank.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimTrans, mArcResourceAccessor, "mf10_cry05_rank_in.brlan");
    mLayout->SetAnimationEnable(mAnimTrans, true);
    mLayout->Animate(0);
    mLoaded = 1;
}

void CMCEffUpRank::play() {
    CMCEffStart::play();
    playUISound(0x8d);
}
/******************************************************************************
 *
 * CMCEffDivide
 *
 ******************************************************************************/
CMCEffDivide::CMCEffDivide(nw4r::lyt::ArcResourceAccessor* pArcResourceAccessor)
    : CMCEffStart(pArcResourceAccessor) {}

CMCEffDivide::~CMCEffDivide() {}

void CMCEffDivide::init() {
    // String pool refs at retail offsets 0x377 / 0x38c.
    buildLayout(&mLayout, mArcResourceAccessor, "mf10_cry05_spl.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimTrans, mArcResourceAccessor, "mf10_cry05_spl_in.brlan");
    mLayout->SetAnimationEnable(mAnimTrans, true);
    mLayout->Animate(0);
    mLoaded = 1;
}

void CMCEffDivide::play() {
    CMCEffStart::play();
    playUISound(0x8d);
}
/******************************************************************************
 *
 * CMCEffCylinder
 *
 ******************************************************************************/
CMCEffCylinder::CMCEffCylinder(nw4r::lyt::ArcResourceAccessor* pArcResourceAccessor)
    : mState(EFF_CYLINDER_CLOSED),
      mIdle(1),
      mArcResourceAccessor(pArcResourceAccessor),
      mLayout(nullptr),
      mAnimIn(nullptr),
      mAnimChange(nullptr),
      mAnimOut(nullptr),
      mLoaded(0) {}

CMCEffCylinder::~CMCEffCylinder() {}

void CMCEffCylinder::init() {
    // String pool: 0x3a4 / 0x3b9 / 0x3d1 / 0x3ed / 0x406.
    buildLayout(&mLayout, mArcResourceAccessor, "mf10_cry06_chn.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimIn, mArcResourceAccessor, "mf10_cry06_chn_in.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimChange, mArcResourceAccessor, "mf10_cry06_chn_change.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimOut, mArcResourceAccessor, "mf10_cry06_chn_out.brlan");
    nw4r::ut::PackedFont* font = CUICfManager::getBattleFont01();
    if(font) {
        setLayoutTextBoxFont(mLayout, "txt_num", font);
    }
    bindInAnim();
    mLoaded = 1;
}

void CMCEffCylinder::update() {
    if(mLoaded == 0) return;
    switch(mState) {
        case EFF_CYLINDER_IN:
            updateIn();
            break;
        case EFF_CYLINDER_OUT:
            updateOut();
            break;
        case EFF_CYLINDER_CHANGE:
            updateChange();
            break;
        default:
            break;
    }
    mLayout->Animate(0);
}

void CMCEffCylinder::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if(mLoaded == 0) return;
    drawLayout(mLayout, drawInfo, 0, 1);
}

void CMCEffCylinder::destroy() {
    mLoaded = 0;
    if(mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
}

int CMCEffCylinder::isFinished() {
    return mIdle;
}

void CMCEffCylinder::startIn() {
    if(mState == EFF_CYLINDER_CLOSED) {
        mState = EFF_CYLINDER_IN;
        bindInAnim();
        mAnimIn->SetFrame(0.0f);
        mIdle = 0;
    }
}

void CMCEffCylinder::startOut() {
    if(mState == EFF_CYLINDER_OPEN) {
        mState = EFF_CYLINDER_OUT;
        bindOutAnim();
        mAnimOut->SetFrame(0.0f);
        mIdle = 0;
    }
}

void CMCEffCylinder::startChange() {
    if(mState == EFF_CYLINDER_OPEN) {
        mState = EFF_CYLINDER_CHANGE;
        bindChangeAnim();
        mAnimChange->SetFrame(0.0f);
        mIdle = 0;
    }
}

void CMCEffCylinder::setNumber(u8 arg) {
    setLayoutTextBoxNumber(mLayout, "txt_num", arg);
}

void CMCEffCylinder::updateIn() {
    if(advanceAnimTransform(mAnimIn, 1.0f)) {
        mState = EFF_CYLINDER_OPEN;
        mIdle = 1;
    }
}

void CMCEffCylinder::updateOut() {
    if(advanceAnimTransform(mAnimOut, 1.0f)) {
        mState = EFF_CYLINDER_CLOSED;
        mIdle = 1;
    }
}

void CMCEffCylinder::updateChange() {
    if(advanceAnimTransform(mAnimChange, 1.0f)) {
        mState = EFF_CYLINDER_OPEN;
        mIdle = 1;
    }
}

void CMCEffCylinder::bindInAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimIn);
    mLayout->SetAnimationEnable(mAnimIn, true);
    mLayout->Animate(0);
}

void CMCEffCylinder::bindChangeAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimChange);
    mLayout->SetAnimationEnable(mAnimChange, true);
    mLayout->Animate(0);
}

void CMCEffCylinder::bindOutAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimOut);
    mLayout->SetAnimationEnable(mAnimOut, true);
    mLayout->Animate(0);
}
