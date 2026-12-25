#pragma once

#include <types.h>

class CScnItemAnim;
namespace nw4r { namespace g3d { struct ResFileData; } }
class CScnItemModel;
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/core/CSchedule.hpp"

#include "monolib/lib/UnkClass_8045F564.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/makecrystal/CMCEffStart.hpp"
#include "kyoshin/makecrystal/CMCCylinderGauge.hpp"
#include "kyoshin/makecrystal/CMCCrystalList.hpp"
#include "kyoshin/makecrystal/CMCCrystalSupport.hpp"
#include "kyoshin/makecrystal/CMCGetItemBox.hpp"

class CEventFile;
class CMCCrystalParamTable;
class CScn;

namespace cf { class CfObjEnumList; }

namespace nw4r { namespace lyt { class DrawInfo; } }
class CMCEffStart;
// Retail free draw helper for CMCEffStart effects (defined in CMCEffStart.cpp;
// global C++ linkage mangles to draw__FP11CMCEffStartPQ34nw4r3lyt8DrawInfo).
void draw(CMCEffStart*, nw4r::lyt::DrawInfo*);

namespace cf { class IResInfo; }

// 12-byte crystal model-file slot (stride 0xc); 6 per display slot at +0x564.
// The out-of-line ctor zeroes all three fields. OnFileEvent moves the loaded
// buffer from mHandle into mData; ReleaseAnimObj frees mData unless borrowed.
struct CMCrySubBuf {
    CMCrySubBuf();

    CFileHandle* mHandle; // +0x00 pending readFile handle
    void* mData;          // +0x04 loaded file buffer
    u8 mBorrowed;         // +0x08 set: mData is not owned (cleared, not freed)
};

// Crystal display sub-object (per 0x5cc slot, embedded at +0x44).
// Real class: retail constructs the two slots with __construct_array
// (element ctor MakeCrystal_InitSlotArray @0x8021E348, element dtor
// __dt__8021C540 @0x8021E398) and destroys them with __destroy_arr, so the
// owner declares `CMCrystalDispSub mSlots[2];` and the compiler emits both.
struct CMCrystalDispSub {
    CMCrystalDispSub();
    ~CMCrystalDispSub();

    void playAnim(int anim) {
        if (mpModel) startAnimSlot(&mAnim, anim, 0, -1, 0);
    }

    CScnItemModel* mpModel;   // +0x00 built display model (CScn::loadModel)
    CScnItemAnim* mpAnimItem;    // +0x04 anim item (initMcaFile result)
    cf::CActParamAnimGame mAnim; // +0x08 inline act-param anim object (ends 0x544)
    u32 mCrystalVals[8];       // +0x544 (retail __as__ block-copies 8 words)
    CMCrySubBuf mSubBufs[6];   // +0x564 (six 0xc sub-buffers; [5] holds the model file handle pair)
    s8 mPartyIndex;              // +0x5ac character index (-1: none)
    ml::CVec3 mPos;           // +0x5b0 leaf position (copied to CAttrTransform::mPos)
    ml::CVec3 mRot;           // +0x5bc leaf rotation (copied to CAttrTransform::mRot)
    u8 mReady;              // +0x5c8 built flag
};

// Bases: public IWorkEvent (+0x0), private IActParamEvent (+0x4) and private
// CScheduleChild (+0x8); the retail RTTI base list names only IWorkEvent.
class CModelDispMakeCrystal : public IWorkEvent, IActParamEvent, CScheduleChild {
public:
    CModelDispMakeCrystal(CScn* scene);
    ~CModelDispMakeCrystal();
    virtual bool OnFileEvent(CEventFile* ev);
    virtual void OnScheduleDelete(CSchedule* pSchedule);

    u32 isIdle();
    u32 isEnded();
    u32 isAgain();
    void setEntries(CMCCrystalParamTable* table);

    void InitFiles();
    void TickAll();
    void CleanupFiles();
    void DrawAll(nw4r::lyt::DrawInfo* drawInfo);
    int IsReady();
    void Start();
    void TickFadeOut();
    void StepRun();
    void StepStart();
    void StepStartEffect();
    void StepDrawColor();
    void StepSecondTurn();
    void StepAddPower();
    void StepFever();
    void StepNextRound();
    void StepJudge();
    void StepSuccess();
    void StepFailure();
    void StepListDrop();
    void StepCrystalIn();
    void StepRankUp();
    void StepDivide();
    void StepCrystalOut();
    void StepSuccessOut();
    void StepCylinderIn();
    void StepCylinderInput();
    void StepCylinderUse();
    void StepCylinderOut();
    void StepFadeIn();
    void StepListOut();
    void StepCrystalBoxInput();
    void StepCrystalBoxAskIn();
    void StepCrystalBoxAskInput();
    void StepCrystalBoxAskOut();
    void StepCrystalBoxMenu();
    void StepGemBoxAskIn();
    void StepGemBoxAskInput();
    void StepGemBoxAskOut();
    void StepGemBoxMenu();
    void StepAgainOpen();
    void StepAgainIn();
    void StepAgainInput();
    void StepAgainOut();
    void ReleaseAnimObj(CMCrystalDispSub* sub);
    void ResetSlotList(u8 arg4);
    void RefreshSlotEntries();
    void DispatchStep();
    void PlaceCrystals();
    void TeardownUI();
    void SetupDispBuffers();
    void BuildCrystalList(CMCrystalDispSub* sub);
    void RebuildSubStruct(CMCrystalDispSub* sub);
    void SetMembers(int slotA, int slotB);
    int GetKeyHelpId();
    void StepSupport();
    void AdvanceSlotEntries();
    void AppendItemSteps();
    void SpawnCrystalItem(int sel, u8 chIn);
    void StepCrystalBoxOut();
    void StepGemBoxInput();

    CScn* mScene;                 // 0x00C owning scene
    CSchedule* mFireSchedule;          // 0x010 effect schedule (name-guess)
    CSchedule* mFeverSchedule;          // 0x014 effect schedule (name-guess)
    CFileHandle* mEffFile;        // 0x018 (CModelDispMakeCrystal::InitFiles readFile slot)
    void* mEffRes;               // 0x01C
    CScnItemModel* mpFurnaceModel;      // 0x020 (name-guess)
    CFileHandle* mModelFile;        // 0x024 (CModelDispMakeCrystal::InitFiles readFile slot)
    nw4r::g3d::ResFileData* mModelData;// 0x028
    CLayoutRegion mMemRegion;    // 0x02C
    CFileHandle* mArcFile;        // 0x03C (CModelDispMakeCrystal::InitFiles readFile slot)
    nw4r::lyt::ArcResourceAccessor* mArcResAcc;// 0x040
    CMCrystalDispSub mSlots[2];   // 0x044 (2 x 0x5CC crystal display slots)
    u8 mState; // 0xBDC a State
    u8 mStep; // 0xBDD a Step
    f32 mAlpha;                // 0xBE0
    f32 mFadeDelay;                // 0xBE4 (name-guess)
    u8 mIdle;                 // 0xBE8 (isIdle)
    u8 mModelReady;                 // 0xBE9
    CMCCylinderGauge mGauge;      // 0x0BEC
    CMCCrystalList mCrystalList;  // 0xC18
    CMCCrystalSupport mSupport;   // 0xC70
    CMCEffStart mEffStart;        // 0xC8C
    CMCEffUpRed mEffUpRed;        // 0xCA4
    CMCEffUpBlue mEffUpBlue;      // 0xCBC
    CMCEffUpGreen mEffUpGreen;    // 0xCD4
    CMCEffUpPrm mEffUpPrm;        // 0xCEC
    CMCEffSuccess mEffSuccess;    // 0xD5C
    CMCEffFailure mEffFailure;    // 0xD78
    CMCEffCrystal mEffCrystal;    // 0xD90
    CMCEffUpRank mEffUpRank;      // 0xDCC
    CMCEffDivide mEffDivide;      // 0xDE4
    CMCEffCylinder mEffCylinder;  // 0xDFC
    CMCCrystalParamTable* mEntries; // 0xE1C selected-crystal table (CMCCrystalBox+0x2D6, set by setEntries)
    CCur18 mListCursor;               // 0xE20
    CScrollBar mScrollBar;        // 0xE38
    CSysWin mSysWin;              // 0xE78
    CCur18 mWinCursor;               // 0xEB4
    CMCGetItemBox mItemBox;       // 0xECC (0x4EC bytes)
    u8 mCrystalIds[7];            // 0x13B8
    u8 mCrystalNum;               // 0x13BF
    CItemData mStepTable[0x80];    // 0x13C0 (128 step item records)
    u8 mStepCount;                // 0x2DC0
    s8 mRow;                      // 0x2DC1 tune-list cursor row within the page (0..7)
    s8 mPage;                     // 0x2DC2 tune-list first visible entry
    u8 mFinished;                // 0x2DC3
    s16 mPower; // 0x2DC4 100 and a part of the relation of the two characters; each round takes some (name-guess)
    u8 mMinRounds; // 0x2DC6 mPower / 30 (name-guess)
    u8 mMaxRounds; // 0x2DC7 mPower / 20 (name-guess)
    u8 mRound; // 0x2DC8 rounds played (name-guess)
    f32 mTimer;               // 0x2DCC
    u8 mExtraTurnUsed; // 0x2DD0 character 6 plays a second turn once (name-guess)
    s8 mResultSel;                // 0x2DD1 result dialog cursor (0/1)
    u8 mAgain;                // 0x2DD2 (name-guess)
    u8 mFeverBonus; // 0x2DD3 added to the chance of a fever: skill 0x90 of the two characters (name-guess)
    u8 mTornDown;                // 0x2DD4 (name-guess)
    u8 mSkipped; // 0x2DD5 a button press ended the wait early (name-guess)
    // (name-guess)
    enum State {
        MC_STATE_IDLE = 0,
        MC_STATE_FADE_OUT = 1, // the menu behind it fades
        MC_STATE_RUN = 2, // goes through the steps
        MC_STATE_END = 3
    };

    // Steps of making crystals; each has its Step* method. Names after what the step starts or waits
    // for (name-guess).
    enum Step {
        MC_STEP_START = 0,
        MC_STEP_START_EFFECT = 1,
        MC_STEP_DRAW_COLOR = 2, // the colour of this turn
        MC_STEP_SECOND_TURN = 3,
        MC_STEP_ADD_POWER = 4, // the powers of the crystals go up
        MC_STEP_FEVER = 5,
        MC_STEP_NEXT_ROUND = 6,
        MC_STEP_SUPPORT = 7, // the helping character acts
        MC_STEP_JUDGE = 8,
        MC_STEP_SUCCESS = 9,
        MC_STEP_FAILURE = 10,
        MC_STEP_LIST_DROP = 11,
        MC_STEP_CRYSTAL_IN = 12,
        MC_STEP_RANK_UP = 13,
        MC_STEP_DIVIDE = 14,
        MC_STEP_CRYSTAL_OUT = 15,
        MC_STEP_SUCCESS_OUT = 16,
        MC_STEP_CYLINDER_IN = 17,
        MC_STEP_CYLINDER_INPUT = 18, // which crystals the cylinders are used on
        MC_STEP_CYLINDER_USE = 19,
        MC_STEP_CYLINDER_OUT = 20,
        MC_STEP_FADE_IN = 21,
        MC_STEP_LIST_OUT = 22,
        MC_STEP_CRYSTAL_BOX_IN = 23, // the crystals that were made (kind 9)
        MC_STEP_CRYSTAL_BOX_INPUT = 24,
        MC_STEP_CRYSTAL_BOX_OUT = 25,
        MC_STEP_CRYSTAL_BOX_ASK_IN = 26,
        MC_STEP_CRYSTAL_BOX_ASK_INPUT = 27,
        MC_STEP_CRYSTAL_BOX_ASK_OUT = 28,
        MC_STEP_CRYSTAL_BOX_MENU = 29, // the item menu, to make room
        MC_STEP_GEM_BOX_IN = 30, // the gems that were made (kind 3)
        MC_STEP_GEM_BOX_INPUT = 31,
        MC_STEP_GEM_BOX_OUT = 32,
        MC_STEP_GEM_BOX_ASK_IN = 33,
        MC_STEP_GEM_BOX_ASK_INPUT = 34,
        MC_STEP_GEM_BOX_ASK_OUT = 35,
        MC_STEP_GEM_BOX_MENU = 36,
        MC_STEP_AGAIN_OPEN = 37, // make more?
        MC_STEP_AGAIN_IN = 38,
        MC_STEP_AGAIN_INPUT = 39,
        MC_STEP_AGAIN_OUT = 40
    };
};

// Color table: rows of 3 bytes, indexed by character state - 1.
struct CMCryColorRow { u8 c[3]; };
extern CMCryColorRow sCrystalColorTable[];

// name-guess: result of the last charge draw. Start copies the character's
// row of sCrystalColorTable into mRates; StepDrawColor draws mColor from them.
struct CMCCrystalProb {
    CMCCrystalProb() {
        mRates.c[0] = 0;
        mRates.c[1] = 0;
        mRates.c[2] = 0;
        mColor = 0;
        mActive = 0;
    }

    // Draws the next colour by the loaded rates.
    void draw() {
        if (mActive) {
            u8 last = mColor;
            u8 rate0, rate1;
            rate1 = mRates.c[1];
            rate0 = mRates.c[0];
            s8 roll = (s32)ml::MTRand::getInstance()->rand31() % 100;
            mColor = roll < (s8)rate0 ? 0 : roll < (s8)(rate0 + rate1) ? 1 : 2;
            if (mColor == last) {
                mStreak++;
            } else {
                mStreak = 0;
            }
        }
    }

    CMCryColorRow mRates; // +0x0 chance of each colour, in percent
    u8 mColor;    // +0x3 colour drawn last (0, 1 or 2)
    u8 mStreak;   // +0x4 times in a row that colour was drawn
    u8 mActive;   // +0x5 set once the rates are loaded
};

// CTaskGame_playVoice is owned by kyoshin/CTaskGame.hpp (single unified decl).

// C-linkage helpers for the cylinder-count finalize (CModelDispMakeCrystal::StepCylinderUse):
// item-step-list setup and scrollbar refresh.
// CItem_initItemImplInstances: canonical CItemImpl*declaration
// comes from kyoshin/cf/CfGameManager.hpp.

// C-linkage imports for the constructor (retail bare-name symbols - the
// member ctors in the sub-object headers would mangle differently).
// (removed unused premangled __ct__17UnkClass_8045F564Fv / __as__17UnkClass_8045F564)
extern "C" void __construct_array(void*, void*, void*, u32, u32);
// Defined in CMenuItem.cpp with C++ linkage.

