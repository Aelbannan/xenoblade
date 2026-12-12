#pragma once

#include <types.h>

#include "libs/monolib/src/scn/CScn_80496B0C.hpp"
#include "kyoshin/action/CActParamData.hpp"

#include "monolib/math/CVec3.hpp"  // ml::CVec3 for alignAnimQuat (same-TU helper)
#include "monolib/math/CAttrTransform.hpp"
#include "monolib/math/CQuat.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)

class CActParamAnim; // real retail class; owning declaration for global-scope users
struct CActParamAnimOwner; // pointer-only owner of the anim-state region


// Word-copy view of the sub-object returned by simGetLeafActData: the anim
// position triple lives at +0xC..+0x14 (setTurnScale copies it as words).
struct CActParamAnimObjVec {
    u8 _pad_00[0x0C];
    u32 x;   // +0xC
    u32 y;   // +0x10
    u32 z;   // +0x14
};

// Raw 32-bit word view of a position/scale triple. setAnimSubPos/B40C copy
// these as plain words (lwz/stw in retail), while field488 in the state view
// reinterprets the y word as f32.
struct CActParamAnimData3 {
    u32 x;
    u32 y;
    u32 z;
};

// Float-typed view of the anim-state region used by the initAnimState
// initializer: offsets that CActParamData declares as u32 (word
// copies in setAnimSubPos/B40C) are written/read as floats here (lfs/stfs
// in retail), and the tail region +0x3C8..+0x4E4 is exposed as named fields.
struct CActParamAnimInitView {
    u8 _pad_00[0x04];
    u32 field04;            // +0x04
    u32 field08;            // +0x08
    u32 field0C;            // +0x0C
    u8 _pad_10[0x370 - 0x10];
    s32 field370;           // +0x370
    s32 field374;           // +0x374
    s32 field378;           // +0x378
    s32 field37C;           // +0x37C
    f32 field380;           // +0x380
    f32 field384;           // +0x384
    f32 field388;           // +0x388
    f32 field38C;           // +0x38C
    f32 field390;           // +0x390
    f32 field394;           // +0x394
    f32 field398;           // +0x398
    f32 field39C;           // +0x39C
    u8* object3A0;          // +0x3A0
    u32 state3A4;           // +0x3A4
    f32 field3A8;           // +0x3A8 (float view)
    f32 field3AC;           // +0x3AC (float view)
    f32 field3B0;           // +0x3B0 (float view)
    f32 field3B4;           // +0x3B4 (float view)
    f32 field3B8;           // +0x3B8 (float view)
    f32 field3BC;           // +0x3BC (float view)
    f32 field3C0;           // +0x3C0
    f32 field3C4;           // +0x3C4
    f32 field3C8;           // +0x3C8
    f32 field3CC;           // +0x3CC
    f32 field3D0;           // +0x3D0
    f32 field3D4;           // +0x3D4
    f32 field3D8;           // +0x3D8
    f32 field3DC;           // +0x3DC
    f32 field3E0;           // +0x3E0
    f32 field3E4;           // +0x3E4
    f32 field3E8;           // +0x3E8
    f32 field3EC;           // +0x3EC
    f32 field3F0;           // +0x3F0
    f32 field3F4;           // +0x3F4
    f32 field3F8;           // +0x3F8
    f32 field3FC;           // +0x3FC
    f32 field400;           // +0x400
    f32 field404;           // +0x404
    f32 field408;           // +0x408
    f32 field40C;           // +0x40C
    f32 field410;           // +0x410
    f32 field414;           // +0x414
    f32 field418;           // +0x418
    f32 field41C;           // +0x41C
    f32 field420;           // +0x420
    f32 field424;           // +0x424
    f32 field428;           // +0x428
    f32 field42C;           // +0x42C
    f32 field430;           // +0x430
    f32 field434;           // +0x434
    f32 field438;           // +0x438
    f32 field43C;           // +0x43C
    f32 field440;           // +0x440
    f32 field444;           // +0x444
    f32 field448;           // +0x448
    f32 field44C;           // +0x44C
    f32 field450;           // +0x450
    f32 field454;           // +0x454
    f32 field458;           // +0x458
    f32 field45C;           // +0x45C
    f32 field460;           // +0x460
    f32 field464;           // +0x464
    f32 field468;           // +0x468
    f32 field46C;           // +0x46C
    f32 field470;           // +0x470
    f32 field474;           // +0x474
    f32 field478;           // +0x478
    f32 field47C;           // +0x47C
    f32 field480;           // +0x480
    f32 field484;           // +0x484
    f32 field488;           // +0x488
    f32 field48C;           // +0x48C
    f32 field490;           // +0x490
    f32 field494;           // +0x494
    u8 field498;            // +0x498
    u8 _pad_499[0x49C - 0x499];
    f32 field49C;           // +0x49C
    f32 field4A0;           // +0x4A0
    f32 field4A4;           // +0x4A4
    u32 field4A8;           // +0x4A8
    u32 field4AC;           // +0x4AC
    u32 field4B0;           // +0x4B0
    u32 field4B4;           // +0x4B4
    u32 field4B8;           // +0x4B8
    u8 field4BC;            // +0x4BC
    u8 field4BD;            // +0x4BD
    u8 field4BE;            // +0x4BE
    u8 field4BF;            // +0x4BF
    u32 field4C0;           // +0x4C0
    u32 field4C4;           // +0x4C4
    s32 field4C8;           // +0x4C8
    f32 field4CC;           // +0x4CC
    f32 field4D0;           // +0x4D0
    s16 field4D4;           // +0x4D4
    s16 field4D6;           // +0x4D6
    s16 field4D8;           // +0x4D8
    u8 field4DA;            // +0x4DA
    u8 _pad_4DB;            // +0x4DB
    u16 field4DC;           // +0x4DC
    u8 _pad_4DE[0x4E4 - 0x4DE];
    u32 field4E4;           // +0x4E4
};

// Cast-only view of the attached sub-object region read by updateLeafDist:
// the anim divisor value at +0x304.
struct CActParamAnimSubObjView {
    u8 _pad_000[0x304];
    f32 field304;   // +0x304
};

// C-linkage callees in sibling units (retail names, keep verbatim).
extern "C" float simGetLeafAnimDist(void* object);
int scn80496HasChild2Node(u8* object);
extern "C" float simGetLeafAnimDist4(u8* object);
extern "C" int simRefreshFadeDist(u8* object);
extern "C" int simRefreshFadeDist2(u8* object, u32 param);
// evalParamBySlot / getParamByteSel / saveParamShadow / clearParamTags /
// resetParamShorts / hasParamSubObjB / checkParamBlks / clearParamShadow
// are now real CActParamData members in kyoshin/action/CActParamData.hpp.
u32 evalParamChain(void* data, u32* out, u32 param, u32 flag, u32 zero);
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
bool setAnimSubPos(CActParamAnim* self, const CActParamAnimData3* value);
bool setAnimLastPos(CActParamAnim* self, const CActParamAnimData3* value);
bool setTurnScale(CActParamAnim* self, f32 value);
// memberized: void clrAnimHeight(CActParamAnim* self);

// memberized: extern "C" void blendAnimHeading(CActParamAnim* self);
// memberized: extern "C" void updateLeafDist(CActParamAnim* self);
// pushParamNode: C++ helper (kyoshin/action/CActParamData.hpp).
extern "C" void* Scn_FindCamItem(void* obj, int index);
#include "kyoshin/cf/CtrlMoveBase.hpp" // canonical ScnRes_VertRayForward_E398 decl
extern "C" void ScnRes_CopyEntryHead(void* out, int a);
extern "C" void ScnRes_CopyEntryMid(void* out, int a);

// Deleted fake views folded onto owning class virtuals (see CActParamAnimForeign split)

// Notify target behind CActParamAnim::object3A0+0x7EC (reached via the
// +0x3A0 attached sub-object). Retail dispatches vtable+0x08 with an int
// fall-state gate (func_8005D2C4), +0x14 with a position vector
// (trackGroundAt/func_8005EEB4), and +0x18 with an int flag
// (func_8005EEB4). The +0x0C/+0x10 slots mirror CObjectState

// from the anim TUs.
class CActParam7ECTarget {
public:
    // Widened: CfObjectMove::CfObjectMove_initAnimTarget passes (1, lbl_eu_8066AF20).
    // AnimGame fall-notify forwards f4F8 so f1 stays live from the compare
    // (retail: no second lfs before +0x08 bctrl).
    virtual void func08(u32 arg, float f); // +0x08 fall-state / scale gate
    virtual int func0C(int arg);        // +0x0C (mirrors CObjectState UVF2)
    virtual void func10(u32 arg);       // +0x10 (mirrors CObjectState UVF3)
    virtual void func14(const void* vec);  // +0x14 position notify
    virtual void func18(int arg);       // +0x18 flag
    u8 unk04[0x26];                     // +0x04..+0x29
    u8 field2A;                         // +0x2A anim sub-target flag byte
};


// Interface base named by retail RTTI (__RTTI__14IActParamShift, the only
// entry of CActParamAnim's class hierarchy; JP typestr IActParamShift).
// name-guess: members unknown; only the virtual destructor is assumed.
class __declspec(novtable) IActParamShift {
public:
    virtual ~IActParamShift() {}
};

class CActParamAnim : public IActParamShift {
public:
    CActParamAnim();
    virtual ~CActParamAnim();
    virtual float getAttachedAnimTime();
    virtual float getAttachedAnimScale();
    virtual float getAttachedAnimRate();
    virtual void clearAnimState();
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
    virtual bool clearFlag80000() = 0;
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
    virtual bool isAnimFrameActive();
    virtual bool isAnimTransActive();
    virtual bool isAnimUpdateActive(u32 param, u32 sel);
    virtual bool isAnimScaleActive(u32 param, u32 sel);
    virtual bool isAnimRotateActive(u32 param, u32 sel);
    virtual bool isAnimEffectActive();
    // Second parameter: retail callers (findParamEntry / findParamWide, the
    // sActParamTbl19 entries for these slots) pass a 16-bit-truncated table
    // index in r5; the base bodies ignore it. name-guess: its role and type.
    virtual int fireOpenGate3(u32 param, u16 index);
    virtual int fireOpenGate2(u32 param, u16 index);
    virtual int checkDelayedAnim();
    virtual int fireFlag4D4Gt(u32 param);
    virtual int fire4D4ZeroGt(u32 param);
    virtual bool isAnimChainActive();
    virtual bool isAnimLoopActive();
    virtual bool isAnimMotionActive();
    virtual bool isAnimBlendActive();
    virtual void initAnimState();
    virtual void stepAnimFrame();
    virtual int initAnimBlendVectors(const ml::CVec3* a, const ml::CVec3* b);
    virtual void solveHeadRate();
    // name-guess: pure in the base (retail slot 0xF0 is 0); named after the
    // cf::CActParamAnimGame override.
    virtual void syncYawToLink() = 0;
    // Legacy non-virtual wrappers (kept for compatibility, now virtual above)

    // Converted free functions → members (non-virtual helpers)
    float getScale();
    int checkRenderFlag();
    float getField10();
public:
    // Real retail layout. The whole state block is part of CActParamAnim;
    // derived classes add only their own tail at +0x4E8.

    u32 field04;                // +0x04
    CActParamAnimOwner* owner08;  // +0x08: owner object
    u32 field0C;                // +0x0C: flags
    CActParamData mData;        // +0x10..+0x36F: embedded parameter block
    s32 field370;               // +0x370
    s32 field374;               // +0x374: anim counter (setAnimCounter)
    s32 field378;               // +0x378
    s32 field37C;               // +0x37C (guard counter, fireTwinCount)
    f32 field380;               // +0x380
    f32 field384;               // +0x384 (anim blend, fireBlendCust)
    f32 field388;               // +0x388 (anim speed scale, tickAnimFrame)
    f32 field38C;               // +0x38C (updateLeafDist)
    f32 field390;               // +0x390: anim speed (tickAnimFrame stores here)
    f32 field394;               // +0x394: anim speed
    f32 field398;               // +0x398
    f32 field39C;               // +0x39C
    u8* object3A0;              // +0x3A0: attached sub-object
    u32 state3A4;               // +0x3A4: sub-object state
    f32 field3A8;               // +0x3A8
    f32 field3AC;               // +0x3AC
    f32 field3B0;               // +0x3B0
    f32 field3B4;               // +0x3B4
    f32 field3B8;               // +0x3B8
    f32 field3BC;               // +0x3BC
    f32 field3C0;               // +0x3C0
    f32 field3C4;               // +0x3C4
    f32 field3C8;               // +0x3C8
    f32 field3CC;               // +0x3CC (anim direction x, func_8004E9EC)
    f32 field3D0;               // +0x3D0 (anim direction y)
    f32 field3D4;               // +0x3D4 (anim direction z, func_8004E9EC)
    f32 field3D8;               // +0x3D8
    f32 field3DC;               // +0x3DC
    f32 field3E0;               // +0x3E0
    f32 field3E4;               // +0x3E4
    f32 field3E8;               // +0x3E8
    f32 field3EC;               // +0x3EC
    f32 field3F0;               // +0x3F0 (stored anim offset x)
    f32 field3F4;               // +0x3F4
    f32 field3F8;               // +0x3F8
    f32 field3FC;               // +0x3FC (ground normal x)
    f32 field400;               // +0x400
    f32 field404;               // +0x404
    f32 field408;               // +0x408
    f32 field40C;               // +0x40C
    f32 field410;               // +0x410
    f32 field414;               // +0x414 (rotation quat x)
    f32 field418;               // +0x418 (rotation quat y)
    f32 field41C;               // +0x41C (rotation quat z)
    f32 field420;               // +0x420 (rotation quat w)
    f32 field424;               // +0x424 (turn axis x)
    f32 field428;               // +0x428 (turn axis y)
    f32 field42C;               // +0x42C (turn axis z)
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
    u8 field498;                // +0x498
    u8 _pad_499[0x49C - 0x499];
    f32 field49C;               // +0x49C (snap position, func_8004E9EC)
    f32 field4A0;               // +0x4A0
    f32 field4A4;               // +0x4A4 (fallback anim ratio)
    u32 field4A8;               // +0x4A8 (collision filter)
    u32 field4AC;               // +0x4AC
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
    u8 field4DA;                // +0x4DA
    u8 _pad_4DB;                // +0x4DB
    u16 field4DC;               // +0x4DC
    u8 _pad_4DE[0x4E4 - 0x4DE]; // +0x4DE..+0x4E3
    u32 field4E4;               // +0x4E4
    // Contiguous triples are also addressed as vectors by the action code.
    ml::CVec3& vec3A8()  { return *reinterpret_cast<ml::CVec3*>(&field3A8); }
    ml::CVec3& vec3B4()  { return *reinterpret_cast<ml::CVec3*>(&field3B4); }
    ml::CVec3& vec3C0()  { return *reinterpret_cast<ml::CVec3*>(&field3C0); }
    ml::CVec3& vec3CC()  { return *reinterpret_cast<ml::CVec3*>(&field3CC); }
    ml::CVec3& vec3D8()  { return *reinterpret_cast<ml::CVec3*>(&field3D8); }
    ml::CVec3& vec3E4()  { return *reinterpret_cast<ml::CVec3*>(&field3E4); }
    ml::CVec3& vec3F0()  { return *reinterpret_cast<ml::CVec3*>(&field3F0); }
    ml::CVec3& vec3FC()  { return *reinterpret_cast<ml::CVec3*>(&field3FC); }
    ml::CQuat& quat414() { return *reinterpret_cast<ml::CQuat*>(&field414); }
    ml::CVec3& vec424()  { return *reinterpret_cast<ml::CVec3*>(&field424); }

    void clrAnimHeight();
    int isSpeedInRange();
    int isSpeedBelow();
    void shiftAnimPos();
    void steerAnimHead();
    void clampAnimMove();
    void mulAnimHeight(f32 param);
    void stopAnimMove();
    void setActiveBit(u32 param);
    f32 getAnimWalkKmh();
    void addAnimHeight(f32 amount);
    void switchSubAnim(u32 param, u32 sel, u32 resId, u32 useDefaultScale);
    void func_800504DC();
    void func_80053198(ml::CVec3* v);
    void blendAnimHeading();
    void updateLeafDist();
    f32 getSnapScale();
    int alignAnimQuat(const ml::CVec3* dirParam);
    void setBlendGate(s32 param);
    void setAttachRate(f32 value);
    CActParamData* getAnimChild();
    CActParamAnimOwner* getAnimOwner();
    f32 getTurnTarget();
    f32 getAnimPlayRate();
};

// Same-TU helper (target us-80053ac8), forward-declared for solveHeadRate.
// extern "C" so the call-site reloc keeps the retail name verbatim.
// memberized: extern "C" int alignAnimQuat(CActParamAnim* self, const ml::CVec3* dirParam);

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
void* simGetLeafActData(void* object);
extern "C" u32 GetResAnmChrNumEntries__Q34nw4r3g3d7ResFileCFv(u8* resFile);
extern "C" void simRefreshFlag8(void* obj, f32 value);
extern "C" void simBindChrAnimChain(void* obj, u32 resId, u32 animIdx, u16 frame, s16 half);
extern "C" void simBindChrAnim(void* obj, u32 resId, u32 animIdx, u16 frame, u32 gateBit, u32 flag,
                              s16 half);
extern "C" int scn80496IsComplete(u8* obj);

// getSubObjPlus14 is now CActParamData::getSubObjPlus14.
// resetParamSubB is a CActParamData member (CActParamData.hpp).
// flushParamPair is now CActParamData::flushParamPair.
extern "C" void startAnimSlot(CActParamAnim* self, u32 anim, u32 noBlend, s32 tag, int seed);
// memberized: extern "C" void switchSubAnim(CActParamAnim* self, u32 a, u32 b, u32 c, u32 d);
// memberized: extern "C" void updateLeafDist(CActParamAnim* self);
extern "C" u32 ScnRes_ResolveGroundHeight(void* a, void* b, u32 c, u32 d, u32 e, u32 f,
                              f32 g, f32 h, f32 i, f32 j, f32 k);
extern "C" u8 lbl_eu_80663D4C;
// sdata2 tuning constants passed by initAnimBlendVectors (kept as labels
// until steerAnimHead's pool residual is fixed).
extern float lbl_eu_80665EB8;
extern const float lbl_eu_80665EA0; // const: lets MWCC hoist the sdata2 load like a pool constant (MWCC_REF §SDA hoist)
extern float lbl_eu_80663D48; // (sdata anim gate, sinit_800539E0 + stepAnimState)
extern float lbl_eu_80665F3C;
extern float lbl_eu_80665F6C;
extern float lbl_eu_80665F70;

// Same-TU helpers called from stepAnimFrame.
// memberized: void func_800504DC(CActParamAnim* self);
// memberized: void func_80053198(CActParamAnim* self, ml::CVec3* v);

// (dead premangled decls removed)
// (line-neutral)
// (line-neutral)
// (line-neutral)

// Child-data gate helpers called with the embedded CActParamData (+0x10).
// getParamRefS16A / getParamRefS16B are now CActParamData members.
// (line-neutral)

// C-linkage imports used by steerAnimHead / stepAnimFrame.
// memberized: extern "C" CActParamData* getAnimChild(CActParamAnim* self);
extern "C" int testAnimBit5(CActParamData* data);
extern "C" int testAnimBit13(CActParamData* data);
// memberized: extern "C" f32 getAnimPlayRate(CActParamAnim* self);
// memberized: extern "C" f32 getSnapScale(CActParamAnim* self);
// memberized: extern "C" f32 getTurnTarget(CActParamAnim* self);
// memberized: extern "C" CActParamAnimOwner* getAnimOwner(CActParamAnim* self);
extern "C" int testFlagMask(u32* flags, u32 mask);
extern "C" void clearFlagMask(u32* flags, u32 mask);
extern "C" f32 getOwnerFloat(CActParamAnimOwner* obj);
extern "C" int takeAnimBit18(CActParamData* data);
extern "C" int testAnimBit16(CActParamData* data);
extern "C" void copyVec3f(f32* out, const f32* src);
extern "C" void* copyVec3Words(void* dst, const void* src);
extern "C" void* writeVec3f(void* out, f32 a, f32 b, f32 c);
extern "C" void noopAnimQuat(void* q);
extern "C" void noopAnimVec3(void* q);
extern "C" f32 atan2AnimFIdx(f32 a, f32 b);
extern "C" ml::CVec3* normVec3(ml::CVec3* vec);
extern "C" f32 sinAnimFIdx(f32 angle);
extern "C" f32 cosAnimFIdx(f32 angle);
// memberized: extern "C" f32 getAnimWalkKmh(CActParamAnim* self);
extern "C" void storeObjVec3(void* dstObj, const f32* srcVec);
extern "C" void* crossVec3(void* self, const void* a, const void* b);
extern "C" void quatFromToVec(Quaternion* out, const Vec* a, const Vec* b);
extern "C" void makeAxisAngleQ(Quaternion* out, const Vec* axis, f32 angle);
extern "C" Quaternion* mulQuatSelf(Quaternion* self, const Quaternion* param);
extern "C" void storeAnimQuat(ml::CAttrTransform* transform, const ml::CQuat* quat);
// Global-scope C++ declaration: mangles to the retail symbol getScnHandle__Fv.
void* getScnHandle();
int ScnData_FwdBC9A0();

// Extra sdata2/sdata float constants.
extern float lbl_eu_8066AF20;

// nw4r debug strings used by the FSqrt-style assert (file/msg pair).
// nw4r acos-domain assert strings (alignAnimQuat, line 0xef).

