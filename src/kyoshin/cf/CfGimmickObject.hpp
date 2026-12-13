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

// NOTE: CtrlMovePC.hpp is not included here; only cf::CtrlMovePC /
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


namespace cf {

class CfGimmickObject;

typedef int (CfGimmickObject::*CfGimmickObjectPMF)();

class CfGimmickObject : public CfGimmick {
public:
    CfGimmickObject(s32 row, CfGimmickObject** tail, int count, u32* flagWords);
    virtual ~CfGimmickObject();
    virtual void CfGimmick_Update();                // +0x10 step-machine driver
    virtual void setBusyBit();                      // +0x14
    virtual void clearStepBits();                   // +0x18
    virtual void finishStep();                      // +0x1C
    virtual void CfGimmick_UpdateColliderMatrix();  // +0x20 rebuild both colliders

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
    bool pollNamePost(u16 id);

    // field_74 state-flag accessors (each use re-reads the flag word).
    bool isFlag(u32 mask) const { return (field_74 & mask) != 0; }
    // Linked peer (field_168) is absent or not fading in (flag 0x2).
    bool isPeerIdle() const { if (field_168 != 0 && field_168->isFlag(0x2)) return false; return true; }
    void setFlag(u32 mask) { field_74 |= mask; }
    void clrFlag(u32 mask) { field_74 &= ~mask; }

    // 0x00-0x83: CfGimmick base (field_04 basis, field_10 reference point,
    // mCollider trigger area, mLod LOD task ids, field_74 state flags).
    /* 0x84 */ CfGimmickObjectArea field_84[2];  // 2 x 0x10-byte gimmick-area tables
    /* 0xA4 */ CfGimmickObjectStep field_A4[2];  // 2 x 0x10 per-step entries
    /* 0xC4 */ u16 field_C4;
    /* 0xC6 */ u8 gap_C6[0xC9 - 0xC6];
    /* 0xC9 */ u8 field_C9;           // mode bits 5..7 gate the busy-flag raise (GimObjDriveSpawnEffects)
    /* 0xCA */ u8 gap_CA[0xF4 - 0xCA];
    /* 0xF4 */ CfGimmickCollider field_F4;  // spawn-effect area (GimObjDriveSpawnEffects checkers)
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
};

} // namespace cf

// Area-table column-name slots: 8 pointers to shared name strings (retail
// .data gGimObjAreaColumnNames). The ctor stamps each slot's second byte with the
// 1-based digit through the pointer (shared-buffer shape, as retail).
extern char* gGimObjAreaColumnNames[8];   // area-table column names (8 slots)
extern char* gGimObjStepColumnNames[10];  // step-table column names (5 slots x 10)

// Gimmick sub-object initializers (CfGimmick.cpp family; holder receives
// &ctor-local bdat handle slot like the sibling gimmick ctors).

// Global flag word tested by GimObjCheckStepBusy (bit 5 = object busy).
extern u32 gmPauseFlags;

// ---------------------------------------------------------------------------
// C-linkage imports (unmangled retail symbols used by this TU).  These are
// CfGimmick-family helpers / engine calls defined in other units; they have
// C linkage in retail so extern "C" is required to emit the raw name.
// ---------------------------------------------------------------------------
extern "C" {
extern "C" cf::CfSoundSlot* CfSoundMan_TouchSlotById(u32 id);  // CfSoundMan.cpp: tail-calls CfSoundMan_FindSlotById
void ScnData_FwdB7D9C(void* snd, u8 id);
void ScnData_FwdB7DD4(void* snd, u8 id);
void* ArtsSelect_GetEntry(int id);
void ColiSetMoveEnableFlag(void* self, int mode);
// Same-TU call targets (scaffold stubs; signatures match the stubs in the .cpp).
int GimObjScanIdTable(cf::CfGimmickObject* self, u16* table);
void GimObjUpdateStep(cf::CfGimmickObject* self);
int GimObjUpdateStepCountdowns(cf::CfGimmickObject* self);
void GimObjCleanupStepMachine(cf::CfGimmickObject* self);
void GimObjRefreshLodTasks(cf::CfGimmickObject* gimObj, int mode);
void GimObjDispatchStateRefresh(cf::CfGimmickObject* self, u8 arg);
void GimObjActivateStepRange(cf::CfGimmickObject* gimObj, int a, int b);
// Sound-stop helper (CfSoundMan_ApplySlotStop) is declared in CfGimmick.hpp.
void GimObjApplyLodFrame(cf::CfGimmickObject* self, u8 lod,
                   const CfGimmickLodFrame* frame);
// Same-TU matched functions (raw retail names).
int GimObjTickStepCountdown(cf::CfGimmickObject* gimObj);
int GimObjProbePartySlots(cf::CfGimmickObject* gimObj);
void GimObjRefreshLodTimer(cf::CfGimmickObject* gimObj, u8 lod, int mode);
// Cross-TU imports (retail names - C linkage keeps the raw names unmangled;
// MWCC would otherwise append __F<argtypes> to global functions).
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
int CtrlObjectParam_HasSlotValue(int* data, int id);





extern "C" unsigned int CfGimmick_IsMessageSystemBusy();
extern "C" int CfGimmick_CheckPartyIdLoaded(cf::CfGimmick* self, CfGimmickObject* obj);
extern "C" void CfGimmick_PostGimmickName(u16 id);
int CfGimmick_QueryTrigger(u32 mask, cf::CfGimmickCollider* gimmick, const ml::CVec3* point,
                  const f32* ang, CfGimmickObject* partyId);
s32 CItem_consumeFamilyCnt(u32 family, s32 count);

unsigned int CItem_findRecByFamily(unsigned short id);
// cf::CfGameManager::getQueuedFileEventCount() / getResourceFromTable() are
// declared in include/kyoshin/cf/CfGameManager.hpp; this TU has no call sites.
void CPartsChange_FireIdEffect(int id);
// Step-table / sound helpers (GimObjUpdateStep / GimObjCleanupStepMachine).
void UIWin_BuildFlagBuf(u32 a, u32 b, u32 c);
void CItem_createBoxContents(u16 id);
extern "C" void UIWin_BuildFlagBufRec(u32 a, u32 b, u32 c);
extern "C" void setChildV40__(void* obj, void* src);  // matches CfObjectImplMove.hpp (const void* is a distinct type)
// Single shared flat-name form (extern "C" keeps MWCC from re-mangling;
// see CfObjectImplMove.hpp).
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
void movePcCondFullReset(void* ctrl, int flag);  // CtrlMovePC helper (CtrlMoveBase)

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

