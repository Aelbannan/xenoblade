#pragma once

/**
 * @file CfGimmickObject.hpp
 * @brief cf::CfGimmickObject -- script/OC gimmick object class.
 *
 * CfGimmickObject is a gimmick entity managed by the cf script VM.
 *
 * Like the sibling gimmick classes (CfGimmickItem / CfGimmickElv) the class
 * carries a MANUAL vtable pointer at +0x00 (no C++ inheritance -- the shared
 * CfGimmick base layout is replicated inline) so the retail vtable
 * `lbl_eu_80534F70` is stored verbatim instead of a compiler-generated one;
 * the base CfGimmick destructor is invoked by name.
 */

#include "kyoshin/cf/CfGimmick.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

// View of the singleton returned by Bdat_GetTable_AA34 whose members are the
// per-gimmick-type bdat table pointers; the ctor loads the object-gimmick
// table pointer through an sda21 member reloc.
struct CfGimmickTableSet {
    u8* mObjectGimmickBdatTable;   // name-guess: object-gimmick bdat table
};

// NOTE: CtrlMovePC.hpp is not included here; only cf::CCtrlMovePC /
// movePcCondFullReset are needed, declared below.
#include "types.h"
#include "kyoshin/cf/CfSoundMan.hpp"

// Per-area table entry at +0x84 (2 entries x 0x10 bytes). Each entry holds
// u16 sequence windows / ids scanned by the per-frame eligibility checks
// (GimObjGateOnStateFlags / GimObjGateStepAvailability / GimObjTickStepGate).
struct CfGimmickObjectArea {
    /* 0x00 */ u16 field_00;
    /* 0x02 */ u16 field_02;
    /* 0x04 */ u16 field_04;
    /* 0x06 */ u16 field_06;
    /* 0x08 */ u16 field_08;
    /* 0x0A */ u16 field_0A;
    /* 0x0C */ u16 field_0C;
    /* 0x0E */ u16 field_0E;
};

// Third argument of GimObjApplyLodFrame: per-frame LOD state record. Only the flag
// byte (+0x05), id byte (+0x06) and frame count (+0x0C) are read.
struct CfGimmickLodFrame {
    /* 0x00 */ u8 gap_00[0x05];
    /* 0x05 */ u8 field_05;   // LOD control flags (bits 0..5 dispatched)
    /* 0x06 */ u8 field_06;   // id byte stored to +0x194
    /* 0x07 */ u8 gap_07[0x0C - 0x07];
    /* 0x0C */ u16 field_0C;  // frame count converted to f32 for func_80462FD8
};

// 16-byte per-step entry at +0xA4 (indexed by field_188 in GimObjUpdateStep).
// The +0x05/+0x06/+0x0C bytes double as the CfGimmickLodFrame layout handed
// to GimObjApplyLodFrame (retail passes the step pointer through unchanged).
struct CfGimmickObjectStep {
    /* 0x00 */ u16 field_00;   // activation frames (seeds field_170)
    /* 0x02 */ u16 field_02;   // camera-event id passed to CamEvtProgramEventCam
    /* 0x04 */ u8 field_04;    // map-object status id (CfObjectMove_setAnimModeArgs)
    /* 0x05 */ u8 field_05;    // LOD flags (CfGimmickLodFrame alias)
    /* 0x06 */ u8 field_06;    // LOD id byte (CfGimmickLodFrame alias)
    /* 0x07 */ u8 field_07;    // area-manager id (createBattleActor)
    /* 0x08 */ u16 field_08;   // effect/flag bitmask
    /* 0x0A */ u16 field_0A;   // sound id (CfGimmick_PlaySoundAtPosScaled / CfGimmick_PlaySoundAtPos)
    /* 0x0C */ u16 field_0C;   // frame count (CfGimmickLodFrame alias)
    /* 0x0E */ u8 field_0E;    // sound flag byte
    /* 0x0F */ u8 gap_0F;
};

// CfGameManager area object (createBattleActor result) stored in field_78. Only
// vtable slots 0x9C / 0xC4 and the +0xB0 back-pointer are used by this TU.
struct CfGimmickObjectMgr {
    void** vtable;              // +0x00
    u8 gap_B0[0xB0 - 0x04];
    void* field_B0;             // +0xB0: owning gimmick
};

namespace cf {

class CfGimmickObject;

typedef int (CfGimmickObject::*CfGimmickObjectPMF)();

class __declspec(novtable) CfGimmickObject {
public:
    virtual ~CfGimmickObject();
    virtual void vf_8020896C(void* other);
    virtual void vf_801F5B00();
    virtual void vf_801F5BF8();
    virtual void vf_801F5C08();
    virtual void vf_801F5C18();
    virtual void vf_801F7930();
    CfGimmickObject(s32 row, CfGimmickObject** tail, int count,
                    u32* flagWords);

    // name-guess: retail .data PMF tables indexed by the step counter; the
    // gate table is selected while flag 0x400 is clear, the step table while
    // it is set (see GimObjDriveStepMachine).
    static CfGimmickObjectPMF sGateStateHandlers[6];
    static CfGimmickObjectPMF sStepStateHandlers[6];

    // Step-machine handlers dispatched through sGateStateHandlers /
    // sStepStateHandlers by GimObjDriveStepMachine.
    // name-guess: no JP/US symbol names exist for these eleven handlers.
    int GimObjGateOnStateFlags();
    int GimObjGateStepAvailability();
    int GimObjTickStepGate();
    int GimObjDriveSpawnEffects();
    int GimObjStepDone();
    int GimObjCheckStepBusy();
    int GimObjAdvanceStep();
    int GimObjDriveStepActivation();
    int GimObjTickCountdownSteps();
    int GimObjTickSpawnSteps();
    int GimObjRefreshStepState();

    // field_74 state-flag accessors (each use re-reads the flag word).
    bool isFlag(u32 mask) const { return (field_74 & mask) != 0; }
    void setFlag(u32 mask) { field_74 |= mask; }
    void clrFlag(u32 mask) { field_74 &= ~mask; }

    // 0x00 vtable (lbl_eu_80534F70) generated by compiler
    /* 0x04 */ f32 field_04[3];        // position basis handed to CfGimmick_BuildColliderMtx
    /* 0x10 */ ml::CVec3 field_10; // reference point for the colliders
    /* 0x1C */ u8 field_1C[0x30];      // collider A 3x4 matrix dest (CfGimmick_BuildColliderMtx)
    /* 0x4C */ u8 gap_4C[0x60 - 0x4C];
    /* 0x60 */ u32 field_60;
    /* 0x64 */ u16 field_64;
    /* 0x66 */ u16 field_66;
    /* 0x68 */ u16 field_68;           // map-object id passed to ArtsSelect_GetEntry
    /* 0x6A */ u16 field_6A;
    /* 0x6C */ u16 field_6C;
    /* 0x6E */ u16 field_6E;
    /* 0x70 */ u8 field_70[4];         // per-LOD CTaskLOD ids (loop uses [0]/[1])
    /* 0x74 */ u32 field_74;           // state flag word
    /* 0x78 */ CfGimmickObjectMgr* field_78;  // area manager (createBattleActor)
    /* 0x7C */ CfGimmickReg field_7C;  // gimmick-object registration slot
    /* 0x80 */ u16 field_80;
    /* 0x82 */ u16 field_82;
    /* 0x84 */ CfGimmickObjectArea field_84[2];  // 2 x 0x10-byte gimmick-area tables
    /* 0xA4 */ CfGimmickObjectStep field_A4[2];  // 2 x 0x10 per-step entries
    /* 0xC4 */ u16 field_C4;
    /* 0xC6 */ u8 gap_C6[0xC9 - 0xC6];
    /* 0xC9 */ u8 field_C9;           // mode bits 5..7 gate the busy-flag raise (GimObjDriveSpawnEffects)
    /* 0xCA */ u8 gap_CA[0xF4 - 0xCA];
    /* 0xF4 */ u8 field_F4[0x30];      // collider B 3x4 matrix dest (CfGimmick_BuildColliderMtx)
    /* 0x124 */ u8 gap_124[0x138 - 0x124];
    /* 0x138 */ u32 field_138;         // jumptable_eu_80535830 dispatch index (GimObjDriveSpawnEffects)
    /* 0x13C */ u16 field_13C;
    /* 0x13E */ u16 field_13E;
    /* 0x140 */ u16 field_140;
    /* 0x142 */ u16 field_142;
    /* 0x144 */ u16 field_144[3];      // u16 id table fired by GimObjRefreshStepState
    /* 0x14A */ u16 field_14A[3];      // u16 table scanned by GimObjScanIdTable
    /* 0x150 */ u16 field_150;         // spawn countdown seed (GimObjTickSpawnSteps)
    /* 0x152 */ u16 field_152;         // party-member flag word (GimObjProbePartySlots)
    /* 0x154 */ u16 field_154;
    /* 0x156 */ u16 field_156;
    /* 0x158 */ u16 field_158;         // gimmick id passed to CfGimmick_PlaySoundAtPos
    /* 0x15A */ u16 field_15A;
    /* 0x15C */ u16 field_15C;         // countdown seed (GimObjTickCountdownSteps)
    /* 0x15E */ u8 field_15E;          // mode byte (1 = active) checked by GimObjRefreshStepState
    /* 0x15F */ u8 field_15F;
    /* 0x160 */ u8 field_160;
    /* 0x161 */ u8 field_161;          // flag byte (bit 7) tested by GimObjRefreshStepState
    /* 0x162 */ u8 field_162;
    /* 0x163 */ u8 field_163;          // LOD refresh id (GimObjTickCountdownSteps)
    /* 0x164 */ u8 field_164;          // mode byte (1 = active) checked by GimObjRefreshStepState
    /* 0x165 */ u8 field_165;
    /* 0x166 */ u8 gap_166[0x168 - 0x166];
    /* 0x168 */ CfGimmickObject* field_168;  // linked peer object (busy check GimObjUpdateStepCountdowns)
    /* 0x16C */ f32 field_16C;         // LOD fade countdown timer (GimObjUpdateStepCountdowns / GimObjDispatchStateRefresh)
    /* 0x170 */ f32 field_170;         // countdown timer (GimObjTickStepCountdown)
    /* 0x174 */ f32 field_174;
    /* 0x178 */ f32 field_178;         // LOD timer diff (GimObjRefreshLodTimer)
    /* 0x17C */ f32 field_17C;
    /* 0x180 */ f32 field_180;         // effect timer (GimObjCleanupStepMachine / GimObjUpdateStep)
    /* 0x184 */ u32 field_184;         // player bitmask (GimObjScanIdTable)
    /* 0x188 */ s16 field_188;         // step counter (clamped to 0..6)
    /* 0x18A */ s16 field_18A;         // LOD fade frames (GimObjUpdateStepCountdowns / GimObjDispatchStateRefresh)
    /* 0x18C */ s16 field_18C;         // +0x14A table scan index (GimObjScanIdTable)
    /* 0x18E */ s16 field_18E;         // countdown frames (GimObjTickSpawnSteps)
    /* 0x190 */ u16 field_190;         // sound id (GimObjUpdateStep / GimObjCleanupStepMachine)
    /* 0x192 */ u16 field_192;         // sound kind selector
    /* 0x194 */ u16 field_194;
    /* 0x196 */ s16 field_196;         // remaining target count (GimObjScanIdTable)
    /* 0x198 */ s16 field_198;
    /* 0x19A */ u8 gap_19A[0x60C - 0x19A];
    /* 0x60C */ u8 field_60C[0x20];    // chain/attach data (ColiSetMoveEnableFlag)
};

} // namespace cf

// Retail vtable for cf::CfGimmickObject (stored at +0x00 by the dtor).
extern u8 lbl_eu_80534F70[];

// Base ctor of the replicated CfGimmick layout (invoked by name).
extern "C" void __ct__cf_CfGimmick(void* self);

// Bdat column-name bases used by the ctor: lbl_eu_80507B60 holds inline
// column names, gGimmickBdatColumns a pointer table (see CfGimmick.hpp).
extern char lbl_eu_80507B60[];
// Area-table column-name slots: 8 pointers to shared name strings (retail
// .data gGimObjAreaColumnNames). The ctor stamps each slot's second byte with the
// 1-based digit through the pointer (shared-buffer shape, as retail).
extern char* gGimObjAreaColumnNames[8];   // area-table column names (8 slots)
extern char* gGimObjStepColumnNames[10];  // step-table column names (5 slots x 10)

// Gimmick sub-object initializers (CfGimmick.cpp family; holder receives
// &ctor-local bdat handle slot like the sibling gimmick ctors).
extern "C" void CfGimmick_LoadBdatAreaPos(void* self, void* out, void* bdat, void* holder);
extern "C" void CfGimmick_LoadBdatAreaExtents(void* self, void* out, void* bdat, void* holder);
extern "C" void CfGimmick_LoadBdatClAreaExtents(void* self, void* out, void* bdat, void* holder);
extern "C" void CfGimmick_LoadBdatAreaRotation(void* self, void* out, void* bdat, void* holder);

// Global flag word tested by GimObjCheckStepBusy (bit 5 = object busy).
extern u32 gmPauseFlags;

// ---------------------------------------------------------------------------
// C-linkage imports (unmangled retail symbols used by this TU).  These are
// CfGimmick-family helpers / engine calls defined in other units; they have
// C linkage in retail so extern "C" is required to emit the raw name.
// ---------------------------------------------------------------------------
extern "C" {
extern "C" void CfGimmick_BuildColliderMtx(void* matrix, const f32* basis, const ml::CVec3* point);
void CfGimmick_ClearManagerBinding(void* self);
extern "C" void CfGimmick_UnregisterSpawnedObject(void* self);
void __dt__Q22cf9CfGimmickFv(void* self, int mode);
void ScnData_FwdB7D9C(void* snd, u8 id);
void ScnData_FwdB7DD4(void* snd, u8 id);
void* ArtsSelect_GetEntry(int id);
void ColiSetMoveEnableFlag(void* self, int mode);
// Same-TU call targets (scaffold stubs; signatures match the stubs in the .cpp).
int GimObjScanIdTable(cf::CfGimmickObject* self, u16* table);
void GimObjUpdateStep(cf::CfGimmickObject* self);
int GimObjUpdateStepCountdowns(cf::CfGimmickObject* self);
void GimObjCleanupStepMachine(cf::CfGimmickObject* self);
void GimObjRefreshLodTasks(cf::CfGimmickObject* self, int mode);
void GimObjDispatchStateRefresh(cf::CfGimmickObject* self, u8 arg);
void GimObjActivateStepRange(cf::CfGimmickObject* self, int a, int b);
// Sound-stop helper (CfSoundMan_ApplySlotStop) is declared in CfGimmick.hpp.
void GimObjApplyLodFrame(cf::CfGimmickObject* self, u8 lod,
                   const CfGimmickLodFrame* frame);
// Same-TU matched functions (raw retail names).
int GimObjTickStepCountdown(cf::CfGimmickObject* self);
int GimObjProbePartySlots(cf::CfGimmickObject* self);
void GimObjRefreshLodTimer(cf::CfGimmickObject* self, u8 lod, int mode);
// Cross-TU imports (retail names - C linkage keeps the raw names unmangled;
// MWCC would otherwise append __F<argtypes> to global functions).
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
int CtrlObjectParam_HasSlotValue(int* data, int id);





extern "C" unsigned int CfGimmick_IsMessageSystemBusy();
extern "C" int CfGimmick_CheckPartyIdLoaded(void* self, u32 arg);
extern "C" void CfGimmick_PostGimmickName(u16 id);
extern "C" int CfGimmick_CheckStateFlag2CC8(void* obj);
extern "C" int CfGimmick_CheckStateFlag1D44(void* obj);
int CfGimmick_QueryTrigger(u32 mask, cf::CfGimmick* gimmick, const ml::CVec3* point,
                  const f32* ang, void* partyId);
void CItem_consumeFamilyCnt(unsigned int a, int b);

unsigned int CItem_findRecByFamily(unsigned short id);
// cf::CfGameManager::getQueuedFileEventCount() / getResourceFromTable() are
// declared in include/kyoshin/cf/CfGameManager.hpp; this TU has no call sites.
extern "C" u16 CfGimmick_PlaySoundAtPos(u16 id, f32* vec);
void CPartsChange_FireIdEffect(int id);
// Step-table / sound helpers (GimObjUpdateStep / GimObjCleanupStepMachine).
void UIWin_BuildFlagBuf(u32 a, u32 b, u32 c);
void CItem_createBoxContents(u16 id);
extern "C" void UIWin_BuildFlagBufRec(u32 a, u32 b, u32 c);
void CfGimmick_UpdateProximity(void* reg, const ml::CVec3* point, u16 c, f32 d,
                  int e, int g);
extern "C" void setChildV40__(void* obj, void* src);  // matches CfObjectImplMove.hpp (const void* is a distinct type)
// Single shared flat-name form (extern "C" keeps MWCC from re-mangling;
// see CfObjectImplMove.hpp).
extern "C" u16 CfGimmick_PlaySoundAtPosScaled(u16 id, f32* pos, f32 d);
int CPartsChange_SpawnById(int id);


// cf::CfGameManager::getPlayer(int) / clearPlayerEffect() are declared in
// include/kyoshin/cf/CfGameManager.hpp; this TU has no call sites.


}
void CfGimmick_SetGlobalFlag80000();
void CfGimmick_SetGlobalFlagC0042();
void CfGimmick_SetGlobalFlag8();
void CfGimmick_SetGlobalFlagC0002();
void CfGimmick_SetGlobalFlag400000();
void CamEvtProgramEventCam(int idx);
void movePcCondFullReset(void* ctrl, int flag);  // CCtrlMovePC helper (CtrlMoveBase)

// ---------------------------------------------------------------------------
// Small-data globals read by this TU (retail @sda21 accesses; global-scope
// variables keep their names without `extern "C"`).
// ---------------------------------------------------------------------------
// .sdata2 countdown constants (GimObjTickStepCountdown) and friends: owned by the
// Sdata2_GimmickObject struct at the top of CfGimmickObject.cpp (which
// #defines these label names to the struct members, so no externs here).

// ---------------------------------------------------------------------------
// Cast-only helper layouts (CfGimmickObject.cpp GimObjUpdateStep / GimObjScanIdTable).
// ---------------------------------------------------------------------------

// Circular object list returned by getReslistB48 (mirror of
// CfGimmickList/CfGimmickListNode in CfGimmick.hpp with a typed node).
struct CfGimmickObjectListNode {
    CfGimmickObjectListNode* next;  // +0x00
    u8 gap_04[4];
    void* object;                   // +0x08
};
struct CfGimmickObjectList {
    void* field_00;                 // +0x00
    CfGimmickObjectListNode* head;  // +0x04
};

// Type-distinct view of the fight-list header (sentinel pointer also at
// +0x04). Used for the init read in cfCountMatchingPlayers so MWCC keeps it
// separate from the loop-condition read (retail hoists that one alone).
struct CfGimmickListNodeRoot {
    u8 pad[4];
    CfGimmickListNode* root;   // +0x04
};

// Free functions defined in this TU (real C++ linkage, retail-mangled names).
void GimObjSetBusyBit(void* self);
void GimObjRebuildColliders(cf::CfGimmickObject* self);
