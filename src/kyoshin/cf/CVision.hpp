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
    class CfObjectEff;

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
        // name-guess: isOwner. The vision belongs to the actor with this id.
        bool isOwner(u32 id) const { return field_00 == id; }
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
            for (int i = 0; i < 2; i++) {
                w_4800[i] = 0;
                f_4808[i] = 0.0f;
                w_4810[i] = 0;
            }
        }

        CObjectState mState;            // 0x00
        CBattleState mBattleState;      // 0x10
        u32 unk15E4;                    // 0x15E4
        float f_15E8;                   // 0x15E8
        s16 h_15EC;                     // 0x15EC gauge
        s16 h_15EE;                     // 0x15EE second gauge
        CActorParam_UnkStruct3 unk15F0; // 0x15F0
        CActorParam_UnkStruct3 unk1668; // 0x1668
        CBattleStateEntryList unk16E0;  // 0x16E0
        CActorParamHateTable mHateTable; // 0x2C00
        u32 w_2CC0;                     // 0x2CC0
        u32 w_2CC4;                     // 0x2CC4
        CArtsSet mArtsSet;              // 0x2CC8
        CAttackSet mAttackSet;          // 0x3A20
        ml::CVec3 mPos;                 // 0x3D60 CfObject position
        float f_3D6C;                   // 0x3D6C head angle
        ml::CVec3 mAnimPos;             // 0x3D70 anim target's mVec3C0 (setAnimPosVec)
        ml::CVec3 mGroundNormal;        // 0x3D7C anim target's mGroundNormal
        float f_3D88;                   // 0x3D88 anim target's field488
        CAIActionSlotQueue unk3D8C;     // 0x3D8C queued AI action slots
        CAIActionSlot unk3F9C;          // 0x3F9C
        s32 w_3FBC;                     // 0x3FBC anim id of the primary anim target
        float f_3FC0;                   // 0x3FC0
        s32 w_3FC4;                     // 0x3FC4 its anim counter (field374)
        CActorParam_UnkStruct1 items[10]; // 0x3FC8
        CActorParam_UnkStruct1 block4720; // 0x4720
        u32 w_47DC;                     // 0x47DC CActorParam::unk3354
        u32 w_47E0;                     // 0x47E0 CActInput::mField18
        u32 w_47E4;                     // 0x47E4 CActInput::mField1C
        s32 w_47E8;                     // 0x47E8 staging move's unk4C
        CTensionGauge mTension;         // 0x47EC
        u32 w_4800[2];                  // 0x4800 anim ids of the two sub anim targets
        float f_4808[2];                // 0x4808 their anim times
        s32 w_4810[2];                  // 0x4810 their anim counters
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
        virtual void detachVisionEffect(CfObjectEff* eff);                        //0x24
        virtual void matchVisionModelCallback(CfObjectActor* obj, CfObjectActor* other);     //0x28
        virtual void createVisionEffect(int index);                                 //0x2C
        virtual void clearVisionEffect(int index);                                  //0x30
        virtual void clearAllVisionEffects();                                       //0x34
        void setEffectScale(u32 active);
        int installVisionStateCallback(CfObjectActor* obj);
        void routeVisionSlotFx(CVisionSub* slot, int mode, int voiceEnabled, cf::CfObjectActor* voiceActor);
        void driveVisionRingFx();
        // The engaged pair record, or NULL when no vision is active.
        CVisionSub* getActiveSub();
        CVisionSub* findSub(u32 id) {
            for (int i = 0; i < 4; i++) {
                if (sub[i].isOwner(id)) {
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
        void manageVisionSlotFx(cf::CfObjectActor* actor, const cf::CBattleStateEntry* entry);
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
        CfObjectEff* effectArray[4]; //0x261A8 (four vision effects; their mFieldB0 points back here)
        StateFunc mState; //0x261B8
        mtl::fixed_ring<CVisionU32F32U32, 8> unk261C4; //0x261C4 (size 0x70)
        u16 unk26234; //0x26234 (battle-move serial)
        u8 unk26236[2]; //0x26236
        f32 unk26238; //0x26238 (ends 0x2623C)
    };

}

// Save an actor's battle state into a vision slot, and restore it (CfObjectActor.cpp).
void Vision_CopyEngageActor(cf::CfObjectActor* obj, cf::CVisionSlot* dst);
void Vision_CopyFxActor(cf::CfObjectActor* obj, cf::CVisionSlot* src);
