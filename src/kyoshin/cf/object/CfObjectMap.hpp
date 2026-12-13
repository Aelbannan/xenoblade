#pragma once

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/KyoshinHeap.hpp"

#include <types.h>
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "monolib/util/FixStr.hpp"  // ml::FixStr<64> for Tok_FormatStr (matches IResInfo.hpp)
#include "monolib/mpfsys/code_8047BB54.hpp"
namespace cf { class IResInfo; }
class CScnEnvLgtCtrlListItem;

class CScn;
class CView;

// External imports used by CfObjectMap.cpp: retail Fv/unmangled symbols
// are declared with their verbatim mangled names (PLAN.md §17.6).
// ---------------------------------------------------------------------------

// Map resource managers returned by CfRes_getInstPtr80/60/A8/FF0.
struct UnkRes866A0 {
    u32 field_0x0;         // 0x00 flags
    u32 field_0x4;         // 0x04
    u32 field_0x8;         // 0x08
    u8 field_0xC[0x14];    // 0x0C-0x1F
    u32 field_0x20;        // 0x20
    u32 field_0x24;        // 0x24
    u32 field_0x28;        // 0x28
    cf::IResInfo* field_0x2C; // 0x2C
};

// Node-pool manager embedded at +0x2F2C (UnkClass_8047CD0C in retail).
struct UnkMapPool2F2C {
    u8 field_0x0[0xC];
};


#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"

namespace cf {
    class CfObjectMap;
}

namespace cf {
class CfMapEffectManager;
}

struct CScnEnvLgtCtrlResList;  // env-controller list owner (CScn::mLgtCtrl)

extern "C" {
    // ---- CTaskLOD task helpers ----
    void syncLODTask__8CTaskLODFv(u32 value);

    // ---- embedded UnkClass_8047BB54 subobject (at +0xF0) ----
    void* initMpfSystem__17UnkClass_8047BB54Fv(void* self, void* r4, void* r5, void* r6);
    void resetMpfInstance__17UnkClass_8047BB54Fv(void* self);

    // ---- embedded UnkClass_8047CD0C node-pool manager (at +0x2F2C) ----
    void initFromConfig__17UnkClass_8047CD0CFv(void* self, void* r4);
    void initNodePool__17UnkClass_8047CD0CFv(void* self, void* r4, u32 r5, u32 r6);
    void clearPoolData__17UnkClass_8047CD0CFv(void* self);
    void resetPoolState__17UnkClass_8047CD0CFv(void* self);

    // ---- CfGameManager / map-effect helpers ----
    cf::CfMapEffectManager* getMapEffectManager__Q22cf13CfGameManagerFv();






    // ---- scene / resource helpers ----
    void* scnLgtCreateEnvController(CScnEnvLgtCtrlResList* mgr, const void* name, int flag);
    void scnLgtRemoveLgtItem(CScnEnvLgtCtrlResList* mgr, void* resource);
    void scnLgtPushLgtValue(CScnEnvLgtCtrlResList* mgr, u16 value, float amount);
    void* Scn_InitGlobalB(void* r3, void* r4, void* r5);
    void* scnImN4BuildByIdx(void* r3, void* r4, u32 r5, u32 r6, u32 r7, u32 r8);
    extern "C++" void CfModel_InstallSub(cf::CfObjectModel* self, cf::CfObjectModelSub98* arg);  // kyoshin/cf/object/CfObjectModel.hpp
    void* getHandleMEM1__Q23mtl10MemManagerFv();

    // ---- CfRes helpers ----
extern "C" u32 CfRes_getNameRecCount();
extern "C" void* CfRes_extType(void* r3, s16 r4, void* r5, void* r6, void* r7);
extern "C" void* CfRes_tryResolveLink(u32 a, u32 b, u32 c);
extern "C" void CfRes_tryResolveSlotF4(u32 a, u32 b, u32 c);
extern "C" u32 CfRes_tryResolveSlot130(u32 a, u32 b, u32 c, u32 d);

    UnkRes866A0* CfRes_getInstPtrBC();


    extern "C++" { struct CfResCleanupEntry; void CfRes_cancelPendingRead(CfResCleanupEntry* child, CfResCleanupEntry* parent); }  // kyoshin/cf/CfRes.hpp
extern "C" void* CfRes_getLazyField20(void* r3, void* r4);
extern "C" void* CfRes_getLazyField10(void* r3, void* r4);



extern "C" void CfRes_tryUpdateSlot16C(void* r3);

    int Tok_FormatStr(ml::FixStr<64>& buf, u32 packed, int prefixFlag, int suffixFlag);

    // getBdatStringColumnValue: canonical decl in plugin/ocBdat.hpp.




}
int CfObjectMap_resolveResource(cf::CfObjectMap* self, u32 a, u32 b);
void CfObjectMap_updateFrame(cf::CfObjectMap* self);
void CfObjectMap_updateEvents(cf::CfObjectMap* self);
UnkRes866A0* CfRes_getInstPtr80();
UnkRes866A0* CfRes_getInstPtrF8();
UnkRes866A0* CfRes_getInstPtr134();
void CfRes_delegateOp2(void* r3, void* r4, void* r5);
u32 getReloadParam2();
u32 getReloadParam1();

// Real C++ declaration from monolib/scn/CScnTimeApi.hpp.
void Scn_SetTimeScale(CScn* scene, float value);

// ---- data symbols
extern CView* gmCurrentView;     // global scene object (secondary)
extern u32 gmPauseFlags;        // global flag word
extern u32 gCurFldMapRow;        // bdat row index

namespace cf {
    //size: 0x2F50
    class CfObjectMap : public CfObjectModel {
    public:
        u8 field_0xC4[0xDC - 0xC4];        // 0xC4-0xDB (0x0-0xC3: CfObjectModel)
        void* field_0xDC;                  // 0xDC
        void* field_0xE0;                  // 0xE0
        void* field_0xE4;                  // 0xE4
        void* field_0xE8;                  // 0xE8
        void* field_0xEC;                  // 0xEC
        UnkClass_8047BB54 field_0xF0;      // 0xF0-0x2F2B
        UnkMapPool2F2C field_0x2F2C;       // 0x2F2C-0x2F37 (UnkClass_8047CD0C)
        u32 field_0x2F38;                  // 0x2F38 packed map id
        CScnEnvLgtCtrlListItem* field_0x2F3C; // 0x2F3C map effect object
        u8 field_0x2F40;                   // 0x2F40
        u8 field_0x2F41;                   // 0x2F41
        u8 field_0x2F42[2];                // 0x2F42-0x2F43
        u32 field_0x2F44;                  // 0x2F44
        float field_0x2F48;                // 0x2F48
        u8 field_0x2F4C[0x2F50 - 0x2F4C];  // 0x2F4C-0x2F4F

        // Inline ctor (retail inlines it into spawnMaskedObject's 0x200 case).
        CfObjectMap()
            : field_0xDC(0), field_0xE0(0), field_0xE4(0), field_0xE8(0), field_0xEC(0),
              field_0x2F38(0), field_0x2F3C(0), field_0x2F40(0), field_0x2F48(1.0f) {}

        // Key function: the out-of-line dtor puts __vt__Q22cf11CfObjectMap in
        // this TU (retail .data 0x80529128). It re-runs the 0x68 teardown
        // (cleanup) through the vtable before the members and base go.
        virtual ~CfObjectMap();

        // CfObject / CfObjectModel slot overrides (base slot names).
        virtual int CfObject_initialize(CfObjectImpl* impl);            //0x58 resolve the bound map id
        virtual void CfObject_UnkVirtualFunc3();                        //0x5C clear map state
        virtual void CfObject_UnkVirtualFunc4();                        //0x60 dispatch map state
        virtual void CfObject_releaseMoveTargets();                     //0x68 release map resources
        virtual void CfObject_UnkVirtualFunc7();                        //0x6C
        virtual bool CfObject_isMoveActiveNow();                        //0x74 map ready (CfGameManager.cpp)
        virtual void CfObject_pushRefreshValue(float f);                //0x88
        virtual void setPointEnabled(int flag);                         //0x158 map visibility
        virtual void* CfObjectModel_checkTargetNode(void* packedId);    //0x18C load map by packed id
        virtual void CfObjectModel_snapSubTarget(ml::CVec3* pos, float scale); //0x190 map effect flag
    };
} // namespace cf
