#pragma once

#include <types.h>
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/object/IObjectInfo.hpp"
#include "monolib/core/CSchedule.hpp"

namespace cf{
    class CfObjectActor;
    // One of the four vision-effect objects referenced by CVision::effectArray.
    // Only the fields touched by this TU are declared; the rest are opaque.
    class CVisionEffect {
    public:
        u8 unk0[0x68];          // 0x00
        u32 field_68;           // 0x68 flag (| 0x40 in clearVisionEffect)
        u8 unk6C[0x94 - 0x6C];  // 0x6C
        CSchedule* mSchedule;   // 0x94
        u8 unk98[0xB0 - 0x98];  // 0x98
        u32 field_B0;           // 0xB0 (owning CVision back-pointer / clear)
    };

    class UnkClass_801A36D0 {
    public:
        u8 unk0[0x4818];
    };

    // {u32, f32, u32} entry repeated 8 times in UnkClass_801A3728 (0xC stride).
    struct CVisionU32F32U32 {
        u32 a;   // 0x00
        f32 b;   // 0x04
        u32 c;   // 0x08
    };

    class UnkClass_801A3728 {
    public:
        UnkClass_801A3728(){}
        ~UnkClass_801A3728(){}

        u32 w0;             // 0x00
        f32 f4;             // 0x04
        u32 w8;             // 0x08
        CVisionU32F32U32 arr[7]; // 0x0C (7 x 0xC = 0x54, ends 0x60)
        u32 w60;            // 0x60 (= this)
        u32 field_64;       // 0x64 (cleared by dtor)
        u32 field_68;       // 0x68 (cleared by dtor)
        u32 w6C;            // 0x6C (= 8)
        u16 unk70;          // 0x70
        u8 unk72[2];        // 0x72
        float unk74;        // 0x74
    };

    // Sub-object embedded at CVisionBattleObj+0x8 (its vtable is at +0x8,
    // slot 0x30 used by driveVisionFxUpdates). Never instantiated -> no vtable
    // emitted. With -RTTI on, declared index N lands at vtable offset (N+2)*4.
    class CVisionBattleSub8 {
    public:
        virtual void s00();
        virtual void s04();
        virtual void s08();
        virtual void s0C();
        virtual void s10();
        virtual void s14();
        virtual void s18();
        virtual void s1C();
        virtual void s20();
        virtual void s24();
        virtual void s30(u32 a);   // declared index 10 -> vtable 0x30
    };

    // Enumeration element dispatched by teardownVisionFx through vtable slot
    // 0x190 (declared index 98 -> (98+2)*4). Never instantiated -> no
    // vtable emitted.
    class CVisionEnumElem {
    public:
        virtual void s00();   virtual void s04();   virtual void s08();   virtual void s0C();
        virtual void s10();   virtual void s14();   virtual void s18();   virtual void s1C();
        virtual void s20();   virtual void s24();   virtual void s28();   virtual void s2C();
        virtual void s30();   virtual void s34();   virtual void s38();   virtual void s3C();
        virtual void s40();   virtual void s44();   virtual void s48();   virtual void s4C();
        virtual void s50();   virtual void s54();   virtual void s58();   virtual void s5C();
        virtual void s60();   virtual void s64();   virtual void s68();   virtual void s6C();
        virtual void s70();   virtual void s74();   virtual void s78();   virtual void s7C();
        virtual void s80();   virtual void s84();   virtual void s88();   virtual void s8C();
        virtual void s90();   virtual void s94();   virtual void s98();   virtual void s9C();
        virtual void sA0();   virtual void sA4();   virtual void sA8();   virtual void sAC();
        virtual void sB0();   virtual void sB4();   virtual void sB8();   virtual void sBC();
        virtual void sC0();   virtual void sC4();   virtual void sC8();   virtual void sCC();
        virtual void sD0();   virtual void sD4();   virtual void sD8();   virtual void sDC();
        virtual void sE0();   virtual void sE4();   virtual void sE8();   virtual void sEC();
        virtual void sF0();   virtual void sF4();   virtual void sF8();   virtual void sFC();
        virtual void s100();  virtual void s104();  virtual void s108();  virtual void s10C();
        virtual void s110();  virtual void s114();  virtual void s118();  virtual void s11C();
        virtual void s120();  virtual void s124();  virtual void s128();  virtual void s12C();
        virtual void s130();  virtual void s134();  virtual void s138();  virtual void s13C();
        virtual void s140();  virtual void s144();  virtual void s148();  virtual void s14C();
        virtual void s150();  virtual void s154();  virtual void s158();  virtual void s15C();
        virtual void s160();  virtual void s164();  virtual void s168();  virtual void s16C();
        virtual void s170();  virtual void s174();  virtual void s178();  virtual void s17C();
        virtual void s180();  virtual void s184();
        virtual void vf190(u32 a);  // declared index 98 -> vtable 0x190
    };


    // CfObjectActor-derived object with the fields touched by
    // driveVisionFxUpdates's second enumeration loop.
    class CVisionActorRef {
    public:
        u8 unk0[0x68];
        u32 field_68;   // 0x68
        u8 unk6C[0x8C - 0x6C];
        u16 field_8C;   // 0x8C
    };

    // Sub-object anchored at CVision+0x4 (valid when field_00 != 0). Size 0x834.
    class CVisionSubRef {
    public:
        u8 unk0[0x2C];      // 0x00
        float field_2C;     // 0x2C
        u8 unk30[0x42 - 0x30];
        s8 field_42;        // 0x42 (forwardVisionShowRequests gate; retail cmpwi)
        u8 unk43[0x77 - 0x43];
        u8 field_77;        // 0x77 (move-request id)
        u32 field_78;       // 0x78 flag bits (bit 0x8000 tested by func_801A70DC)
        float field_7C;     // 0x7C
    };

    // CfObjectActor view used by func_801A70DC's enumeration loop (reads the
    // u16 flag at +0x3388 and clears bit 0x8).
    class CVisionActor3388 {
    public:
        u8 unk0[0x3388];
        u16 field_3388;     // 0x3388
    };

    // 0xBC-byte init block shared by the 10-entry CVisionSub::items array
    // (at +0xCC) and the CVisionSlot item array at +0x3FC8 (the CVisionSlot
    // +0x4720 struct is one of these blocks followed by a 0x2C-byte tail).
    // The constructors zero every field in this exact order; the two w_74/
    // w_78 stores at the end repeat the pair cleared near the start.
    class CVisionInitBlock {
    public:
        u32 w_00;           // 0x00
        u32 w_04;           // 0x04
        u8 unk_08[0x40];    // 0x08 (memset 0x40)
        u32 w_48;           // 0x48
        u32 w_4C;           // 0x4C (= -1)
        u32 w_50;           // 0x50
        f32 f_54;           // 0x54
        f32 f_58;           // 0x58
        f32 f_5C;           // 0x5C
        f32 f_60;           // 0x60
        f32 f_64;           // 0x64
        f32 f_68;           // 0x68
        f32 f_6C;           // 0x6C
        s16 h_70;           // 0x70 (s16: struct-copy emits lha)
        s16 h_72;           // 0x72 (s16: struct-copy emits lha)
        u32 w_74pair[2];    // 0x74 (array pair: struct-copy merges into one quad)
        u32 w_7C;           // 0x7C
        u16 h_80;           // 0x80
        // 0x82-0x83 are implicit padding: retail's struct copy skips them, so
        // the tail block must be a 4-aligned array (no named member at 0x82).
        u32 unk_84[0xD];    // 0x84 (memset 0x34)
        u32 w_B8;           // 0xB8
    };

    // 5-float argument block passed by value to CVisionBattleObj::vf1E8;
    // f[4] is also the scale in routeVisionSlotFx's player loop.
    struct CVisionArg5 {
        f32 f[5];
    };

    // Typed view of the actor reference held at battle-object +0x50
    // (u16 gate flag at 0x3C, flag word at 0x78).
    class CVisionActor50 {
    public:
        u8 unk0[0x3C];
        u16 field_3C;               // 0x3C
        u8 unk3E[0x78 - 0x3E];
        u32 field_78;               // 0x78 flag bits (bit 0x1000)
    };

    // Typed view of the battle objects handled by func_801A6BCC: vtable slot
    // 0x2BC (declared index 173) plus the fields that function touches.
    class CVisionObjV {
    public:
        virtual void f000();   virtual void f001();   virtual void f002();   virtual void f003();
        virtual void f004();   virtual void f005();   virtual void f006();   virtual void f007();
        virtual void f008();   virtual void f009();   virtual void f010();   virtual void f011();
        virtual void f012();   virtual void f013();   virtual void f014();   virtual void f015();
        virtual void f016();   virtual void f017();   virtual void f018();   virtual void f019();
        virtual void f020();   virtual void f021();   virtual void f022();   virtual void f023();
        virtual void f024();   virtual void f025();   virtual void f026();   virtual void f027();
        virtual void f028();   virtual void f029();   virtual void f030();   virtual void f031();
        virtual void f032();   virtual void f033();   virtual void f034();   virtual void f035();
        virtual void f036();   virtual void f037();   virtual void f038();   virtual void f039();
        virtual void f040();   virtual void f041();   virtual void f042();   virtual void f043();
        virtual void f044();   virtual void f045();   virtual void f046();   virtual void f047();
        virtual void f048();   virtual void f049();   virtual void f050();   virtual void f051();
        virtual void f052();   virtual void f053();   virtual void f054();   virtual void f055();
        virtual void f056();   virtual void f057();   virtual void f058();   virtual void f059();
        virtual void f060();   virtual void f061();   virtual void f062();   virtual void f063();
        virtual void f064();   virtual void f065();   virtual void f066();   virtual void f067();
        virtual void f068();   virtual void f069();   virtual void f070();   virtual void f071();
        virtual void f072();   virtual void f073();   virtual void f074();   virtual void f075();
        virtual void f076();   virtual void f077();   virtual void f078();   virtual void f079();
        virtual void f080();   virtual void f081();   virtual void f082();   virtual void f083();
        virtual void f084();   virtual void f085();   virtual void f086();   virtual void f087();
        virtual void f088();   virtual void f089();   virtual void f090();   virtual void f091();
        virtual void f092();   virtual void f093();   virtual void f094();   virtual void f095();
        virtual void f096();   virtual void f097();   virtual void f098();   virtual void f099();
        virtual void f100();   virtual void f101();   virtual void f102();   virtual void f103();
        virtual void f104();   virtual void f105();   virtual void f106();   virtual void f107();
        virtual void f108();   virtual void f109();   virtual void f110();   virtual void f111();
        virtual void f112();   virtual void f113();   virtual void f114();   virtual void f115();
        virtual void f116();   virtual void f117();   virtual void f118();   virtual void f119();
        virtual void f120();   virtual void f121();   virtual void f122();   virtual void f123();
        virtual void f124();   virtual void f125();   virtual void f126();   virtual void f127();
        virtual void f128();   virtual void f129();   virtual void f130();   virtual void f131();
        virtual void f132();   virtual void f133();   virtual void f134();   virtual void f135();
        virtual void f136();   virtual void f137();   virtual void f138();   virtual void f139();
        virtual void f140();   virtual void f141();   virtual void f142();   virtual void f143();
        virtual void f144();   virtual void f145();   virtual void f146();   virtual void f147();
        virtual void f148();   virtual void f149();   virtual void f150();   virtual void f151();
        virtual void f152();   virtual void f153();   virtual void f154();   virtual void f155();
        virtual void f156();   virtual void f157();   virtual void f158();   virtual void f159();
        virtual void f160();   virtual void f161();   virtual void f162();   virtual void f163();
        virtual void f164();   virtual void f165();   virtual void f166();   virtual void f167();
        virtual void f168();   virtual void f169();   virtual void f170();   virtual void f171();
        virtual void f172();
        virtual s32 vt2BC();        // index 173 -> vtable 0x2BC

        u32 field_04;               // 0x04 (id handed to findObjectById)
        u8 unk08[0x50 - 0x08];
        CVisionActor50* field_50;   // 0x50
        u8 unk54[0x3F00 - 0x54];
        u32 field_3F00;             // 0x3F00 flags (bit 29 / bit 30)
        u8 unk3F04[0x3F10 - 0x3F04];
        u32 field_3F10;             // 0x3F10 model id
        u8 unk3F14[0x3F28 - 0x3F14];
        u16 field_3F28;             // 0x3F28
    };

    // HP holder pointed to by CVisionFusionV+0x3F60 (float at 0x3E8).
    class CVisionHpRef {
    public:
        u8 unk0[0x3E8];
        f32 f_3E8;                  // 0x3E8 current HP
    };

    // Result of CVisionEmbAC's 0xAC vtable slot: a remaining-time f32 at +0x04.
    struct CVisionAcResult {
        u8 pad0[4];
        f32 time;       // +0x04
    };

    // Embedded polymorphic sub-object at CVisionFusionV+0x3E9C; slot 0xAC
    // (declared index 41) returns a pointer whose +4 is an f32.
    class CVisionEmbAC {
    public:
        virtual void f000(); virtual void f004(); virtual void f008(); virtual void f00C();
        virtual void f010(); virtual void f014(); virtual void f018(); virtual void f01C();
        virtual void f020(); virtual void f024(); virtual void f028(); virtual void f02C();
        virtual void f030(); virtual void f034(); virtual void f038(); virtual void f03C();
        virtual void f040(); virtual void f044(); virtual void f048(); virtual void f04C();
        virtual void f050(); virtual void f054(); virtual void f058(); virtual void f05C();
        virtual void f060(); virtual void f064(); virtual void f068(); virtual void f06C();
        virtual void f070(); virtual void f074(); virtual void f078(); virtual void f07C();
        virtual void f080(); virtual void f084(); virtual void f088(); virtual void f08C();
        virtual void f090(); virtual void f094(); virtual void f098();
        virtual void f09C(); virtual void f0A0();
        virtual CVisionAcResult* vfAC();  // index 41 -> vtable 0xAC
    };

    // Typed view of the MapFx_ResolveOwner fusion object used by func_801A6BCC:
    // f32-returning HP accessors at vtable 0x128/0x12C (indices 72/73).
    class CVisionFusionV {
    public:
        virtual void f000();   virtual void f001();   virtual void f002();   virtual void f003();
        virtual void f004();   virtual void f005();   virtual void f006();   virtual void f007();
        virtual void f008();   virtual void f009();   virtual void f010();   virtual void f011();
        virtual void f012();   virtual void f013();   virtual void f014();   virtual void f015();
        virtual void f016();   virtual void f017();   virtual void f018();   virtual void f019();
        virtual void f020();   virtual void f021();   virtual void f022();   virtual void f023();
        virtual void f024();   virtual void f025();   virtual void f026();   virtual void f027();
        virtual void f028();   virtual void f029();   virtual void f030();   virtual void f031();
        virtual void f032();   virtual void f033();   virtual void f034();   virtual void f035();
        virtual void f036();   virtual void f037();   virtual void f038();   virtual void f039();
        virtual void f040();   virtual void f041();   virtual void f042();   virtual void f043();
        virtual void f044();   virtual void f045();   virtual void f046();   virtual void f047();
        virtual void f048();   virtual void f049();   virtual void f050();   virtual void f051();
        virtual void f052();   virtual void f053();   virtual void f054();   virtual void f055();
        virtual void f056();   virtual void f057();   virtual void f058();   virtual void f059();
        virtual void f060();   virtual void f061();   virtual void f062();   virtual void f063();
        virtual void f064();   virtual void f065();   virtual void f066();   virtual void f067();
        virtual void f068();   virtual void f069();   virtual void f070();   virtual void f071();
        virtual f32 vt128();        // index 72 -> vtable 0x128
        virtual f32 vt12C();        // index 73 -> vtable 0x12C

        u8 unk4[0x3388 - 0x04];
        u16 field_3388;             // 0x3388 flags (bit 1 / bit 3)
        u8 unk338A[0x3E9C - 0x338A];
        CVisionEmbAC emb;           // 0x3E9C
        u8 unk3EA0[0x3F00 - 0x3EA0];
        u32 field_3F00;             // 0x3F00 flags (bit 30)
        u8 unk3F04[0x3F60 - 0x3F04];
        CVisionHpRef* field_3F60;   // 0x3F60
    };

    // Large per-model battle object (MapFx_ResolveOwner result). Never
    // instantiated, so no vtable is emitted; filler virtuals keep the named
    // slots at their retail vtable offsets (declared index N -> (N+2)*4).
    class CVisionBattleObj {
    public:
        virtual void f000();   virtual void f001();   virtual void f002();   virtual void f003();
        virtual void f004();   virtual void f005();   virtual void f006();   virtual void f007();
        virtual void f008();   virtual void f009();   virtual void f010();   virtual void f011();
        virtual void f012();   virtual void f013();   virtual void f014();   virtual void f015();
        virtual void f016();   virtual void f017();   virtual void f018();   virtual void f019();
        virtual void f020();   virtual void f021();   virtual void f022();   virtual void f023();
        virtual void f024();   virtual void f025();   virtual void f026();   virtual void f027();
        virtual void f028();   virtual void f029();   virtual void f030();   virtual void f031();
        virtual void f032();   virtual void f033();   virtual void f034();   virtual void f035();
        virtual void f036();   virtual void f037();   virtual void f038();   virtual void f039();
        virtual void f040();   virtual void f041();   virtual void f042();   virtual void f043();
        virtual void f044();   virtual void f045();   virtual void f046();   virtual void f047();
        virtual void f048();   virtual void f049();   virtual void f050();   virtual void f051();
        virtual void f052();   virtual void f053();   virtual void f054();   virtual void f055();
        virtual void f056();   virtual void f057();   virtual void f058();   virtual void f059();
        virtual void f060();   virtual void f061();   virtual void f062();   virtual void f063();
        virtual void* vf108();   // index 64 -> vtable 0x108
        virtual void f065();   virtual void f066();   virtual void f067();   virtual void f068();
        virtual void f069();   virtual void f070();   virtual void f071();   virtual void f072();
        virtual void f073();   virtual void f074();   virtual void f075();   virtual void f076();
        virtual void f077();   virtual void f078();   virtual void f079();   virtual void f080();
        virtual void f081();   virtual void f082();   virtual void f083();   virtual void f084();
        virtual void f085();   virtual void f086();   virtual void f087();   virtual void f088();
        virtual void f089();   virtual void f090();   virtual void f091();   virtual void f092();
        virtual void f093();   virtual void f094();   virtual void f095();   virtual void f096();
        virtual void f097();   virtual void f098();   virtual void f099();   virtual void f100();
        virtual void f101();   virtual void f102();
        virtual int vf1A4(u32 a);   // index 103 -> vtable 0x1a4
        virtual void f104();
        virtual void f105();   virtual void f106();   virtual void f107();   virtual void f108();
        virtual void f109();   virtual void f110();   virtual void f111();   virtual void f112();
        virtual void f113();   virtual void f114();   virtual void f115();   virtual void f116();
        virtual void f117();   virtual void f118();   virtual void f119();
        virtual void* vf1E8(CVisionArg5 a5);  // index 120 -> vtable 0x1e8
        virtual void f121();   virtual void f122();   virtual void f123();   virtual void f124();
        virtual void f125();   virtual void f126();   virtual void f127();   virtual void f128();
        virtual void f129();   virtual void f130();   virtual void f131();   virtual void f132();
        virtual void f133();   virtual void f134();   virtual void f135();   virtual void f136();
        virtual void f137();   virtual void f138();   virtual void f139();   virtual void f140();
        virtual void f141();   virtual void f142();   virtual void f143();   virtual void f144();
        virtual void f145();   virtual void f146();   virtual void f147();   virtual void f148();
        virtual void f149();   virtual void f150();   virtual void f151();   virtual void f152();
        virtual void f153();   virtual void f154();   virtual void f155();   virtual void f156();
        virtual void f157();   virtual void f158();   virtual void f159();   virtual void f160();
        virtual void f161();
        virtual cf::CActorParamStatusTable* vf290();     // index 162 -> vtable 0x290 (CActorParam_getStatusTable)
        virtual void f163();
        virtual CVisionInitBlock* vf298();        // index 164 -> vtable 0x298
        virtual CVisionInitBlock* vf29C(u32 idx); // index 165 -> vtable 0x29c
        virtual void f166();
        virtual CVisionInitBlock* vf2A4();        // index 167 -> vtable 0x2a4
        virtual int vf2A8();                      // index 168 -> vtable 0x2a8
        virtual void f169();   virtual void f170();   virtual void f171();   virtual void f172();
        virtual int vf2BC();   // index 173 -> vtable 0x2bc
        virtual void f174();
        virtual void vf2C4(void* a, f32 x, f32 y, f32 z);  // index 175 -> vtable 0x2c4
        virtual void f176();   virtual void f177();   virtual void f178();   virtual void f179();
        virtual void f180();   virtual void f181();   virtual void f182();   virtual void f183();
        virtual void f184();   virtual void f185();   virtual void f186();   virtual void f187();
        virtual void f188();   virtual void f189();   virtual void f190();
        virtual void vf304(u32 a);  // index 191 -> vtable 0x304
        virtual int vf308();        // index 192 -> vtable 0x308

        u32 field_04;             // 0x04
        CVisionBattleSub8 sub8;   // 0x08
    };

    class CVisionSub {
    public:
        u32 field_00;        // 0x00 model / id
        u32 field_04;        // 0x04
        u32 field_08;        // 0x08
        CVisionSubRef* field_0C;  // 0x0C
        u32 field_10;        // 0x10
        u32 field_14;        // 0x14
        u8 unk18[0x58 - 0x18];    // 0x18 (memset 0x40)
        u32 field_58;        // 0x58
        u32 field_5C;        // 0x5C (= -1)
        u32 field_60;        // 0x60
        f32 f_64;            // 0x64
        f32 f_68;            // 0x68
        f32 f_6C;            // 0x6C
        f32 f_70;            // 0x70
        f32 f_74;            // 0x74
        f32 f_78;            // 0x78
        f32 f_7C;            // 0x7C
        u16 h_80;            // 0x80
        u16 h_82;            // 0x82
        u32 field_84;        // 0x84
        u32 field_88;        // 0x88 (1-word clear target)
        u32 field_8C;        // 0x8C
        u16 field_90;        // 0x90
        u8 unk92[0x94 - 0x92];
        u8 unk94[0xC8 - 0x94];    // 0x94 (memset 0x34)
        u32 field_C8;        // 0xC8
        CVisionInitBlock items[10]; // 0xCC (10 x 0xBC = 0x758, ends 0x824)
        u32 field_824;       // 0x824 flag bits
        u32 field_828[2];    // 0x828 (memset 8 in reset)
        f32 field_830;       // 0x830 (effective alpha/fader)

        // Defined in kyoshin/cf/code_800F42AC.cpp.
        f32 getRoundedMetric();
        f32 getRatio();
        void reset();
        int getSummedInt();
        int isDistinctFrom(CfObjectActor* actor);
        u32 decodeFlagPriority();
        CVisionSubRef* getSubObject();
        CVisionSubRef* getOptSubObject();
    };

    // Field block at CVisionSub+0x10, copied wholesale from the vf298
    // result in func_801A5444 (0xBC bytes, ends just before items at +0xCC).
    class CVisionSubMid {
    public:
        u32 field_10;   // 0x10
        u32 field_14;   // 0x14
        u8 unk18[0x40]; // 0x18 (memset 0x40)
        u32 field_58;   // 0x58
        u32 field_5C;   // 0x5C (= -1)
        u32 field_60;   // 0x60
        f32 f_64; f32 f_68; f32 f_6C; f32 f_70; f32 f_74; f32 f_78; f32 f_7C;
        s16 h_80;       // 0x80
        s16 h_82;       // 0x82
        u32 field_84;   // 0x84
        u32 field_88;   // 0x88
        u32 field_8C;   // 0x8C
        u16 field_90;   // 0x90
        u8 unk92[2];    // 0x92
        u8 unk94[0x34]; // 0x94 (memset 0x34)
        u32 field_C8;   // 0xC8
    };

    // Member-function pointer triplet (ptmf) at CVision+0x261B8.
    struct CVisionPtmf {
        u32 mPfn;    // 0x00
        u32 mObj;    // 0x04
        u32 mDelta;  // 0x08
    };

    // View of the CVision tail block as addressed by retail driveVisionRingFx:
    // every field is reached through a base pointer anchored at CVision+0x20000
    // (the compiler hoists `self + 0x20000` into a saved GPR).
    class CVisionRingBase {
    public:
        u8 unk0[0x6194];       // 0x00 (= CVision+0x20000 .. 0x26194)
        f32 f_6194;            // 0x6194 (= CVision::field_26194)
        f32 f_6198;            // 0x6198
        f32 f_619C;            // 0x619C
        f32 f_61A0;            // 0x61A0
        u8 b_61A4;             // 0x61A4 (= CVision::field_261A4)
        u8 unkA5[3];
        u8 unkA8[0x61B8 - 0x61A8];
        CVisionPtmf mPtmf;     // 0x61B8 (= CVision::mPtmf)
        UnkClass_801A3728 ring; // 0x61C4 (= CVision::unk261C4)
    };

    // One of the 0x4818-byte members of CVision::unk20D4. The constructor
    // (retail __ct__801A33AC) runs the CBattleState / sub-object ctors and
    // the memset / word-clear loops below, then resets the tail fields.
    class CVisionSlot {
    public:
        u32 field_00;       // 0x00 vtable (lbl_eu_8052813C)
        u32 field_04;       // 0x04
        u32 field_08;       // 0x08
        u32 field_0C;       // 0x0C
        u8 unk10[0x15D8];   // 0x10 CBattleState ctor region (0x15D8 bytes)
        float f_15E8;   // 0x15E8
        u16 h_15EC;     // 0x15EC
        u16 h_15EE;     // 0x15EE
        u8 unk15F0[0x78];   // 0x15F0 resetMapMarker sub-object
        u8 unk1668[0x78];   // 0x1668 resetMapMarker sub-object
        u8 unk16E0[0x1520]; // 0x16E0 (memset 0x1520, ends 0x2C00)
        u8 blocks2C00[0xC0];    // 0x2C00 (8 x 0x18 memset loop, ends 0x2CC0)
        u32 w_2CC0;     // 0x2CC0
        u32 w_2CC4;     // 0x2CC4
        u8 unk2CC8[0x34];   // 0x2CC8 cf::_sArtsSet ctor region (ends 0x2CFC)
        u32 field_2CFC; // 0x2CFC CArtsSet vtable (lbl_eu_8052F5C0)
        u8 unk2D00[0xD20];  // 0x2D00 24 x 0x8C CArtsParam region (ends 0x3A20)
        u8 unk3A20[0xC];    // 0x3A20
        u32 field_3A2C; // 0x3A2C CAttackSet vtable (lbl_eu_8052F5A8)
        u8 unk3A30[0x330];  // 0x3A30 6 x 0x88 CAttackParam region (ends 0x3D60)
        u8 unk3D60[0xC];    // 0x3D60
        float f_3D6C;   // 0x3D6C
        u8 unk3D70[0x1C];   // 0x3D70
        u8 unk3D8C[0x200];  // 0x3D8C 16 x 0x20 double-memset loop (ends 0x3F8C)
        u32 field_3F8C; // 0x3F8C (= this + 0x3D8C)
        u32 field_3F90; // 0x3F90
        u32 field_3F94; // 0x3F94
        u32 field_3F98; // 0x3F98 (= 0x10)
        u8 unk3F9C[4];  // 0x3F9C
        u8 unk3FA0[0xE];    // 0x3FA0 (memset 0xe)
        u8 unk3FAE[0xE];    // 0x3FAE
        u32 w_3FBC;     // 0x3FBC
        float f_3FC0;   // 0x3FC0
        u8 unk3FC4[4];  // 0x3FC4
        CVisionInitBlock items[10]; // 0x3FC8 (10 x 0xBC, ends 0x4720)
        CVisionInitBlock block4720; // 0x4720
        u8 unk47DC[0x10];   // 0x47DC
        ItemWorkState unk47EC; // 0x47EC initItemWorkState sub-object (ends 0x4800)
        u32 w_4800;     // 0x4800
        u32 w_4804;     // 0x4804
        float f_4808;   // 0x4808
        float f_480C;   // 0x480C
        u32 w_4810;     // 0x4810
        u32 w_4814;     // 0x4814
    };

    //size: 0x2623C
    class CVision : public IObjectInfo {
    public:
        // Vision state handler, installed with setState and run every frame
        // by driveVisionRingFx.
        typedef void (CVision::*StateFunc)();

        CVision();
        virtual ~CVision();
        virtual void releaseEffect(CfObjectEff* eff);                               //0x0C
        virtual int tryEngageVisionCutscene(CVisionObjV* obj, CVisionObjV* target); //0x10
        virtual int setupVisionEngagement(void* obj, void* obj2);                   //0x14
        virtual void driveVisionFxUpdates();                                        //0x18
        virtual void checkVisionCallbackState();                                    //0x1C
        virtual void teardownVisionFx(int releaseFx);                               //0x20
        virtual void detachVisionEffect(CVisionEffect* eff);                        //0x24
        virtual void matchVisionModelCallback(CVisionBattleObj* obj, CVisionBattleObj* other); //0x28
        virtual void createVisionEffect(int index);                                 //0x2C
        virtual void clearVisionEffect(int index);                                  //0x30
        virtual void clearAllVisionEffects();                                       //0x34
        void setEffectScale(u32 r4);
        // The engaged pair record, or NULL when no vision is active.
        CVisionSub* getActiveSub();

        // State handlers (installed through setState).
        void openVisionPairEngage();
        void manageVisionPlayerCallbacks();
        void openVisionForPairs();
        void runVisionIdleWindows();
        void resumeVisionFromFader();
        void checkSecondFusionVision();
        void func_801A5260();
        void runVisionTierWindows();
        void gateVisionByFusionParam();
        void forwardVisionShowRequests();
        void runVisionResetWindows();
        void evalVisionTrigger();
        void pollVisionSlots();
        void driveSubVisionFx();

        // name-guess: setState. Switches the state handler and restarts the
        // state clock from the current time.
        void setState(StateFunc state) {
            mState = state;
            field_2619C = 0.0f;
            field_261A0 = field_26194;
            if (state) {
            }
        }

        // name-guess: isState.
        bool isState(StateFunc state) const { return mState == state; }

        // name-guess: isStateTimeReached. True on the frame the time spent in
        // the current state reaches `time`.
        bool isStateTimeReached(f32 time) const {
            if (field_26198 - field_261A0 <= time && time < field_26194 - field_261A0) {
                return true;
            }
            return false;
        }

        //0x0: vtable
        //0x0-4: IObjectInfo
        CVisionSub sub; //0x04 (0x834 bytes)
        u8 unk838[0x20D4 - 0x838]; //0x838..0x20D4
        CVisionSlot unk20D4[8]; //0x20D4 (0x240C0 bytes, ends 0x26194)
        f32 field_26194; //0x26194
        f32 field_26198; //0x26198
        f32 field_2619C; //0x2619C
        f32 field_261A0; //0x261A0
        u8 field_261A4; //0x261A4
        u8 unk261A5[3]; //0x261A5
        CVisionEffect* effectArray[4]; //0x261A8 (four pointed-to effect objects)
        StateFunc mState; //0x261B8
        UnkClass_801A3728 unk261C4; //0x261C4 (size 0x78, ends 0x2623C)
    };

}
