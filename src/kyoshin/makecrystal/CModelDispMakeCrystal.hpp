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

#include "monolib/lib/CLayoutRegion.hpp"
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
struct SchedResData;

namespace cf { class CfObjEnumList; }

namespace nw4r { namespace lyt { class DrawInfo; } }
class CMCEffStart;

namespace cf { class IResInfo; }

// One file of a character: its handle while it loads, then its data.
struct CMCMemberFile {
    CMCMemberFile();

    CFileHandle* mHandle; // +0x00 pending readFile handle
    void* mData;          // +0x04 loaded file buffer
    u8 mBorrowed;         // +0x08 set: mData is not owned (cleared, not freed)
};

// One of the two characters, with the files of its model and animation.
struct CMCMember {
    CMCMember();
    ~CMCMember();

    void playAnim(int anim) {
        if (mpModel) mAnim.startAnimSlot(anim, 0, -1, 0);
    }

    CScnItemModel* mpModel;   // +0x00 built display model (CScn::loadModel)
    CScnItemAnim* mpAnimItem;    // +0x04 anim item (initMcaFile result)
    cf::CActParamAnimGame mAnim; // +0x08
    u32 mResIds[8];            // +0x544 resource ids of the equipment, from [1] on
    CMCMemberFile mFiles[6];   // +0x564 five equipment models; [5] is the animation file
    s8 mPartyIndex;              // +0x5ac place in the party (-1: none)
    ml::CVec3 mPos;           // +0x5b0
    ml::CVec3 mRot;           // +0x5bc
    u8 mReady;              // +0x5c8 the model is built
};

// Only IWorkEvent is in the base list of the class's type info, so the other bases are private.
class CModelDispMakeCrystal : public IWorkEvent, IActParamEvent, CScheduleChild {
public:
    CModelDispMakeCrystal(CScn* scene);
    ~CModelDispMakeCrystal();
    virtual bool OnFileEvent(CEventFile* ev);
    virtual void OnScheduleDelete(CSchedule* pSchedule);

    bool isIdle();
    bool isEnded();
    bool isAgain();
    void setParamTable(CMCCrystalParamTable* table);

    void LoadFiles();
    void Update();
    void UnloadFiles();
    void Draw(nw4r::lyt::DrawInfo* drawInfo);
    bool IsReady();
    void Start();
    void TickFadeIn();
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
    void StepFadeOut();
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
    void ReleaseMember(CMCMember* sub);
    void RefreshSkillList(u8 keepHeat);
    void InitRounds();
    void RunStep();
    void RaisePowers();
    void TeardownUI();
    void BuildModels();
    void BuildFieldMember(CMCMember* sub);
    void BuildReserveMember(CMCMember* sub);
    void SetMembers(int slotA, int slotB);
    int GetKeyHelpId();
    void StepSupport();
    void ShowGains();
    void MakeGem();
    void PlayVoice(int event, u8 speaker);
    void StepCrystalBoxOut();
    void StepGemBoxInput();

    CScn* mScene;                 // 0x00C owning scene
    CSchedule* mFireSchedule;          // 0x010 effect schedule (name-guess)
    CSchedule* mFeverSchedule;          // 0x014 effect schedule (name-guess)
    CFileHandle* mEffFile;        // 0x018
    SchedResData* mEffRes;       // 0x01C
    CScnItemModel* mpFurnaceModel;      // 0x020 (name-guess)
    CFileHandle* mModelFile;        // 0x024
    nw4r::g3d::ResFileData* mModelData;// 0x028
    CLayoutRegion mMemRegion;    // 0x02C
    CFileHandle* mArcFile;        // 0x03C
    nw4r::lyt::ArcResourceAccessor* mArcResAcc;// 0x040
    CMCMember mMembers[2];        // 0x044 the two characters who craft
    u8 mState; // 0xBDC a State
    u8 mStep; // 0xBDD a Step
    f32 mTransparency;         // 0xBE0 of the furnace and the characters
    f32 mFadeDelay;                // 0xBE4 (name-guess)
    bool mIdle;               // 0xBE8 (isIdle)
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
    CMCCrystalParamTable* mParamTable; // 0xE1C the skills of the crystals that were placed
    CCur18 mListCursor;               // 0xE20
    CScrollBar mScrollBar;        // 0xE38
    CSysWin mSysWin;              // 0xE78
    CCur18 mWinCursor;               // 0xEB4
    CMCGetItemBox mItemBox;       // 0xECC (0x4EC bytes)
    u8 mHelpers[7];               // 0x13B8 the other characters of the party, 0 once one has helped
    u8 mFeverCount;               // 0x13BF draws in this fever
    CItemData mMadeItems[0x80];    // 0x13C0 the gems and cylinders that were made
    u8 mMadeCount;                // 0x2DC0
    s8 mRow;                      // 0x2DC1 cursor row in the skill list (0 to 7)
    s8 mTop;                      // 0x2DC2 first skill shown
    bool mFinished;              // 0x2DC3
    s16 mPower; // 0x2DC4 100 and a part of the relation of the two characters; each round takes some (name-guess)
    u8 mMinRounds; // 0x2DC6 mPower / 30 (name-guess)
    u8 mMaxRounds; // 0x2DC7 mPower / 20 (name-guess)
    u8 mRound; // 0x2DC8 rounds played (name-guess)
    f32 mTimer;               // 0x2DCC
    u8 mExtraTurnUsed; // 0x2DD0 Riki plays a second turn once (name-guess)
    s8 mResultSel;                // 0x2DD1 result dialog cursor (0/1)
    bool mAgain;              // 0x2DD2 (name-guess)
    u8 mFeverBonus; // 0x2DD3 added to the chance of a fever: SKILL_CRYSTAL_FEVER_UP of the two characters (name-guess)
    u8 mTornDown;                // 0x2DD4 (name-guess)
    u8 mSkipped; // 0x2DD5 a button press ended the wait early (name-guess)
    // What the characters comment on. name-guess
    enum VoiceEvent {
        VOICE_CALL = 0, // the first call of each of the two
        VOICE_TURN = 1,
        VOICE_POWER_UP = 2,
        VOICE_FEVER = 3,
        VOICE_HELP = 4,
        VOICE_SUCCESS = 5,
        VOICE_GREAT_SUCCESS = 6, // 200 percent
        VOICE_RANK_UP = 7
    };

    // (name-guess)
    enum State {
        MC_STATE_IDLE = 0,
        MC_STATE_FADE_IN = 1, // the models appear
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
        MC_STEP_FADE_OUT = 21,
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

// Chance of each colour in percent, a row for each character. name-guess
struct CMCColorRates { u8 c[3]; };
extern CMCColorRates sColorRates[];

// Draws the colour of the fire by the rates of the second character. name-guess
struct CMCColorDraw {
    CMCColorDraw() {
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

    // What the colour of the fire raises. name-guess
    enum Color {
        COLOR_ONE = 0, // one crystal
        COLOR_ALL = 1, // all of them
        COLOR_GAUGE = 2
    };

    CMCColorRates mRates; // +0x0 chance of each colour, in percent
    u8 mColor;    // +0x3 a Color, drawn last
    u8 mStreak;   // +0x4 times in a row that colour was drawn
    u8 mActive;   // +0x5 set once the rates are loaded
};
