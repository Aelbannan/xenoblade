#pragma once

namespace cf { class CfObjectMove; }
#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
// CfSoundMan is included by the .cpp; keeping it out of this widely-included
// header avoids pulling real nw4r/ut headers into TU-local ut:: color views.


// Internal driver struct for CfObjectImplMove.
// Function CfObjectImplMove::matchIdSetRegion accesses a sub-object at +0x14 and reads a uint at +0xc4.
struct CfObjectImplMoveSubObj;
namespace cf { class CActParamAnimGame; }
struct CfObjectImplMoveData {
    u8 _00_13[0x14];              // 0x00-0x13
    CfObjectImplMoveSubObj* mSubObj;                // 0x14, sub-object with field at +0xc4

};

class CfMoveFieldE4;
// Forward views used by the class declarations below.
struct CfVf218Result;
struct CfBoundObj;

// Vtable-view replacement for the driver sub-object dispatch: genuine virtual
// calls reproduce retail's r12 dispatch (lwz r12,0(rX); lwz r12,slot(r12)).
// Slots 0xAC/0x128 return position objects, slot 0x220 takes the move id.
class CfObjectImplMoveSubObj {
public:
    virtual void* f00(); virtual u32 f01(u32 a); virtual void* f02(u32 a); virtual void* f03();
    virtual void* f04(u32 a); virtual void* f05(); virtual void* f06(u32 a);
    virtual void* f07(u32 a);
    virtual void* f08(); virtual void* f09(); virtual void* f10(); virtual void* f11();
    virtual void* f12(); virtual void* f13(); virtual void* f14(); virtual void* f15();
    virtual void* f16(); virtual void* f17(); virtual void* f18(); virtual void* f19();
    virtual void* f20(); virtual void* f21(); virtual void* f22(); virtual void* f23();
    virtual void* f24(); virtual void* f25(); virtual void* f26(); virtual void* f27();
    virtual void* f28(); virtual void* f29(); virtual void* f30(); virtual void* f31();
    virtual void* f32(); virtual void* f33(); virtual void* f34(); virtual void* f35();
    virtual void* f36(); virtual void* f37(); virtual void* f38(); virtual void* f39();
    virtual void* f40();
    virtual void* vfnAC();            // index 41 -> vtable 0xac
    virtual void* f42(); virtual void* f43(); virtual void* f44(); virtual void* f45();
    virtual void* f46(); virtual void* f47(); virtual void* f48(); virtual void* f49();
    virtual void* f50(); virtual void* f51(); virtual void* f52(); virtual void* f53();
    virtual void* f54();
    virtual CfMoveFieldE4* vfnE4();   // index 55 -> vtable 0xe4 (returns the field-E4 object)
    virtual void* f56(); virtual void* f57();
    virtual void* f58(); virtual void* f59(); virtual void* f60(); virtual void* f61();
    virtual void* f62(); virtual void* f63(); virtual void* f64(); virtual void* f65();
    virtual void* f66(); virtual void* f67(); virtual void* f68(); virtual void* f69();
    virtual void* f70(); virtual void* f71();
    virtual void* vfn128();           // index 72 -> vtable 0x128
    virtual void* f73(); virtual void* f74(); virtual void* f75(); virtual void* f76();
    virtual void* f77(); virtual void* f78(); virtual void* f79(); virtual void* f80();
    virtual void* f81(); virtual void* f82(); virtual void* f83(); virtual void* f84();
    virtual void* f85(); virtual void* f86(); virtual void* f87(); virtual void* f88();
    virtual void* f89(); virtual void* f90(); virtual void* f91(); virtual void* f92();
    virtual void* f93(); virtual void* f94(); virtual void* f95(); virtual void* f96();
    virtual void* f97(); virtual void* f98(); virtual void* f99(); virtual void* f100();
    virtual void* f101(); virtual void* f102(); virtual void* f103(); virtual void* f104();
    virtual void* f105(); virtual void* f106(); virtual void* f107(); virtual void* f108();
    virtual void* f109(); virtual void* f110(); virtual void* f111(); virtual void* f112();
    virtual void* f113(); virtual void* f114(); virtual void* f115(); virtual void* f116();
    virtual void* f117(); virtual void* f118(); virtual void* f119(); virtual void* f120();
    virtual void* f121(); virtual void* f122(); virtual void* f123(); virtual void* f124();
    virtual void* f125();
    virtual void* vfn200();           // index 126 -> vtable 0x200
    virtual void vfn204(u32 cmd, int a, int b, int c, int d); // index 127 -> vtable 0x204
    virtual void vfn208(u32 cmd);     // index 128 -> vtable 0x208
    virtual void vfn20C(u32 cmd);     // index 129 -> vtable 0x20c
    virtual u32 vfn210(u32 cmd);      // index 130 -> vtable 0x210
    virtual void* f131(); virtual void* f132();
    virtual void* f133();
    virtual void* vfn220(u16 id);     // index 134 -> vtable 0x220

    // vptr occupies 0x00-0x03; fields keep their absolute retail offsets.
    u8 _04_63[0x60];              // 0x04-0x63
    u32 field_0x64;               // 0x64 (flags: bit 1 = 0x2, bit 7 = 0x80)
    u8 _68_6B[0x6c - 0x68];       // 0x68-0x6b
    u32 mPresentFlags;            // 0x6c (presentation flag word)
    u32 field_0x70;               // 0x70 (packed resource token)
    u32 field_0x74;               // 0x74 (sound-arg handle word)
    u8 _78_8B[0x8c - 0x78];       // 0x78-0x8b
    u16 field_0x8C;               // 0x8c (halfword compared against 6)
    u8 _8E_8F[2];                 // 0x8e-0x8f
    u32 field_0x90;               // 0x90 (status word)
    u8 _94_97[0x98 - 0x94];       // 0x94-0x97
    unsigned int field_0x98;      // 0x98 (event / handle id; also an object ptr in CfObjectImplMove::syncEffectState)
    u8 _9C_C3[0x28];              // 0x9c-0xc3
    cf::CActParamAnimGame* mSomeId; // 0xc4 primary anim target (CfObjectMove::mTarget[0]); events are matched against it
    u8 _C8_6F7[0x6f8 - 0xc8];     // 0xc8-0x6f7
    void* field_0x6F8;            // 0x6f8 (partner object, vtable slot 0xa8)
    void* field_0x6FC;            // 0x6fc (partner object, vtable slot 0xa8)
};

// Partner objects at driver +0x6F8 / +0x6FC: slot 0xA8 returns the object
// handed to bindPartnerO_.
class CfMoveDriverSubObj {
public:
    virtual void* f00(); virtual void* f01(); virtual void* f02(); virtual void* f03();
    virtual void* f04(); virtual void* f05(); virtual void* f06(); virtual void* f07();
    virtual void* f08(); virtual void* f09(); virtual void* f10(); virtual void* f11();
    virtual void* f12(); virtual void* f13(); virtual void* f14(); virtual void* f15();
    virtual void* f16(); virtual void* f17(); virtual void* f18(); virtual void* f19();
    virtual void* f20(); virtual void* f21(); virtual void* f22(); virtual void* f23();
    virtual void* f24(); virtual void* f25(); virtual void* f26(); virtual void* f27();
    virtual void* f28(); virtual void* f29(); virtual void* f30(); virtual void* f31();
    virtual void* f32(); virtual void* f33(); virtual void* f34(); virtual void* f35();
    virtual void* f36(); virtual void* f37(); virtual void* f38(); virtual void* f39();
    virtual void* vfnA8();            // index 40 -> vtable 0xa8
};

// Move/effect object returned by the driver dispatch (CfObjectEff family):
// slot 0x9C receives a position vector, slot 0x194 a flag word; +0x94 holds
// the child-effect pointer fed to schedSetStepIntervals.
class CfMoveEffObj {
public:
    virtual void* f00(); virtual void* f01(); virtual void* f02(); virtual void* f03();
    virtual void* f04(); virtual void* f05(); virtual void* f06(); virtual void* f07();
    virtual void* f08(); virtual void* f09(); virtual void* f10(); virtual void* f11();
    virtual void* f12(); virtual void* f13(); virtual void* f14(); virtual void* f15();
    virtual void* f16(); virtual void* f17(); virtual void* f18(); virtual void* f19();
    virtual void* f20(); virtual void* f21(); virtual void* f22(); virtual void* f23();
    virtual void* f24(); virtual void* f25(); virtual void* f26(); virtual void* f27();
    virtual void* f28(); virtual void* f29(); virtual void* f30(); virtual void* f31();
    virtual void* f32(); virtual void* f33(); virtual void* f34(); virtual void* f35();
    virtual void* f36();
    virtual void vfn9C(struct CfMoveVec3f* vec);  // index 37 -> vtable 0x9c
    virtual void* f38(); virtual void* f39(); virtual void* f40(); virtual void* f41();
    virtual void* f42(); virtual void* f43(); virtual void* f44(); virtual void* f45();
    virtual void* f46(); virtual void* f47(); virtual void* f48(); virtual void* f49();
    virtual void* f50(); virtual void* f51(); virtual void* f52(); virtual void* f53();
    virtual void* f54(); virtual void* f55(); virtual void* f56(); virtual void* f57();
    virtual void* f58(); virtual void* f59(); virtual void* f60(); virtual void* f61();
    virtual void* f62(); virtual void* f63(); virtual void* f64(); virtual void* f65();
    virtual void* f66(); virtual void* f67(); virtual void* f68(); virtual void* f69();
    virtual void* f70(); virtual void* f71(); virtual void* f72(); virtual void* f73();
    virtual void* f74(); virtual void* f75(); virtual void* f76(); virtual void* f77();
    virtual void* f78(); virtual void* f79(); virtual void* f80(); virtual void* f81();
    virtual void* f82(); virtual void* f83(); virtual void* f84(); virtual void* f85();
    virtual void* f86(); virtual void* f87(); virtual void* f88(); virtual void* f89();
    virtual void* f90(); virtual void* f91(); virtual void* f92(); virtual void* f93();
    virtual void* f94(); virtual void* f95(); virtual void* f96(); virtual void* f97();
    virtual void* f98();
    virtual void vfn194(u32 a);           // index 99 -> vtable 0x194

    u8 _04_93[0x90];               // 0x04-0x93
    void* field_0x94;              // 0x94 (child effect)
};

// Event object reached via CfObjectImplMoveSubObj::field_0x98 (CfObjectImplMove::syncEffectState):
// vtable slot 0x88 is dispatched with a u32 argument; slot 0x4c (f17) returns
// a float compared against lbl_eu_80666C88 by CfObjectImplMove::driveRequest.
class CfMoveEventObj {
public:
    virtual void* f00();   virtual void* f01();   virtual void* f02();   virtual void* f03();
    virtual void* f04();   virtual void* f05();   virtual void* f06();   virtual void* f07();
    virtual void notify(const char* msg, int flag); // index 8 -> vtable 0x28
    virtual void* f09();   virtual void* f10();   virtual void* f11();
    virtual void* f12();   virtual void* f13();   virtual void* f14();   virtual void* f15();
    virtual void* f16();   virtual f32 f17();    // index 17 -> vtable 0x4c (returns float)
    virtual void* f18();   virtual void* f19();   virtual void* f20();
    virtual void setTalkLevel(f32 level); // index 21 -> vtable 0x5c
    virtual void* f22();   virtual void* f23();   virtual void* f24();   virtual void* f25();
    virtual void* f26();   virtual void* f27();   virtual void* f28();   virtual void* f29();
    virtual void* f30();   virtual void* f31();
    virtual void vfn88(u32 a);    // index 32 -> vtable 0x88
};

// Battle-state block behind CActorParam_UnkStruct1::unk50 (getBattleStats): kind byte at +0x43,
// count byte at +0x44.
struct CfMoveBattleState {
    u8 _00_42[0x43];              // 0x00-0x42
    u8 field_0x43;                // 0x43 (kind: 1 -> count from +0x44, 2 -> 1)
    u8 field_0x44;                // 0x44 (count value)
};

// View of the CActorParam_UnkStruct1 entry returned by CActorParam_UnkVirtualFunc130 (vtable 0x29c): word written at +0x4
// by CfObjectImplMove::syncBattleRoster's loop.
struct CfMoveVf29CItem {
    u8 _00_03[0x4];               // 0x00-0x03
    void* field_0x4;              // 0x4
    u8 _08_47[0x48 - 0x8];
    u16 field_0x48;               // 0x48 (state halfword)
    u8 _4A_4F[0x50 - 0x4a];
    void* field_0x50;             // 0x50 (chained item pointer)
    u8 _54_73[0x74 - 0x54];
    u32 field_0x74;               // 0x74 (flag word; dispatchEvent clears bit groups)
    u32 field_0x78;               // 0x78 (flag word)
};

// Result of the actor vtable slot 0xe4: vtable slot 0x10 (index 2)
// called with no args (CfObjectImplMove::updateState).
class CfMoveFieldE4 {
public:
    virtual void e00();           // index 0
    virtual void e04();           // index 1
    virtual void e10();           // index 2 -> vtable 0x10
    virtual void e14();           // index 3 -> vtable 0x14
};

// Request parameter consumed by CfObjectImplMove::driveRequest: mode byte at +0xA, move id at
// +0xC, flag/type byte at +0xE (bit 7 = flag, low 7 bits = effect type), and
// a count byte at +0xF.
struct CfMoveParam {
    u8 _00_09[0xa];               // 0x00-0x09
    u8 field_0xA;                 // 0xa (mode: 0 = manager lookup, 1 = driver dispatch, 2 = manager pair)
    u8 _pad0B;                    // 0xb
    u16 field_0xC;                // 0xc (move id)
    u8 field_0xE;                 // 0xe (bit 7 = flag, low 7 bits = effect type)
    u8 field_0xF;                 // 0xf (count)
};

// 3-component float vector.
struct CfMoveVec3f {
    f32 x, y, z;
};

// Float/word bit-cast pair for word-copying float values (stfs->lwz->stw).
union CfMoveFloatBits {
    f32 f;
    u32 w;
};

// u32 word-pair / f64 view for MWCC's 0x43300000 int->float conversion
// (CfMapEffectManager.hpp convention): subtract the named sdata2 magic double
// lbl_eu_80666C90 so the pool reloc matches retail instead of an MWCC @N.
union CfMoveF64Conv {
    u32 w[2];
    f64 d;
};

// Position object returned by driver vtable slot 0x128 (CfObjectImplMove::driveRequest reads
// float fields at +0xC, +0x1C, +0x2C).
struct CfMovePosObj {
    u8 _00_0B[0xc];               // 0x00-0x0b
    f32 field_0xC;                // 0xc
    u8 _10_1B[0x0C];              // 0x10-0x1b
    f32 field_0x1C;               // 0x1c
    u8 _20_2B[0x0C];              // 0x20-0x2b
    f32 field_0x2C;               // 0x2c
};

// Object attached at CfObjectImplMove::mLinkEff (CfObjectImplMove::resetFull clears a
// flag word at +0xb0 and sets bit 0x40 of the word at +0x68).
struct CfMoveField1CObj {
    u8 _00_67[0x68];              // 0x00-0x67
    u32 field_0x68;               // 0x68 (flag word)
    u8 _6C_AF[0xb0 - 0x6c];       // 0x6c-0xaf
    u32 field_0xB0;               // 0xb0 (cleared on reset)
};

// Event/effect state block bound at actor +0x3F60 (embedded sub-object's
// +0xc4 pointer). Fields read by CfObjectImplMove::repositionEffect / CfObjectImplMove::groundProbeB.
struct CfMoveEvt60 {
    u8 _00_0B[0xc];               // 0x00-0x0b
    u32 field_0xC;                // 0xc (flag word; bit 30 probed)
    u8 _10_E7[0x2e8 - 0x10];
    f32 field_2E8;                // 0x2e8 (effect scale source)
    u8 _2EC_97[0x39c - 0x2ec];
    f32 field_39C;                // 0x39c
    u8 _3A0_C3[0x3c4 - 0x3a0];
    f32 field_3C4;                // 0x3c4
    u8 _3C8_43[0x444 - 0x3c8];
    f32 field_444;                // 0x444
    u8 _448_B[0x4ac - 0x448];
    s32 field_4AC;                // 0x4ac (state id)
    u8 _4B0_B[0x4ec - 0x4b0];
    u32 field_4EC;                // 0x4ec (flag word)
    u8 _4F0_F7[0x4f8 - 0x4f0];    // 0x4f0-0x4f7
    f32 field_4F8;                // 0x4f8 (elapsed timer)
    f32 field_4FC;                // 0x4fc
    u8 _500_531[0x532 - 0x500];
    s16 field_532;                // 0x532 (drain percent)
    u8 _534_75F[0x760 - 0x534];
    f32 field_760;                // 0x760 (presentation position)
    f32 field_764;                // 0x764
    f32 field_768;                // 0x768
};

// Game-manager effect-object view: slot 0x9c takes a position vector, slot
// 0xbc takes a 3-float angle triple.
class CfMoveMgrEfView {
public:
    virtual void* g00(); virtual void* g01(); virtual void* g02(); virtual void* g03();
    virtual void* g04(); virtual void* g05(); virtual void* g06(); virtual void* g07();
    virtual void* g08(); virtual void* g09(); virtual void* g10(); virtual void* g11();
    virtual void* g12(); virtual void* g13(); virtual void* g14(); virtual void* g15();
    virtual void* g16(); virtual void* g17(); virtual void* g18(); virtual void* g19();
    virtual void* g20(); virtual void* g21(); virtual void* g22(); virtual void* g23();
    virtual void* g24(); virtual void* g25(); virtual void* g26(); virtual void* g27();
    virtual void* g28(); virtual void* g29(); virtual void* g30(); virtual void* g31();
    virtual void* g32(); virtual void* g33(); virtual void* g34(); virtual void* g35();
    virtual void* g36();
    virtual void vfn9C(CfMoveVec3f* vec);      // offset 0x9c
    virtual void* g38(); virtual void* g39(); virtual void* g40(); virtual void* g41();
    virtual void* g42(); virtual void* g43(); virtual void* g44();
    virtual void vfBC(f32* angs);               // offset 0xbc
};

// Event object behind the embedded sub-object's +0x98 registration slot
// (actor +0x3f34), as dispatched by CfObjectImplMove::presentEffect: slots 0x40/0x44 manage the
// cached effect handle, the +0x7a4 flag word gates the query, +0x14ac is a
// fallback result object, and +0x760..0x768 is a presentation position triple.
class CfMoveEvt98 {
public:
    virtual void* p00(); virtual void* p01(); virtual void* p02(); virtual void* p03();
    virtual void* p04(); virtual void* p05(); virtual void* p06(); virtual void* p07();
    virtual void* p08(); virtual void* p09(); virtual void* p10(); virtual void* p11();
    virtual void* p12();
    virtual ml::CMat34* findBone(const char* name); // index 13 -> vtable 0x3C (bone world matrix)
    virtual ml::CMat34* vf40(u32 joint);       // index 14 -> vtable 0x40 (joint matrix)
    virtual u32 vf44(const char* name);        // index 15 -> vtable 0x44 (joint index, -1 if none)

    u8 _04_75F[0x760 - 0x04];         // 0x04-0x75f
    f32 field_760;                    // 0x760 (presentation position)
    f32 field_764;                    // 0x764
    f32 field_768;                    // 0x768
    u8 _76C_7A3[0x7a4 - 0x76c];       // 0x76c-0x7a3
    u32 field_0x7A4;                  // 0x7a4 (flag word; bit 30 probed)
    u8 _7A8_14AB[0x14ac - 0x7a8];     // 0x7a8-0x14ab
    u32 field_0x14AC;                 // 0x14ac (fallback result object)
};

// Contact parameter block handed to CfObjectImplMove::groundProbeB.
struct CfMoveContact {
    u8 _00_09[0xa];
    u8 field_0xA;                 // 0xa (request mode byte)
    u8 _0B_0F[5];
    f32 field_10[3];              // 0x10 local-space contact point
    u8 field_1C;                  // 0x1c flag byte
    u8 _1D_20[3];
};

// Driver sub-object view for slot 0x120 (index 70).
class CfDriverSlot120 {
public:
    virtual void* d00(); virtual void* d01(); virtual void* d02(); virtual void* d03();
    virtual void* d04(); virtual void* d05(); virtual void* d06(); virtual void* d07();
    virtual void* d08(); virtual void* d09(); virtual void* d10(); virtual void* d11();
    virtual void* d12(); virtual void* d13(); virtual void* d14(); virtual void* d15();
    virtual void* d16(); virtual void* d17(); virtual void* d18(); virtual void* d19();
    virtual void* d20(); virtual void* d21(); virtual void* d22(); virtual void* d23();
    virtual void* d24(); virtual void* d25(); virtual void* d26(); virtual void* d27();
    virtual void* d28(); virtual void* d29(); virtual void* d30(); virtual void* d31();
    virtual void* d32(); virtual void* d33(); virtual void* d34(); virtual void* d35();
    virtual void* d36(); virtual void* d37(); virtual void* d38(); virtual void* d39();
    virtual void* d40(); virtual void* d41(); virtual void* d42(); virtual void* d43();
    virtual void* d44(); virtual void* d45(); virtual void* d46(); virtual void* d47();
    virtual void* d48(); virtual void* d49(); virtual void* d50(); virtual void* d51();
    virtual void* d52(); virtual void* d53(); virtual void* d54(); virtual void* d55();
    virtual void* d56(); virtual void* d57(); virtual void* d58(); virtual void* d59();
    virtual void* d60(); virtual void* d61(); virtual void* d62(); virtual void* d63();
    virtual void* d64(); virtual void* d65(); virtual void* d66(); virtual void* d67();
    virtual void* d68(); virtual void* d69();
    virtual void* vfn120(void* a);   // index 70 -> vtable 0x120
};

// 0x20-byte request buffer built on the stack by CfObjectImplMove::dispatchEvent and handed to
// aiRingPrepend. Bytes 0x04-0x11 are cleared by one memset, then individual
// fields are stored.
struct CfMoveAcReqBody {
    u8 _04_05[2];                 // 0x04-0x05
    u8 field_6;                   // 0x06
    u8 _07_0C[6];                 // 0x07-0x0c
    u8 field_D;                   // 0x0d
    u8 _0E_0F[2];                 // 0x0e-0x0f
    u16 field_10;                 // 0x10
};

struct CfMoveAcReq {
    u32 field_0;                  // 0x00
    union {
        CfMoveAcReqBody body;     // named-field view of 0x04..0x11
        u8 raw[0xe];              // memset target (0x04-0x11)
    } at4;
    s16 field_12;                 // 0x12
    f32 field_14;                 // 0x14 (float constant)
    u8 _18_1F[8];
};

// First word of the CBattleManager::CBattleMan_FetchVisionObj result (CfObjectImplMove::syncBattleRoster).
struct CfMoveBMId {
    u32 field_0;                               // 0x00
};

// CBattleManager::CBattleMan_FetchVisionObj result view reading the flag word at +0x824
// (CfObjectImplMove::driveTransition probes bit 11).
struct CfMoveBM824 {
    u8 _00_823[0x824];                         // 0x00-0x823
    u32 field_824;                             // 0x824 (flag word; bit 11)
};

// Result of the embedded sub-object's slot 0x218 (CfObjectImplMove::driveTransition knockback
// scaling): signed halfword at +0x28.
struct CfVf218Result {
    u8 _00_27[0x28];                           // 0x00-0x27
    s16 field_28;                              // 0x28
};

// Object returned by the embedded sub-object's slot 0x110: its +0x18 is the
// bound move-driver object swapped by CfObjectImplMove::driveTransition's partner tail.
struct CfBoundObj {
    u8 _00_17[0x18];                           // 0x00-0x17
    void* field_0x18;                          // 0x18 (bound move object)
};

// Battle-manager gate view for CfObjectImplMove::dispatchRequest: battle-intro counter halfword
// at +0x20c8 suppresses the 0x27 request while non-zero.

// --- imports referenced by this TU (retail symbol names) ---

extern const f32 lbl_eu_80666C60;       // float constant, SDA21 (r2)

// C++-mangled retail helper findObjectById__Fi (actor id -> source).
extern void* findObjectById(int id);

// isGlobalCamFlagSet__Fi: presentation/event flag-bit probe (mangled C++ match).


#include "kyoshin/cf/CfMapItemManager.hpp" // testActorStatus / requestItemLoad (owner decl)

// C-linkage imports (retail symbol names are unmangled - keep verbatim).
extern "C" {

void updatePosition(void* self);

// Enum-list helper family: canonical extern "C" void* forms (CVision.hpp).

void aiRingCompact(void* buf);   // move-state buffer init (actor +0x3380)

void schedSetStepIntervals(void* effect, f32 f1, f32 f2);
extern "C" void stopVoiceA(void* self);
}
void CCharVoiceMan_EnqueueRebindVoice(void* actor, u32 oldId, u32 newId);


// Battle-manager helpers dispatched by CfObjectImplMove::driveTransition (retail symbols are
// unmangled; owners: CfObjectImplEne.cpp / CBattleManager.cpp).
// Voice-manager hook fired at the end of CfObjectImplMove::driveTransition's case 8 body.
void CCharVoiceMan_FlushPendingActorVoice(void* actor);
// Vision-system refresh (code_800F42AC.cpp), called by CfObjectImplMove::driveTransition.
struct ScMain;
void ScMain_Reset(ScMain* obj);
// Battle-status add helper (CActParamAnimGame.cpp), used by CfObjectImplMove::driveTransition.

// (CBattleManager.cpp): retail symbols are unmangled, so keep C linkage
// (same pattern as the other imports above).
extern "C" cf::CfObjectMove* func_800BBC0C(void* objParam);

// getInstance__Q22cf14CBattleManagerFv: the one shared declaration lives in
// kyoshin/cf/CBattleManager.hpp (included at the top of this header).
// Camera-shake parameter block
// vectors at +0x04 / +0x10 are scaled by the distance falloff factor before
// the call.
struct CfMoveCd460Shake {
    f32 field_00;                   // 0x00 intensity
    CfMoveVec3f vecA;               // 0x04
    CfMoveVec3f vecB;               // 0x10
    u8 _1C_34[0x34 - 0x1c];
};

// Parameter block for CfObjectImplMove::triggerCamShake: embedded shake data plus a distance
// threshold (0 means derive it from the event object's effect scale).
struct CfMoveCd460Arg {
    u8 _00_0B[0xc];
    CfMoveCd460Shake shake;         // 0x0c-0x3f
    f32 field_40;                   // 0x40 threshold override
};

// Move-target object view (position at +0x3a8, cf/object/CfObjectMove.hpp).
struct CfMoveCd460Target {
    u8 _00_3A7[0x3a8];
    CfMoveVec3f pos;                // 0x3a8
};

// Scene pose block returned by CScn::findCamera(scene, -1) (position at +0x10c).
struct CfMoveCd460Pose {
    u8 _00_10B[0x10c];
    CfMoveVec3f pos;                // 0x10c
};


// Retail float constants (sdata2 pool) used by CfObjectImplMove::driveRequest.
extern const f32 lbl_eu_80666C88;   // event-object f17() comparison threshold
extern const f32 lbl_eu_80666C68;   // move-distance base threshold
extern const f32 lbl_eu_80666C64;   // schedSetStepIntervals second argument

extern s32 sMoveImplEffectCooldown;
class CScn;  // monolib scene (canonical decl: cf/object/CfObjectMove.hpp)

extern const f32 lbl_eu_80666C9C;

namespace nw4r {
namespace db {
void Warning(const char* file, int line, const char* fmt, ...);
} // namespace db
} // namespace nw4r

// cf::CfGameManager::getPlayer(int) - extern "C" keeps MWCC from
// re-mangling the pre-mangled retail name (CPartsChange.hpp convention).
extern "C" void* getPlayer__Q22cf13CfGameManagerFi(int idx);

// Volatile here: CfObjectImplMove::presentEffect performs a dead reload of this pointer
// (retail keeps the load), so the compiler must not elide it.
extern const char* sMoveNeckJoint;

// Presentation / sound / effect helpers used by the move-event dispatchers.
extern "C" void releaseVisionSlot(void* actor, int param); // canonical (void*,int) form (CfObjectActor.hpp)
// CfCode_GetSubObject
extern "C" void aiRingPrepend(void* buf, void* req); // canonical void* form (CVision.hpp/CtrlPc.hpp)
#include <string.h>
// Single shared flat-name form (CfGimmickEne/CfGimmickObject/CVision/
// CfMapMineManager/CPartsChange convention).
// Same form as CfResPcImpl/CfResReloadImpl/CfResObjImpl (single shared
// signature; retail function returns the sound id).
extern "C" int CfSoundMan_PlayActorParam(int a, int b, u8* c, float f1, float f2);
extern "C" void setChildV40__(void* a, void* b);
void* simGetLeafActData(void* object);
// CfObjectImplMove::groundProbeB shape: ground/screen probe writing the adjusted position and
// taking the source vector plus a float constant. The canonical BE398 declaration
// lives in CtrlMoveBase.hpp (included here); its int parameters match the other
// matched callers. Variant call ABIs cast through local fn-pointer typedefs
// (CfCam BE398Fn convention).
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
// (remaining helpers are declared by their owning headers)

// Sound parameter handed to the +0x1C slot (CfObjectImplMove::driveMoveSounds):
// play mode at +0xA (0 = plain, 1 = linked, 2 = relayed through the driver),
// percent volume at +0xB, two sound ids, a range and an optional bone name.
struct CfMoveSndParam {
    u8 _00_09[0xa];
    u8 mode;                      // 0x0a
    u8 volume;                    // 0x0b (percent)
    u16 relayId;                  // 0x0c
    u16 soundId;                  // 0x0e
    u16 range;                    // 0x10 (0 = default 30)
    char boneName[1];             // 0x12 (NUL-terminated)
};

// Request parameter handed to the +0x18 slot (CfObjectImplMove::dispatchRequest and
// the leaf overrides): mode byte at +0xA, an ASCII digit at +0x1C.
// CfMoveReqParam: defined with its interface in kyoshin/cf/IActParamEvent.hpp.
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
