#pragma once

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/CUIWindowManagerApi.hpp"
#include "kyoshin/code_8025FB10.hpp"

#include <types.h>
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"  // cf::CtrlObjectParamEntry (owner)


// Retail data labels referenced by the CfObjectPc methods.
extern const char lbl_eu_804FC5EC[];    // .rodata column-name string table

namespace cf { class CfResPcImpl; }
// mtl::MemManager::allocate is declared once by monolib/util/MemManager.hpp.


// C-ABI imports from other kyoshin units: retail links them under their
// unmangled names, so the declarations need C linkage to emit the exact
// reloc symbols (CtrlObjectParam_GetCharEntry is declared in kyoshin/CArtsInfo.hpp).
extern "C" void __ct__8009F8B8(cf::CtrlObjectParamEntry* paramObj); // CtrlObjectParam.cpp (arts/param ctor)

void CfObjectMove_setRegionAttached(void* obj, int flag);      // CfObjectMove.cpp
void CtrlObjectParam_CopyCharRow(u32 rowA, u32 rowB);   // CtrlObjectParam.cpp
unsigned long CfRes_getAllocHandle();   // bdat heap handle getter
// NOTE: retail keeps the virtual-call result in r3 across the second arg's
// address computation, so the value is the FIRST declared parameter.
// NOTE: the real definition is CActorParam_copyAll(CActorParam* dst, CActorParam*
// src) - the write target comes FIRST.
void CActorParam_copyAll(cf::CActorParam* dst, cf::CActorParam* src);       // CActorParam.cpp
// getInstance__Q22cf14CBattleManagerFv is declared by kyoshin/cf/CBattleManager.hpp
// (pulled in via CAIAction.hpp).
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
void UIBattleReleaseAll();                          // camera/screen reset
extern "C" void CActorParam_updateTick(cf::CActorParam* self, int arg, f32 delta); // CActorParam.cpp
extern "C" void BpsStateQueueDamage(u32 actorId, u32 a, u32 b, u32 c); // CMenuBattlePlayerState.cpp
extern "C" void fireLvUpMode4(u32 actorId);              // CMenuLvUp.cpp
extern "C" void fireLvUpCombo(u32 actorId, int learned); // CMenuLvUp.cpp
// .rodata literal copied onto the stack by UnkVirtualFunc4 (struct defined
// below); bdat file ptr.

// Gravity constant (defined in CfObjectPc.cpp; read by CfResPcImpl).
extern const float lbl_eu_80666B08;

// Imports used by CfObjectPc_refreshGauge.
extern u16 gmGlobalFlag42;
extern u16 gmGlobalFlag44;
extern "C" {
void* Bdat_GetTable_AA34();

u32 Bdat_GetMaxRow_B1EC(void* mgr);                  // bdat row count (canonical form per ocBdat.cpp def)
}
u32 Bdat_GetRowBase_B41C(void* mgr);                  // first bdat row index (canonical form per ocBdat.cpp def)
// cf::CfSoundMan lives on kyoshin/cf/CfSoundMan.hpp (single definition;
// include it where playActorSound is needed).

// Dtor vtable restores use direct *(void**) stores (same layout as former CfPcVt).
// Deleted CfPcVt pad; the shared struct is gone - both ctor and dtor write
// the four retail pointers directly.

namespace cf {
    //size: 0x45C4 (code_800B06A4 allocates 0x45C4 for new CfObjectPc)
    // Tail slots (0x5D4..0x608) are appended to the CfObjectMove vtable
    // group in declaration order: overrides of CfObjectMove-chain slots get
    // a direct tail slot plus an @16028@ thunk; the eight slots from
    // scanArtsEntries on are CfObjectPc's own virtuals.
    class CfObjectPc : public CfObjectActor {
    public:
        CfObjectPc();
        virtual ~CfObjectPc();                        //0x5A0
        virtual int CfObject_initialize(CfObjectImpl* impl);       //0x5D4 (CfObject slot 0x58: initialise)
        virtual void CfObject_UnkVirtualFunc3();      //0x5D8 (CfObject slot 0x5C: enable hook)
        virtual void CfObject_UnkVirtualFunc4();      //0x5DC (CfObject slot 0x60: per-frame update)
        virtual void CfObject_releaseMoveTargets();   //0x5E0 (CfObject slot 0x68)
        virtual void CObjectParam_UnkVirtualFunc4();  //0x5E4 (CObjectParam slot 0x48: refresh arts data)
        virtual void scanArtsEntries();               //0x5E8
        virtual int resetArtsState();                 //0x5EC
        virtual void applyArtsParam(int param);       //0x5F0
        virtual void dispatchPlayerBranch();          //0x5F4
        virtual void resetActionTable();              //0x5F8
        virtual void setupActionTable();              //0x5FC
        virtual void triggerActionRefreshA();         //0x600
        virtual void triggerActionRefreshB();         //0x604
        virtual void CfObjectMove_attachEffectSlot(int a, u32 b, int c, u16 d, u8 e); //0x608 (CfObjectMove slot 0x204)

        // Overrides that reuse an existing offset-0 slot (CActorParam tail).
        virtual void CActorParam_resetArtsStatus(void* arts);            //0xA4
        virtual int CActorParam_getCurrencyBalance();                    //0x1EC
        virtual void CActorParam_UnkVirtualFunc88(u32 a, u32 b, u32 c);  //0x1F4
        virtual void CActorParam_UnkVirtualFunc166();                    //0x32C
        virtual void CActorParam_UnkVirtualFunc167();                    //0x330
        virtual void CActorParam_UnkVirtualFunc173();                    //0x348
        virtual void CActorParam_decayArtsMatrix(float f1);              //0x354
        virtual int CActorParam_UnkVirtualFunc178();                     //0x35C

        // Non-virtual helpers.
        void setupFrame(u32 arg);
        void applyArtsEntry(u32 destRow, s32 itemId);
        int refreshGauge(int flag);

        inline UNKTYPE* unkInline1(){
            BOOL thing = CObjectParam_getSelfObjectId();
            UNKTYPE* idk = findObjectById(thing);
            return getEffOwner__(static_cast<CfObject*>(idk));
        }

        inline UNKTYPE* unkInline2(){
            BOOL thing2 = CObjectParam_getSelfObjectId();
            UNKTYPE* idk2 = findObjectById(thing2);
            return getValidObject(idk2);
        }


        //0x0-45C0: CfObjectActor
        float mDamageTimer; // 0x45C0 field-damage interval accumulator (refreshGauge)
    };
}

