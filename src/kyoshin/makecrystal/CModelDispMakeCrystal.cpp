#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/Award.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include <types.h>
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/menu/MenuSnd.hpp"

#include "kyoshin/makecrystal/CModelDispMakeCrystal.hpp"
#include "kyoshin/makecrystal/CMenuMakeCrystal.hpp"
#include "kyoshin/makecrystal/CMCGetItemBox.hpp"
#include "kyoshin/makecrystal/CMCCrystalParamTable.hpp"

#include "kyoshin/makecrystal/CMCEffStart.hpp"
#include "kyoshin/makecrystal/CMCCylinderGauge.hpp"
#include "kyoshin/makecrystal/CMCCrystalList.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/core/CPadManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CItemImpl.hpp"
#include "kyoshin/cf/CfPadData.hpp"

#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/math/CAttrTransform.hpp"
#include "monolib/scn/CScnItemCamera.hpp"

#include "monolib/work/CEventFile.hpp"

#include "kyoshin/action/CActParamAnim.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/menu/parts/CModelDispEquip.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

CMCColorRates sColorRates[8] = { // a row for each character
    {{0x19, 0x19, 0x32}}, {{0x50, 0x0A, 0x0A}},
    {{0x05, 0x5A, 0x05}}, {{0x3C, 0x0F, 0x19}},
    {{0x0F, 0x3C, 0x19}}, {{0x0A, 0x0A, 0x50}},
    {{0x0A, 0x50, 0x0A}}, {{0x05, 0x5A, 0x05}},
};

#include "kyoshin/cf/CMcaFile.hpp"
#include "kyoshin/cf/CfObjEnumList.hpp"
#include "kyoshin/menu/CMenuItem.hpp"

#include <cstdio>
#include "kyoshin/cf/CfGameFlag.hpp"

static CMCColorDraw sColorDraw;
// Place of the furnace.
static ml::CVec3 sFurnacePos(1.05f, -0.15f, -1.3f);
static ml::CVec3 sFurnaceRot(0.0f, ml::math::degToRad(-20.0f), 0.0f);

CModelDispMakeCrystal::CModelDispMakeCrystal(CScn* scene)
    : mScene(scene),
      mFireSchedule(nullptr),
      mFeverSchedule(nullptr),
      mEffFile(nullptr),
      mEffRes(nullptr),
      mpFurnaceModel(nullptr),
      mModelFile(nullptr),
      mModelData(nullptr),
      mArcFile(nullptr),
      mArcResAcc(nullptr),
      mState(MC_STATE_IDLE),
      mStep(MC_STEP_START),
      mTransparency(1.0f),
      mFadeDelay(0.0f),
      mIdle(true),
      mModelReady(1),
      mGauge(nullptr),
      mCrystalList(),
      mSupport(nullptr),
      mEffStart(nullptr),
      mEffUpRed(nullptr),
      mEffUpBlue(nullptr),
      mEffUpGreen(nullptr),
      mEffUpPrm(nullptr),
      mEffSuccess(nullptr),
      mEffFailure(nullptr),
      mEffCrystal(nullptr),
      mEffUpRank(nullptr),
      mEffDivide(nullptr),
      mEffCylinder(nullptr),
      mParamTable(nullptr),
      mListCursor(nullptr),
      mScrollBar(0),
      mSysWin(0),
      mWinCursor(nullptr),
      mItemBox(),
      mFeverCount(0) {
    mMadeCount = 0;
    mRow = 0;
    mTop = 0;
    mFinished = false;
    mPower = 0;
    mMinRounds = 0;
    mMaxRounds = 0;
    mRound = 0;
    mTimer = 0.0f;
    mExtraTurnUsed = 0;
    mResultSel = 0;
    mAgain = false;
    mFeverBonus = 0;
    mTornDown = 0;
    mSkipped = 0;

    // Model position and rotation of the two characters.
    ml::CVec3 positions[2] = {
        ml::CVec3(0.063f, -0.15f, -1.659f),
        ml::CVec3(2.037f, -0.15f, -0.941f),
    };
    ml::CVec3 rotations[2] = {
        ml::CVec3(0.0f, ml::math::degToRad(70.0f), 0.0f),
        ml::CVec3(0.0f, ml::math::degToRad(-110.0f), 0.0f),
    };

    for (u8 i = 0; i < 2; i++) {
        CMCMember* member = &mMembers[i];
        member->mpModel = nullptr;
        member->mpAnimItem = nullptr;
        for (u8 j = 0; j < 8; j++) {
            member->mResIds[j] = 0;
        }
        for (u8 j = 0; j < 6; j++) {
            member->mFiles[j] = CMCMemberFile();
        }
        member->mPartyIndex = -1;
        member->mPos = positions[i];
        member->mRot = rotations[i];
        member->mReady = 1;
    }

    mCrystalList = CMCCrystalList();

    mScrollBar = CScrollBar(0);

    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);

    mItemBox = CMCGetItemBox();
}

CMCMemberFile::CMCMemberFile() {
    mHandle = nullptr;
    mData = nullptr;
    mBorrowed = 0;
}

CMCMember::CMCMember()
{
}

CMCMember::~CMCMember()
{
}

CModelDispMakeCrystal::~CModelDispMakeCrystal() {}

void CModelDispMakeCrystal::LoadFiles() {
    mModelFile =
        CDeviceFile::readFile(
            mtl::MemManager::getHandleMEM2(), "obj/oj820002.chr", this, 0, 0);
    mEffFile =
        CDeviceFile::readFile(
            mtl::MemManager::getHandleMEM2(), "eff/rec/eu/eu01.rec", this, 0, 0);
    mArcFile =
        CDeviceFile::readFile(
            mtl::MemManager::getHandleMEM2(), "menu/jp/McData.arc", this, 0, 0);
    mCrystalList.loadFiles();
    mScrollBar.loadLayoutArc();
    mSysWin.loadSystemArc();
    mModelReady = 0;
    mStep = MC_STEP_START;
    mAgain = false;
    mTornDown = 0;
}

void CModelDispMakeCrystal::Update() {
    switch (mState) {
    case MC_STATE_IDLE:
        BuildModels();
        break;
    case MC_STATE_FADE_IN:
        TickFadeIn();
        break;
    case MC_STATE_RUN:
        StepRun();
        break;
    case MC_STATE_END:
        mState = MC_STATE_IDLE;
        mFinished = true;
        break;
    }
    mGauge.update();
    mCrystalList.update();
    mSupport.Update();
    mEffStart.update();
    mEffUpRed.update();
    mEffUpBlue.update();
    mEffUpGreen.update();
    mEffUpPrm.update();
    mEffSuccess.update();
    mEffFailure.update();
    mEffCrystal.update();
    mEffUpRank.update();
    mEffDivide.update();
    mEffCylinder.update();
    mListCursor.Update();
    mScrollBar.UpdateDispatch();
    mSysWin.dispatchPhase();
    mWinCursor.Update();
    mItemBox.update();
}

void CModelDispMakeCrystal::UnloadFiles() {
    CDeviceVI::waitForDrawDone();
    TeardownUI();
    mSysWin.termLayout();
    mWinCursor.cleanup();
    mItemBox.term();
    closeFileHandle(&mArcFile);
    releaseArcResourceAccessor(mArcResAcc);
    mArcResAcc = nullptr;
    mMemRegion.deleteRegion();
}

void CModelDispMakeCrystal::Draw(nw4r::lyt::DrawInfo* drawInfo) {
    mCrystalList.draw(drawInfo);
    mGauge.draw(drawInfo);
    mSupport.DrawLayout(drawInfo);
    mEffStart.draw(drawInfo);
    mEffUpRed.draw(drawInfo);
    mEffUpBlue.draw(drawInfo);
    mEffUpGreen.draw(drawInfo);
    mEffUpPrm.draw(drawInfo);
    mEffSuccess.draw(drawInfo);
    mEffFailure.draw(drawInfo);
    mEffCrystal.draw(drawInfo);
    mEffUpRank.draw(drawInfo);
    mEffDivide.draw(drawInfo);
    mEffCylinder.draw(drawInfo);
    mListCursor.DrawLayout(drawInfo);
    mScrollBar.draw(drawInfo);
    mItemBox.draw(drawInfo);
    mSysWin.drawLayout(drawInfo);
    mWinCursor.DrawLayout(drawInfo);
}

bool CModelDispMakeCrystal::isIdle() { return mIdle; }

bool CModelDispMakeCrystal::IsReady() {
    for (u8 i = 0; i < 2; i++) {
        if (mMembers[i].mReady == 0) return false;
    }
    if (mModelReady == 0) return false;
    if (mArcResAcc == nullptr) return false;
    if (!mCrystalList.isReady()) return false;
    if (!mScrollBar.isReady()) return false;
    if (!mSysWin.isReady()) return false;
    if (!mItemBox.isLoaded()) return false;
    return true;
}

bool CModelDispMakeCrystal::isEnded() { return mFinished; }

bool CModelDispMakeCrystal::isAgain() { return mAgain; }

void CModelDispMakeCrystal::Start() {
    if (mState) return;
    mState = MC_STATE_FADE_IN;
    mIdle = false;
    int charId = getPartyPcId(mMembers[0].mPartyIndex);
    if (charId == cf::CHARA_FIORA || charId == cf::CHARA_FIORA_MECHON) {
        mGauge.setLevel(3);
    } else {
        mGauge.setLevel(1);
    }
    mGauge.start();
    mCrystalList.open();
    CMCCrystalParamTable* entries = mParamTable;
    nw4r::math::VEC3 v;
    v.x = -86.0f;
    v.y = 72.0f;
    v.z = 0.0f;
    mScrollBar.setRootPaneTranslate(&v);
    mScrollBar.UpdateThumb(8, entries->mCount);
    mScrollBar.requestScrollIn();
    RefreshSkillList(0);
    // The colours are drawn by the rates of the second character.
    u8 second = mMembers[1].mPartyIndex;
    getPartyPcId(mMembers[0].mPartyIndex);
    int row = getPartyPcId(second) - 1;
    sColorDraw.mRates.c[0] = sColorRates[row].c[0];
    sColorDraw.mRates.c[1] = sColorRates[row].c[1];
    sColorDraw.mRates.c[2] = sColorRates[row].c[2];
    sColorDraw.mColor = 0;
    sColorDraw.mActive = 1;
    InitRounds();
}

// The models appear.
void CModelDispMakeCrystal::TickFadeIn() {
    f32 delay = (mFadeDelay += 1.0f);
    if (delay >= 5.0f) {
        f32 alpha = mTransparency - 0.2f;
        mTransparency = alpha;
        if (alpha < 0.0f) {
            mTransparency = 0.0f;
            mState = MC_STATE_RUN;
            mIdle = true;
            for (u8 i = 0; i < 8; i++) {
                mEffUpPrm.setTranslate(i, mCrystalList.getSlotPos(i));
            }
            playUISound(0x3d);
        }
        if (mpFurnaceModel) {
            mpFurnaceModel->setTransparency(mTransparency);
        }
        for (u8 i = 0; i < 2; i++) {
            CScnItemModel* model = mMembers[i].mpModel;
            if (model) {
                model->setTransparency(mTransparency);
            }
        }
    }
}

void CModelDispMakeCrystal::StepRun() {
    if (mModelReady == 0) {
        BuildModels();
    } else {
        for (u8 i = 0; i < 2; i++) {
            CMCMember* member = &mMembers[i];
            if (member->mpModel) {
                member->mAnim.tickAnimFrame();
            }
        }
    }
    // A button press skips the waits.
    CPad* pad = cf::CfGameManager::getCurrentPad();
    u32 skip;
    if (cf::CfGameManager::isClassicController(-1))
        skip = (pad->mTurboPressButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
    else
        skip = (pad->mTurboPressButtonFlags >> PAD_INPUT_CORE_A) & 1;
    if (skip) {
        mTimer = 50.0f;
        mSkipped = 1;
    }
    RunStep();
}

void CModelDispMakeCrystal::StepStart() {
    for (u8 i = 0; i < 2; i++) {
        CMCMember* member = &mMembers[i];
        if (member->mpModel) {
            member->playAnim(0x22);
        }
    }
    mEffStart.play();
    mStep = MC_STEP_START_EFFECT;
    PlayVoice(VOICE_CALL, getPartyPcId(mMembers[1].mPartyIndex));
}

void CModelDispMakeCrystal::StepStartEffect() {
    mTimer += 1.0f;
    if (mEffStart.isFinished()) {
        if (!(mTimer < 30.0f)) {
            mTimer = 0.0f;
            for (u8 i = 0; i < 2; i++) {
                CMCMember* member = &mMembers[i];
                if (member->mpModel) {
                    member->playAnim(0x21);
                }
            }
            mStep = MC_STEP_DRAW_COLOR;
            PlayVoice(VOICE_CALL, getPartyPcId(mMembers[0].mPartyIndex));
        }
    }
}

void CModelDispMakeCrystal::StepDrawColor() {
    mTimer += 1.0f;
    if (mTimer < 30.0f) return;
    mTimer = 0.0f;
    if (mMembers[1].mpModel) {
        mMembers[1].playAnim(0x23);
    }
    sColorDraw.draw();
    if (mFireSchedule) {
        switch (sColorDraw.mColor) {
        case CMCColorDraw::COLOR_ONE:
            if ((int)mFireSchedule->mChannel != 1) mFireSchedule->mChannel = 1;
            break;
        case CMCColorDraw::COLOR_ALL:
            if ((int)mFireSchedule->mChannel != 3) mFireSchedule->mChannel = 3;
            break;
        case CMCColorDraw::COLOR_GAUGE:
            if ((int)mFireSchedule->mChannel != 2) mFireSchedule->mChannel = 2;
            break;
        }
    }
    mStep = MC_STEP_SECOND_TURN;
    PlayVoice(VOICE_TURN, getPartyPcId(mMembers[1].mPartyIndex));
}

void CModelDispMakeCrystal::StepSecondTurn() {
    f32 timer = (mTimer += 1.0f);
    if (timer < 20.0f) return;
    CScnItemModel* model = mMembers[0].mpModel;
    mTimer = 0.0f;
    if (model) {
        mMembers[0].playAnim(0x24);
    }
    mStep = MC_STEP_ADD_POWER;
    PlayVoice(VOICE_TURN, getPartyPcId(mMembers[0].mPartyIndex));
}

// Raises the powers. Riki as the first member has a second turn. Then the next round, or by a small chance, a little
// better with Shulk first, a fever.
void CModelDispMakeCrystal::StepAddPower() {
    mTimer += 1.0f;
    if (mTimer < 20.0f) return;
    mTimer = 0.0f;
    RaisePowers();
    countPlayAward(AWARD_GEM_TURNS_1);
    countPlayAward(AWARD_GEM_TURNS_250);
    countPlayAward(AWARD_GEM_TURNS_500);
    if (mExtraTurnUsed == 0 && (getPartyPcId((u8)mMembers[0].mPartyIndex) & 0xFF) == cf::CHARA_RIKI) {
        mExtraTurnUsed = 1;
        return;
    }
    mExtraTurnUsed = 0;
    u8 place = mMembers[0].mPartyIndex;
    mStep = MC_STEP_NEXT_ROUND;
    int charId = (getPartyPcId(place));
    u8 chance = 0;
    if (charId == cf::CHARA_SHULK) chance = 1;
    s32 random = ml::MTRand::getInstance()->rand31();
    int quotient = random / 128;
    if ((s8)(random - quotient * 128) > (int)(chance + mFeverBonus)) return;
    mStep = MC_STEP_FEVER;
    playUISound(0x96);
    EffectRoot* effects = &gEffectSystem;
    if (effects != nullptr) {
        if (mFeverSchedule != nullptr) {
            mFeverSchedule->Retire();
        }
        CSchedule* schedule = effects->addSchedReq(mEffRes, mScene, 1, 1, 1);
        mFeverSchedule = schedule;
        if (schedule != nullptr) {
            schedule->AttachChild(this);
            if (mpFurnaceModel != nullptr) {
                mFeverSchedule->mAct = mpFurnaceModel->getEffectAct();
            }
        }
    }
    for (u8 i = 0; i < 2; i++) {
        CMCMember* member = &mMembers[i];
        if (member->mpModel) {
            member->playAnim(0x25);
        }
    }
    countPlayAward(AWARD_GEM_FEVERS_1);
    countPlayAward(AWARD_GEM_FEVERS_3);
    PlayVoice(VOICE_FEVER, 0);
}

void CModelDispMakeCrystal::StepFever() {
    f32 timer = (mTimer += 1.0f);
    if (timer < 20.0f) return;
    mTimer = 0.0f;
    mFeverCount++;
    sColorDraw.mStreak++;
    RaisePowers();
    if (mFeverCount >= 0xa) {
        mStep = MC_STEP_NEXT_ROUND;
        mFeverCount = 0;
        if (mFeverSchedule) mFeverSchedule->mChannel = 1;
        for (u8 i = 0; i < 2; i++) {
            CMCMember* member = &mMembers[i];
            if (member->mpModel) {
                member->playAnim(0x21);
            }
        }
    } else if (mFeverCount >= 3) {
        s8 rem = (s8)ml::MTRand::getInstance()->rand(10);
        if (rem < 3) {
            mStep = MC_STEP_NEXT_ROUND;
            mFeverCount = 0;
            if (mFeverSchedule) mFeverSchedule->mChannel = 1;
            for (u8 i = 0; i < 2; i++) {
                CMCMember* member = &mMembers[i];
                if (member->mpModel) {
                    member->playAnim(0x21);
                }
            }
        }
    }
}

void CModelDispMakeCrystal::StepNextRound() {
    f32 timer = (mTimer += 1.0f);
    if (timer < 20.0f) return;
    mTimer = 0.0f;
    u8 round = mRound + 1;
    int last = 0;
    mRound = round;
    if (round >= mMaxRounds) {
        last = 1;
    } else if (round >= mMinRounds) {
        // One time in five there is no further round.
        if ((s8)((int)ml::MTRand::getInstance()->rand31() % 5) == 0) last = 1;
    }
    if (last == 0) {
        // A round costs 20 to 30, twice that for Riki.
        s8 cost = (s8)((int)ml::MTRand::getInstance()->rand31() % 11);
        cost += 0x14;
        int charId = getPartyPcId(mMembers[0].mPartyIndex);
        if (charId == cf::CHARA_RIKI) cost = (s8)((s8)cost * 2);
        s16 power = mPower - (s8)cost;
        mPower = power;
        if (power > 0) {
            mStep = MC_STEP_SUPPORT;
            return;
        }
    }
    mStep = MC_STEP_JUDGE;
    RefreshSkillList(0);
    mCrystalList.playBlIn();
    if (mFireSchedule) {
        mFireSchedule->mChannel = 7;
    }
    playUISound(0x3f);
}

// One of the other party members may help: the better it gets on with the second character, the more often.
void CModelDispMakeCrystal::StepSupport()
{
    mTimer = 30.0f;
    if ((u8)getPartyCount() > 2) {
        u8 charId = (u8)getPartyPcId((u8)mMembers[1].mPartyIndex);
        for (u8 i = 0; i < 7; i++) {
            int helperId = mHelpers[i];
            if (helperId <= 0) continue;
            u16 chance = LookupRelateValue(charId, helperId);
            chance *= 0.01f;
            if ((s8)ml::MTRand::getInstance()->rand(100) >= chance) continue;
            // One to three skills gain 10 to 20 each; a member helps only once.
            mTimer = 0.0f;
            s8 pick;
            s8 num = ml::MTRand::getInstance()->rand(3);
            num += 1;
            CMCCrystalParamTable* entries = mParamTable;
            s8 picks[3] = {-1, -1, -1};
            s16 adds[3] = {-1, -1, -1};
            u8 count = entries->mCount;
            for (u8 j = 0; j < num; j++) {
                pick = ml::MTRand::getInstance()->rand(count);
                s8 delta = ml::MTRand::getInstance()->rand(11);
                delta += 10;
                bool found = false;
                for (u8 k = 0; k < num; k++) {
                    if (picks[k] == pick) {
                        adds[k] += delta;
                        found = true;
                    }
                }
                if (!found) {
                    picks[j] = pick;
                    adds[j] = delta;
                }
            }
            for (u8 m = 0; m < num; m++) {
                if (picks[m] != -1) {
                    entries->setSlotValue(picks[m], entries->getSlot(picks[m]).mValue + adds[m], adds[m]);
                }
            }
            ShowGains();
            RefreshSkillList(0);
            mSupport.SetFace(mHelpers[i]);
            mSupport.Play();
            countPlayAward(AWARD_GEM_HELPS_1);
            countPlayAward(AWARD_GEM_HELPS_5);
            playUISound(0x8e);
            PlayVoice(VOICE_HELP, mHelpers[i]);
            mHelpers[i] = 0;
            break;
        }
    }
    mStep = MC_STEP_DRAW_COLOR;
}

void CMCCrystalParamTable::setSlotValue(u16 idx, u16 value, u16 added)
{
    CMCCrystalBoxParam& slot = getSlot(idx);
    slot.mValue = value;
    slot.mAdded = added;
    slot.mRaised = 1;
}

void CModelDispMakeCrystal::StepJudge() {
    if (!mCrystalList.isIdle()) return;
    u16 percent = mParamTable->mSlots[0].mValue;
    if (percent >= 100) {
        // 100 percent makes a gem, 200 percent has its own voice line.
        mStep = MC_STEP_SUCCESS;
        mEffSuccess.startIn();
        for (u8 i = 0; i < 2; i++) {
            CMCMember* member = &mMembers[i];
            if (member->mpModel) member->playAnim(0x26);
        }
        playUISound(0x91);
        if (percent >= 200) {
            PlayVoice(VOICE_GREAT_SUCCESS, 0);
        } else {
            PlayVoice(VOICE_SUCCESS, 0);
        }
    } else {
        mStep = MC_STEP_FAILURE;
        mEffFailure.play();
        for (u8 i = 0; i < 2; i++) {
            CMCMember* member = &mMembers[i];
            if (member->mpModel) member->playAnim(0x27);
        }
        playUISound(0xb2);
    }
}

void CModelDispMakeCrystal::StepSuccess() {
    if (mEffSuccess.isFinished()) {
        mStep = MC_STEP_LIST_DROP;
        mCrystalList.playDrop();
    }
}

void CModelDispMakeCrystal::StepFailure() {
    mTimer += 1.0f;
    if (mEffFailure.isFinished()) {
        mTimer = 0.0f;
        mStep = MC_STEP_SUCCESS_OUT;
        mEffSuccess.startOut();
    }
}

void CModelDispMakeCrystal::StepListDrop() {
    if (mCrystalList.isIdle()) {
        if (50.0f == mTimer) {
            mStep = MC_STEP_CRYSTAL_OUT;
        } else {
            mStep = MC_STEP_CRYSTAL_IN;
            mEffCrystal.setCrystalInfo(
                mParamTable->mSlots[0].mSkillId, mParamTable->mRank);
            mEffCrystal.startIn();
            playUISound(0x8c);
        }
    }
}

void CModelDispMakeCrystal::StepCrystalIn() {
    if (mEffCrystal.isFinished()) {
        if (mParamTable->mSlots[0].mValue >= 0xc8) {
            mStep = MC_STEP_RANK_UP;
            mEffCrystal.startChange();
            mEffUpRank.play();
            for (u8 i = 0; i < 2; i++) {
                CMCMember* member = &mMembers[i];
                if (member->mpModel) {
                    member->playAnim(0x22);
                }
            }
            playUISound(0x8d);
            PlayVoice(VOICE_RANK_UP, 0);
        } else {
            mStep = MC_STEP_CRYSTAL_OUT;
            mEffCrystal.setTraceVisible(0);
            mEffCrystal.startOut();
            playUISound(0x8c);
        }
    }
}

void CModelDispMakeCrystal::StepRankUp() {
    if (!mEffUpRank.isFinished()) return;
    f32 timer = (mTimer += 1.0f);
    if (timer < 30.0f) return;
    mTimer = 0.0f;
    u16 percent = mParamTable->mSlots[0].mValue;
    if (percent >= 300) {
        mStep = MC_STEP_DIVIDE;
        mEffDivide.play();
        mEffCrystal.startSpecial();
        for (u8 i = 0; i < 2; i++) {
            CMCMember* member = &mMembers[i];
            if (member->mpModel) {
                member->playAnim(0x22);
            }
        }
        playUISound(0x8d);
        PlayVoice(VOICE_RANK_UP, 0);
    } else {
        mStep = MC_STEP_CRYSTAL_OUT;
        mEffCrystal.setTraceVisible(0);
        mEffCrystal.startOut();
    }
}

void CModelDispMakeCrystal::StepDivide() {
    if (mEffDivide.isFinished()) {
        mTimer = 0.0f;
        mStep = MC_STEP_CRYSTAL_OUT;
        mEffCrystal.setTraceVisible(1);
        mEffCrystal.startOut();
    }
}

void CModelDispMakeCrystal::StepCrystalOut() {
    if (mEffCrystal.isFinished()) {
        MakeGem();
        u16 percent = mParamTable->mSlots[0].mValue;
        if (percent >= 100) {
            mStep = MC_STEP_LIST_DROP;
            mCrystalList.playDrop();
        } else {
            mTimer = 0.0f;
            mStep = MC_STEP_SUCCESS_OUT;
            mEffSuccess.startOut();
        }
    }
}

void CModelDispMakeCrystal::StepSuccessOut() {
    if (mEffSuccess.isFinished()) {
        if (mParamTable->mCount) {
            mStep = MC_STEP_CYLINDER_IN;
            mEffCylinder.setNumber(mGauge.getLevel());
            mGauge.startOut();
            mEffCylinder.startIn();
        } else {
            mStep = MC_STEP_CYLINDER_OUT;
            mGauge.startOut();
        }
    }
}

void CModelDispMakeCrystal::StepCylinderIn() {
    if (!mEffCylinder.isFinished() ||
        !mGauge.isIdle()) {
        return;
    }
    mStep = MC_STEP_CYLINDER_INPUT;
    mListCursor.SetVisible(1);
    nw4r::math::VEC3 pos = mCrystalList.getSlotPos(mRow);
    mListCursor.setRootPaneTranslate(&pos);
    mCrystalList.finishBlIn();
}

// The cursor of the skill list: which skill is kept in a cylinder.
void CModelDispMakeCrystal::StepCylinderInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 up;
    u32 down;
    u32 detail;
    u32 confirm;
    u32 cancel;
    u32 pageDown;
    u32 pageUp;
    if (cf::CfGameManager::isClassicController(-1)) {
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
        pageUp = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_B) & 1;
        detail = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_PLUS) & 1;
        pageDown = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
    } else {
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
        pageUp = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_B) & 1;
        detail = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_PLUS) & 1;
        pageDown = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
    }

    if (confirm) {
        if (mSysWin.isOpened()) {
            if (mSysWin.isIdle()) {
                mSysWin.close();
                mListCursor.SetVisible(1);
            }
        } else {
            mStep = MC_STEP_CYLINDER_USE;
            mEffCylinder.startChange();
            playUISound(3);
        }
    } else if (cancel) {
        if (mSysWin.isOpened()) {
            if (mSysWin.isIdle()) {
                mSysWin.close();
                mListCursor.SetVisible(1);
            }
        }
    } else if (up) {
        // One row back; from the first row to the last one.
        if (!mSysWin.isOpened()) {
            u8 count = mParamTable->mCount;
            mRow--;
            if (mRow < 0) {
                mRow = 0;
                mTop--;
                if (mTop < 0) {
                    if (count >= 8) {
                        mRow = 7;
                        mTop = count - 8;
                    } else {
                        mRow = count - 1;
                        mTop = 0;
                        if (mRow < 0) {
                            mRow = 0;
                        }
                    }
                }
            }
            nw4r::math::VEC3 pos = mCrystalList.getSlotPos(mRow);
            mListCursor.setRootPaneTranslate(&pos);
            RefreshSkillList(1);
            mScrollBar.PlaceThumb(mTop);
            playUISound(1);
        }
    } else if (down) {
        // One row on; from the last row to the first one.
        if (!mSysWin.isOpened()) {
            u8 count = mParamTable->mCount;
            if (count >= 8) {
                mRow++;
                if (mRow >= 8) {
                    mRow = 7;
                    mTop++;
                    if (mTop > count - 8) {
                        mRow = 0;
                        mTop = 0;
                    }
                }
            } else {
                mRow++;
                if (mRow >= count) {
                    mRow = 0;
                    mTop = 0;
                }
            }
            nw4r::math::VEC3 pos = mCrystalList.getSlotPos(mRow);
            mListCursor.setRootPaneTranslate(&pos);
            RefreshSkillList(1);
            mScrollBar.PlaceThumb(mTop);
            playUISound(1);
        }
    } else if (pageUp) {
        // One page back.
        if (!mSysWin.isOpened()) {
            if (mParamTable->mCount >= 8) {
                mTop -= 8;
                if (mTop < 0) {
                    mRow = mTop + 7;
                    mTop = 0;
                    if (mRow < 0) {
                        mRow = 0;
                    }
                }
            } else {
                mRow = 0;
                mTop = 0;
            }
            nw4r::math::VEC3 pos = mCrystalList.getSlotPos(mRow);
            mListCursor.setRootPaneTranslate(&pos);
            RefreshSkillList(1);
            mScrollBar.PlaceThumb(mTop);
            playUISound(1);
        }
    } else if (pageDown) {
        // One page on.
        if (!mSysWin.isOpened()) {
            u8 count = mParamTable->mCount;
            if (count >= 8) {
                mTop += 8;
                if (mTop > count - 8) {
                    mRow = mTop - (count - 8);
                    mTop = count - 8;
                    if (mRow >= 8) {
                        mRow = 7;
                    }
                }
            } else {
                mRow = count - 1;
                mTop = 0;
                if (mRow < 0) {
                    mRow = 0;
                }
            }
            nw4r::math::VEC3 pos = mCrystalList.getSlotPos(mRow);
            mListCursor.setRootPaneTranslate(&pos);
            RefreshSkillList(1);
            mScrollBar.PlaceThumb(mTop);
            playUISound(1);
        }
    } else if (detail) {
        if (mSysWin.isOpened()) {
            if (mSysWin.isIdle()) {
                mSysWin.close();
                mListCursor.SetVisible(1);
            }
        } else {
            s32 idx = mRow + mTop;
            u16 skillId = mParamTable->mSlots[(u16)idx].mSkillId;
            char* help = BdatGetStrByTableKey("MNU_skill", "help", skillId);
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            mSysWin.setTexts(help, nullptr);
            mSysWin.setButtonHelp(1);
            mSysWin.open();
            mListCursor.SetVisible(0);
        }
    }
}

void CModelDispMakeCrystal::StepCylinderUse() {
    if (!mEffCylinder.isFinished()) return;
    mGauge.decrementLevel();
    u8 level = mGauge.getLevel();
    mEffCylinder.setNumber(level);
    CMCCrystalParamTable* entries = mParamTable;
    CItemData item;
    (&item)->initMadeCrystal(1);
    (item.getImpl())->setup(&item);
    (item.getImpl())->setCylinder(&item, 1);
    (&item)->setRank(entries->mRank);
    for (u8 i = 0; i < 4; i++) {
        (item.getImpl())->setSlotSkill(&item, i, 0);
        (item.getImpl())->setSlotSkillValue(&item, i, 0);
    }
    (item.getImpl())->setSlotSkill(&item, 0, entries->mSlots[(u16)(mRow + mTop)].mSkillId);
    (item.getImpl())->setSlotSkillValue(&item, 0, entries->mSlots[(u16)(mRow + mTop)].mValue);
    mMadeItems[mMadeCount++] = item;
    entries->clearSlot((u16)(mRow + mTop));
    entries->refreshCount();
    mRow = 0;
    mTop = 0;
    nw4r::math::VEC3 pos = mCrystalList.getSlotPos(0);
    mListCursor.setRootPaneTranslate(&pos);
    RefreshSkillList(1);
    mScrollBar.UpdateThumb(8, entries->mCount);
    mScrollBar.PlaceThumb((u16)mTop);
    playUISound(0xb1);
    if (entries->mCount != 0 &&
        mGauge.getLevel() != 0) {
        mStep = MC_STEP_CYLINDER_INPUT;
    } else {
        mStep = MC_STEP_CYLINDER_OUT;
        mEffCylinder.startOut();
    }
}

void CMCCrystalParamTable::clearSlot(u16 idx)
{
    mSlots[idx] = CMCCrystalBoxParam();
}

void CMCCrystalParamTable::refreshCount()
{
    sortSlots();
    for (u8 i = 0; i < 0x20; i++) {
        if (mSlots[i].mSkillId == 0) {
            mCount = i;
            break;
        }
    }
}

void CMCCrystalParamTable::sortSlots()
{
    for (u8 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u8 j = 0; j < mCount - 1 - i; j++) {
            CMCCrystalBoxParam& a = getSlot(j);
            CMCCrystalBoxParam& b = getSlot(j + 1);
            if (a.mValue < b.mValue) {
                CMCCrystalBoxParam t(a);
                a = CMCCrystalBoxParam(b);
                b = CMCCrystalBoxParam(t);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
    for (u8 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u8 j = 0; j < mCount - 1 - i; j++) {
            CMCCrystalBoxParam& a = getSlot(j);
            CMCCrystalBoxParam& b = getSlot(j + 1);
            if (a.mRaised < b.mRaised) {
                CMCCrystalBoxParam t(a);
                a = CMCCrystalBoxParam(b);
                b = CMCCrystalBoxParam(t);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
    for (u8 m = 0; m < mCount; m++) {
        mSlots[m].mRaised = 0;
    }
}

void CModelDispMakeCrystal::StepCylinderOut() {
    if (mEffCylinder.isFinished()) {
        mStep = MC_STEP_FADE_OUT;
        mCrystalList.playBlOut();
    }
}

// The models disappear, then the skill list closes.
void CModelDispMakeCrystal::StepFadeOut() {
    f32 transparency = (mTransparency += 0.2f);
    if (transparency > 1.0f) {
        mTransparency = 1.0f;
        mState = MC_STATE_IDLE;
        mIdle = true;
        mFinished = true;
    }
    if (mpFurnaceModel) {
        mpFurnaceModel->setTransparency(mTransparency);
    }
    for (u8 i = 0; i < 2; i++) {
        CScnItemModel* model = mMembers[i].mpModel;
        if (model) {
            model->setTransparency(mTransparency);
        }
    }
    if (!(mTransparency < 1.0f)) {
        if (mCrystalList.isIdle()) {
            mStep = MC_STEP_LIST_OUT;
            mCrystalList.close();
            mScrollBar.requestScrollOut();
            mListCursor.SetVisible(0);
        }
    }
}

// Then the box with the crystals, or the one with the gems when no crystal was made.
void CModelDispMakeCrystal::StepListOut() {
    if (mCrystalList.isIdle() == 0) return;
    TeardownUI();
    int found = 0;
    for (u8 i = 0; i < mMadeCount; i++) {
        CItemData* item = &mMadeItems[i];
        if (item && item->mWord.mKind == ITEM_KIND_CRYSTAL) {
            found = 1;
            break;
        }
    }
    if (found) {
        mStep = MC_STEP_CRYSTAL_BOX_IN;
        mItemBox.open(ITEM_KIND_CRYSTAL, mMadeItems, mMadeCount);
    } else {
        mStep = MC_STEP_GEM_BOX_IN;
        mItemBox.open(ITEM_KIND_GEM, mMadeItems, mMadeCount);
    }
}

void CModelDispMakeCrystal::StepCrystalBoxInput()
{
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int decide, cancel, up, down, left, right, detail;
    // The bit positions differ between Classic Controller and Wiimote/Nunchuk.
    if (cf::CfGameManager::isClassicController(-1)) {
        decide = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_B) & 1;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN)) != 0;
        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        right = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        detail = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_PLUS) & 1;
    } else {
        decide = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_B) & 1;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN)) != 0;
        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        right = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        detail = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_PLUS) & 1;
    }

    if (decide) {
        if (mItemBox.isInInfo()) {
            mItemBox.closeSysWin();
        } else {
            switch ((u8)mItemBox.checkTakeAll()) {
            case 1:
                mStep = MC_STEP_CRYSTAL_BOX_OUT;
                mItemBox.takeAll();
                mItemBox.close();
                playUISound(3);
                break;
            case 2: {
                mStep = MC_STEP_CRYSTAL_BOX_ASK_IN;
                mResultSel = 0;
                char* message = BdatGetStrByTableKey("MNU_sysmes", "name", 2);
                char* yes = BdatGetStrByTableKey("MNU_sysmes", "name", 4);
                char* no = BdatGetStrByTableKey("MNU_sysmes", "name", 5);
                mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
                mSysWin.setTexts(message, nullptr);
                mSysWin.setAnswers(yes, no);
                mSysWin.setButtonHelp(0);
                mSysWin.open();
                mItemBox.setButtonCursorVisible(0);
                playUISound(5);
                break;
            }
            }
        }
    } else if (cancel) {
        mItemBox.cancel();
    } else if (up) {
        mItemBox.moveUp();
    } else if (down) {
        mItemBox.moveDown();
    } else if (left) {
        mItemBox.moveLeft();
    } else if (right) {
        mItemBox.moveRight();
    } else if (detail) {
        mItemBox.inspect();
    }
}

// The box with the gems comes next, if there are any.
void CModelDispMakeCrystal::StepCrystalBoxOut()
{
    if (!mItemBox.isSettled()) return;
    u8 count = mMadeCount;
    int found = 0;
    for (u8 i = 0; i < count; i++) {
        CItemData* item = &mMadeItems[i];
        if (item && item->mWord.mKind == ITEM_KIND_GEM) {
            found = 1;
            break;
        }
    }
    if (found) {
        mStep = MC_STEP_GEM_BOX_IN;
        mItemBox.open(ITEM_KIND_GEM, mMadeItems, mMadeCount);
    } else {
        mStep = MC_STEP_AGAIN_OPEN;
    }
}

void CModelDispMakeCrystal::StepCrystalBoxAskIn() {
    if (!mSysWin.isIdle()) return;
    mStep = MC_STEP_CRYSTAL_BOX_ASK_INPUT;
    mWinCursor.SetVisible(1);
    nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mResultSel);
    mWinCursor.setRootPaneTranslate(&pos);
}

void CModelDispMakeCrystal::StepCrystalBoxAskInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    // The bit positions differ between Classic Controller and Wiimote/Nunchuk.
    u32 decide, cancel, up, down;
    if (cf::CfGameManager::isClassicController(-1)) {
        u32 pressed = pad->mPad.mPressedButtonFlags;
        u32 turbo = pad->mTurboPressButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((turbo & PAD_INPUT_FLAG_LSTICK_DOWN) | (turbo & PAD_INPUT_FLAG_DOWN)) != 0;
        decide = (pressed >> PAD_INPUT_CLASSIC_A) & 1;
        cancel = (pressed >> PAD_INPUT_CLASSIC_B) & 1;
    } else {
        u32 pressed = pad->mPad.mPressedButtonFlags;
        u32 turbo = pad->mTurboPressButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((turbo & PAD_INPUT_FLAG_LSTICK_DOWN) | (turbo & PAD_INPUT_FLAG_DOWN)) != 0;
        decide = (pressed >> PAD_INPUT_CORE_A) & 1;
        cancel = (pressed >> PAD_INPUT_CORE_B) & 1;
    }

    if (decide) {
        mStep = MC_STEP_CRYSTAL_BOX_ASK_OUT;
        mWinCursor.SetVisible(0);
        mSysWin.close();
        playUISound(3);
    } else if (cancel) {
        mStep = MC_STEP_CRYSTAL_BOX_ASK_OUT;
        mResultSel = 1;
        mWinCursor.SetVisible(0);
        mSysWin.close();
        playUISound(6);
    } else if (up) {
        // The other answer.
        u8 choice = mResultSel - 1;
        mResultSel = choice;
        if ((s8)choice < 0) mResultSel = 1;
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mResultSel);
        mWinCursor.setRootPaneTranslate(&pos);
        playUISound(1);
    } else if (down) {
        // The other answer.
        u8 choice = mResultSel + 1;
        mResultSel = choice;
        if ((s8)choice > 1) mResultSel = 0;
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mResultSel);
        mWinCursor.setRootPaneTranslate(&pos);
        playUISound(1);
    }
}

void CModelDispMakeCrystal::StepCrystalBoxAskOut() {
    if (mSysWin.isIdle()) {
        if ((s8)mResultSel == 0) {
            mStep = MC_STEP_CRYSTAL_BOX_MENU;
            cf::CCharVoiceMan::flushAll();
            MenuSndManager::stopAll();
            CTaskGame::stopVoice();
            CUICfManager::createItemMenu(ITEM_KIND_CRYSTAL, mScene, 0x0);
        } else {
            mStep = MC_STEP_CRYSTAL_BOX_OUT;
            mItemBox.close();
        }
    }
}

void CModelDispMakeCrystal::StepCrystalBoxMenu() {
    if (!CMenuItem::isCreated()) {
        mStep = MC_STEP_CRYSTAL_BOX_INPUT;
        mItemBox.setButtonCursorVisible(1);
    }
}

void CModelDispMakeCrystal::StepGemBoxInput()
{
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int decide, cancel, up, down, left, right, detail;
    // The bit positions differ between Classic Controller and Wiimote/Nunchuk.
    if (cf::CfGameManager::isClassicController(-1)) {
        decide = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_B) & 1;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN)) != 0;
        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        right = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        detail = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_PLUS) & 1;
    } else {
        decide = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_B) & 1;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN)) != 0;
        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        right = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        detail = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_PLUS) & 1;
    }

    if (decide) {
        if (mItemBox.isInInfo()) {
            mItemBox.closeSysWin();
        } else {
            switch ((u8)mItemBox.checkTakeAll()) {
            case 1:
                mStep = MC_STEP_GEM_BOX_OUT;
                mItemBox.takeAll();
                mItemBox.close();
                playUISound(3);
                break;
            case 2: {
                mStep = MC_STEP_GEM_BOX_ASK_IN;
                mResultSel = 0;
                char* message = BdatGetStrByTableKey("MNU_sysmes", "name", 2);
                char* yes = BdatGetStrByTableKey("MNU_sysmes", "name", 4);
                char* no = BdatGetStrByTableKey("MNU_sysmes", "name", 5);
                mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
                mSysWin.setTexts(message, nullptr);
                mSysWin.setAnswers(yes, no);
                mSysWin.setButtonHelp(0);
                mSysWin.open();
                mItemBox.setButtonCursorVisible(0);
                playUISound(5);
                break;
            }
            }
        }
    } else if (cancel) {
        mItemBox.cancel();
    } else if (up) {
        mItemBox.moveUp();
    } else if (down) {
        mItemBox.moveDown();
    } else if (left) {
        mItemBox.moveLeft();
    } else if (right) {
        mItemBox.moveRight();
    } else if (detail) {
        mItemBox.inspect();
    }
}

void CModelDispMakeCrystal::StepGemBoxAskIn() {
    if (!mSysWin.isIdle()) return;
    mStep = MC_STEP_GEM_BOX_ASK_INPUT;
    mWinCursor.SetVisible(1);
    nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mResultSel);
    mWinCursor.setRootPaneTranslate(&pos);
}

void CModelDispMakeCrystal::StepGemBoxAskInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 decide, cancel, up, down;
    if (cf::CfGameManager::isClassicController(-1)) {
        u32 pressed = pad->mPad.mPressedButtonFlags;
        u32 turbo = pad->mTurboPressButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((turbo & PAD_INPUT_FLAG_LSTICK_DOWN) | (turbo & PAD_INPUT_FLAG_DOWN)) != 0;
        decide = (pressed >> PAD_INPUT_CLASSIC_A) & 1;
        cancel = (pressed >> PAD_INPUT_CLASSIC_B) & 1;
    } else {
        u32 pressed = pad->mPad.mPressedButtonFlags;
        u32 turbo = pad->mTurboPressButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((turbo & PAD_INPUT_FLAG_LSTICK_DOWN) | (turbo & PAD_INPUT_FLAG_DOWN)) != 0;
        decide = (pressed >> PAD_INPUT_CORE_A) & 1;
        cancel = (pressed >> PAD_INPUT_CORE_B) & 1;
    }

    if (decide) {
        mStep = MC_STEP_GEM_BOX_ASK_OUT;
        mWinCursor.SetVisible(0);
        mSysWin.close();
        playUISound(3);
    } else if (cancel) {
        mStep = MC_STEP_GEM_BOX_ASK_OUT;
        mResultSel = 1;
        mWinCursor.SetVisible(0);
        mSysWin.close();
        playUISound(6);
    } else if (up) {
        u8 choice = mResultSel - 1;
        mResultSel = choice;
        if ((s8)choice < 0) mResultSel = 1;
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mResultSel);
        mWinCursor.setRootPaneTranslate(&pos);
        playUISound(1);
    } else if (down) {
        u8 choice = mResultSel + 1;
        mResultSel = choice;
        if ((s8)choice > 1) mResultSel = 0;
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mResultSel);
        mWinCursor.setRootPaneTranslate(&pos);
        playUISound(1);
    }
}

void CModelDispMakeCrystal::StepGemBoxAskOut() {
    if (mSysWin.isIdle()) {
        if ((s8)mResultSel == 0) {
            mStep = MC_STEP_GEM_BOX_MENU;
            cf::CCharVoiceMan::flushAll();
            MenuSndManager::stopAll();
            CTaskGame::stopVoice();
            CUICfManager::createItemMenu(ITEM_KIND_GEM, mScene, 0x0);
        } else {
            mStep = MC_STEP_GEM_BOX_OUT;
            mItemBox.close();
        }
    }
}

void CModelDispMakeCrystal::StepGemBoxMenu() {
    if (!CMenuItem::isCreated()) {
        mStep = MC_STEP_GEM_BOX_INPUT;
        mItemBox.setButtonCursorVisible(1);
    }
}

void CModelDispMakeCrystal::StepAgainOpen() {
    mStep = MC_STEP_AGAIN_IN;
    mResultSel = 0x0;
    char* message = BdatGetStrByTableKey("MNU_crystal", "info", 0x3d);
    char* yes = BdatGetStrByTableKey("MNU_crystal", "info", 0x3e);
    char* no = BdatGetStrByTableKey("MNU_crystal", "info", 0x3f);
    mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
    mSysWin.setTexts(message, nullptr);
    mSysWin.setAnswers(yes, no);
    mSysWin.setButtonHelp(0);
    mSysWin.open();
}

void CModelDispMakeCrystal::StepAgainIn() {
    if (!mSysWin.isIdle()) return;
    mStep = MC_STEP_AGAIN_INPUT;
    mWinCursor.SetVisible(1);
    nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mResultSel);
    mWinCursor.setRootPaneTranslate(&pos);
}

void CModelDispMakeCrystal::StepAgainInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 confirm;
    u32 cancel;
    u32 up;
    u32 down;
    if (cf::CfGameManager::isClassicController(-1)) {
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_B) & 1;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
    } else {
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_B) & 1;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
    }

    if (confirm) {
        mStep = MC_STEP_AGAIN_OUT;
        mWinCursor.SetVisible(0);
        mSysWin.close();
        playUISound(3);
    } else if (cancel) {
        mStep = MC_STEP_AGAIN_OUT;
        mResultSel = 1;
        mWinCursor.SetVisible(0);
        mSysWin.close();
        playUISound(6);
    } else if (up) {
        mResultSel--;
        if (mResultSel < 0) {
            mResultSel = 1;
        }
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mResultSel);
        mWinCursor.setRootPaneTranslate(&pos);
        playUISound(1);
    } else if (down) {
        mResultSel++;
        if (mResultSel > 1) {
            mResultSel = 0;
        }
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mResultSel);
        mWinCursor.setRootPaneTranslate(&pos);
        playUISound(1);
    }
}

void CModelDispMakeCrystal::StepAgainOut() {
    if (mSysWin.isIdle()) {
        mState = MC_STATE_END;
        if (mResultSel == 0) {
            mAgain = true;
        }
    }
}

void CModelDispMakeCrystal::ReleaseMember(CMCMember* member) {
    CDeviceVI::waitForDrawDone();
    if (member->mpModel == nullptr) return;
    member->mAnim.releaseAnimObj(member->mpAnimItem);
    member->mAnim.initAnimState();
    CScn::releaseItem(member->mpAnimItem);
    CScn::releaseItem(member->mpModel);
    member->mpModel = nullptr;
    // Borrowed files belong to the loaded resources and are not freed.
    for (u8 i = 0; i < 6; i++) {
        if (member->mFiles[i].mBorrowed) {
            member->mFiles[i].mData = nullptr;
            member->mFiles[i].mBorrowed = 0;
        } else if (member->mFiles[i].mData != nullptr) {
            mtl::MemManager::deallocate(member->mFiles[i].mData);
            member->mFiles[i].mData = nullptr;
        }
    }
    member->mPartyIndex = -1;
}

void CModelDispMakeCrystal::RefreshSkillList(u8 keepHeat) {
    CMCCrystalParamTable* entries = mParamTable;
    if (entries == nullptr) return;
    entries->sortSlots();
    mCrystalList.clearSlots(keepHeat);
    u8 count = entries->mCount;
    // The eight rows from mTop on.
    for (u8 i = 0; i < 8; i++) {
        int idx = (int)i + (s8)mTop;
        if (idx >= count) return;
        u16 value = entries->mSlots[(u16)idx].mValue;
        u8 heat = entries->mSlots[(u16)idx].mHeat;
        u16 skillId = entries->mSlots[(u16)idx].mSkillId;
        mCrystalList.setSlot(i, skillId, value);
        if (keepHeat == 0) {
            mCrystalList.showHeat(i, value, heat);
        }
        switch (heat) {
        case 0:
            if (value >= 200) {
                entries->mSlots[(u16)((int)i + (s8)mTop)].mHeat = 1;
            }
            break;
        case 1:
            if (value >= 300) {
                entries->mSlots[(u16)((int)i + (s8)mTop)].mHeat = 2;
            }
            break;
        }
    }
}

// The affinity of the two gives the power and by it the least and most rounds; the others of the party can help.
void CModelDispMakeCrystal::InitRounds() {
    cf::CActorParamSkillTable* table;
    int mainPcId = getPartyPcId(mMembers[0].mPartyIndex);
    int partnerPcId = getPartyPcId(mMembers[1].mPartyIndex);
    mPower = (s16)(0.04f * LookupRelateValue(mainPcId, partnerPcId) + 100.0f);
    mRound = 0;
    mTimer = 0.0f;
    mMinRounds = mPower / 30;
    mMaxRounds = mPower / 20;
    for (u8 k = 0; k < 7; k++) {
        if (k >= getPartyCount()) {
            mHelpers[k] = 0;
        } else {
            mHelpers[k] = getPartyPcId(k);
        }
    }
    mHelpers[mMembers[0].mPartyIndex] = 0;
    mHelpers[mMembers[1].mPartyIndex] = 0;
    mFeverBonus = 0;
    table = &cf::CtrlObjectParamWork::getCharEntry(mainPcId)->mSkillTable;
    if (table->TestBit(cf::SKILL_CRYSTAL_FEVER_UP)) mFeverBonus += table->SumValues(cf::SKILL_CRYSTAL_FEVER_UP);
    table = &cf::CtrlObjectParamWork::getCharEntry(partnerPcId)->mSkillTable;
    if (table->TestBit(cf::SKILL_CRYSTAL_FEVER_UP)) mFeverBonus += table->SumValues(cf::SKILL_CRYSTAL_FEVER_UP);
}

void CModelDispMakeCrystal::RunStep() {
    switch (mStep) {
    case MC_STEP_START: StepStart(); break;
    case MC_STEP_START_EFFECT: StepStartEffect(); break;
    case MC_STEP_DRAW_COLOR: StepDrawColor(); break;
    case MC_STEP_SECOND_TURN: StepSecondTurn(); break;
    case MC_STEP_ADD_POWER: StepAddPower(); break;
    case MC_STEP_FEVER: StepFever(); break;
    case MC_STEP_NEXT_ROUND: StepNextRound(); break;
    case MC_STEP_SUPPORT: StepSupport(); break;
    case MC_STEP_JUDGE: StepJudge(); break;
    case MC_STEP_SUCCESS: StepSuccess(); break;
    case MC_STEP_FAILURE: StepFailure(); break;
    case MC_STEP_LIST_DROP: StepListDrop(); break;
    case MC_STEP_CRYSTAL_IN: StepCrystalIn(); break;
    case MC_STEP_RANK_UP: StepRankUp(); break;
    case MC_STEP_DIVIDE: StepDivide(); break;
    case MC_STEP_CRYSTAL_OUT: StepCrystalOut(); break;
    case MC_STEP_SUCCESS_OUT: StepSuccessOut(); break;
    case MC_STEP_CYLINDER_IN: StepCylinderIn(); break;
    case MC_STEP_CYLINDER_INPUT: StepCylinderInput(); break;
    case MC_STEP_CYLINDER_USE: StepCylinderUse(); break;
    case MC_STEP_CYLINDER_OUT: StepCylinderOut(); break;
    case MC_STEP_FADE_OUT: StepFadeOut(); break;
    case MC_STEP_LIST_OUT: StepListOut(); break;
    case MC_STEP_CRYSTAL_BOX_IN:
        if (mItemBox.isSettled()) mStep = MC_STEP_CRYSTAL_BOX_INPUT;
        break;
    case MC_STEP_CRYSTAL_BOX_INPUT: StepCrystalBoxInput(); break;
    case MC_STEP_CRYSTAL_BOX_OUT: StepCrystalBoxOut(); break;
    case MC_STEP_CRYSTAL_BOX_ASK_IN: StepCrystalBoxAskIn(); break;
    case MC_STEP_CRYSTAL_BOX_ASK_INPUT: StepCrystalBoxAskInput(); break;
    case MC_STEP_CRYSTAL_BOX_ASK_OUT: StepCrystalBoxAskOut(); break;
    case MC_STEP_CRYSTAL_BOX_MENU: StepCrystalBoxMenu(); break;
    case MC_STEP_GEM_BOX_IN:
        if (mItemBox.isSettled()) mStep = MC_STEP_GEM_BOX_INPUT;
        break;
    case MC_STEP_GEM_BOX_INPUT: StepGemBoxInput(); break;
    case MC_STEP_GEM_BOX_OUT:
        if (mItemBox.isSettled()) mStep = MC_STEP_AGAIN_OPEN;
        break;
    case MC_STEP_GEM_BOX_ASK_IN: StepGemBoxAskIn(); break;
    case MC_STEP_GEM_BOX_ASK_INPUT: StepGemBoxAskInput(); break;
    case MC_STEP_GEM_BOX_ASK_OUT: StepGemBoxAskOut(); break;
    case MC_STEP_GEM_BOX_MENU: StepGemBoxMenu(); break;
    case MC_STEP_AGAIN_OPEN: StepAgainOpen(); break;
    case MC_STEP_AGAIN_IN: StepAgainIn(); break;
    case MC_STEP_AGAIN_INPUT: StepAgainInput(); break;
    case MC_STEP_AGAIN_OUT: StepAgainOut(); break;
    }
}

// Shows what each crystal gained this time.
void CModelDispMakeCrystal::ShowGains()
{
    u8 slot = 0;
    CMCCrystalParamTable* entries = mParamTable;
    u8 entryCount = entries->mCount;
    u8 i = 0;
    while (i < entryCount) {
        CMCCrystalBoxParam* e = &entries->mSlots[i];
        if (e->mRaised != 0) {
            mEffUpPrm.setNumber(slot++, e->mAdded);
        }
        i++;
    }
    mEffUpPrm.activateSlots(slot);
}

// Raises the powers after a draw: of one crystal, of all of them, or the gauge.
void CModelDispMakeCrystal::RaisePowers() {
    switch (sColorDraw.mColor) {
    case CMCColorDraw::COLOR_ONE: {
        // One crystal gains 3 to 10; Reyn adds 1 to 5, Dunban gives the streak and one instead.
        CMCCrystalParamTable* entries = mParamTable;
        s8 slot = ml::MTRand::getInstance()->rand(entries->mCount);
        s8 gain = ml::MTRand::getInstance()->rand(8);
        gain += 3;
        int charId = getPartyPcId(mMembers[0].mPartyIndex);
        if (charId == cf::CHARA_REYN) {
            s8 bonus = (s8)ml::MTRand::getInstance()->rand(5) + 1;
            gain += bonus;
        } else if (charId == cf::CHARA_DUNBAN) {
            gain = sColorDraw.mStreak + 1;
        }
        entries->setSlotValue(slot, entries->getSlot(slot).mValue + gain, gain);
        mEffUpRed.play();
        ShowGains();
        RefreshSkillList(0);
        playUISound(0x8d);
        break;
    }
    case CMCColorDraw::COLOR_ALL: {
        // All crystals gain 1 to 5; Melia adds 1 to 5, Dunban gives the streak and one instead.
        CMCCrystalParamTable* entries = mParamTable;
        u8 count = entries->mCount;
        for (u8 i = 0; i < count; i++) {
            ml::MTRand::getInstance()->rand(count);
            s8 gain = ml::MTRand::getInstance()->rand(5);
            gain += 1;
            int charId = getPartyPcId(mMembers[0].mPartyIndex);
            if (charId == cf::CHARA_MELIA) {
                s8 bonus = (s8)ml::MTRand::getInstance()->rand(5) + 1;
                gain += bonus;
            } else if (charId == cf::CHARA_DUNBAN) {
                gain = sColorDraw.mStreak + 1;
            }
            entries->setSlotValue(i, entries->getSlot(i).mValue + gain, gain);
        }
        mEffUpBlue.play();
        ShowGains();
        RefreshSkillList(0);
        playUISound(0x8c);
        break;
    }
    case CMCColorDraw::COLOR_GAUGE: {
        // The gauge rises, further with Sharla.
        int charId = getPartyPcId(mMembers[0].mPartyIndex);
        if (charId == cf::CHARA_SHARLA) {
            mGauge.addFillValue(
                25.0f);
        } else {
            mGauge.addFillValue(
                0.0f);
        }
        mEffUpGreen.play();
        playUISound(0xb0);
        break;
    }
    }
    PlayVoice(VOICE_POWER_UP, 0);
}

// name-guess
static inline f32 scaleValue(f32 value, f32 scale) {
    return value * scale;
}

// Makes a gem of the first skill, two of them from 300 percent on, and takes the skill off the table.
void CModelDispMakeCrystal::MakeGem()
{
    u16 percent;
    CMCCrystalParamTable* entries = mParamTable;
    if (entries == nullptr) return;
    u16 skillId = entries->mSlots[0].mSkillId;
    percent = entries->mSlots[0].mValue;
    u8 rank;
    u8 itemRank = entries->mRank;
    BdatHeader* skillTable;
    BdatHeader* itemTable = ::cf::CfBdat::spItmItemListFileData;
    // The gem's row in the item table: the last one of its kind.
    u16 itemRow = CBdat::getMaxRow(itemTable) - 1;
    while (itemRow != 0) {
        if (getBdatStringColumnValue(itemTable, "itemType", itemRow).h == ITEM_KIND_GEM) break;
        itemRow--;
    }
    if (percent >= 200) itemRank = itemRank + 1;
    CItemData item;
    rank = itemRank < 1 ? 1 : itemRank > 6 ? 6 : itemRank;
    item.initGem(itemRow, skillId, rank);
    item.getImpl()->setSkillId(&item, skillId);
    skillTable = ::cf::CfBdat::spBtlSkillListFileData;
    u8 lower = 0;
    u8 upper = 0;
    switch (rank) {
    case 1:
        lower = BdatGetU8Direct(skillTable, "lower_E", skillId);
        upper = BdatGetU8Direct(skillTable, "upper_E", skillId);
        break;
    case 2:
        lower = BdatGetU8Direct(skillTable, "lower_D", skillId);
        upper = BdatGetU8Direct(skillTable, "upper_D", skillId);
        break;
    case 3:
        lower = BdatGetU8Direct(skillTable, "lower_C", skillId);
        upper = BdatGetU8Direct(skillTable, "upper_C", skillId);
        break;
    case 4:
        lower = BdatGetU8Direct(skillTable, "lower_B", skillId);
        upper = BdatGetU8Direct(skillTable, "upper_B", skillId);
        break;
    case 5:
        lower = BdatGetU8Direct(skillTable, "lower_A", skillId);
        upper = BdatGetU8Direct(skillTable, "upper_A", skillId);
        break;
    case 6:
        lower = BdatGetU8Direct(skillTable, "lower_S", skillId);
        upper = BdatGetU8Direct(skillTable, "upper_S", skillId);
        break;
    }
    u8 copies = 1;
    u8 value;
    if (percent >= 300) {
        value = upper;
        copies = 2;
    } else {
        u8 range = upper - lower;
        u16 hundreds = scaleValue(percent, 0.01f);
        u16 rest = percent - (int)scaleValue(hundreds, 100.0f);
        range *= scaleValue(rest, 0.01f);
        value = range + lower;
    }
    item.getImpl()->setSkillValue(&item, value);
    for (u8 i = 0; i < copies; i++) {
        mMadeItems[mMadeCount++] = item;
    }
    entries->clearSlot(0);
    entries->refreshCount();
    RefreshSkillList(0);
    mScrollBar.UpdateThumb(8, entries->mCount);
    mCrystalList.resetDrop();
}

void CModelDispMakeCrystal::TeardownUI() {
    if (mTornDown == 0) {
        CDeviceVI::waitForDrawDone();
        closeFileHandle(&mEffFile);
        closeFileHandle(&mModelFile);
        EffectRoot* effects = &gEffectSystem;
        if (effects != nullptr) {
            if (mFireSchedule != nullptr) {
                mFireSchedule->Retire();
            }
            if (mFeverSchedule != nullptr) {
                mFeverSchedule->Retire();
            }
            if (mEffRes != nullptr) {
                effects->releaseRes(mEffRes);
            }
        }
        mFireSchedule = nullptr;
        mFeverSchedule = nullptr;
        if (mEffRes != nullptr) {
            mtl::MemManager::deallocate(mEffRes);
            mEffRes = nullptr;
        }
        if (mpFurnaceModel != nullptr) {
            CScn::releaseItem(mpFurnaceModel);
            mpFurnaceModel = nullptr;
        }
        if (mModelData != nullptr) {
            mtl::MemManager::deallocate(mModelData);
            mModelData = nullptr;
        }
        for (u8 i = 0; i < 2; i++) {
            CMCMember* member = &mMembers[i];
            for (u8 j = 0; j < 6; j++) {
                closeFileHandle(&member->mFiles[j].mHandle);
            }
        }
        for (u8 i = 0; i < 2; i++) {
            ReleaseMember(&mMembers[i]);
        }
        mGauge.destroy();
        mCrystalList.term();
        mSupport.Unload();
        mEffStart.destroy();
        mEffUpRed.destroy();
        mEffUpBlue.destroy();
        mEffUpGreen.destroy();
        mEffUpPrm.destroy();
        mEffSuccess.destroy();
        mEffFailure.destroy();
        mEffCrystal.destroy();
        mEffUpRank.destroy();
        mEffDivide.destroy();
        mEffCylinder.destroy();
        mListCursor.cleanup();
        mScrollBar.Teardown();
        mTornDown = 1;
    }
}

// One of the voice lines for the event, spoken by the speaker or by one of the two at random. Skipping a wait skips the line.
void CModelDispMakeCrystal::PlayVoice(int event, u8 speaker)
{
    if (mSkipped != 0) {
        mSkipped = 0;
        return;
    }
    u8 charId = 0;
    u16 voiceId = 0;
    switch (event) {
    case VOICE_CALL:
        charId = speaker;
        voiceId = 0xe1f;
        break;
    case VOICE_TURN:
        charId = speaker;
        voiceId = (s8)ml::MTRand::getInstance()->rand(2) != 0 ? 0xe11 : 0xe12;
        break;
    case VOICE_POWER_UP:
        charId = getPartyPcId((u8)mMembers[(s8)ml::MTRand::getInstance()->rand(2)].mPartyIndex);
        voiceId = (s8)ml::MTRand::getInstance()->rand(2) != 0 ? 0xe13 : 0xe14;
        break;
    case VOICE_FEVER:
        charId = getPartyPcId((u8)mMembers[(s8)ml::MTRand::getInstance()->rand(2)].mPartyIndex);
        voiceId = (s8)ml::MTRand::getInstance()->rand(2) != 0 ? 0xe19 : 0xe1a;
        break;
    case VOICE_HELP:
        charId = speaker;
        voiceId = (s8)ml::MTRand::getInstance()->rand(2) != 0 ? 0xe17 : 0xe18;
        break;
    case VOICE_SUCCESS:
        charId = getPartyPcId((u8)mMembers[(s8)ml::MTRand::getInstance()->rand(2)].mPartyIndex);
        voiceId = (s8)ml::MTRand::getInstance()->rand(2) != 0 ? 0xe1b : 0xe1c;
        break;
    case VOICE_GREAT_SUCCESS:
        charId = getPartyPcId((u8)mMembers[(s8)ml::MTRand::getInstance()->rand(2)].mPartyIndex);
        voiceId = (s8)ml::MTRand::getInstance()->rand(2) != 0 ? 0xe1d : 0xe1e;
        break;
    case VOICE_RANK_UP:
        charId = getPartyPcId((u8)mMembers[(s8)ml::MTRand::getInstance()->rand(2)].mPartyIndex);
        voiceId = (s8)ml::MTRand::getInstance()->rand(2) != 0 ? 0xe15 : 0xe16;
        break;
    }
    CTaskGame::playVoice(charId, voiceId, 1.0f, (u32)mtl::MemManager::getHandleMEM2(), 2, 1);
}

void CModelDispMakeCrystal::BuildModels() {
    // Once the files are there: the furnace with its fire effect.
    if (mModelReady == 0 &&
        mModelFile == nullptr &&
        mEffFile == nullptr &&
        mModelData != nullptr &&
        mEffRes != nullptr &&
        mpFurnaceModel == nullptr &&
        mFireSchedule == nullptr) {
        mpFurnaceModel =
            mScene->loadModel(mModelData, -1, 1);
        mpFurnaceModel->setLeafFlag4000(1);
        mpFurnaceModel->setDynamicsRestart(1);
        mpFurnaceModel->setTransparency(
            mTransparency);
        mpFurnaceModel->getTransform()->mPos = sFurnacePos;
        mpFurnaceModel->getTransform()->mRot = sFurnaceRot;
        EffectRoot* effects = &gEffectSystem;
        if (effects != nullptr) {
            CSchedule* schedule = effects->addSchedReq(mEffRes, mScene, 0, 1, 1);
            mFireSchedule = schedule;
            if (schedule != nullptr) {
                schedule->AttachChild(this);
                mFireSchedule->mAct = mpFurnaceModel->getEffectAct();
            }
        }
        mModelReady = 1;
    }

    // The two characters: party places 0 to 2 are on the field and share its model, the others are loaded.
    for (u8 i = 0; i < 2; i++) {
        CMCMember* member = &mMembers[i];
        if (member->mReady == 0) {
            if (member->mPartyIndex >= 0) {
                if (member->mPartyIndex < 3) {
                    BuildFieldMember(member);
                } else {
                    BuildReserveMember(member);
                }
            }
        }
    }
}

// The model of a character that is on the field.
void CModelDispMakeCrystal::BuildFieldMember(CMCMember* member) {
    u32 filters[3] = { cf::CfObjEnumList::ENUM_LEADER, cf::CfObjEnumList::ENUM_MEMBER_2, cf::CfObjEnumList::ENUM_MEMBER_3 };
    CfEnumListHolder holder;

    // The character of this party place on the field.
    holder.get()->startEnumObjects(filters[member->mPartyIndex], 0);
    if (holder.get()->mObjList.mCount == 0) {
        ReleaseMember(member);
        return;
    }

    cf::CfObject* object = holder.get()->getEntryAt(0)->object;
    if (object == nullptr) {
        ReleaseMember(member);
        return;
    }

    cf::CfObjectPc* actor = getCfObjectPc(object);
    int ready = actor != nullptr ? 1 : 0;
    nw4r::g3d::ResFileData* modelData = nullptr;
    if (actor != nullptr) {
        modelData = actor->mModelData;
        if (modelData == nullptr) ready = 0;
        if (!actor->isReady()) ready = 0;
        if (member->mFiles[5].mData == nullptr) {
            if (member->mFiles[5].mHandle == nullptr) {
                // Its animation file. Fiora uses the one of her Mechon body.
                int pcId = actor->mDataIndex;
                if (pcId == cf::CHARA_FIORA) pcId = cf::CHARA_FIORA_MECHON;
                char buf[0x20];
                sprintf(buf, "/chr/jp/pc/mu%02d%02d%02d.mca", pcId, 0, 10);
                member->mFiles[5].mHandle = CDeviceFile::readFile(
                    mtl::MemManager::getHandleMEM2(), buf, this, 0, 0);
            }
            ready = 0;
        }
    }

    if (member->mpModel == nullptr && ready != 0) {
        member->mpModel = mScene->loadModel(modelData, -1, 1);
        member->mResIds[1] =
            (actor->getResId(1) >> 10) & 0x3ff;
        s16 entryIndex = actor->getResEntryIndex();
        ResInfoEntry* params = cf::CfRes::tryGetPcEntry(entryIndex, 0);
        // The other parts of its equipment.
        for (u8 idx = 2; idx <= 5; idx++) {
            if (actor->getResId(idx) != 0) {
                nw4r::g3d::ResFileData* partData = (nw4r::g3d::ResFileData*)params[idx].mInfo->getResourceBase(&params[idx], actor->mDataIndex);
                member->mpModel->attachModel(partData);
                member->mResIds[idx] =
                    (actor->getResId(idx) >> 10) & 0x3ff;
            }
        }
        ActParamStream* mca = static_cast<ActParamStream*>(member->mFiles[5].mData);
        member->mpAnimItem = initMcaFile(mScene, mca, "ANM");
        member->mAnim.initAnimState();
        member->mAnim.attachAnimObj(member->mpModel, member->mpAnimItem, mca);
        member->mAnim.mFlags.set(CActParamAnim::ANIM_NO_TURN | CActParamAnim::ANIM_NO_GRAVITY | CActParamAnim::ANIM_PLACED_BY_OWNER);
        setActParamParent(&member->mAnim, this);
        member->mpModel->getTransform()->mPos = member->mPos;
        member->mpModel->getTransform()->mRot = member->mRot;
        member->mpModel->setTransparency(mTransparency);
        member->mpModel->setFixedLight(3, 0);
        member->playAnim(0x21);
        member->mReady = 1;
    } else if (member->mpModel != nullptr && ready == 0) {
        ReleaseMember(member);
    }

}

// The model of a character that is not on the field, from the files of its equipment.
void CModelDispMakeCrystal::BuildReserveMember(CMCMember* member) {
    if (member->mpModel != nullptr) return;
    cf::CtrlObjectParamWork::getSlots();
    int pcId = getPartyPcId(member->mPartyIndex);
    if (pcId == 0) return;
    cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(pcId);
    member->mResIds[1] = cf::CfBdat::getPcPartsRes(pcId, (s16)(u16)data->mItemRows[cf::CtrlObjectParamEquipStats::SLOT_HEAD], 1, 0);
    member->mResIds[2] = cf::CfBdat::getPcPartsRes(pcId, (s16)(u16)data->mItemRows[cf::CtrlObjectParamEquipStats::SLOT_BODY], 2, 0);
    member->mResIds[3] = cf::CfBdat::getPcPartsRes(pcId, (s16)(u16)data->mItemRows[cf::CtrlObjectParamEquipStats::SLOT_ARM], 3, 0);
    member->mResIds[4] = cf::CfBdat::getPcPartsRes(pcId, (s16)(u16)data->mItemRows[cf::CtrlObjectParamEquipStats::SLOT_WAIST], 4, 0);
    member->mResIds[5] = cf::CfBdat::getPcPartsRes(pcId, (s16)(u16)data->mItemRows[cf::CtrlObjectParamEquipStats::SLOT_LEGG], 5, 0);

    // The five equipment models, borrowed from the loaded resources.
    int allLoaded = 1;
    for (u32 i = 1, j = 0; i <= 5; i++, j++) {
        if (member->mResIds[i] != 0) {
            ml::FixStr<64> path;
            if (formatToken(path, member->mResIds[i], 1, 1) != 0) {
                CMCMemberFile* slot = &member->mFiles[j];
                if (slot->mData == nullptr) {
                    allLoaded = 0;
                    if (cf::CfRes::arePcFilesRead()) {
                        slot->mBorrowed = 1;
                        int outTag;
                        slot->mData = cf::CfRes::tryGetResData(member->mResIds[i], &outTag);
                        if (outTag == -1) {
                            cf::CfGameManager::requestCharResources(pcId, false);
                        }
                    }
                }
            }
        }
    }

    // Its animation file; without it there is no model yet.
    if (member->mFiles[5].mData == nullptr) {
        if (member->mFiles[5].mHandle == nullptr) {
            if (pcId == cf::CHARA_FIORA) pcId = cf::CHARA_FIORA_MECHON;
            char buf[0x20];
            sprintf(buf, "/chr/jp/pc/mu%02d%02d%02d.mca", pcId, 0, 10);
            member->mFiles[5].mHandle = CDeviceFile::readFile(
                mtl::MemManager::getHandleMEM2(), buf, this, 0, 0);
        }
        allLoaded = 0;
    }
    if (allLoaded) {
        member->mpModel = mScene->loadModel(static_cast<nw4r::g3d::ResFileData*>(member->mFiles[0].mData), -1, 1);
        member->mpModel->setLeafFlag4000(1);
        member->mpModel->setDynamicsRestart(1);
        if (member->mpModel == nullptr) return;
        member->mpModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(member->mFiles[1].mData));
        member->mpModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(member->mFiles[2].mData));
        member->mpModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(member->mFiles[3].mData));
        member->mpModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(member->mFiles[4].mData));
        ActParamStream* motionData = static_cast<ActParamStream*>(member->mFiles[5].mData);
        member->mpAnimItem = initMcaFile(
            mScene, motionData,
            "ANM");
        member->mAnim.initAnimState();
        member->mAnim.attachAnimObj(member->mpModel, member->mpAnimItem, motionData);
        member->mAnim.mFlags.set(CActParamAnim::ANIM_NO_TURN | CActParamAnim::ANIM_NO_GRAVITY | CActParamAnim::ANIM_PLACED_BY_OWNER);
        setActParamParent(&member->mAnim, this);
        member->mpModel->getTransform()->mPos = member->mPos;
        member->mpModel->getTransform()->mRot = member->mRot;
        member->mpModel->setTransparency(
            mTransparency);
        member->mpModel->setFixedLight(3, 0);
        member->playAnim(0x21);
        member->mReady = 1;
    }
}

bool CModelDispMakeCrystal::OnFileEvent(CEventFile* ev)
{
    if (mModelFile == ev->mFileHandle) {
        mModelData = reinterpret_cast<nw4r::g3d::ResFileData*>(mModelFile->getData());
        mModelFile = nullptr;
        return true;
    }
    if (mEffFile == ev->mFileHandle) {
        mEffRes = reinterpret_cast<SchedResData*>(mEffFile->getData());
        if (&gEffectSystem != nullptr) (&gEffectSystem)->loadRes(mEffRes);
        mEffFile = nullptr;
        return true;
    }
    if (mArcFile == ev->mFileHandle) {
        mMemRegion.createRegion((int)mtl::MemManager::getHandleMEM2(), 0x2f000,
            "CModelDispMakeCrystal", 0);
        CLayoutRegionScope guard(&mMemRegion);
        u8* fileData = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(
            fileData, "arc");
        mGauge = CMCCylinderGauge(mArcResAcc);
        mGauge.init();
        mSupport = CMCCrystalSupport(mArcResAcc);
        mSupport.BuildLayout();
        mEffStart = CMCEffStart(mArcResAcc);
        mEffStart.init();
        mEffUpRed = CMCEffUpRed(mArcResAcc);
        mEffUpRed.init();
        mEffUpBlue = CMCEffUpBlue(mArcResAcc);
        mEffUpBlue.init();
        mEffUpGreen = CMCEffUpGreen(mArcResAcc);
        mEffUpGreen.init();
        mEffUpPrm = CMCEffUpPrm(mArcResAcc);
        mEffUpPrm.init();
        mEffSuccess = CMCEffSuccess(mArcResAcc);
        mEffSuccess.init();
        mEffFailure = CMCEffFailure(mArcResAcc);
        mEffFailure.init();
        mEffCrystal = CMCEffCrystal(mArcResAcc);
        mEffCrystal.init();
        mEffUpRank = CMCEffUpRank(mArcResAcc);
        mEffUpRank.init();
        mEffDivide = CMCEffDivide(mArcResAcc);
        mEffDivide.init();
        mEffCylinder = CMCEffCylinder(mArcResAcc);
        mEffCylinder.init();
        mListCursor = CCur18(CUICfManager::getArcResourceAccessor());
        mListCursor.initLayout();
        mWinCursor = CCur18(CUICfManager::getArcResourceAccessor());
        mWinCursor.initLayout();
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    // A file of one of the two characters.
    const CEventFile* file = ev;
    for (u8 i = 0; i < 2; i++) {
        CMCMember* member = &mMembers[i];
        for (u8 j = 0; j < 6; j++) {
            CMCMemberFile* e = &member->mFiles[j];
            if (e->mHandle == file->mFileHandle) {
                e->mData = e->mHandle->getData();
                e->mHandle = nullptr;
                return true;
            }
        }
    }
    return false;
}

void CModelDispMakeCrystal::SetMembers(int partyIndexA, int partyIndexB) {
    mItemBox.loadFiles();
    // The same camera as CModelDisp::init.
    CScnItemCamera* camera = mScene->findCamera(-1);
    camera->pointAt(ml::CVec3(0.0f, 1.5f, 5.0f), ml::CVec3(0.0f, 1.0f, 0.0f), 0.0f);
    for (u8 j = 0; j < 2; j++) {
        CMCMember* member = &mMembers[j];
        for (u8 i = 0; i < 6; i++) {
            closeFileHandle(&member->mFiles[i].mHandle);
        }
    }
    for (u8 k = 0; k < 2; k++) {
        ReleaseMember(&mMembers[k]);
    }
    mMembers[0].mPartyIndex = partyIndexA;
    mMembers[1].mPartyIndex = partyIndexB;
    mMembers[0].mReady = 0;
    mMembers[1].mReady = 0;
    getPartyPcId(partyIndexA);
    getPartyPcId(partyIndexB);
    setGameFlag(FLAG_AWARD_COUNT + 125, 0);
    setGameFlag(FLAG_AWARD_COUNT + 127, 0);
}

void CModelDispMakeCrystal::setParamTable(CMCCrystalParamTable* table) { mParamTable = table; }

int CModelDispMakeCrystal::GetKeyHelpId() {
    if (mSysWin.isOpened()) return 0;
    if (mStep == MC_STEP_CYLINDER_INPUT || mStep == MC_STEP_CYLINDER_USE) return 0x38;
    if (mStep == MC_STEP_CRYSTAL_BOX_INPUT || mStep == MC_STEP_GEM_BOX_INPUT)
        return mItemBox.getKeyHelpId();
    return (mStep < MC_STEP_CYLINDER_INPUT) ? 0x3b : 0;
}

void CModelDispMakeCrystal::OnScheduleDelete(CSchedule* pSchedule) {
    if (pSchedule == mFireSchedule) {
        mFireSchedule->DetachChild(this);
        mFireSchedule = nullptr;
    } else if (pSchedule == mFeverSchedule) {
        mFeverSchedule->DetachChild(this);
        mFeverSchedule = nullptr;
    }
}
