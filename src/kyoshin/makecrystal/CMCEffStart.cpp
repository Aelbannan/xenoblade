#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/makecrystal/CMCEffStart.hpp"
#include <nw4r/ut/ut_PackedFont.h>

#include "kyoshin/MenuUtil.hpp"
#include "monolib/device/CDeviceFont.hpp"

#include "nw4r/lyt/lyt_pane.h"
#include <types.h>
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

CMCEffStart::CMCEffStart(nw4r::lyt::ArcResourceAccessor* arcResourceAccessor)
    : mState(0),
      mIdle(true),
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
        if((s8)mState == STATE_PLAYING) {
            updateInAnim();
        }
        mLayout->Animate(false);
    }
}

void CMCEffStart::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (!mLoaded) return;
    drawLayout(mLayout, drawInfo, 0, 1);
}

void CMCEffStart::destroy() {
    mLoaded = 0;
    if(mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
}

bool CMCEffStart::isFinished() {
    return mIdle;
}

void CMCEffStart::play() {
    mState = STATE_PLAYING;
    mAnimTrans->SetFrame(0.0f);
    mIdle = false;
}

void CMCEffStart::updateInAnim() {
    if(advanceAnimTransform(mAnimTrans, 1.0f)) {
        mState = STATE_IDLE;
        mIdle = true;
    }
}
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
    playUISound(0x8c);
}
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
    playUISound(0x8c);
}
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
    playUISound(0x8c);
}
CMCEffUpPrm::CMCEffUpPrm(nw4r::lyt::ArcResourceAccessor* pArcResourceAccessor) : unk4(1), mArcResourceAccessor(pArcResourceAccessor) {
    CMCEffUpPrmSlot* slot = mSlots;
    do {
        slot->layout = nullptr;
        slot->animTrans = nullptr;
        slot->mState = 0;
        slot += 1;
    } while(slot < &mSlots[8]);
    mLoaded = 0;
}

CMCEffUpPrm::~CMCEffUpPrm() {}

void CMCEffUpPrm::init() {
    for(u8 i = 0; i < 8; ++i) {
        CMCEffUpPrmSlot* slot = &mSlots[i];
        buildLayout(&slot->layout, mArcResourceAccessor, "mf10_cry02_prt03.brlyt");
        bindLayoutAnimTransform(slot->layout, &slot->animTrans, mArcResourceAccessor, "mf10_cry02_prt03_in.brlan");
        nw4r::lyt::Pane* rootPane = slot->layout->GetRootPane();
        ApplyFontToTxtPanes(rootPane, CUICfManager::getBattleFont02());
        slot->layout->SetAnimationEnable(slot->animTrans, true);
        slot->layout->Animate(0);
    }
    mLoaded = 1;
}

void CMCEffUpPrm::update() {
    if(mLoaded == 0) {
        return;
    }
    for(u8 i = 0; i < 8; ++i) {
        if((s8)mSlots[i].mState == CMCEffUpPrmSlot::STATE_PLAYING && advanceAnimTransform(mSlots[i].animTrans, 1.0f) != 0) {
            mSlots[i].mState = CMCEffUpPrmSlot::STATE_IDLE;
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
        CMCEffUpPrmSlot* slot = &mSlots[i];
        if(slot->layout != nullptr) {
            delete slot->layout;
            slot->layout = nullptr;
        }
    }
}

void CMCEffUpPrm::activateSlots(u32 count) {
    for(u8 i = 0; i < 8; ++i) {
        mSlots[i].mState = CMCEffUpPrmSlot::STATE_IDLE;
        mSlots[i].animTrans->SetFrame(0.0f);
        mSlots[i].layout->Animate(0);
        if(i < count) {
            mSlots[i].mState = CMCEffUpPrmSlot::STATE_PLAYING;
        }
    }
}

void CMCEffUpPrm::setTranslate(u32 index, nw4r::math::VEC3 trans) {
    if(index >= 8) {
        return;
    }
    mSlots[index].layout->GetRootPane()->SetTranslate(trans);
}

void CMCEffUpPrm::setNumber(u32 index, u16 number) {
    if(index >= 8) {
        return;
    }
    setLayoutTextBoxNumber(mSlots[index].layout, "txt_bns", number);
}
CMCEffSuccess::CMCEffSuccess(nw4r::lyt::ArcResourceAccessor* pArcResourceAccessor)
    : mState(EFF_SUCCESS_CLOSED),
      mIdle(true),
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

bool CMCEffSuccess::isFinished() {
    return mIdle;
}

void CMCEffSuccess::startIn() {
    if(mState != EFF_SUCCESS_CLOSED) {
        return;
    }
    mState = EFF_SUCCESS_IN;
    bindInAnim();
    mAnimIn->SetFrame(0.0f);
    mIdle = false;
    playUISound(0x91);
}

void CMCEffSuccess::startOut() {
    if(mState == EFF_SUCCESS_OPEN) {
        mState = EFF_SUCCESS_OUT;
        bindOutAnim();
        mAnimOut->SetFrame(0.0f);
        mIdle = false;
    }
}

void CMCEffSuccess::updateIn() {
    if(advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mState = EFF_SUCCESS_OPEN;
        mIdle = true;
    }
}

void CMCEffSuccess::updateOut() {
    if(advanceAnimTransform(mAnimOut, 1.0f) != 0) {
        mState = EFF_SUCCESS_CLOSED;
        mIdle = true;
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
CMCEffCrystal::CMCEffCrystal(nw4r::lyt::ArcResourceAccessor* pArcResourceAccessor)
    : mState(CMCEffCrystal::CRYSTAL_STATE_CLOSED),
      mIdle(true),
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

bool CMCEffCrystal::isFinished() {
    return mIdle;
}

void CMCEffCrystal::startIn() {
    if(mState == CMCEffCrystal::CRYSTAL_STATE_CLOSED) {
        mState = CMCEffCrystal::CRYSTAL_STATE_OPENING;
        bindInAnimTrace();
        mTraceAnimIn->SetFrame(0.0f);
        bindInAnimCrystal();
        mCrystalAnimIn->SetFrame(0.0f);
        mIdle = false;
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
        mIdle = false;
    }
}

void CMCEffCrystal::startChange() {
    if(mState == CMCEffCrystal::CRYSTAL_STATE_READY) {
        mState = CMCEffCrystal::CRYSTAL_STATE_CHANGING;
        bindChangeAnim();
        mCrystalAnimChange->SetFrame(0.0f);
        mIdle = false;
    }
}

void CMCEffCrystal::startSpecial() {
    if(mState == CMCEffCrystal::CRYSTAL_STATE_READY) {
        mState = CMCEffCrystal::CRYSTAL_STATE_SPECIAL;
        bindSpecialAnim();
        mCrystalAnimSpecial->SetFrame(0.0f);
        mIdle = false;
        mListLayout->GetRootPane()->SetVisible(false);
    }
}

void CMCEffCrystal::setTraceVisible(bool visible) {
    mTraceLayout->GetRootPane()->FindPaneByName("nul_trc01", true)->SetVisible(visible);
}

void CMCEffCrystal::setCrystalInfo(u16 skillId, u8 rank) {
    mSkillId = skillId;
    mRank = rank;
    char* name = BdatGetStrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", skillId);
    char* rankName = BdatGetStrByTableKey("MNU_item", "name", 0x1e - (rank - 1));
    char buffer[0x20];
    sprintf(buffer, "%s%s", name, rankName);
    LayoutSetTextBoxText(mCrystalLayout, "txt_listname01", buffer, nullptr);
    void* tex = nullptr;
    u8 element = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "atr_type", skillId);
    switch(element) {
        case cf::ELEMENT_NONE:
            tex = mArcResourceAccessor->GetResource(mArcResourceAccessor->RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
            break;
        case cf::ELEMENT_FIRE:
            tex = mArcResourceAccessor->GetResource(mArcResourceAccessor->RES_TYPE_TEXTURE, "mf10_cry00_crys01.tpl", nullptr);
            break;
        case cf::ELEMENT_WATER:
            tex = mArcResourceAccessor->GetResource(mArcResourceAccessor->RES_TYPE_TEXTURE, "mf10_cry00_crys02.tpl", nullptr);
            break;
        case cf::ELEMENT_ELECTRIC:
            tex = mArcResourceAccessor->GetResource(mArcResourceAccessor->RES_TYPE_TEXTURE, "mf10_cry00_crys03.tpl", nullptr);
            break;
        case cf::ELEMENT_ICE:
            tex = mArcResourceAccessor->GetResource(mArcResourceAccessor->RES_TYPE_TEXTURE, "mf10_cry00_crys04.tpl", nullptr);
            break;
        case cf::ELEMENT_WIND:
            tex = mArcResourceAccessor->GetResource(mArcResourceAccessor->RES_TYPE_TEXTURE, "mf10_cry00_crys05.tpl", nullptr);
            break;
        case cf::ELEMENT_EARTH:
            tex = mArcResourceAccessor->GetResource(mArcResourceAccessor->RES_TYPE_TEXTURE, "mf10_cry00_crys06.tpl", nullptr);
            break;
        default:
            break;
    }
    if(tex != nullptr) {
        PaneSetTexPaletteByName(mCrystalLayout, "pic_crs", (TPLPalette*)tex);
        PaneSetTexPaletteByName(mCrystalLayout, "pic_crs01", (TPLPalette*)tex);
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
        mIdle = true;
    }
}

void CMCEffCrystal::updateOut() {
    u32 traceDone = advanceAnimTransform(mTraceAnimOut, 1.0f);
    u32 crystalDone = advanceAnimTransform(mCrystalAnimOut, 1.0f);
    if(traceDone != 0 && crystalDone != 0) {
        mState = CMCEffCrystal::CRYSTAL_STATE_CLOSED;
        mIdle = true;
    }
}

void CMCEffCrystal::updateChange() {
    if(advanceAnimTransform(mCrystalAnimChange, 1.0f)) {
        mState = CMCEffCrystal::CRYSTAL_STATE_READY;
        mIdle = true;
    }
    if(mCrystalAnimChange->GetFrame() >= 5.0f) {
        char* name = BdatGetStrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", mSkillId);
        char* rankName = BdatGetStrByTableKey("MNU_item", "name", 0x1e - mRank);
        char buffer[0x20];
        sprintf(buffer, "%s%s", name, rankName);
        LayoutSetTextBoxText(mCrystalLayout, "txt_listname01", buffer, nullptr);
    }
}

void CMCEffCrystal::updateSpecial() {
    if(advanceAnimTransform(mCrystalAnimSpecial, 1.0f)) {
        mState = CMCEffCrystal::CRYSTAL_STATE_READY;
        mIdle = true;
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
CMCEffDivide::CMCEffDivide(nw4r::lyt::ArcResourceAccessor* pArcResourceAccessor)
    : CMCEffStart(pArcResourceAccessor) {}

CMCEffDivide::~CMCEffDivide() {}

void CMCEffDivide::init() {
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
CMCEffCylinder::CMCEffCylinder(nw4r::lyt::ArcResourceAccessor* pArcResourceAccessor)
    : mState(EFF_CYLINDER_CLOSED),
      mIdle(true),
      mArcResourceAccessor(pArcResourceAccessor),
      mLayout(nullptr),
      mAnimIn(nullptr),
      mAnimChange(nullptr),
      mAnimOut(nullptr),
      mLoaded(0) {}

CMCEffCylinder::~CMCEffCylinder() {}

void CMCEffCylinder::init() {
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

bool CMCEffCylinder::isFinished() {
    return mIdle;
}

void CMCEffCylinder::startIn() {
    if(mState == EFF_CYLINDER_CLOSED) {
        mState = EFF_CYLINDER_IN;
        bindInAnim();
        mAnimIn->SetFrame(0.0f);
        mIdle = false;
    }
}

void CMCEffCylinder::startOut() {
    if(mState == EFF_CYLINDER_OPEN) {
        mState = EFF_CYLINDER_OUT;
        bindOutAnim();
        mAnimOut->SetFrame(0.0f);
        mIdle = false;
    }
}

void CMCEffCylinder::startChange() {
    if(mState == EFF_CYLINDER_OPEN) {
        mState = EFF_CYLINDER_CHANGE;
        bindChangeAnim();
        mAnimChange->SetFrame(0.0f);
        mIdle = false;
    }
}

void CMCEffCylinder::setNumber(u8 number) {
    setLayoutTextBoxNumber(mLayout, "txt_num", number);
}

void CMCEffCylinder::updateIn() {
    if(advanceAnimTransform(mAnimIn, 1.0f)) {
        mState = EFF_CYLINDER_OPEN;
        mIdle = true;
    }
}

void CMCEffCylinder::updateOut() {
    if(advanceAnimTransform(mAnimOut, 1.0f)) {
        mState = EFF_CYLINDER_CLOSED;
        mIdle = true;
    }
}

void CMCEffCylinder::updateChange() {
    if(advanceAnimTransform(mAnimChange, 1.0f)) {
        mState = EFF_CYLINDER_OPEN;
        mIdle = true;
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
