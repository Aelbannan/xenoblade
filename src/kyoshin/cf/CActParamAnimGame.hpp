#pragma once

#include "monolib/util/flagword.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
// Include CActParamData.hpp BEFORE the rename macros so its typed
// declarations keep the real names; only CActParamAnim.hpp's legacy
// void*-first declarations get renamed (this TU never calls any of them).
#include "kyoshin/action/CActParamData.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "monolib/coli/CColiNode.hpp"

namespace cf {

class CfObjectMove;

// Retail hierarchy: cf::CActParamAnimGame : CActParamAnim (base ctor/dtor are
// __ct__13CActParamAnimFv / __dt__13CActParamAnimFv). Object size 0x53C.
class CActParamAnimGame : public ::CActParamAnim {
public:
    CActParamAnimGame();
    // Target ctor used by CfObjectMove_ensureAnimTargets (retail 0x8005AA64).
    CActParamAnimGame(CfObjectMove* owner);
    virtual ~CActParamAnimGame();
    // CActParamAnim virtual overrides (retail vtable slots +0xE0 / +0xE4).
    void initAnimState();
    void stepAnimFrame();
    bool isActionReady(u32 type);
    bool checkHeightThreshold(u32 type);
    bool checkHeightBelow(u32 type);
    bool clearFlag80000(u32 type);
    bool startMoveGate(u32 type, u32 state);
    bool fireStateGate(u32 type, u32 state);
    bool isFiringAllowed() const { return !field530.test(0x200); }
    bool hasFlag80000() const { return field4EC.test(0x80000); }
    bool hasFlag10000() const { return field4EC.test(0x10000); }
    bool hasFlag100000() const { return field4EC.test(0x100000); }
    bool hasFlag80() const { return field4EC.test(0x80); }
    int getField532() const { return static_cast<s16>(field532); }
    u32 getFlags4EC() const { return field4EC; }
    bool isHeld() const { return (mData.mSubA.mField04 & 0x100000) != 0 && (mData.mSubA.mField00 & 0x200000) == 0; }
    void endClimb() {
        if ((field4EC & 0x10) && (field0C.test(2) || (field4EC & 2))) {
            field4EC.clear(0x10);
        }
    }
    // Flag/float accessors emitted out of line in CfCam.cpp.
    unsigned int getBit1_4EC() const { return (field4EC.mBits >> 1) & 1; }
    int getBit13_4EC() { return (field4EC.mBits >> 13) & 1; }
    int getBit23_4EC() { return (field4EC.mBits >> 23) & 1; }
    int getBit24_4EC() { return (field4EC.mBits >> 24) & 1; }
    int getBit25_4EC() { return (field4EC.mBits >> 25) & 1; }
    int getBit26_4EC() { return (field4EC.mBits >> 26) & 1; }
    int testMask4EC(u32 mask) { return (field4EC.mBits & mask) != 0; }
    f32 getFloat4F8() { return field4F8; }
    f32 getFloat4FC() { return field4FC; }
    f32 getFloat508() { return field508; }
    int testBit0530() { return field530.mBits & 1; }
    int testBitsC530() { return (field530.mBits & 0xC) != 0; }
    int testBits30530() { return (field530.mBits & 0x30) != 0; }
    bool tryGroundStep(u32 type, u32 state);
    bool dashStartGate(u32 type);
    bool scanActorList(u32 type);
    bool tryLinkActive(u32 type);
    void solveHeadRate();
    int initAnimBlendVectors(ml::CVec3* pos, ml::CVec3* move);
    void aimAtActorPos();
    // Per-state movement steps called from dispatchState / the gate probes.
    void trackGroundAt();
    void applyFallMove();
    void runBattleMove();
    bool probeGroundAt();
    bool refineHitNorm();
    bool probeStandGnd();
    bool snapActorDown();
    bool probeWallPair();
    void syncYawToLink();
    bool pushYawToLink();
    virtual int stepAnimState(u32 param);
    // Retail vtable +0xD0/+0xDC override the CActParamAnim base slots
    // isAnimChainActive/isAnimBlendActive (base decls in CActParamAnim.hpp).
    virtual bool isAnimChainActive(u32 type);
    virtual bool isAnimBlendActive();

    // Only the class's own tail lives here; all fields up to +0x4E7 are
    // declared in ::CActParamAnim.
    CfObjectMove* field4E8;     // +0x4E8 owning object (CfObjectMove sets it to itself)
    ml::CFlags<u32> field4EC;                         // +0x4EC flags
    ml::CFlags<u32> field4F0;                         // +0x4F0
    CfObjectMove* field4F4;      // +0x4F4 parent object of a sub anim target
    f32 field4F8;                         // +0x4F8
    f32 field4FC;                         // +0x4FC
    f32 field500;                         // +0x500
    f32 field504;                         // +0x504
    f32 field508;                         // +0x508
    f32 field50C;                         // +0x50C
    f32 field510;                         // +0x510 (func_8005EEB4 y-replace)
    ml::CVec3 vec514;                     // +0x514 saved ground point
    ml::CVec3 vec520;                     // +0x520 trackGroundAt step vec
    int field52C;                         // +0x52C
    ml::CFlags<u16> field530;                         // +0x530
    s16 field532;                         // +0x532
    s16 field534;                         // +0x534
    s16 field536;                         // +0x536
    s16 field538;                         // +0x538
    void setStateFlags();
    // name-guess: the step ahead (+0x4F8) is higher than the actor can climb
    // (+0x508). Retail tests it as a returned bool in all four callers.
    bool isOverStepHeight() const { return field4F8 > field508; }
    // name-guess: leaves the grounded state (0x20000, 0x80000) and falls (0x40000).
    void startFall() {
        field4EC.clear(0xA0000);
        field4EC.set(0x40000);
    }
};

} // namespace cf

// Opaque object stored at the actor's +0x8 slot; its +0x4 word holds gate flag bits consumed by isActionReady.
struct CActParamAnimGameOwner {
    u32 _00;
    u32 flags04;
};

// sEneColiProbe is declared once in monolib/coli/code_804B2FF0.hpp.


// C-linkage imports (retail names, defined in kyoshin/action/CActParamAnim.cpp).
// memberized: extern "C" int isSpeedInRange(CActParamAnim* self);

// C-linkage imports from kyoshin/action/CActParamData.cpp: float getters on
// the +0x10 child-data region, and a global state query (func_8005D2C4).
// getParamFloat0C / getParamFloat08 are CActParamData members (CActParamData.hpp).
// (The float getters read the +0x18 entry, not the +0x10 child-data region.)

// C-linkage imports from libs/monolib/src/scn/code_804BC9EC.cpp (sound
// system global state / query) and kyoshin/CUIBattleManager.cpp (link
// resolution), used by func_8005D2C4.

