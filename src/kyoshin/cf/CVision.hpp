#pragma once

#include <types.h>
#include "monolib/util/fixed_ring.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/object/CAIActionSlot.hpp"
#include "kyoshin/cf/object/IObjectInfo.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "monolib/core/CSchedule.hpp"

namespace cf{
    class CfObjectActor;
    struct CBattleStateEntry;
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
        CVisionU32F32U32() {
            a = 0;
            b = 0.0f;
            c = 0;
        }
        CVisionU32F32U32(int a_, f32 b_, u32 c_) {
            a = a_;
            b = b_;
            c = c_;
        }

        int a;   // 0x00 (event id)
        f32 b;   // 0x04
        u32 c;   // 0x08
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






    // 5-float argument block; f[4] is also the scale in routeVisionSlotFx's
    // player loop.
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






    class CVisionSub {
    public:
        u32 field_00;        // 0x00 model / id
        u32 field_04;        // 0x04
        u32 field_08;        // 0x08
        CAttackParam* field_0C;  // 0x0C (selected arts record)
        CActorParam_UnkStruct1 unk10; // 0x10 (0xBC, ends 0xCC)
        CActorParam_UnkStruct1 items[10]; // 0xCC (10 x 0xBC = 0x758, ends 0x824)
        u32 field_824;       // 0x824 flag bits
        u32 field_828[2];    // 0x828 (memset 8 in reset)
        f32 field_830;       // 0x830 (effective alpha/fader)

        CVisionSub() {
            field_824 = 0;
            reset();
        }

        // Defined in kyoshin/cf/code_800F42AC.cpp.
        f32 getRoundedMetric();
        f32 getRatio();
        void reset();
        int getSummedInt();
        int isDistinctFrom(CfObjectActor* actor);
        int decodeFlagPriority();
        CAttackParam* getSubObject();
        CAttackParam* getOptSubObject();
    };

    // Member-function pointer triplet (ptmf) at CVision+0x261B8.
    struct CVisionPtmf {
        u32 mPfn;    // 0x00
        u32 mObj;    // 0x04
        u32 mDelta;  // 0x08
    };


    // One of the 0x4818-byte members of CVision::unk20D4: a standalone copy
    // of an actor's battle parameters (the same component types as
    // CActorParam). Its members construct in declaration order.
    class CVisionSlot {
    public:
        // us-801a4acc / us-801a4df0: inline; retail emits both right after
        // CVision::CVision (their first use, the unk20D4 array ctor), ahead of
        // the fixed_ring dtor.
        CVisionSlot() {
            reset();
        }
        ~CVisionSlot() {}

        void reset() {
            f_15E8 = 0.0f;
            h_15EE = 0;
            h_15EC = 0;
            w_2CC4 = 0;
            w_2CC0 = 0;
            f_3D6C = 0.0f;
            w_3FBC = 0;
            f_3FC0 = 0.0f;
            w_4800 = 0;
            f_4808 = 0.0f;
            w_4810 = 0;
            w_4804 = 0;
            f_480C = 0.0f;
            w_4814 = 0;
        }

        CObjectState mState;            // 0x00
        CBattleState mBattleState;      // 0x10
        u32 unk15E4;                    // 0x15E4
        float f_15E8;                   // 0x15E8
        u16 h_15EC;                     // 0x15EC
        u16 h_15EE;                     // 0x15EE
        CActorParam_UnkStruct3 unk15F0; // 0x15F0
        CActorParam_UnkStruct3 unk1668; // 0x1668
        CBattleStateEntryList unk16E0;  // 0x16E0
        CActorParam_UnkStruct5 blocks2C00[8]; // 0x2C00
        u32 w_2CC0;                     // 0x2CC0
        u32 w_2CC4;                     // 0x2CC4
        CArtsSet mArtsSet;              // 0x2CC8
        CAttackSet mAttackSet;          // 0x3A20
        u8 unk3D60[0xC];                // 0x3D60
        float f_3D6C;                   // 0x3D6C
        u8 unk3D70[0x1C];               // 0x3D70
        CAIActionSlotQueue unk3D8C;     // 0x3D8C queued AI action slots
        CAIActionSlot unk3F9C;          // 0x3F9C
        u32 w_3FBC;                     // 0x3FBC
        float f_3FC0;                   // 0x3FC0
        u8 unk3FC4[4];                  // 0x3FC4
        CActorParam_UnkStruct1 items[10]; // 0x3FC8
        CActorParam_UnkStruct1 block4720; // 0x4720
        u8 unk47DC[0x10];               // 0x47DC
        ItemWorkState unk47EC;          // 0x47EC
        u32 w_4800;                     // 0x4800
        u32 w_4804;                     // 0x4804
        float f_4808;                   // 0x4808
        float f_480C;                   // 0x480C
        u32 w_4810;                     // 0x4810
        u32 w_4814;                     // 0x4814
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
        virtual int tryEngageVisionCutscene(CfObjectActor* obj, CActorParam_UnkStruct1* move); //0x10
        virtual int setupVisionEngagement(CfObjectActor* obj, CfObjectActor* obj2);  //0x14
        virtual void driveVisionFxUpdates();                                        //0x18
        virtual void checkVisionCallbackState();                                    //0x1C
        virtual void teardownVisionFx(int releaseFx);                               //0x20
        virtual void detachVisionEffect(CVisionEffect* eff);                        //0x24
        virtual void matchVisionModelCallback(CfObjectActor* obj, CfObjectActor* other);     //0x28
        virtual void createVisionEffect(int index);                                 //0x2C
        virtual void clearVisionEffect(int index);                                  //0x30
        virtual void clearAllVisionEffects();                                       //0x34
        void setEffectScale(u32 r4);
        int installVisionStateCallback(CfObjectActor* obj);
        void routeVisionSlotFx(CVisionSub* slot, int mode, int voiceEnabled, int voiceArg);
        void driveVisionRingFx();
        // The engaged pair record, or NULL when no vision is active.
        CVisionSub* getActiveSub();
        CVisionSub* findSub(u32 id) {
            for (int i = 0; i < 4; i++) {
                if (sub[i].field_00 == id) {
                    return &sub[i];
                }
            }
            return 0;
        }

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
        void manageVisionSlotFx(cf::CfObjectActor* actor, cf::CBattleStateEntry* entry);
        void driveSubVisionFx();

        // name-guess: setState. Switches the state handler and restarts the
        // state clock from the current time.
        void reset();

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
        CVisionSub sub[4]; //0x04 (4 x 0x834 bytes, ends 0x20D4)
        CVisionSlot unk20D4[8]; //0x20D4 (0x240C0 bytes, ends 0x26194)
        f32 field_26194; //0x26194
        f32 field_26198; //0x26198
        f32 field_2619C; //0x2619C
        f32 field_261A0; //0x261A0
        u8 field_261A4; //0x261A4
        u8 unk261A5[3]; //0x261A5
        CVisionEffect* effectArray[4]; //0x261A8 (four pointed-to effect objects)
        StateFunc mState; //0x261B8
        mtl::fixed_ring<CVisionU32F32U32, 8> unk261C4; //0x261C4 (size 0x70)
        u16 unk26234; //0x26234 (battle-move serial)
        u8 unk26236[2]; //0x26236
        f32 unk26238; //0x26238 (ends 0x2623C)
    };

}
