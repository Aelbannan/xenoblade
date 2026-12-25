#pragma once

#include <types.h>
#include "kyoshin/cf/CfGimmick.hpp"

namespace nw4r { namespace g3d { class ScnProc; } }

namespace cf {

class CArtsParam;
class CfObjectEne;

// Enemy-driven scene change (size 0xC0).  Once the bound enemy uses the arts
// named by artID (or, with state bit 4, falls to artID percent of its HP),
// the gimmick runs three timed phases (startF / watiF / endF) over two LOD
// groups, a and b: each group's aCL column picks the phases it fades in,
// aType the LOD-object ops it applies once, aSpd the move-rate scale it
// blends to.  State bit 1 also draws a full-screen colour veil (cl1..cl3)
// whose alpha follows the first and last phases.  Base fields used:
// mPos (area position), mRowId (bdat row), mStateFlags (state flags),
// mEffectObj (effect work object), mGimmickType (type id 7).
class CfGimmickEne : public CfGimmick {
public:
    CfGimmickEne(int row);
    virtual ~CfGimmickEne();
    virtual void update();                // +0x10
    virtual void updateColliderMatrix();  // +0x20

    void bindActor(CfObjectEne* actor);
    void unbindActor(CfObjectEne* actor);
    void start();
    void draw(bool opa);

    // Trigger modes and phase states (dispatched through sStateFuncs by mMode).
    // name-guess: values of mMode, rows of sStateFuncs.
    enum Mode {
        MODE_WAIT_ARTS = 0,
        MODE_WAIT_HP = 1,
        MODE_WAIT_DELAY = 2,
        MODE_RUN_PHASES = 3,
        MODE_FINISH = 4,
        MODE_IDLE = 5
    };

    void waitArts();
    void waitHp();
    void waitDelay();
    void runPhases();
    void finish();
    void idle();

    static void drawProc(nw4r::g3d::ScnProc* proc, bool opa);

    // Start the phases, after the spWF delay when the row has one.
    void trigger() {
        if (mDelay != 0) {
            mPhase = 0;
            mMode = 2;
            mTimer = 0.0f;
        } else {
            start();
        }
    }

    void releaseProc();

    /* 0x84 */ u16 mEneId;            // eneID: enemy row that binds to this gimmick
    /* 0x86 */ u16 mArtsId;           // artID: arts id (state bit 4: HP percent)
    /* 0x88 */ u8 mLodB[4];           // bLOD1..4: LOD models of group b
    /* 0x8C */ u8 mLodOp[2];          // aType / bType: LOD-object ops
    /* 0x8E */ u8 mLodPhase[2];       // aCL / bCL: fade flags and phase mask
    /* 0x90 */ u8 mRateTarget[2];     // aSpd / bSpd: move-rate target (tenths)
    /* 0x92 */ u16 mSe;               // SE: sound played on start
    /* 0x94 */ u16 mEnvSe;            // envSE: ambient sound started in the last phase
    /* 0x96 */ u8 mEffect;            // EFF: effect work object spawned on start
    /* 0x97 */ u8 mColor[3];          // cl1..cl3: veil colour
    /* 0x9A */ u8 mState;             // state: 1 = veil, 2 = keep, 4 = HP trigger
    /* 0x9B */ u8 mWeather;           // wet: weather set in the last phase (+1)
    /* 0x9C */ u8 mHour;              // hour
    /* 0x9E */ u16 mPhaseFrames[3];   // startF / watiF / endF
    /* 0xA4 */ u16 mDelay;            // spWF: frames waited before starting
    /* 0xA6 */ u16 mGimId;            // gimID: gimmick notified when done
    /* 0xA8 */ u8 mPhase;
    /* 0xA9 */ u8 mAlpha;             // veil alpha
    /* 0xAA */ u16 mMode;
    /* 0xAC */ f32 mTimer;
    /* 0xB0 */ f32 mRate;             // move-rate scale saved at the phase start
    /* 0xB4 */ CfObjectEne* mActor;   // bound enemy
    /* 0xB8 */ CArtsParam* mArts;     // the enemy's arts named by artID
    /* 0xBC */ nw4r::g3d::ScnProc* mProc;  // veil draw node
};

} // namespace cf
