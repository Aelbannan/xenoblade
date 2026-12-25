#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include <types.h>
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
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
#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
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
#include "kyoshin/menu/parts/CModelDispEquipClass.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

CMCryColorRow sCrystalColorTable[8] = { // name-guess: 8 rows of per-character crystal-draw colors indexed by collected-flag byte
    {{0x19, 0x19, 0x32}}, {{0x50, 0x0A, 0x0A}},
    {{0x05, 0x5A, 0x05}}, {{0x3C, 0x0F, 0x19}},
    {{0x0F, 0x3C, 0x19}}, {{0x0A, 0x0A, 0x50}},
    {{0x0A, 0x50, 0x0A}}, {{0x05, 0x5A, 0x05}},
};

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/CMcaFile.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/menu/CMenuItem.hpp"

#include <cstdio>
namespace cf { class CfObjectMove; }
#include "kyoshin/cf/CfGameFlag.hpp"

static CMCCrystalProb sCrystalProbState;
// Pose of the crystal model on its item model (set in RebuildSubStruct).
static ml::CVec3 sCrystalLeafVecA(1.05f, -0.15f, -1.3f);
static ml::CVec3 sCrystalLeafVecB(0.0f, ml::math::degToRad(-20.0f), 0.0f);

struct CMCStep {
    u32 _pad0 : 12;
    u32 type : 4;
    u32 _pad16 : 16;
};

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
      mAlpha(1.0f),
      mFadeDelay(0.0f),
      mIdle(1),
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
      mEntries(nullptr),
      mListCursor(nullptr),
      mScrollBar(0),
      mSysWin(0),
      mWinCursor(nullptr),
      mItemBox(),
      mCrystalNum(0) {
    mStepCount = 0;
    mRow = 0;
    mPage = 0;
    mFinished = 0;
    mPower = 0;
    mMinRounds = 0;
    mMaxRounds = 0;
    mRound = 0;
    mTimer = 0.0f;
    mExtraTurnUsed = 0;
    mResultSel = 0;
    mAgain = 0;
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
        CMCrystalDispSub* sb = &mSlots[i];
        sb->mpModel = nullptr;
        sb->mpAnimItem = nullptr;
        for (u8 j = 0; j < 8; j++) {
            sb->mCrystalVals[j] = 0;
        }
        for (u8 j = 0; j < 6; j++) {
            sb->mSubBufs[j] = CMCrySubBuf();
        }
        sb->mPartyIndex = -1;
        sb->mPos = positions[i];
        sb->mRot = rotations[i];
        sb->mReady = 1;
    }

    mCrystalList = CMCCrystalList();

    mScrollBar = CScrollBar(0);

    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);

    mItemBox = CMCGetItemBox();
}

CMCrySubBuf::CMCrySubBuf() {
    mHandle = nullptr;
    mData = nullptr;
    mBorrowed = 0;
}

CMCrystalDispSub::CMCrystalDispSub()
{
}

CMCrystalDispSub::~CMCrystalDispSub()
{
}

CModelDispMakeCrystal::~CModelDispMakeCrystal() {}

void CModelDispMakeCrystal::InitFiles() {
    mModelFile =
        CDeviceFile::readFile(
            mtl::MemManager::getHandleMEM2(), "obj/oj820002.chr", this, 0, 0);
    mEffFile =
        CDeviceFile::readFile(
            mtl::MemManager::getHandleMEM2(), "eff/rec/eu/eu01.rec", this, 0, 0);
    mArcFile =
        CDeviceFile::readFile(
            mtl::MemManager::getHandleMEM2(), "menu/jp/McData.arc", this, 0, 0);
    mCrystalList.crystalListLoadFiles();
    mScrollBar.loadLayoutArc();
    mSysWin.loadSystemArc();
    mModelReady = 0;
    mStep = MC_STEP_START;
    mAgain = 0;
    mTornDown = 0;
}

void CModelDispMakeCrystal::TickAll() {
    switch (mState) {
    case MC_STATE_IDLE:
        SetupDispBuffers();
        break;
    case MC_STATE_FADE_OUT:
        TickFadeOut();
        break;
    case MC_STATE_RUN:
        StepRun();
        break;
    case MC_STATE_END:
        mState = MC_STATE_IDLE;
        mFinished = 1;
        break;
    }
    mGauge.update();
    mCrystalList.crystalListDispatch();
    mSupport.TickAnim();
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

void CModelDispMakeCrystal::CleanupFiles() {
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

void CModelDispMakeCrystal::DrawAll(nw4r::lyt::DrawInfo* drawInfo) {
    mCrystalList.crystalListDrawIfActive(drawInfo);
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

u32 CModelDispMakeCrystal::isIdle() { return mIdle; }

int CModelDispMakeCrystal::IsReady() {
    for (u8 i = 0; i < 2; i++) {
        if (mSlots[i].mReady == 0) return 0;
    }
    if (mModelReady == 0) return 0;
    if (mArcResAcc == nullptr) return 0;
    if (mCrystalList.crystalListIsReady() == 0) return 0;
    if (mScrollBar.isVisible() == 0) return 0;
    if (mSysWin.isReady() == 0) return 0;
    return mItemBox.isLoaded();
}

u32 CModelDispMakeCrystal::isEnded() { return mFinished; }

u32 CModelDispMakeCrystal::isAgain() { return mAgain; }

void CModelDispMakeCrystal::Start() {
    if (mState) return;
    mState = MC_STATE_FADE_OUT;
    mIdle = 0;
    int charId = getPartyPcId(mSlots[0].mPartyIndex);
    if (charId == cf::CHARA_FIORA || charId == cf::CHARA_FIORA_MECHON) {
        mGauge.setLevel(3);
    } else {
        mGauge.setLevel(1);
    }
    mGauge.start();
    mCrystalList.crystalListOpen();
    CMCCrystalParamTable* entries = mEntries;
    nw4r::math::VEC3 v;
    v.x = -86.0f;
    v.y = 72.0f;
    v.z = 0.0f;
    mScrollBar.InitRootPane(&v);
    mScrollBar.UpdateThumb(8, entries->mCount);
    mScrollBar.requestScrollIn();
    ResetSlotList(0);
    // The colours are drawn by the rates of the second character.
    u8 second = mSlots[1].mPartyIndex;
    getPartyPcId(mSlots[0].mPartyIndex);
    int row = getPartyPcId(second) - 1;
    sCrystalProbState.mRates.c[0] = sCrystalColorTable[row].c[0];
    sCrystalProbState.mRates.c[1] = sCrystalColorTable[row].c[1];
    sCrystalProbState.mRates.c[2] = sCrystalColorTable[row].c[2];
    sCrystalProbState.mColor = 0;
    sCrystalProbState.mActive = 1;
    RefreshSlotEntries();
}

void CModelDispMakeCrystal::TickFadeOut() {
    f32 delay = (mFadeDelay += 1.0f);
    if (delay >= 5.0f) {
        f32 alpha = mAlpha - 0.2f;
        mAlpha = alpha;
        if (alpha < 0.0f) {
            mAlpha = 0.0f;
            mState = MC_STATE_RUN;
            mIdle = 1;
            for (u8 i = 0; i < 8; i++) {
                mEffUpPrm.setTranslate(i, mCrystalList.crystalListAlignSlot(i));
            }
            playUISound(0x3d);
        }
        if (mpFurnaceModel) {
            mpFurnaceModel->setTransparency(mAlpha);
        }
        for (u8 i = 0; i < 2; i++) {
            CScnItemModel* p = mSlots[i].mpModel;
            if (p) {
                p->setTransparency(mAlpha);
            }
        }
    }
}

void CModelDispMakeCrystal::StepRun() {
    if (mModelReady == 0) {
        SetupDispBuffers();
    } else {
        for (u8 i = 0; i < 2; i++) {
            CMCrystalDispSub* p = &mSlots[i];
            if (p->mpModel) {
                p->mAnim.tickAnimFrame();
            }
        }
    }
    // A button press skips the waits.
    CPad* pad = cf::CfGameManager::getCurrentPad();
    u32 bit;
    if (cf::CfGameManager::isClassicController(-1) != 0)
        bit = (pad->mTurboPressButtonFlags >> 21) & 1;
    else
        bit = (pad->mTurboPressButtonFlags >> 4) & 1;
    if (bit) {
        mTimer = 50.0f;
        mSkipped = 1;
    }
    DispatchStep();
}

void CModelDispMakeCrystal::StepStart() {
    for (u8 i = 0; i < 2; i++) {
        CMCrystalDispSub* s = &mSlots[i];
        if (s->mpModel) {
            s->playAnim(0x22);
        }
    }
    mEffStart.play();
    mStep = MC_STEP_START_EFFECT;
    SpawnCrystalItem(0, getPartyPcId(mSlots[1].mPartyIndex));
}

void CModelDispMakeCrystal::StepStartEffect() {
    mTimer += 1.0f;
    if (mEffStart.isFinished()) {
        if (!(mTimer < 30.0f)) {
            mTimer = 0.0f;
            for (u8 i = 0; i < 2; i++) {
                CMCrystalDispSub* s = &mSlots[i];
                if (s->mpModel) {
                    s->playAnim(0x21);
                }
            }
            mStep = MC_STEP_DRAW_COLOR;
            SpawnCrystalItem(0, getPartyPcId(mSlots[0].mPartyIndex));
        }
    }
}

void CModelDispMakeCrystal::StepDrawColor() {
    mTimer += 1.0f;
    if (mTimer < 30.0f) return;
    mTimer = 0.0f;
    if (mSlots[1].mpModel) {
        mSlots[1].playAnim(0x23);
    }
    sCrystalProbState.draw();
    if (mFireSchedule) {
        switch (sCrystalProbState.mColor) {
        case CMCCrystalProb::COLOR_ONE:
            if ((int)mFireSchedule->mChannel != 1) mFireSchedule->mChannel = 1;
            break;
        case CMCCrystalProb::COLOR_ALL:
            if ((int)mFireSchedule->mChannel != 3) mFireSchedule->mChannel = 3;
            break;
        case CMCCrystalProb::COLOR_GAUGE:
            if ((int)mFireSchedule->mChannel != 2) mFireSchedule->mChannel = 2;
            break;
        }
    }
    mStep = MC_STEP_SECOND_TURN;
    SpawnCrystalItem(1, getPartyPcId(mSlots[1].mPartyIndex));
}

void CModelDispMakeCrystal::StepSecondTurn() {
    f32 v = (mTimer += 1.0f);
    if (v < 20.0f) return;
    CScnItemModel* model = mSlots[0].mpModel;
    mTimer = 0.0f;
    if (model) {
        mSlots[0].playAnim(0x24);
    }
    mStep = MC_STEP_ADD_POWER;
    SpawnCrystalItem(1, getPartyPcId(mSlots[0].mPartyIndex));
}

// The powers of this turn have been shown. The first member may get a second turn; after the
// last round, or by chance, comes the next step.
void CModelDispMakeCrystal::StepAddPower() {
    mTimer += 1.0f;
    if (mTimer < 20.0f) return;
    mTimer = 0.0f;
    PlaceCrystals();
    countPlayAward(0x79);
    countPlayAward(0x7a);
    countPlayAward(0x7b);
    if (mExtraTurnUsed == 0 && (getPartyPcId((u8)mSlots[0].mPartyIndex) & 0xFF) == 6) {
        mExtraTurnUsed = 1;
        return;
    }
    mExtraTurnUsed = 0;
    u8 chArg = mSlots[0].mPartyIndex;
    mStep = MC_STEP_NEXT_ROUND;
    int cres = (getPartyPcId(chArg));
    u8 phase = 0;
    if (cres == 1) phase = 1;
    s32 rv = ml::MTRand::getInstance()->rand31();
    int q = rv / 128;
    if ((s8)(rv - q * 128) > (int)(phase + mFeverBonus)) return;
        mStep = MC_STEP_FEVER;
        playUISound(0x96);
        EffectRoot* arc = &gEffectSystem;
        if (arc != nullptr) {
            if (mFeverSchedule != nullptr) {
                mFeverSchedule->Retire();
            }
            CSchedule* e = arc->addSchedReq(mEffRes, mScene, 1, 1, 1);
            mFeverSchedule = e;
            if (e != nullptr) {
                e->AttachChild(this);
                if (mpFurnaceModel != nullptr) {
                    mFeverSchedule->mAct = mpFurnaceModel->getEffectAct();
                }
            }
        }
        for (u8 i = 0; i < 2; i++) {
            CMCrystalDispSub* s = &mSlots[i];
            if (s->mpModel) {
                s->playAnim(0x25);
            }
        }
        countPlayAward(0x7c);
        countPlayAward(0x7d);
        SpawnCrystalItem(3, 0);
}

void CModelDispMakeCrystal::StepFever() {
    f32 v = (mTimer += 1.0f);
    if (v < 20.0f) return;
    mTimer = 0.0f;
    mCrystalNum++;
    sCrystalProbState.mStreak++;
    PlaceCrystals();
    if (mCrystalNum >= 0xa) {
        mStep = MC_STEP_NEXT_ROUND;
        mCrystalNum = 0;
        if (mFeverSchedule) mFeverSchedule->mChannel = 1;
        for (u8 i = 0; i < 2; i++) {
            CMCrystalDispSub* s = &mSlots[i];
            if (s->mpModel) {
                s->playAnim(0x21);
            }
        }
    } else if (mCrystalNum >= 3) {
        s8 rem = (s8)ml::MTRand::getInstance()->rand(10);
        if (rem < 3) {
            mStep = MC_STEP_NEXT_ROUND;
            mCrystalNum = 0;
            if (mFeverSchedule) mFeverSchedule->mChannel = 1;
            for (u8 i = 0; i < 2; i++) {
                CMCrystalDispSub* s = &mSlots[i];
                if (s->mpModel) {
                    s->playAnim(0x21);
                }
            }
        }
    }
}

void CModelDispMakeCrystal::StepNextRound() {
    f32 v = (mTimer += 1.0f);
    if (v < 20.0f) return;
    mTimer = 0.0f;
    u8 n = mRound + 1;
    int charged = 0;
    mRound = n;
    if (n >= mMaxRounds) {
        charged = 1;
    } else if (n >= mMinRounds) {
        // One time in five there is no further round.
        if ((s8)((int)ml::MTRand::getInstance()->rand31() % 5) == 0) charged = 1;
    }
    if (charged == 0) {
        // A round costs 20 to 30, twice that for character 6.
        s8 delta = (s8)((int)ml::MTRand::getInstance()->rand31() % 11);
        delta += 0x14;
        int collectVal = getPartyPcId(mSlots[0].mPartyIndex);
        if (collectVal == 6) delta = (s8)((s8)delta * 2);
        s16 nv = mPower - (s8)delta;
        mPower = nv;
        if (nv > 0) {
            mStep = MC_STEP_SUPPORT;
            return;
        }
    }
    mStep = MC_STEP_JUDGE;
    ResetSlotList(0);
    mCrystalList.crystalListPlayBlIn();
    if (mFireSchedule) {
        mFireSchedule->mChannel = 7;
    }
    playUISound(0x3f);
}

// The helping character may act on one of the crystals.
void CModelDispMakeCrystal::StepSupport()
{
    mTimer = 30.0f;
    if ((u8)getPartyCount() > 2) {
        u8 charId = (u8)getPartyPcId((u8)mSlots[1].mPartyIndex);
        for (u8 i = 0; i < 7; i++) {
            int id = mCrystalIds[i];
            if (id <= 0) continue;
            u16 val = LookupRelateValue(charId, id);
            val *= 0.01f;
            if ((s8)ml::MTRand::getInstance()->rand(100) >= val) continue;
            // One to three crystals gain 10 to 20 each; a member helps only once.
            mTimer = 0.0f;
            s8 pick;
            s8 n = ml::MTRand::getInstance()->rand(3);
            n += 1;
            CMCCrystalParamTable* entries = mEntries;
            s8 picks[3] = {-1, -1, -1};
            s16 adds[3] = {-1, -1, -1};
            u8 count = entries->mCount;
            for (u8 j = 0; j < n; j++) {
                pick = ml::MTRand::getInstance()->rand(count);
                s8 delta = ml::MTRand::getInstance()->rand(11);
                delta += 10;
                bool found = false;
                for (u8 k = 0; k < n; k++) {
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
            for (u8 m = 0; m < n; m++) {
                if (picks[m] != -1) {
                    entries->setSlotCount(picks[m], entries->getSlot(picks[m]).mValue + adds[m], adds[m]);
                }
            }
            AdvanceSlotEntries();
            ResetSlotList(0);
            mSupport.SetTexByIndex(mCrystalIds[i]);
            mSupport.StartState();
            countPlayAward(0x7e);
            countPlayAward(0x7f);
            playUISound(0x8e);
            SpawnCrystalItem(4, mCrystalIds[i]);
            mCrystalIds[i] = 0;
            break;
        }
    }
    mStep = MC_STEP_DRAW_COLOR;
}

void CMCCrystalParamTable::setSlotCount(u16 idx, u16 count, u16 added)
{
    CMCCrystalBoxParam& slot = getSlot(idx);
    slot.mValue = count;
    slot.mAdded = added;
    slot.mRaised = 1;
}

void CModelDispMakeCrystal::StepJudge() {
    if (!mCrystalList.crystalListIsIdle()) return;
    u16 crystalCount = mEntries->mSlots[0].mValue;
    if (crystalCount >= 0x64) {
        // 100 percent makes a gem, 200 percent has its own voice line.
        mStep = MC_STEP_SUCCESS;
        mEffSuccess.startIn();
        for (u8 i = 0; i < 2; i++) {
            CMCrystalDispSub* sub = &mSlots[i];
            if (sub->mpModel) sub->playAnim(0x26);
        }
        playUISound(0x91);
        if (crystalCount >= 0xc8) {
            SpawnCrystalItem(6, 0);
        } else {
            SpawnCrystalItem(5, 0);
        }
    } else {
        mStep = MC_STEP_FAILURE;
        mEffFailure.play();
        for (u8 i = 0; i < 2; i++) {
            CMCrystalDispSub* sub = &mSlots[i];
            if (sub->mpModel) sub->playAnim(0x27);
        }
        playUISound(0xb2);
    }
}

void CModelDispMakeCrystal::StepSuccess() {
    if (mEffSuccess.isFinished()) {
        mStep = MC_STEP_LIST_DROP;
        mCrystalList.crystalListPlayDrop();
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
    if (mCrystalList.crystalListIsIdle()) {
        if (50.0f == mTimer) {
            mStep = MC_STEP_CRYSTAL_OUT;
        } else {
            mStep = MC_STEP_CRYSTAL_IN;
            mEffCrystal.setCrystalInfo(
                mEntries->mSlots[0].mSkillId, mEntries->mItemId);
            mEffCrystal.startIn();
            playUISound(0x8c);
        }
    }
}

void CModelDispMakeCrystal::StepCrystalIn() {
    if (mEffCrystal.isFinished()) {
        if (mEntries->mSlots[0].mValue >= 0xc8) {
            mStep = MC_STEP_RANK_UP;
            mEffCrystal.startChange();
            mEffUpRank.play();
            for (u8 i = 0; i < 2; i++) {
                CMCrystalDispSub* s = &mSlots[i];
                if (s->mpModel) {
                    s->playAnim(0x22);
                }
            }
            playUISound(0x8d);
            SpawnCrystalItem(7, 0);
        } else {
            mStep = MC_STEP_CRYSTAL_OUT;
            mEffCrystal.setTraceVisible(0);
            mEffCrystal.startOut();
            playUISound(0x8c);
        }
    }
}

void CModelDispMakeCrystal::StepRankUp() {
    if (mEffUpRank.isFinished() == 0) return;
    f32 v = (mTimer += 1.0f);
    if (v < 30.0f) return;
    mTimer = 0.0f;
    u16 count = mEntries->mSlots[0].mValue;
    if (count >= 0x12c) {
        mStep = MC_STEP_DIVIDE;
        mEffDivide.play();
        mEffCrystal.startSpecial();
        for (u8 i = 0; i < 2; i++) {
            CMCrystalDispSub* s = &mSlots[i];
            if (s->mpModel) {
                s->playAnim(0x22);
            }
        }
        playUISound(0x8d);
        SpawnCrystalItem(7, 0);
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
        AppendItemSteps();
        u16 count = mEntries->mSlots[0].mValue;
        if (count >= 0x64) {
            mStep = MC_STEP_LIST_DROP;
            mCrystalList.crystalListPlayDrop();
        } else {
            mTimer = 0.0f;
            mStep = MC_STEP_SUCCESS_OUT;
            mEffSuccess.startOut();
        }
    }
}

void CModelDispMakeCrystal::StepSuccessOut() {
    if (mEffSuccess.isFinished()) {
        if (mEntries->mCount) {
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
    if (mEffCylinder.isFinished() == 0 ||
        mGauge.isIdle() == 0) {
        return;
    }
    mStep = MC_STEP_CYLINDER_INPUT;
    mListCursor.SetVisible(1);
    nw4r::math::VEC3 pos = mCrystalList.crystalListAlignSlot(mRow);
    mListCursor.setRootPaneTranslate(&pos);
    mCrystalList.crystalListEndBlIn();
}

// The cursor of the crystal list: which crystal the cylinder is used on.
void CModelDispMakeCrystal::StepCylinderInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 up;
    u32 down;
    u32 detail;
    u32 cancel;
    u32 select;
    u32 pageDown;
    u32 pageUp;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        cancel = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        pageUp = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        select = (pad->mPad.mPressedButtonFlags >> 22) & 1;
        detail = (pad->mPad.mPressedButtonFlags >> 9) & 1;
        pageDown = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
    } else {
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        cancel = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        pageUp = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        select = (pad->mPad.mPressedButtonFlags >> 5) & 1;
        detail = (pad->mPad.mPressedButtonFlags >> 9) & 1;
        pageDown = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
    }

    if (cancel) {
        if (mSysWin.isOpened() != 0) {
            if (mSysWin.isIdle()) {
                mSysWin.close();
                mListCursor.SetVisible(1);
            }
        } else {
            mStep = MC_STEP_CYLINDER_USE;
            mEffCylinder.startChange();
            playUISound(3);
        }
    } else if (select) {
        if (mSysWin.isOpened() != 0) {
            if (mSysWin.isIdle()) {
                mSysWin.close();
                mListCursor.SetVisible(1);
            }
        }
    } else if (up) {
        // One row back; from the first row to the last one.
        if (mSysWin.isOpened() == 0) {
            u8 count = mEntries->mCount;
            mRow--;
            if (mRow < 0) {
                mRow = 0;
                mPage--;
                if (mPage < 0) {
                    if (count >= 8) {
                        mRow = 7;
                        mPage = count - 8;
                    } else {
                        mRow = count - 1;
                        mPage = 0;
                        if (mRow < 0) {
                            mRow = 0;
                        }
                    }
                }
            }
            nw4r::math::VEC3 pos = mCrystalList.crystalListAlignSlot(mRow);
            mListCursor.setRootPaneTranslate(&pos);
            ResetSlotList(1);
            mScrollBar.PlaceThumb(mPage);
            playUISound(1);
        }
    } else if (down) {
        // One row on; from the last row to the first one.
        if (mSysWin.isOpened() == 0) {
            u8 count = mEntries->mCount;
            if (count >= 8) {
                mRow++;
                if (mRow >= 8) {
                    mRow = 7;
                    mPage++;
                    if (mPage > count - 8) {
                        mRow = 0;
                        mPage = 0;
                    }
                }
            } else {
                mRow++;
                if (mRow >= count) {
                    mRow = 0;
                    mPage = 0;
                }
            }
            nw4r::math::VEC3 pos = mCrystalList.crystalListAlignSlot(mRow);
            mListCursor.setRootPaneTranslate(&pos);
            ResetSlotList(1);
            mScrollBar.PlaceThumb(mPage);
            playUISound(1);
        }
    } else if (pageUp) {
        // One page back.
        if (mSysWin.isOpened() == 0) {
            if (mEntries->mCount >= 8) {
                mPage -= 8;
                if (mPage < 0) {
                    mRow = mPage + 7;
                    mPage = 0;
                    if (mRow < 0) {
                        mRow = 0;
                    }
                }
            } else {
                mRow = 0;
                mPage = 0;
            }
            nw4r::math::VEC3 pos = mCrystalList.crystalListAlignSlot(mRow);
            mListCursor.setRootPaneTranslate(&pos);
            ResetSlotList(1);
            mScrollBar.PlaceThumb(mPage);
            playUISound(1);
        }
    } else if (pageDown) {
        // One page on.
        if (mSysWin.isOpened() == 0) {
            u8 count = mEntries->mCount;
            if (count >= 8) {
                mPage += 8;
                if (mPage > count - 8) {
                    mRow = mPage - (count - 8);
                    mPage = count - 8;
                    if (mRow >= 8) {
                        mRow = 7;
                    }
                }
            } else {
                mRow = count - 1;
                mPage = 0;
                if (mRow < 0) {
                    mRow = 0;
                }
            }
            nw4r::math::VEC3 pos = mCrystalList.crystalListAlignSlot(mRow);
            mListCursor.setRootPaneTranslate(&pos);
            ResetSlotList(1);
            mScrollBar.PlaceThumb(mPage);
            playUISound(1);
        }
    } else if (detail) {
        if (mSysWin.isOpened() != 0) {
            if (mSysWin.isIdle()) {
                mSysWin.close();
                mListCursor.SetVisible(1);
            }
        } else {
            s32 idx = mRow + mPage;
            u16 ev = mEntries->mSlots[(u16)idx].mSkillId;
            char* s = BdatTouchStringCell("MNU_skill", "help", ev);
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            mSysWin.setKindContent(s, nullptr);
            mSysWin.applyKind(1);
            mSysWin.open();
            mListCursor.SetVisible(0);
        }
    }
}

void CModelDispMakeCrystal::StepCylinderUse() {
    if (mEffCylinder.isFinished() == 0) return;
    mGauge.decrementLevel();
    u8 v = mGauge.getLevel();
    mEffCylinder.setNumber(v);
    CMCCrystalParamTable* entries = mEntries;
    CItemData item;
    (&item)->initKind9Rec(1);
    (item.getImpl())->setup(&item);
    (item.getImpl())->setCylinder(&item, 1);
    (&item)->setRank(entries->mItemId);
    for (u8 i = 0; i < 4; i++) {
        (item.getImpl())->setSlotSkill(&item, i, 0);
        (item.getImpl())->setSlotSkillValue(&item, i, 0);
    }
    (item.getImpl())->setSlotSkill(&item, 0, entries->mSlots[(u16)(mRow + mPage)].mSkillId);
    (item.getImpl())->setSlotSkillValue(&item, 0, entries->mSlots[(u16)(mRow + mPage)].mValue);
    mStepTable[mStepCount++] = item;
    entries->clearSlot((u16)(mRow + mPage));
    entries->refreshCount();
    mRow = 0;
    mPage = 0;
    nw4r::math::VEC3 pos = mCrystalList.crystalListAlignSlot(0);
    mListCursor.setRootPaneTranslate(&pos);
    ResetSlotList(1);
    mScrollBar.UpdateThumb(8, entries->mCount);
    mScrollBar.PlaceThumb((u16)mPage);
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
        mStep = MC_STEP_FADE_IN;
        mCrystalList.crystalListPlayBlOut();
    }
}

void CModelDispMakeCrystal::StepFadeIn() {
    f32 v = (mAlpha += 0.2f);
    if (v > 1.0f) {
        mAlpha = 1.0f;
        mState = MC_STATE_IDLE;
        mIdle = 1;
        mFinished = 1;
    }
    if (mpFurnaceModel) {
        mpFurnaceModel->setTransparency(mAlpha);
    }
    for (u8 i = 0; i < 2; i++) {
        CScnItemModel* p = mSlots[i].mpModel;
        if (p) {
            p->setTransparency(mAlpha);
        }
    }
    if (!(mAlpha < 1.0f)) {
        if (mCrystalList.crystalListIsIdle()) {
            mStep = MC_STEP_LIST_OUT;
            mCrystalList.crystalListClose();
            mScrollBar.requestScrollOut();
            mListCursor.SetVisible(0);
        }
    }
}

// Then the box with the crystals, or the one with the gems when no crystal was made.
void CModelDispMakeCrystal::StepListOut() {
    if (mCrystalList.crystalListIsIdle() == 0) return;
    TeardownUI();
    int found = 0;
    for (u8 i = 0; i < mStepCount; i++) {
        CItemData* p = &mStepTable[i];
        if (p && p->mWord.mKind == ITEM_KIND_CRYSTAL) {
            found = 1;
            break;
        }
    }
    if (found) {
        mStep = MC_STEP_CRYSTAL_BOX_IN;
        mItemBox.open(0x9, mStepTable, mStepCount);
    } else {
        mStep = MC_STEP_GEM_BOX_IN;
        mItemBox.open(0x3, mStepTable, mStepCount);
    }
}

void CModelDispMakeCrystal::StepCrystalBoxInput()
{
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int decide, cancel, up, down, left, right, trigger3;
    // The bit positions differ between Classic Controller and Wiimote/Nunchuk.
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        decide = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 22) & 1;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN)) != 0;
        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        right = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        trigger3 = (pad->mPad.mPressedButtonFlags >> 9) & 1;
    } else {
        decide = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 5) & 1;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN)) != 0;
        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        right = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        trigger3 = (pad->mPad.mPressedButtonFlags >> 9) & 1;
    }

    if (decide) {
        if (mItemBox.isInInfo() != 0) {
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
                char* a = BdatTouchStringCell("MNU_sysmes", "name", 2);
                char* b = BdatTouchStringCell("MNU_sysmes", "name", 4);
                char* c = BdatTouchStringCell("MNU_sysmes", "name", 5);
                mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
                mSysWin.setKindContent(a, nullptr);
                mSysWin.setTwoTextValues(b, c);
                mSysWin.applyKind(0);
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
        mItemBox.moveLeft();
    } else if (down) {
        mItemBox.moveRight();
    } else if (left) {
        mItemBox.moveUp();
    } else if (right) {
        mItemBox.moveDown();
    } else if (trigger3) {
        mItemBox.inspect();
    }
}

// The box with the gems comes next, if there are any.
void CModelDispMakeCrystal::StepCrystalBoxOut()
{
    if (!mItemBox.isSettled()) return;
    u8 count = mStepCount;
    int found = 0;
    for (u8 i = 0; i < count; i++) {
        CItemData* p = &mStepTable[i];
        if (p && p->mWord.mKind == ITEM_KIND_GEM) {
            found = 1;
            break;
        }
    }
    if (found) {
        mStep = MC_STEP_GEM_BOX_IN;
        mItemBox.open(3, mStepTable, mStepCount);
    } else {
        mStep = MC_STEP_AGAIN_OPEN;
    }
}

void CModelDispMakeCrystal::StepCrystalBoxAskIn() {
    if (!mSysWin.isIdle()) return;
    mStep = MC_STEP_CRYSTAL_BOX_ASK_INPUT;
    mWinCursor.SetVisible(1);
    nw4r::math::VEC3 buf = CSysWin::getPaneScreenPos(&mSysWin, mResultSel);
    mWinCursor.setRootPaneTranslate(&buf);
}

void CModelDispMakeCrystal::StepCrystalBoxAskInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    // The bit positions differ between Classic Controller and Wiimote/Nunchuk.
    u32 decide, cancel, up, down;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 p = pad->mPad.mPressedButtonFlags;
        u32 f = pad->mTurboPressButtonFlags;
        up = (f & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((f & PAD_INPUT_FLAG_LSTICK_DOWN) | (f & PAD_INPUT_FLAG_DOWN)) != 0;
        decide = (p >> 21) & 1;
        cancel = (p >> 22) & 1;
    } else {
        u32 p = pad->mPad.mPressedButtonFlags;
        u32 f = pad->mTurboPressButtonFlags;
        up = (f & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((f & PAD_INPUT_FLAG_LSTICK_DOWN) | (f & PAD_INPUT_FLAG_DOWN)) != 0;
        decide = (p >> 4) & 1;
        cancel = (p >> 5) & 1;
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
        u8 v = mResultSel - 1;
        mResultSel = v;
        if ((s8)v < 0) mResultSel = 1;
        nw4r::math::VEC3 buf = CSysWin::getPaneScreenPos(&mSysWin, mResultSel);
        mWinCursor.setRootPaneTranslate(&buf);
        playUISound(1);
    } else if (down) {
        // The other answer.
        u8 v = mResultSel + 1;
        mResultSel = v;
        if ((s8)v > 1) mResultSel = 0;
        nw4r::math::VEC3 buf = CSysWin::getPaneScreenPos(&mSysWin, mResultSel);
        mWinCursor.setRootPaneTranslate(&buf);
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
            CUICfManager::queueItemMenu(ITEM_KIND_CRYSTAL, mScene, 0x0);
        } else {
            mStep = MC_STEP_CRYSTAL_BOX_OUT;
            mItemBox.close();
        }
    }
}

void CModelDispMakeCrystal::StepCrystalBoxMenu() {
    if (CMenuItem::isCreated() == 0) {
        mStep = MC_STEP_CRYSTAL_BOX_INPUT;
        mItemBox.setButtonCursorVisible(1);
    }
}

void CModelDispMakeCrystal::StepGemBoxInput()
{
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int decide, cancel, up, down, left, right, trigger3;
    // The bit positions differ between Classic Controller and Wiimote/Nunchuk.
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        decide = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 22) & 1;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN)) != 0;
        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        right = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        trigger3 = (pad->mPad.mPressedButtonFlags >> 9) & 1;
    } else {
        decide = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 5) & 1;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN)) != 0;
        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        right = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        trigger3 = (pad->mPad.mPressedButtonFlags >> 9) & 1;
    }

    if (decide) {
        if (mItemBox.isInInfo() != 0) {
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
                char* a = BdatTouchStringCell("MNU_sysmes", "name", 2);
                char* b = BdatTouchStringCell("MNU_sysmes", "name", 4);
                char* c = BdatTouchStringCell("MNU_sysmes", "name", 5);
                mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
                mSysWin.setKindContent(a, nullptr);
                mSysWin.setTwoTextValues(b, c);
                mSysWin.applyKind(0);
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
        mItemBox.moveLeft();
    } else if (down) {
        mItemBox.moveRight();
    } else if (left) {
        mItemBox.moveUp();
    } else if (right) {
        mItemBox.moveDown();
    } else if (trigger3) {
        mItemBox.inspect();
    }
}

void CModelDispMakeCrystal::StepGemBoxAskIn() {
    if (!mSysWin.isIdle()) return;
    mStep = MC_STEP_GEM_BOX_ASK_INPUT;
    mWinCursor.SetVisible(1);
    nw4r::math::VEC3 buf = CSysWin::getPaneScreenPos(&mSysWin, mResultSel);
    mWinCursor.setRootPaneTranslate(&buf);
}

void CModelDispMakeCrystal::StepGemBoxAskInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 decide, cancel, up, down;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 p = pad->mPad.mPressedButtonFlags;
        u32 f = pad->mTurboPressButtonFlags;
        up = (f & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((f & PAD_INPUT_FLAG_LSTICK_DOWN) | (f & PAD_INPUT_FLAG_DOWN)) != 0;
        decide = (p >> 21) & 1;
        cancel = (p >> 22) & 1;
    } else {
        u32 p = pad->mPad.mPressedButtonFlags;
        u32 f = pad->mTurboPressButtonFlags;
        up = (f & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((f & PAD_INPUT_FLAG_LSTICK_DOWN) | (f & PAD_INPUT_FLAG_DOWN)) != 0;
        decide = (p >> 4) & 1;
        cancel = (p >> 5) & 1;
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
        u8 v = mResultSel - 1;
        mResultSel = v;
        if ((s8)v < 0) mResultSel = 1;
        nw4r::math::VEC3 buf = CSysWin::getPaneScreenPos(&mSysWin, mResultSel);
        mWinCursor.setRootPaneTranslate(&buf);
        playUISound(1);
    } else if (down) {
        u8 v = mResultSel + 1;
        mResultSel = v;
        if ((s8)v > 1) mResultSel = 0;
        nw4r::math::VEC3 buf = CSysWin::getPaneScreenPos(&mSysWin, mResultSel);
        mWinCursor.setRootPaneTranslate(&buf);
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
            CUICfManager::queueItemMenu(ITEM_KIND_GEM, mScene, 0x0);
        } else {
            mStep = MC_STEP_GEM_BOX_OUT;
            mItemBox.close();
        }
    }
}

void CModelDispMakeCrystal::StepGemBoxMenu() {
    if (CMenuItem::isCreated() == 0) {
        mStep = MC_STEP_GEM_BOX_INPUT;
        mItemBox.setButtonCursorVisible(1);
    }
}

void CModelDispMakeCrystal::StepAgainOpen() {
    mStep = MC_STEP_AGAIN_IN;
    mResultSel = 0x0;
    char* a = BdatTouchStringCell("MNU_crystal", "info", 0x3d);
    char* b = BdatTouchStringCell("MNU_crystal", "info", 0x3e);
    char* c = BdatTouchStringCell("MNU_crystal", "info", 0x3f);
    mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
    mSysWin.setKindContent(a, nullptr);
    mSysWin.setTwoTextValues(b, c);
    mSysWin.applyKind(0);
    mSysWin.open();
}

void CModelDispMakeCrystal::StepAgainIn() {
    if (!mSysWin.isIdle()) return;
    mStep = MC_STEP_AGAIN_INPUT;
    mWinCursor.SetVisible(1);
    nw4r::math::VEC3 buf = CSysWin::getPaneScreenPos(&mSysWin, mResultSel);
    mWinCursor.setRootPaneTranslate(&buf);
}

void CModelDispMakeCrystal::StepAgainInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 cancel;
    u32 select;
    u32 up;
    u32 down;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        cancel = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        select = (pad->mPad.mPressedButtonFlags >> 22) & 1;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
    } else {
        cancel = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        select = (pad->mPad.mPressedButtonFlags >> 5) & 1;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
    }

    if (cancel) {
        mStep = MC_STEP_AGAIN_OUT;
        mWinCursor.SetVisible(0);
        mSysWin.close();
        playUISound(3);
    } else if (select) {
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
            mAgain = 1;
        }
    }
}

void CModelDispMakeCrystal::ReleaseAnimObj(CMCrystalDispSub* sub) {
    CDeviceVI::waitForDrawDone();
    if (sub->mpModel == nullptr) return;
    sub->mAnim.releaseAnimObj(sub->mpAnimItem);
    sub->mAnim.initAnimState();
    CScn::releaseItem(sub->mpAnimItem);
    CScn::releaseItem(sub->mpModel);
    sub->mpModel = nullptr;
    // Borrowed files belong to the loaded resources and are not freed.
    for (u8 i = 0; i < 6; i++) {
        if (sub->mSubBufs[i].mBorrowed) {
            sub->mSubBufs[i].mData = nullptr;
            sub->mSubBufs[i].mBorrowed = 0;
        } else if (sub->mSubBufs[i].mData != nullptr) {
            mtl::MemManager::deallocate(sub->mSubBufs[i].mData);
            sub->mSubBufs[i].mData = nullptr;
        }
    }
    sub->mPartyIndex = -1;
}

void CModelDispMakeCrystal::ResetSlotList(u8 keepRows) {
    CMCCrystalParamTable* entries = mEntries;
    if (entries == nullptr) return;
    entries->sortSlots();
    mCrystalList.crystalListClearSlots(keepRows);
    u8 count = entries->mCount;
    // The eight rows from mPage on.
    for (u8 i = 0; i < 8; i++) {
        int idx = (int)i + (s8)mPage;
        if (idx >= count) return;
        u16 value = entries->mSlots[(u16)idx].mValue;
        u8 heat = entries->mSlots[(u16)idx].mHeat;
        u16 skillId = entries->mSlots[(u16)idx].mSkillId;
        mCrystalList.crystalListSetSlot(i, skillId, value);
        if (keepRows == 0) {
            mCrystalList.crystalListUpdateSlot(i, value, heat);
        }
        switch (heat) {
        case 0:
            if (value >= 0xc8) {
                entries->mSlots[(u16)((int)i + (s8)mPage)].mHeat = 1;
            }
            break;
        case 1:
            if (value >= 0x12c) {
                entries->mSlots[(u16)((int)i + (s8)mPage)].mHeat = 2;
            }
            break;
        }
    }
}

void CModelDispMakeCrystal::RefreshSlotEntries() {
    cf::CActorParamStatusTable* table;
    int flagA = getPartyPcId(mSlots[0].mPartyIndex);
    int flagB = getPartyPcId(mSlots[1].mPartyIndex);
    mPower = (s16)(0.04f * LookupRelateValue(flagA, flagB) + 100.0f);
    mRound = 0;
    mTimer = 0.0f;
    mMinRounds = mPower / 30;
    mMaxRounds = mPower / 20;
    for (u8 k = 0; k < 7; k++) {
        if (k >= getPartyCount()) {
            mCrystalIds[k] = 0;
        } else {
            mCrystalIds[k] = getPartyPcId(k);
        }
    }
    mCrystalIds[mSlots[0].mPartyIndex] = 0;
    mCrystalIds[mSlots[1].mPartyIndex] = 0;
    mFeverBonus = 0;
    table = &cf::CtrlObjectParamWork::getCharEntry(flagA)->mStatusTable;
    if (table->TestBit(0x90)) mFeverBonus += table->SumValues(0x90);
    table = &cf::CtrlObjectParamWork::getCharEntry(flagB)->mStatusTable;
    if (table->TestBit(0x90)) mFeverBonus += table->SumValues(0x90);
}

void CModelDispMakeCrystal::DispatchStep() {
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
    case MC_STEP_FADE_IN: StepFadeIn(); break;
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
void CModelDispMakeCrystal::AdvanceSlotEntries()
{
    u8 slot = 0;
    CMCCrystalParamTable* entries = mEntries;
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
void CModelDispMakeCrystal::PlaceCrystals() {
    switch (sCrystalProbState.mColor) {
    case CMCCrystalProb::COLOR_ONE: {
        // One crystal gains 3 to 10; character 2 adds 1 to 5, character 4 gives the streak and one instead.
        CMCCrystalParamTable* entries = mEntries;
        s8 slot = ml::MTRand::getInstance()->rand(entries->mCount);
        s8 d = ml::MTRand::getInstance()->rand(8);
        d += 3;
        int c = getPartyPcId(mSlots[0].mPartyIndex);
        if (c == 2) {
            s8 bonus = (s8)ml::MTRand::getInstance()->rand(5) + 1;
            d += bonus;
        } else if (c == 4) {
            d = sCrystalProbState.mStreak + 1;
        }
        entries->setSlotCount(slot, entries->getSlot(slot).mValue + d, d);
        mEffUpRed.play();
        AdvanceSlotEntries();
        ResetSlotList(0);
        playUISound(0x8d);
        break;
    }
    case CMCCrystalProb::COLOR_ALL: {
        // All crystals gain 1 to 5; character 7 adds 1 to 5, character 4 gives the streak and one instead.
        CMCCrystalParamTable* entries = mEntries;
        u8 count = entries->mCount;
        for (u8 i = 0; i < count; i++) {
            ml::MTRand::getInstance()->rand(count);
            s8 d = ml::MTRand::getInstance()->rand(5);
            d += 1;
            int c = getPartyPcId(mSlots[0].mPartyIndex);
            if (c == 7) {
                s8 bonus = (s8)ml::MTRand::getInstance()->rand(5) + 1;
                d += bonus;
            } else if (c == 4) {
                d = sCrystalProbState.mStreak + 1;
            }
            entries->setSlotCount(i, entries->getSlot(i).mValue + d, d);
        }
        mEffUpBlue.play();
        AdvanceSlotEntries();
        ResetSlotList(0);
        playUISound(0x8c);
        break;
    }
    case CMCCrystalProb::COLOR_GAUGE: {
        // The gauge rises, further with character 5.
        int c = getPartyPcId(mSlots[0].mPartyIndex);
        if (c == 5) {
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
    SpawnCrystalItem(2, 0);
}

// name-guess
static inline f32 scaleValue(f32 value, f32 scale) {
    return value * scale;
}

void CModelDispMakeCrystal::AppendItemSteps()
{
    u16 count;
    CMCCrystalParamTable* entries = mEntries;
    if (entries == nullptr) return;
    u16 skillId = entries->mSlots[0].mSkillId;
    count = entries->mSlots[0].mValue;
    u8 rank;
    u8 itemRank = entries->mItemId;
    BdatHeader* skillTable;
    BdatHeader* itemTable = ::cf::CfBdat::spItmItemListFileData;
    // The crystal's row in the item table: the last one with item type 3.
    u16 itemRow = CBdat::getMaxRow(itemTable) - 1;
    while (itemRow != 0) {
        if (getBdatStringColumnValue(itemTable, "itemType", itemRow).h == 3) break;
        itemRow--;
    }
    if (count >= 0xc8) itemRank = itemRank + 1;
    CItemData item;
    rank = itemRank < 1 ? 1 : itemRank > 6 ? 6 : itemRank;
    item.initSlot(itemRow, skillId, rank);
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
    if (count >= 300) {
        value = upper;
        copies = 2;
    } else {
        u8 range = upper - lower;
        u16 hundreds = scaleValue(count, 0.01f);
        u16 rest = count - (int)scaleValue(hundreds, 100.0f);
        range *= scaleValue(rest, 0.01f);
        value = range + lower;
    }
    item.getImpl()->setSkillValue(&item, value);
    for (u8 i = 0; i < copies; i++) {
        mStepTable[mStepCount++] = item;
    }
    entries->clearSlot(0);
    entries->refreshCount();
    ResetSlotList(0);
    mScrollBar.UpdateThumb(8, entries->mCount);
    mCrystalList.crystalListRewindDrop();
}

void CModelDispMakeCrystal::TeardownUI() {
    if (mTornDown == 0) {
        CDeviceVI::waitForDrawDone();
        closeFileHandle(&mEffFile);
        closeFileHandle(&mModelFile);
        EffectRoot* arc = &gEffectSystem;
        if (arc != nullptr) {
            if (mFireSchedule != nullptr) {
                mFireSchedule->Retire();
            }
            if (mFeverSchedule != nullptr) {
                mFeverSchedule->Retire();
            }
            if (mEffRes != nullptr) {
                arc->releaseRes(mEffRes);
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
            CMCrystalDispSub* sub = &mSlots[i];
            for (u8 j = 0; j < 6; j++) {
                closeFileHandle(&sub->mSubBufs[j].mHandle);
            }
        }
        for (u8 i = 0; i < 2; i++) {
            ReleaseAnimObj(&mSlots[i]);
        }
        mGauge.destroy();
        mCrystalList.crystalListTerm();
        mSupport.UnloadLayout();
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

void CModelDispMakeCrystal::SpawnCrystalItem(int sel, u8 chIn)
{
    if (mSkipped != 0) {
        mSkipped = 0;
        return;
    }
    u8 ch = 0;
    u16 off = 0;
    switch (sel) {
    case 0:
        ch = chIn;
        off = 0xe1f;
        break;
    case 1:
        ch = chIn;
        off = (s8)ml::MTRand::getInstance()->rand(2) != 0 ? 0xe11 : 0xe12;
        break;
    case 2:
        ch = getPartyPcId((u8)mSlots[(s8)ml::MTRand::getInstance()->rand(2)].mPartyIndex);
        off = (s8)ml::MTRand::getInstance()->rand(2) != 0 ? 0xe13 : 0xe14;
        break;
    case 3:
        ch = getPartyPcId((u8)mSlots[(s8)ml::MTRand::getInstance()->rand(2)].mPartyIndex);
        off = (s8)ml::MTRand::getInstance()->rand(2) != 0 ? 0xe19 : 0xe1a;
        break;
    case 4:
        ch = chIn;
        off = (s8)ml::MTRand::getInstance()->rand(2) != 0 ? 0xe17 : 0xe18;
        break;
    case 5:
        ch = getPartyPcId((u8)mSlots[(s8)ml::MTRand::getInstance()->rand(2)].mPartyIndex);
        off = (s8)ml::MTRand::getInstance()->rand(2) != 0 ? 0xe1b : 0xe1c;
        break;
    case 6:
        ch = getPartyPcId((u8)mSlots[(s8)ml::MTRand::getInstance()->rand(2)].mPartyIndex);
        off = (s8)ml::MTRand::getInstance()->rand(2) != 0 ? 0xe1d : 0xe1e;
        break;
    case 7:
        ch = getPartyPcId((u8)mSlots[(s8)ml::MTRand::getInstance()->rand(2)].mPartyIndex);
        off = (s8)ml::MTRand::getInstance()->rand(2) != 0 ? 0xe15 : 0xe16;
        break;
    }
    CTaskGame::playVoice(ch, off, 1.0f, (u32)mtl::MemManager::getHandleMEM2(), 2, 1);
}

void CModelDispMakeCrystal::SetupDispBuffers() {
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
            mAlpha);
        mpFurnaceModel->getTransform()->mPos = sCrystalLeafVecA;
        mpFurnaceModel->getTransform()->mRot = sCrystalLeafVecB;
        EffectRoot* arc = &gEffectSystem;
        if (arc != nullptr) {
            CSchedule* e = arc->addSchedReq(mEffRes, mScene, 0, 1, 1);
            mFireSchedule = e;
            if (e != nullptr) {
                e->AttachChild(this);
                mFireSchedule->mAct = mpFurnaceModel->getEffectAct();
            }
        }
        mModelReady = 1;
    }

    // The two characters: party places 0 to 2 are on the field and share its model, the others are loaded.
    for (u8 i = 0; i < 2; i++) {
        CMCrystalDispSub* slot = &mSlots[i];
        if (slot->mReady == 0) {
            if (slot->mPartyIndex >= 0) {
                if (slot->mPartyIndex < 3) {
                    BuildCrystalList(slot);
                } else {
                    RebuildSubStruct(slot);
                }
            }
        }
    }
}

void CModelDispMakeCrystal::BuildCrystalList(CMCrystalDispSub* sub) {
    u32 filters[3] = { 0x10, 0x100000, 0x200000 };
    CfEnumListHolder holder;

    // The character of this party place on the field.
    holder.get()->startEnumObjects(filters[sub->mPartyIndex], 0);
    if (holder.get()->mObjList.mCount == 0) {
        ReleaseAnimObj(sub);
        return;
    }

    cf::CfObject* cfMove = holder.get()->getEntryAt(0)->object;
    if (cfMove == nullptr) {
        ReleaseAnimObj(sub);
        return;
    }

    cf::CfObjectPc* actor = getCfObjectPc(cfMove);
    int ready = actor != nullptr ? 1 : 0;
    nw4r::g3d::ResFileData* modelData = nullptr;
    if (actor != nullptr) {
        modelData = actor->mModelData;
        if (modelData == nullptr) ready = 0;
        if (actor->isReady() == 0) ready = 0;
        if (sub->mSubBufs[5].mData == nullptr) {
            if (sub->mSubBufs[5].mHandle == nullptr) {
                // Its animation file. Character 3 uses number 8.
                int ch = actor->mDataIndex;
                if (ch == 3) ch = 8;
                char buf[0x20];
                sprintf(buf, "/chr/jp/pc/mu%02d%02d%02d.mca", ch, 0, 10);
                sub->mSubBufs[5].mHandle = CDeviceFile::readFile(
                    mtl::MemManager::getHandleMEM2(), buf, this, 0, 0);
            }
            ready = 0;
        }
    }

    if (sub->mpModel == nullptr && ready != 0) {
        sub->mpModel = mScene->loadModel(modelData, -1, 1);
        sub->mCrystalVals[1] =
            (actor->getResId(1) >> 10) & 0x3ff;
        s16 be = actor->getResEntryIndex();
        ResInfoEntry* params = cf::CfRes::tryGetPcEntry(be, 0);
        // The other parts of its equipment.
        for (u8 idx = 2; idx <= 5; idx++) {
            if (actor->getResId(idx) != 0) {
                nw4r::g3d::ResFileData* obj = (nw4r::g3d::ResFileData*)params[idx].mInfo->getResourceBase(&params[idx], actor->mDataIndex);
                sub->mpModel->attachModel(obj);
                sub->mCrystalVals[idx] =
                    (actor->getResId(idx) >> 10) & 0x3ff;
            }
        }
        ActParamStream* mca = static_cast<ActParamStream*>(sub->mSubBufs[5].mData);
        sub->mpAnimItem = initMcaFile(mScene, mca, "ANM");
        sub->mAnim.initAnimState();
        sub->mAnim.attachAnimObj(sub->mpModel, sub->mpAnimItem, mca);
        sub->mAnim.mFlags.set(CActParamAnim::ANIM_NO_TURN | CActParamAnim::ANIM_NO_GRAVITY | CActParamAnim::ANIM_PLACED_BY_OWNER);
        setActParamParent(&sub->mAnim, this);
        sub->mpModel->getTransform()->mPos = sub->mPos;
        sub->mpModel->getTransform()->mRot = sub->mRot;
        sub->mpModel->setTransparency(mAlpha);
        sub->mpModel->setFixedLight(3, 0);
        sub->playAnim(0x21);
        sub->mReady = 1;
    } else if (sub->mpModel != nullptr && ready == 0) {
        ReleaseAnimObj(sub);
    }

}

void CModelDispMakeCrystal::RebuildSubStruct(CMCrystalDispSub* sub) {
    if (sub->mpModel != nullptr) return;
    cf::CtrlObjectParamWork::getSlots();
    int ch = getPartyPcId(sub->mPartyIndex);
    if (ch == 0) return;
    cf::CtrlObjectParamEntry* data = cf::CtrlObjectParamWork::getCharEntry(ch);
    sub->mCrystalVals[1] = cf::CfBdat::getPcPartsRes(ch, (s16)(u16)data->mItemRows[0], 1, 0);
    sub->mCrystalVals[2] = cf::CfBdat::getPcPartsRes(ch, (s16)(u16)data->mItemRows[1], 2, 0);
    sub->mCrystalVals[3] = cf::CfBdat::getPcPartsRes(ch, (s16)(u16)data->mItemRows[2], 3, 0);
    sub->mCrystalVals[4] = cf::CfBdat::getPcPartsRes(ch, (s16)(u16)data->mItemRows[3], 4, 0);
    sub->mCrystalVals[5] = cf::CfBdat::getPcPartsRes(ch, (s16)(u16)data->mItemRows[4], 5, 0);

    // The five equipment models, borrowed from the loaded resources.
    int allLoaded = 1;
    for (u32 i = 1, j = 0; i <= 5; i++, j++) {
        if (sub->mCrystalVals[i] != 0) {
            ml::FixStr<64> path;
            if (formatToken(path, sub->mCrystalVals[i], 1, 1) != 0) {
                CMCrySubBuf* slot = &sub->mSubBufs[j];
                if (slot->mData == nullptr) {
                    allLoaded = 0;
                    if (cf::CfRes::isGridLoadIdle() != 0) {
                        slot->mBorrowed = 1;
                        int outTag;
                        slot->mData = cf::CfRes::tryResolveToken(sub->mCrystalVals[i], &outTag);
                        if (outTag == -1) {
                            cf::CfGameManager::requestCharResources(ch, false);
                        }
                    }
                }
            }
        }
    }

    // Its animation file; without it there is no model yet.
    if (sub->mSubBufs[5].mData == nullptr) {
        if (sub->mSubBufs[5].mHandle == nullptr) {
            if (ch == 3) ch = 8;
            char buf[0x20];
            sprintf(buf, "/chr/jp/pc/mu%02d%02d%02d.mca", ch, 0, 10);
            sub->mSubBufs[5].mHandle = CDeviceFile::readFile(
                mtl::MemManager::getHandleMEM2(), buf, this, 0, 0);
        }
        allLoaded = 0;
    }
    if (allLoaded) {
        sub->mpModel = mScene->loadModel(static_cast<nw4r::g3d::ResFileData*>(sub->mSubBufs[0].mData), -1, 1);
        sub->mpModel->setLeafFlag4000(1);
        sub->mpModel->setDynamicsRestart(1);
        if (sub->mpModel == nullptr) return;
        sub->mpModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(sub->mSubBufs[1].mData));
        sub->mpModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(sub->mSubBufs[2].mData));
        sub->mpModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(sub->mSubBufs[3].mData));
        sub->mpModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(sub->mSubBufs[4].mData));
        ActParamStream* motionData = static_cast<ActParamStream*>(sub->mSubBufs[5].mData);
        sub->mpAnimItem = initMcaFile(
            mScene, motionData,
            "ANM");
        sub->mAnim.initAnimState();
        sub->mAnim.attachAnimObj(sub->mpModel, sub->mpAnimItem, motionData);
        sub->mAnim.mFlags.set(CActParamAnim::ANIM_NO_TURN | CActParamAnim::ANIM_NO_GRAVITY | CActParamAnim::ANIM_PLACED_BY_OWNER);
        setActParamParent(&sub->mAnim, this);
        sub->mpModel->getTransform()->mPos = sub->mPos;
        sub->mpModel->getTransform()->mRot = sub->mRot;
        sub->mpModel->setTransparency(
            mAlpha);
        sub->mpModel->setFixedLight(3, 0);
        sub->playAnim(0x21);
        sub->mReady = 1;
    }
}

bool CModelDispMakeCrystal::OnFileEvent(CEventFile* ev)
{
    if (mModelFile == ev->mFileHandle) {
        mModelData = reinterpret_cast<nw4r::g3d::ResFileData*>(mModelFile->getData());
        mModelFile = nullptr;
        return 1;
    }
    if (mEffFile == ev->mFileHandle) {
        mEffRes = reinterpret_cast<SchedResData*>(mEffFile->getData());
        if (&gEffectSystem != nullptr) (&gEffectSystem)->loadRes(mEffRes);
        mEffFile = nullptr;
        return 1;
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
        return 1;
    }
    // A file of one of the two characters.
    const CEventFile* file = ev;
    for (u8 i = 0; i < 2; i++) {
        CMCrystalDispSub* slot = &mSlots[i];
        for (u8 j = 0; j < 6; j++) {
            CMCrySubBuf* e = &slot->mSubBufs[j];
            if (e->mHandle == file->mFileHandle) {
                e->mData = e->mHandle->getData();
                e->mHandle = nullptr;
                return 1;
            }
        }
    }
    return 0;
}

void CModelDispMakeCrystal::SetMembers(int slotA, int slotB) {
    mItemBox.loadFiles();
    // The same camera as CModelDisp::initPoseSlots.
    CScnItemCamera* camera = mScene->findCamera(-1);
    camera->pointAt(ml::CVec3(0.0f, 1.5f, 5.0f), ml::CVec3(0.0f, 1.0f, 0.0f), 0.0f);
    for (u8 j = 0; j < 2; j++) {
        CMCrystalDispSub* slot = &mSlots[j];
        for (u8 i = 0; i < 6; i++) {
            closeFileHandle(&slot->mSubBufs[i].mHandle);
        }
    }
    for (u8 k = 0; k < 2; k++) {
        ReleaseAnimObj(&mSlots[k]);
    }
    mSlots[0].mPartyIndex = slotA;
    mSlots[1].mPartyIndex = slotB;
    mSlots[0].mReady = 0;
    mSlots[1].mReady = 0;
    getPartyPcId(slotA);
    getPartyPcId(slotB);
    setGameFlag(FLAG_AWARD_COUNT + 125, 0);
    setGameFlag(FLAG_AWARD_COUNT + 127, 0);
}

void CModelDispMakeCrystal::setEntries(CMCCrystalParamTable* table) { mEntries = table; }

int CModelDispMakeCrystal::GetKeyHelpId() {
    if (mSysWin.isOpened()) return 0;
    if ((u8)(mStep + 0xee) <= 1) return 0x38;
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
