#pragma once

#include "kyoshin/cf/CtrlNpcApi.hpp"

#include <types.h>
namespace nw4r { namespace g3d { struct ResFileData; } }
class CActParamAnim;
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/CfGameManagerApi.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"

namespace cf {
class CtrlNpc;
class CActParamAnimGame;
class CfObjectMove;
}

namespace ml {
struct CVec3;
}

#include "monolib/scn/CScn.hpp"  // canonical scene type

// Cross-TU dispatch targets for the CfObjectMove mTarget6C0 wrappers (defined
// in kyoshin/cf/CtrlNpc.cpp, retail CtrlNpcInitMoveWindow family). extern "C" keeps
// the call relocs unmangled - plain C++ global decls get __F-suffix mangled
// at call sites (same scheme as CtrlNpc.hpp's CfObjectMove_setAnimModeArgs declarations).
extern "C" void CtrlNpcSetupAction(cf::CtrlNpc* moveObj, const ml::CVec3* vec, int val, f32 scale, f32 paramB);
extern "C" void CtrlNpcSetFlagActivate(cf::CtrlNpc* moveObj, u8 val);
// NPC movement-target action setter (CtrlNpc.cpp, retail CtrlNpcSetAction):
// CfObject_forwardNpcAction tail-dispatches the incoming action id.
extern "C" void CtrlNpcSetAction(cf::CtrlNpc* moveObj, u32 param);
// Action-advance query on the NPC movement target (CtrlNpc.cpp, retail
// CtrlNpcCanAdvanceAction / US 0x800956F4): whether the NPC may advance.
extern "C" int CtrlNpcCanAdvanceAction(const cf::CtrlNpc* moveObj);
// Region-library helpers (0x804B0xxx): attach/detach a region object to the
// shared manager global below. CfGimmickLock.hpp also declares these but is
// not included here (its func_800817BC return type conflicts with the
// CfGameManager unity header). ColiNodeInit is the +0x60C region
// sub-object ctor called from the CfObjectMove ctor.
extern "C" void ColiNodeInit(void* region);
extern "C" void ColiListAppend(void* manager, void* region);
extern "C" void Coli_ListRemoveNode(void* manager, void* region);
#include "monolib/coli/code_804B2FF0.hpp"
// Destructor-chain imports (defined in the region library, in
// kyoshin/cf/CActParamAnimGame.cpp and in CfObjectModel.cpp). extern "C"
// keeps the bl relocs at the unmangled retail names (same scheme as
// CfGimmickLock.hpp's __dt__Q22cf9CfGimmickFv declaration).
extern "C" void __dt__804B095C(void* moveObj, int flag);
extern "C" void __ct__Q22cf17CActParamAnimGameFv(cf::CActParamAnimGame* moveObj);
extern "C" void __dt__Q22cf17CActParamAnimGameFv(void* moveObj, int flag);
// CfGameManager resource loader (defined in CfGameManagerUnityHelpers.hpp as
// extern "C" with Unk8187CData* return; declared void* here to avoid pulling
// that unity-TU header into this TU).
extern "C" void* createEffectForPlayer__Q22cf13CfGameManagerFv(u32 first, u32 value, u32 resource);

// Retail data labels referenced by this unit.
extern const char lbl_eu_804FC550[];   // bdat column-name table (CfObjectMove_lookupBdatCol7 / CfObjectMove_lookupBdatCol11)
extern u32 gmPauseFlags;   // global flag word (bit 26) gating the CfObjectMove::detachMoveRegion flag clear
// Global flag word (bits 25/9) gating CfObjectMove_tickSpeed's flag block. Non-volatile
// extern so the type agrees with CSystemWindow.hpp and the .sbss definition in
// CUICfManager.cpp; reads that must stay separate use explicit volatile casts
// in CfObjectMove.cpp (retail loads it twice there - see the double-lwz note).
extern u32 gmGameFlags;
extern u16 gmGlobalFlag42;   // mode words checked by CfObject_UnkVirtualFunc26 (== 4 / == 1)
extern u16 gmGlobalFlag44;
#include "kyoshin/cf/CfGameManagerData.hpp"  // canonical gmScene owner
// ScnRes_ResolveGroundHeight tail factor used by CfObjectMove_resetMoveTarget.
extern f32 lbl_eu_8066AF20; // f32 form: must match CtrlMoveBase.hpp (10197/10505 on mixed spellings)

// Scene-time query (CfGameManager.cpp, retail unmangled name): returns the
// current time value from the shared scene object. extern "C" keeps the
// call-site reloc at the unmangled retail name (docs/MWCC_CASES.md sec 2).
// Retail sbss bdat globals used by CfObjectMove_initAnimTarget.
extern u32 gCurFldMapRow;     // cached fld-map row index
// One-arg call form of the CActParamAnim translation helper (defined 2-arg
// in kyoshin/action/CActParamAnim.cpp). Retail CfObject_setMoveTargetVec
// calls it with only r3 set. C linkage keeps the retail unmangled name.

// Second heap handle query (retail unmangled name, same family as
// CfRes_getHeapHandle): used by CfObject_createMoveTarget's CtrlEnemy/CtrlNpc
// allocations.
u32 CfRes_getAllocHandle();
// CActParamAnim translation helper (defined in kyoshin/action/CActParamAnim.cpp
// as extern "C"). Retail CfObject_UnkVirtualFunc27 / UnkVirtualFunc29 call it
// with the +0xC4 target; C linkage keeps the retail unmangled name.
extern "C" void setTurnAngle(void* target, f32 value);
// Region-library helpers (retail unmangled names, defined outside this unit):
// ColiNodeReleaseBuffer is the +0x60C region sub-object release called from
// CfObjectModel_UnkVirtualFunc1 (CfObjectMove); CfModel_SyncVisFlag forwards a
// visibility flag to the +0x98 sub-object (CfObjectModel.cpp).
extern "C" void ColiNodeReleaseBuffer(u8* region);
void CfModel_SyncVisFlag(cf::CfObjectModel* moveObj, u32 flag);
// Movement-position update (defined in this TU below; forward-declared here
// because CfObject_updateMoveRate calls it). extern "C" keeps the call-site
// reloc at the unmangled retail name.
// (tickSpeed moved to cf::CfObjectMove::tickSpeed)
// Movement-speed helper (defined in this TU below) and the status query used
// by CfObjectMove::tickSpeed. extern "C" keeps the call-site relocs unmangled.
// (testMoveProximity moved to cf::CfObjectMove::testMoveProximity)
// Same-TU movement/position helpers (defined in CfObjectMove.cpp below;
// CfObject_UnkVirtualFunc4 dispatches CfObjectMove::refreshPosition).
// (refreshPosition moved to cf::CfObjectMove::refreshPosition)
// (resetMoveTarget moved to cf::CfObjectMove::resetMoveTarget)
// (initAnimTarget moved to cf::CfObjectMove::initAnimTarget)
// TU-private imports of CfObjectMove.cpp live in CfObjectMoveImports.hpp.

// Battle-status setter (retail unmangled C symbol; canonical 5-arg form
// matching CfObjectActor.hpp / CtrlNpc.hpp / all call sites; the retail
// body only consumes r3-r6). Declared here so the CfObjectMove.cpp
// definition inherits C linkage without a local extern "C".
extern "C" void CfObjectMove_setAnimModeArgs(u8* obj, int a, int b, int c, int d);

namespace cf {
    // Byte view of CfObjectMove::mFlags6C9 as bitfields (MWCC lays out the
    // first-declared field at the MSB). top3 spans word bits 24-26; clearing
    // it emits the retail rlwinm r0,r0,0,27,23 that CfObjectMove_setAnimModeArgs keeps (a
    // plain byte AND folds the mask to 27,31 via range analysis). mid4 spans
    // word bits 27-30 and b0 is word bit 31: the ctor's flag init assigns
    // mid4 = 10 and b0 = 0, which MWCC decomposes into the retail
    // li r3,5; rlwimi r0,r3,1,27,30; clrrwi r0,r0,1 sequence.
    struct CfFlags6C9 {
        u8 top3 : 3;   // word bits 24-26
        u8 mid4 : 4;   // word bits 27-30
        u8 b0 : 1;     // word bit 31
    };
    //min size: 0x71c
    // Key function: the out-of-line virtual destructor, so this TU owns
    // __vt__Q22cf12CfObjectMove.
    class CfObjectMove : public CfObjectModel {
    public:
        CfObjectMove();
        virtual ~CfObjectMove();                                        //0x54

        // CObjectParam / CfObject / CfObjectModel overrides (slot order).
        virtual void* CObjectParam_getParamPtr();                       //0x40
        virtual void CfObject_UnkVirtualFunc4();                        //0x60
        virtual void CfObject_updateMoveRate();                         //0x64
        virtual void CfObject_releaseMoveTargets();                     //0x68
        virtual void CfObject_UnkVirtualFunc7();                        //0x6C
        // Body is the extern "C" CfObject_isMoveActiveNow__Q22cf12CfObjectMoveFv
        // in CfObjectMove.cpp: retail tail-calls the +0xB0 impl's int query,
        // which a bool member cannot reproduce without a conversion.
        virtual bool CfObject_isMoveActiveNow();                        //0x74
        virtual void CfObject_forwardSubObject();                       //0x78
        virtual void CfObject_refreshSubB0();                           //0x80
        virtual int CfObject_queryTargetState();                        //0x84
        virtual void CfObject_pushRefreshValue(float value);            //0x88
        virtual float CfObject_getMoveSpeedRate();                      //0x8C
        virtual void CfObject_pushRefreshExtra(float value);            //0x90
        virtual float CfObject_readRefreshValue();                      //0x94
        virtual int CfObject_checkTargetState();                        //0x98
        virtual void CfObject_setMoveTargetVec(const ml::CVec3* vec);   //0x9C
        virtual void CfObject_syncMoveTarget(const ml::CVec3* vec);     //0xA8
        virtual ml::CVec3* CfObject_getPosVector();                     //0xAC
        virtual void CfObject_snapMoveTarget(const ml::CVec3* pos, float scale); //0xB4
        virtual void CfObject_applyMoveOffset(const ml::CVec3* vec, float amount); //0xB8
        virtual void CfObject_setRotVec(const ml::CVec3* vec);          //0xBC
        virtual void CfObject_setMoveHeadAngle(float value);            //0xC4
        virtual void CfObject_setMoveYaw(float value);                  //0xC8
        virtual void CfObject_syncMoveHead(float deg);                  //0xD0
        virtual void CfObject_applyMoveYaw(float deg);                  //0xD4
        virtual int CfObject_resetAnimSlots(u32 arg);                   //0xE4
        virtual int CfObject_clearAnimEntry(u32 arg);                   //0xE8
        virtual int CfObject_armAnimSlot0(u32 id, u32 tag);             //0xEC
        virtual int CfObject_armAnimSlot0N(u32 id, u32 nameIdx);        //0xF0
        virtual int CfObject_armAnimSlot1(u32 id, u32 tag);             //0xF8
        virtual int CfObject_armAnimSlot1N(u32 id, u32 nameIdx);        //0xFC
        virtual void CfObject_rearmAnimSlot(u32 value, u32 index);      //0x104
        virtual void CfObject_setMoveTargetPtr(void* arg);              //0x108
        virtual void CfObject_createMoveTarget(int kind);               //0x10C
        virtual void* CfObject_getCurrentTarget();                      //0x110
        virtual void CfObject_forwardNpcAction(int action);             //0x114
        virtual int CfObject_getNpcActionState() { return field_6CE; }  //0x118
        virtual int CfObject_getNpcTargetAction() { return field_6CF; } //0x11C
        virtual void CfObject_setMoveValue(float value);                //0x134
        virtual u32* CfObject_getMoveRateScale();                       //0x138

        void tickSpeed();
        int testMoveProximity();
        void refreshPosition();
        void resetMoveTarget();
        void initAnimTarget();
        virtual void CfObject_setMoveScale(float value);                //0x13C
        virtual float CfObject_getMoveFactor();                         //0x140
        virtual void CfObject_setAnimSlotEntry(u32 a, u32 b);           //0x144
        virtual u32 CfObject_getSlotBits(u32 idx);                      //0x148
        virtual void CfObject_setMoveBusyState(int flag);               //0x150
        virtual void CfObject_setMoveReadyFlag(int flag);               //0x154
        virtual void setPointEnabled(int flag);                         //0x158
        virtual void CfObject_syncModelRate(float value);               //0x168
        virtual void CfObjectModel_releaseModelSub();                   //0x178
        virtual void CfObjectModel_releaseModelList();                  //0x17C
        virtual void* CfObjectModel_getAnimState();                     //0x184
        virtual u32 CfObjectModel_getAnimFlags();                       //0x188
        virtual void* CfObjectModel_checkTargetNode(void* arg);         //0x18C
        virtual void CfObjectModel_detachEffectSlot(void* arg);         //0x1BC
        virtual void CfObjectModel_setModelVisible(int flag);           //0x1C0

        // New CfObjectMove virtuals (0x1C8..0x220).
        virtual void CfObjectMove_dropMoveRequest();  //0x1C8
        virtual void CfObjectMove_detachModelList();  //0x1CC
        virtual void CfObjectMove_releaseSlotById(int arg);  //0x1D0
        virtual void CfObjectMove_recordMoveValue(float value);  //0x1D4
        virtual void* CfObjectMove_getMovementRate();  //0x1D8
        virtual void CfObjectMove_setTargetC4Arg(u32 arg);  //0x1DC
        // Retail ocUnit call sites leave args live into these bctrs (walkR
        // f1, CED0 mullw r4, CF48 stack vec r4, D060 r4-r7/f1, D570 r4,
        // D5DC r4-r6); the impls ignore them (CtrlNpc tails / direct
        // stores).
        virtual void CfObjectMove_refreshNpcState(int modeA, int modeB, int count, const ml::CVec3* start, double angle);  //0x1E0
        // Retail ocUnit moveTo leaves r4/f1/r5 live into this bctr (vec,
        // frames*secPerFrame step, booleanized flag, angle as float); forwarded
        // unchanged to CtrlNpcSetupAction on the movement target.
        virtual void CfObjectMove_updateNpcTarget(const ml::CVec3* vec, float step, int flag, float angle);  //0x1E4
        virtual int CfObjectMove_queryNpcAdvance() const;  //0x1E8 (1, or the CtrlNpc action-advance query)
        virtual void CfObjectMove_setNpcMoveRange(float value); //0x1EC
        // Legacy Unk spelling (non-virtual inline alias): same-arity forwarder.
        void CfObjectMove_UnkVirtualFunc6(u32 arg) { CfObjectMove_setTargetC4Arg(arg); } //0x1DC
        virtual void CfObjectMove_writeTargetField(int value); //0x1F0
        virtual void CfObjectMove_advanceNpcTarget(const ml::CVec3* vec); //0x1F4
        virtual void CfObjectMove_commandNpcTarget(int arg); //0x1F8
        virtual void CfObjectMove_restartNpcTarget(int a, int b, int c); //0x1FC
        // Base body (returns 0) is emitted in code_800B06A4.cpp (retail 0x800B5400).
        virtual int CfObjectMove_hasActorScale(); //0x200 (tested != 0 in syncReloadObjectNameScale)
        virtual void CfObjectMove_attachEffectSlot(int a, u32 b, int c, u16 d, u8 e); //0x204
        virtual void CfObjectMove_setEffectSlotBit(u32 arg); //0x208
        virtual void CfObjectMove_transferSlotBits(u32 flag); //0x20C
        virtual int CfObjectMove_isEffectSlotUsed(u32 flag); //0x210
        virtual void CfObjectMove_signalEffectSlot(u32 arg); //0x214
        virtual void CfObjectMove_flushEffectSlots(); //0x218
        virtual void CfObjectMove_setAllEffectBits(); //0x21C
        virtual void* CfObjectMove_loadResourceById(u32 id); //0x220 (loader result; 0 when mField6DC/mField6E0 NULL)

        void detachMoveRegion();
        void resetMoveSpeed();
        void setSubB0ScaledRate(float v);
        void updateSpeedA8(u32 arg);
        void ensureAnimTargets();
        void* getSubObj54();
        void resetAnimModeArgs();
        void forwardNpcSignal(u8 enable);
        void setModelDisplayFlag(int flag);
        void setModelListLock(int flag);
        void relaySubB0Slot38();
        void relaySubB0Slot3C(u32 id, u32 flag);
        void relaySubB0Slot5C(int arg2, int arg3, int arg4);
        void setMoveSpeedGated(float value);
        void setMoveSpeed(float value);
        void attachMoveRegion();
        void syncRegionToPos();
        void setMoveModeField(u32 value);
        int checkSubCounter(int value);
        void releaseVoiceHandle();
        void setSubB0FieldC(unsigned short val);
        int getSubB0FieldA();
        void setSubB0FieldA(short val);
        int getSubB0FieldE();
        void setSubB0FieldE(short val);
        const char* getBdatNameCol7(u32 flag);
        const char* getBdatNameCol11(u32 flag);
        void relaySubB0Slot40(int arg);
        void relaySubB0Slot54(int a, int b, int c, float f1, float f2);
        int relaySubB0Slot60();
        void relaySubB0Slot28();
        u32 relaySubB0Slot68();
        void setFlag6C9Bit0(unsigned long bit);
        CfObjectMove* getSelfIfActive();

        //0x0: vtable
        //0x0-C3: CfObjectModel (mFieldC0 at +0xC0)
        cf::CActParamAnimGame* mTarget[3]; // 0xC4-0xCF (primary + 2 sub anim targets)
        u8 _D0[0x53C];           // 0xD0-0x60B
        // 0x60C-0x6B3 collision region (ColiNode* APIs take &_60C_region and
        // index the whole 0xA8 block; the region continues past this array).
        u8 _60C_region[0x30];   // 0x60C-0x63B
        f32 mField63C;          // 0x63C region extent x (camera follow limit, CamEvtSolveAimPair)
        f32 mField640;          // 0x640 region extent y
        f32 mField644;          // 0x644 region extent z
        u8 _648_region[0x6B4 - 0x648]; // 0x648-0x6B3
        u32 mField6B4;          // 0x6B4 region flag word
        u32 mField6B8;          // 0x6B8-0x6BB (CfResObjImpl stores 2 when the region attaches)
        u8 unk6BC[2];           // 0x6BC-0x6BD
        u16 mField6BE;          // 0x6BE (chain actor stores 0x64/0xEC; CChainActorPc::update/setChainMode)
        void* mTarget6C0;         // 0x6C0-0x6C3
        u32 mField6C4;           // 0x6C4-0x6C7 (CfObjectMove::resetAnimModeArgs stores 1)
        s8 mField6C8;            // 0x6C8 (CfObjectMove::resetAnimModeArgs stores -1)
        union {
            u8 mFlags6C9;         // 0x6C9
            CfFlags6C9 mMode6C9;
        };
        s16 _6CA;               // 0x6CA-0x6CB (ctor stores -1)
        u16 field_6CC;          // 0x6CC-0x6CD (u16 read by CfObjectMove::setModelDisplayFlag)
        s8 field_6CE;           // 0x6CE
        s8 field_6CF;            // 0x6CF
        u16 mGroupId;           // 0x6D0-0x6D1 group id (high 12 bits) / slot (low nibble); ctor stores 0
        u8 _6D2[2];             // 0x6D2-0x6D3
        CScnItemAnim* mField6D4; // 0x6D4-0x6D7 anim item (initMcaFile of mField708)
        CScnItemAnim* mField6D8; // 0x6D8-0x6DB anim item (CScn::createItemAnim)
        void* mField6DC;         // 0x6DC-0x6DF (CfObjectMove_loadResourceById)
        u32 mField6E0;           // 0x6E0-0x6E3 packed resource token (CfObjectMove_loadResourceById)
        float mField6E4;          // 0x6E4-0x6E7 (CfObject_setMoveValue stores f1)
        float mField6E8;          // 0x6E8-0x6EB (CfObjectMove_recordMoveValue)
        float mField6EC;          // 0x6EC-0x6EF (ctor stores lbl_eu_80666A88)
        float mMoveSpeed;         // 0x6F0-0x6F3
        u8 _6F4;                 // 0x6F4 (ctor stores 0)
        u8 _6F5[3];             // 0x6F5-0x6F7
        ::CScnItemModel* mField6F8[2]; // 0x6F8-0x6FF attached part models (slots walked by CfObjectModel_UnkVirtualFunc19)
        nw4r::g3d::ResFileData* mField700; // 0x700 accessory model ResFile (ctor stores 0)
        void* mField704;         // 0x704-0x707 (CfObjectMove_detachModelList clears with 0x6D8)
        u32 mField708;           // 0x708-0x70B (ctor stores 0)
        u16 field_70C[2];        // 0x70C-0x70F (bdat id array written by CfObject_UnkVirtualFunc45)
        u16 field_710[2];        // 0x710-0x713 (bdat index array read by CfObjectMove_getBdatNameCol7 / CfObjectMove_getBdatNameCol11)
        u8 _714;                 // 0x714
        u8 unk715[3];            // 0x715-0x717
        float mField718;         // 0x718-0x71B (ctor stores lbl_eu_80666A88)
    };
    // View of the scene object CScn::findCamera returns: its +0x10C position
    // vector is read by CfObjectMove_testMoveProximity (the ColiCheckMoveRadius target).
    struct CfResScene10C {
        u8 _pad[0x10C];         // 0x00-0x10B
        float x;                // 0x10C
        float y;                // 0x110
        float z;                // 0x114
    };
    // View of the getEffOwner result's +0x45CA u16 (CfObjectMove_resetMoveTarget tests its
    // bit 0).
    struct CfObjectMoveAD86View {
        u8 _pad[0x45CA];        // 0x00-0x45C9
        u16 field_45CA;         // 0x45CA
    };
}
