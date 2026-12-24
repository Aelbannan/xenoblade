#pragma once

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/code_804BD8E8.hpp"
#include "monolib/scn/code_804BC9EC.hpp"
#include <types.h>
#include "monolib/util/CFlag.hpp"

#include "libs/monolib/src/scn/CScn_80496B0C.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/action/CActParamData.hpp"

#include "monolib/math/CVec3.hpp"  // ml::CVec3 for alignAnimQuat (same-TU helper)
#include "monolib/math/CAttrTransform.hpp"
#include "monolib/math/CQuat.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)

class CActParamAnim; // real retail class; owning declaration for global-scope users
class CActInput; // input/controller object driving the anim (owner08)
struct ActParamStackNode;  // mca stream node (CActParamData.hpp)
class CScnItemAnim;
class CScnItemModel;





// C-linkage callees in sibling units (retail names, keep verbatim).
// evalParamBySlot / evalParamChain / getParamByteSel / saveParamShadow / clearParamTags /
// resetParamShorts / hasParamSubObjB / checkParamBlks / clearParamShadow
// are now real CActParamData members in kyoshin/action/CActParamData.hpp.
bool setTurnScale(CActParamAnim* anim, f32 value);

// name-guess: play time covered by a number of frames. Retail loads the frame
// count before the CDeviceVI call at every such product, as an inline does.
inline f32 framesToSeconds(f32 frames) { return frames * CDeviceVI::getSecPerFrame(); }

// pushParamNode: C++ helper (kyoshin/action/CActParamData.hpp).
#include "kyoshin/cf/CtrlMoveBase.hpp" // canonical ScnRes_VertRayForward_E398 decl

// Deleted fake views folded onto owning class virtuals (see CActParamAnimForeign split)



// Interface base named by retail RTTI (__RTTI__14IActParamShift, the only
// entry of CActParamAnim's class hierarchy; JP typestr IActParamShift).
// name-guess: members unknown; only the virtual destructor is assumed.
class __declspec(novtable) IActParamShift {
public:
    virtual ~IActParamShift() {}
};

extern float sAnimGateThreshold; // (sbss anim gate, dynamic-init + stepAnimState)

class CActParamAnim : public IActParamShift {
public:
    CActParamAnim();
    virtual ~CActParamAnim();
    static void clrAnimGate();
    ml::CVec3* getPos3D8() { return &mVec3D8; }
    int getBit19_0C() { return (field0C.mFlags >> 19) & 1; }
    int checkAnimDist(int param) const;
    u32 getAnimTick() const;
    static int getAnimGate();
    static void setAnimGate();
    virtual float getAttachedAnimTime();
    virtual float getAttachedAnimScale();
    virtual float getAttachedAnimRate();
    // Slot names below follow cf::CActParamAnimGame, the only class that
    // overrides them (retail vtable); the base bodies are stubs.
    virtual void aimAtActorPos();
    virtual int dispatchAnimSlot(u32 param, u32 arg2);
    virtual int startFlag2000Anim(u32 param);
    virtual int startFlag0800Anim(u32 param);
    virtual int startFlag0400Anim(u32 param);
    virtual int startFlag1000Anim(u32 param);
    virtual int fireSpeedGate(u32 param);
    virtual int fireBlendGate(u32 param);
    virtual int startUnfinishedAnim(u32 param);
    virtual int startFinishedAnim(u32 param);
    virtual int fireSpeedOkGt(u32 param);
    virtual int fireAnimParam(u32 param);
    // name-guess: pure in the base (retail slot 0x48 is 0); the name and
    // signature are those of the only override, cf::CActParamAnimGame.
    virtual bool isActionReady(u32 type) = 0;
    virtual int startOwnerFlag8Anim(u32 param);
    virtual int startOwnerFlag2Anim(u32 param);
    virtual int restartMoveAnim(f32 from, f32 to);
    virtual int stepAnimState(u32 param);
    virtual int fireCountGate(u32 param, s32 val);
    virtual int fireWord378Gt(u32 param, s32 val);
    virtual int fireBlendFwd(u32 param);
    virtual int fireBlendDflt(u32 param);
    virtual int fireParamGate(u32 param);
    virtual int fireBlendCust(u32 param);
    virtual int startIfActive(u32 param);
    // name-guess: pure in the base (retail slot 0x78 is 0); named after the
    // cf::CActParamAnimGame override.
    // The sActParamTbl19 thunks forward the anim id in r4, which the
    // override passes on to startAnimDual.
    virtual bool clearFlag80000(u32 type) = 0;
    virtual int fireTimerGate(u32 param, s32 val);
    virtual int calcAnimBlendWeight(u32 param);
    virtual int startRandAnim(u32 param, int rngArg);
    virtual int fireAngleGate(u32 param);
    virtual int fireAngleLoGt(u32 param);
    virtual int fireAngleBand(u32 param);
    virtual int fireAngleHiGt(u32 param);
    virtual int fireOpenGate1(u32 param);
    virtual int fireTwinCount(u32 param, s32 val);
    virtual int fireOwnerIdGt(u32 animId, u32 id);
    virtual bool checkHeightThreshold(u32 type);
    virtual bool checkHeightBelow(u32 type);
    virtual bool startMoveGate(u32 type, u32 state);
    virtual bool fireStateGate(u32 type, u32 state);
    virtual bool tryGroundStep(u32 type, u32 state);
    virtual bool dashStartGate(u32 type);
    // Second parameter: retail callers (findParamEntry / findParamWide, the
    // sActParamTbl19 entries for these slots) pass a 16-bit-truncated table
    // index in r5; the base bodies ignore it. name-guess: its role and type.
    virtual int fireOpenGate3(u32 param, u16 index);
    virtual int fireOpenGate2(u32 param, u16 index);
    virtual int checkDelayedAnim();
    virtual int fireFlag4D4Gt(u32 param);
    virtual int fire4D4ZeroGt(u32 param);
    virtual bool isAnimChainActive(u32 type);
    virtual bool scanActorList(u32 type);
    virtual bool tryLinkActive(u32 type);
    virtual bool isAnimBlendActive();
    virtual void initAnimState();
    virtual void stepAnimFrame();
    virtual int initAnimBlendVectors(ml::CVec3* pos, ml::CVec3* move);
    virtual void solveHeadRate();
    // name-guess: pure in the base (retail slot 0xF0 is 0); named after the
    // cf::CActParamAnimGame override.
    virtual void syncYawToLink() = 0;
    // Legacy non-virtual wrappers (kept for compatibility, now virtual above)

    // Converted free functions → members (non-virtual helpers)
    // name-guess: distance scale of the movement (the turn radius follows it).
    void setMoveRate(f32 rate) {
        field430 = rate;
        field43C = field438 * rate;
    }
    // name-guess: bit 0x40 of field0C.
    void setFlag40(int on) {
        if (on) {
            field0C.set(0x40);
        } else {
            field0C.reset(0x40);
        }
    }
    // name-guess: the owner's CfObjectImpl, told about the action's events. field04 holds
    // the same address as an integer word (see ModelDispEquip_SetActParamParent).
    void setEventReceiver(IActParamEvent* receiver) {
        field04 = reinterpret_cast<u32>(receiver);
        mData.mEvent = receiver;
    }
    void attachAnimObj(CScnItemModel* model, CScnItemAnim* anim, u8* mca);
    void releaseAnimObj(CScnItemAnim* anim);
    void pushAnimNode(CScnItemAnim* anim, u8* mca);
    void tickAnimFrame();
    void setAnimOwner(CActInput* val);
    u32 getAnimModelId();
    void startAnimModeA();
    void startAnimModeA2();
    void startAnimModeB();
    void startAnimModeC();
    int checkRenderFlag();
    // Attached-model fade query (sel picks the second fade distance).
    int callAttachFn(u32 sel);
    u32 getAnimChain();
    bool setTurnAngle(f32 value);
    void setAnimHeight(f32 val);
    void setSnapFlags(u32 param1, u32 param2, f32 value);
    void startAnimDual(u32 param);
    void setAnimCount(u32 value);
    // Effect-state bytes at +0x4BE..+0x4C0 (getAnimEff reads +0x4C0).
    void clrAnimEff();
    u32 getAnimEff();
public:
    // Real retail layout. The whole state block is part of CActParamAnim;
    // derived classes add only their own tail at +0x4E8.

    u32 field04;                // +0x04
    CActInput* owner08;  // +0x08: owner object
    CFlag32 field0C;            // +0x0C: flags
    CActParamData mData;        // +0x10..+0x36F: embedded parameter block
    s32 field370;               // +0x370
    s32 field374;               // +0x374: anim counter (setAnimCounter)
    s32 field378;               // +0x378
    s32 field37C;               // +0x37C (guard counter, fireTwinCount)
    f32 field380;               // +0x380: gravity (9.8 in the constructor)
    f32 field384;               // +0x384 (anim blend, fireBlendCust)
    f32 field388;               // +0x388 (anim speed scale, tickAnimFrame)
    f32 field38C;               // +0x38C (updateLeafDist)
    f32 field390;               // +0x390: anim speed (tickAnimFrame stores here)
    f32 field394;               // +0x394: anim speed
    f32 field398;               // +0x398
    f32 field39C;               // +0x39C
    CScnItemModel* mModel;      // +0x3A0: attached model
    CScnItemAnim* mAnim;        // +0x3A4: attached anim item (attachAnimObj)
    ml::CVec3 mVec3A8;          // +0x3A8
    ml::CVec3 mVec3B4;          // +0x3B4
    ml::CVec3 mVec3C0;          // +0x3C0
    ml::CVec3 mAnimDir;         // +0x3CC: anim direction (func_8004E9EC)
    ml::CVec3 mVec3D8;          // +0x3D8 (getPos3D8)
    ml::CVec3 mVec3E4;          // +0x3E4
    ml::CVec3 mAnimOffset;      // +0x3F0: stored anim offset
    ml::CVec3 mGroundNormal;    // +0x3FC: ground normal
    ml::CVec3 mVec408;          // +0x408
    ml::CQuat mRotQuat;         // +0x414: rotation quaternion
    ml::CVec3 mTurnAxis;        // +0x424: turn axis
    f32 field430;               // +0x430
    f32 field434;               // +0x434
    f32 field438;               // +0x438
    f32 field43C;               // +0x43C (turn radius, func_80053198)
    f32 field440;               // +0x440
    f32 field444;               // +0x444
    f32 field448;               // +0x448 (updateLeafDist: anim blend accumulator)
    f32 field44C;               // +0x44C
    f32 field450;               // +0x450
    f32 field454;               // +0x454
    f32 field458;               // +0x458
    f32 field45C;               // +0x45C (switchSubAnim blend reset)
    f32 field460;               // +0x460
    f32 field464;               // +0x464
    f32 field468;               // +0x468
    f32 field46C;               // +0x46C
    f32 field470;               // +0x470
    f32 field474;               // +0x474
    f32 field478;               // +0x478
    f32 field47C;               // +0x47C
    f32 field480;               // +0x480
    f32 field484;               // +0x484
    f32 field488;               // +0x488: last anim value (stored as f32)
    f32 field48C;               // +0x48C
    f32 field490;               // +0x490
    f32 field494;               // +0x494
    bool field498;              // +0x498 (+0x499..+0x49B alignment padding)
    f32 field49C;               // +0x49C (snap position, func_8004E9EC)
    f32 field4A0;               // +0x4A0
    f32 field4A4;               // +0x4A4 (fallback anim ratio)
    u32 field4A8;               // +0x4A8 (collision filter)
    s32 field4AC;               // +0x4AC
    u32 field4B0;               // +0x4B0 (tickAnimFrame: cleared each frame)
    u32 field4B4;               // +0x4B4 (eff timer fallback when no owner)
    u32 field4B8;               // +0x4B8 (anim id matched in fireOwnerIdGt)
    u8 field4BC;                // +0x4BC
    u8 field4BD;                // +0x4BD
    u8 field4BE;                // +0x4BE
    u8 field4BF;                // +0x4BF
    u32 field4C0;               // +0x4C0 (eff timer latched by checkDelayedAnim)
    u32 field4C4;               // +0x4C4
    s32 field4C8;               // +0x4C8 (anim request/owner id, -1 = none)
    f32 field4CC;               // +0x4CC
    f32 field4D0;               // +0x4D0
    s16 field4D4;               // +0x4D4 (signed anim guard, lha in retail)
    s16 field4D6;               // +0x4D6 (frame counter)
    s16 field4D8;               // +0x4D8 (anim-stay counter, tickAnimFrame)
    u8 field4DA;                // +0x4DA (+0x4DB alignment padding)
    s16 field4DC;               // +0x4DC (signed counter, lha in steerAnimHead)
    u32 field4E0;               // +0x4E0 (word copy in retail CMCrystalDispSub::operator=; +0x4DE padding)
    u32 field4E4;               // +0x4E4
    // Blow-away launch: forward (+0x470) and upward (+0x474) speeds that
    // fireBlendDflt turns by the +0x478 heading.
    void setLaunchSpeed(f32 forward, f32 up) {
        field470 = forward;
        field474 = up;
    }

    void clrAnimHeight();
    int isSpeedInRange();
    int isSpeedAbove();
    int isSpeedBelow();
    void shiftAnimPos();
    void steerAnimHead();
    void clampAnimMove();
    void mulAnimHeight(f32 param);
    void stopAnimMove();
    void setActiveBit(u32 param);
    f32 getAnimWalkKmh();
    void addAnimHeight(f32 amount);
    void switchSubAnim(u32 param, u32 sel, CScnItemAnim* anim, u32 useDefaultScale);
    void func_800504DC();
    void func_80053198(ml::CVec3* v);
    void blendAnimHeading();
    void updateLeafDist();
    f32 getSnapScale() { return field4A0; }
    int alignAnimQuat(const ml::CVec3* dirParam);
    void setBlendGate(s32 param);
    void setAttachRate(f32 value);
    CActParamData* getAnimChild();
    CActInput* getAnimOwner() { return owner08; }
    f32 getTurnTarget() { return field444; }
    f32 getAnimPlayRate();
    bool setAnimSubPos(const ml::CVec3& value);
    bool setAnimLastPos(const ml::CVec3& value);
    // name-guess inline accessors: trackGroundAt's three ground steps need the
    // read, the write and the position call as separate inlined functions.
    f32 getGroundHeight() const { return field488; }
    void setGroundHeight(f32 height) { field488 = height; }
    void moveTo(const ml::CVec3& pos) { setAnimSubPos(pos); }
    // Same for initAnimBlendVectors: retail loads these before the constants
    // and globals of the expression they are in. Names from their use there:
    // the height the current jump or fall left the ground, and the collision
    // sphere's radius, start height and lift for ScnRes_ResolveGroundHeight.
    // getMoveSpeedScale: factor of the stick speed on a wall (runBattleMove).
    f32 getStartHeight() const { return field464; }
    // name-guess: stepAnimState's movement gate. Retail reads the height twice there, once through
    // a const member, and stores the result of the fall test before it looks at the gap.
    const ml::CVec3& getAnimPos() const { return mVec3A8; }
    bool isFalling() const { return mVec3D8.y < sAnimGateThreshold && mVec3C0.y <= -3.0f; }
    // name-guess: play-speed factors of the leaf anim (updateLeafDist, switchSubAnim).
    f32 getAnimSpeedScale() const { return field388; }
    f32 getLeafScale() const { return field38C; }
    // name-guess: scale of the attached model, 1 when bit 0x10000 of field0C says to ignore it.
    f32 getModelScale() const { return field0C.test(0x10000) ? 1.0f : mModel->mScale.x; }
    // name-guess: movement of this frame at the current speed (field48C) and whether
    // it stays below walking distance (field498).
    void updateStepLength();
    // name-guess: attribute word of the ground contact.
    s32 getGroundAttr() const { return field4AC; }
    // name-guess: factor of the sideways swing in shiftAnimPos-style moves (field398).
    f32 getSwingScale() const { return field398; }
    f32 getMoveKmh() const { return field43C; }
    f32 getMoveSpeedScale() const { return field394; }
    f32 getCollisionRadius() const { return field494; }
    f32 getCollisionHeight() const { return field490; }
    f32 getCollisionOffset() const { return field484; }
};


// getSubObjPlus14 is now CActParamData::getSubObjPlus14.
// resetParamSubB is a CActParamData member (CActParamData.hpp).
// flushParamPair is now CActParamData::flushParamPair.
extern "C" void startAnimSlot(CActParamAnim* obj, u32 anim, u32 noBlend, s32 tag, int seed);
extern u8 sAnimGateFlag;

// Same-TU helpers called from stepAnimFrame.

// (dead premangled decls removed)

// Child-data gate helpers called with the embedded CActParamData (+0x10).
// getParamRefS16A / getParamRefS16B are now CActParamData members.

// Helpers used by steerAnimHead / stepAnimFrame.
f32 getAnimMinSpeed();
extern "C" u32 testAnimMoveBit(const CActParamAnim* anim);
// Copies the vector's words into the anim's +0x3C0 triplet.
extern "C" void setAnimPosVec(CActParamAnim* anim, const ml::CVec3* pos);

// Extra sdata2/sdata float constants.

// nw4r debug strings used by the FSqrt-style assert (file/msg pair).
// nw4r acos-domain assert strings (alignAnimQuat, line 0xef).

