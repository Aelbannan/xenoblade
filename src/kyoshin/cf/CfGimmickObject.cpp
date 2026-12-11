// Auto-scaffolded catalog TU for kyoshin/cf/CfGimmickObject
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/harness_catalog.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectMoveApi.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGimmickObject.hpp"
static float delta = 0.0f;
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "monolib/scn/code_804BC9EC.hpp"

// .data 0xD8: PMF dispatch tables and column-name pointer tables (the
// column names are unpooled literals: long ones in .rodata 80507AA0-80507B3C,
// those of 8 bytes or fewer in .sdata2; the loader patches their digit). They
// come before the code so MWCC's compiler-generated GimObjDispatchStateRefresh dispatch
// table lands after them at 0xD8, exactly like retail (zeros + section
// relocs in the .o). Every object sits on an aligned offset.
__attribute__((used))
cf::CfGimmickObjectPMF cf::CfGimmickObject::sGateStateHandlers[6] = {
    &cf::CfGimmickObject::GimObjGateOnStateFlags,
    &cf::CfGimmickObject::GimObjGateStepAvailability,
    &cf::CfGimmickObject::GimObjTickStepGate,
    &cf::CfGimmickObject::GimObjDriveSpawnEffects,
    &cf::CfGimmickObject::GimObjStepDone,
    &cf::CfGimmickObject::GimObjCheckStepBusy,
};
__attribute__((used))
cf::CfGimmickObjectPMF cf::CfGimmickObject::sStepStateHandlers[6] = {
    &cf::CfGimmickObject::GimObjAdvanceStep,
    &cf::CfGimmickObject::GimObjAdvanceStep,
    &cf::CfGimmickObject::GimObjDriveStepActivation,
    &cf::CfGimmickObject::GimObjTickCountdownSteps,
    &cf::CfGimmickObject::GimObjTickSpawnSteps,
    &cf::CfGimmickObject::GimObjRefreshStepState,
};
__attribute__((used))
char* gGimObjAreaColumnNames[8] = { // name-guess: eight per-area bdat column-name slots
    "r1_quest_FLG", "r1_quest_STFLG", "r1_S_FLG_MIN", "r1_S_FLG_MAX",
    "r1_gimID", "r1_named_FLG", "r1_item", "r1_item_lost",
};
__attribute__((used))
char* gGimObjStepColumnNames[10] = { // name-guess: ten per-step bdat column-name slots
    "s1pcwait", "s1camID", "s1ACT", "s1LODtype",
    "s1LODsub", "s1EF", "s1EFATR", "s1SE",
    "s1SEATR", "s1LODSTOP",
};




using namespace cf;

// getBdatStringColumnValue: canonical decl in plugin/ocBdat.hpp (pulled in
// by harness_catalog.hpp) with the s32(long) row parameter.

// Column fetch helpers mirroring retail's (u16)/(u8) truncation round-trip
// through the ctor frame (same shape as the matched CfGimmickItem ctor).
static inline u16 ctorCol16(void* table, const char* col, s32 row) {
    return (u16)getBdatStringColumnValue(table, col, row);
}
static inline u8 ctorCol8(void* table, const char* col, s32 row) {
    return (u8)getBdatStringColumnValue(table, col, row);
}

/**
 * Constructor -- populates every field from the object-gimmick bdat row
 * `row`, initializes the four sub-objects (placement vec / collider A /
 * collider B / reference point) and registers the LOD tasks into the shared
 * per-id flag word array (`flagWords`, 32 ids per u32). The tail of the
 * gimmick container (`tail`/`count`) is scanned to wire up same-area peers:
 * a duplicate area id suppresses the initial step-machine start, and the
 * first LOD-matching peer becomes the linked object at +0x168 (both sides).
 */
extern "C" cf::CfGimmickObject* __ct__cf_CfGimmickObject(
    cf::CfGimmickObject* self, s32 row, cf::CfGimmickObject** tail, int count,
    u32* flagWords) {
    __ct__cf_CfGimmick((void*)self);
    *(void**)self = (void*)lbl_eu_80534F70;
    self->field_82 = 1;
    self->field_194 = 0;

    void* mgr = Bdat_GetTable_AA34();
    void* holder = ((CfGimmickTableSet*)mgr)->mObjectGimmickBdatTable;
    char* colBase = lbl_eu_80507B60;
    self->field_64 = row;

    // Scalar columns from lbl_eu_80507B60 and the gGimmickBdatColumns pointer
    // table, read in the exact retail order.
    self->field_66 = ctorCol8(holder, &colBase[0], row);

    // Sub-object init: placement vec (+0x04), collider A (+0x1C), collider B
    // (+0xF4), reference point (+0x10); then the vtable slot 0x20 hook.
    CfGimmick_LoadBdatAreaPos(self, &self->field_04, mgr, &holder);
    CfGimmick_LoadBdatAreaExtents(self, &self->field_1C, mgr, &holder);
    CfGimmick_LoadBdatClAreaExtents(self, &self->field_F4, mgr, &holder);
    CfGimmick_LoadBdatAreaRotation(self, &self->field_10, mgr, &holder);
    self->vf_801F7930();

    // Scalar columns from lbl_eu_80507B60 and the gGimmickBdatColumns pointer
    // table. Retail interleaves each call with the next column address, so
    // the reads/writes below are kept in the exact retail order.
    self->field_15E = ctorCol8(holder, &colBase[0x8], row);
    self->field_161 = ctorCol8(holder, &colBase[0xb], row);
    self->field_13C = ctorCol16(holder, *(char**)&gGimmickBdatColumns[0x3c], row);
    self->field_13E = ctorCol16(holder, *(char**)&gGimmickBdatColumns[0x40], row);
    self->field_6C = ctorCol16(holder, *(char**)&gGimmickBdatColumns[0x34], row);
    self->field_6E = ctorCol16(holder, *(char**)&gGimmickBdatColumns[0x38], row);
    self->field_140 = ctorCol16(holder, *(char**)&gGimmickBdatColumns[0x2c], row);
    self->field_142 = ctorCol16(holder, &colBase[0x13], row);
    self->field_15F = ctorCol8(holder, &colBase[0x1d], row);
    self->field_160 = ctorCol8(holder, &colBase[0x26], row);
    self->field_68 = ctorCol16(holder, &colBase[0x2f], row);
    self->field_70[0] = ctorCol8(holder, &colBase[0x36], row);
    self->field_70[1] = ctorCol8(holder, &colBase[0x3d], row);
    self->field_6A = ctorCol16(holder, &colBase[0x45], row);
    self->field_156 = ctorCol16(holder, &colBase[0x4d], row);
    self->field_162 = ctorCol8(holder, &colBase[0x55], row);
    self->field_163 = ctorCol8(holder, &colBase[0x61], row);
    self->field_164 = ctorCol8(holder, &colBase[0x6d], row);
    self->field_144[0] = ctorCol16(holder, &colBase[0x79], row);
    self->field_144[1] = ctorCol16(holder, &colBase[0x84], row);
    self->field_144[2] = ctorCol16(holder, &colBase[0x8f], row);
    self->field_14A[0] = ctorCol16(holder, &colBase[0x9a], row);
    self->field_14A[1] = ctorCol16(holder, &colBase[0xa5], row);
    self->field_14A[2] = ctorCol16(holder, &colBase[0xb0], row);
    self->field_158 = ctorCol16(holder, &colBase[0xbb], row);
    self->field_15A = ctorCol16(holder, &colBase[0xc5], row);
    self->field_15C = ctorCol16(holder, &colBase[0xcc], row);

    // Either non-0.0f id table raises its availability flag.
    if (self->field_144[0] != 0 || self->field_144[1] != 0 ||
        self->field_144[2] != 0)
        self->field_74 |= 0x800;
    if (self->field_14A[0] != 0 || self->field_14A[1] != 0 ||
        self->field_14A[2] != 0)
        self->field_74 |= 0x1000;

    self->field_154 = ctorCol16(holder, &colBase[0xd3], row);
    self->field_165 = ctorCol8(holder, &colBase[0xdc], row);
    self->field_150 = ctorCol16(holder, &colBase[0xe7], row);

    // Per-area tables: the shared column-name slots get the slot digit
    // ('1'/'2') stamped in before each batch of eight columns is read.
    // (Scaffold note: retail keeps 34F00 as pointers to shared strings;
    // the stamp writes through to the shared slot.)
    for (int i = 0; i < 2; ++i) {
        char digit = (char)('1' + i);
        for (int k = 0; k < 8; ++k)
            gGimObjAreaColumnNames[k][1] = digit;
        CfGimmickObjectArea* e = &self->field_84[i];
        e->field_00 = ctorCol16(holder, gGimObjAreaColumnNames[0], row);
        e->field_02 = ctorCol16(holder, gGimObjAreaColumnNames[1], row);
        e->field_04 = ctorCol16(holder, gGimObjAreaColumnNames[2], row);
        e->field_06 = ctorCol16(holder, gGimObjAreaColumnNames[3], row);
        e->field_08 = ctorCol16(holder, gGimObjAreaColumnNames[4], row);
        e->field_0A = ctorCol16(holder, gGimObjAreaColumnNames[5], row);
        e->field_0C = ctorCol16(holder, gGimObjAreaColumnNames[6], row);
        e->field_0E = ctorCol16(holder, gGimObjAreaColumnNames[7], row);
    }

    self->field_152 = ctorCol16(holder, &colBase[0xf0], row);

    // Per-step entries (5 x 16 bytes). Steps 4+ hard-code field_00 to 0.
    for (int i = 0; i < 5; ++i) {
        char digit = (char)('1' + i);
        for (int k = 0; k < 10; ++k)
            gGimObjStepColumnNames[k][1] = digit;
        CfGimmickObjectStep* s = &self->field_A4[i];
        if (i < 4)
            s->field_00 = ctorCol16(holder, gGimObjStepColumnNames[0], row);
        else
            s->field_00 = 0;
        s->field_02 = ctorCol16(holder, gGimObjStepColumnNames[1], row);
        s->field_04 = ctorCol8(holder, gGimObjStepColumnNames[2], row);
        s->field_05 = ctorCol8(holder, gGimObjStepColumnNames[3], row);
        s->field_06 = ctorCol8(holder, gGimObjStepColumnNames[4], row);
        s->field_07 = ctorCol8(holder, gGimObjStepColumnNames[5], row);
        s->field_08 = ctorCol8(holder, gGimObjStepColumnNames[6], row);
        s->field_0A = ctorCol16(holder, gGimObjStepColumnNames[7], row);
        s->field_0E = ctorCol8(holder, gGimObjStepColumnNames[8], row);
        s->field_0C = ctorCol16(holder, gGimObjStepColumnNames[9], row);
    }

    // Register both configured LOD tasks unless their shared flag bit is
    // already claimed by another gimmick; registration claims the bit.
    for (int i = 0; i < 2; ++i) {
        u8 lod = self->field_70[i];
        if (lod == 0)
            continue;
        u32 bit = 1u << (lod & 31);
        u32* word = &flagWords[lod >> 5];
        if ((*word & bit) != 0)
            continue;
        if ((self->field_161 & 0x2) != 0) {
            CTaskLOD::setLODEnable(lod, 0);
            ScnData_FwdB7DD4(getScnHandle(), lod);
        } else if (self->field_162 != 0 || self->field_163 != 0) {
            CTaskLOD::setLODEnable(lod, 1);
            ScnData_FwdB7D9C(getScnHandle(), lod);
        }
        CTaskLOD::attachLODObject(lod, 0);
        *word |= bit;
    }

    if ((self->field_C9 & 0x40) != 0)
        self->field_74 |= 0x100;

    // Active-mode seeding: reset the step machine, and when either high mode
    // bit is set force mode 3 and clear the working state.
    int stepInit = 1;
    self->field_188 = 0;
    self->field_18C = 0;
    if ((self->field_15E & 0xC0) != 0) {
        if ((self->field_15E & 0x40) != 0) {
            self->field_74 |= 0x01000000;
            stepInit = 0;
        }
        u16 f66 = self->field_66 | 0x8000;
        self->field_15E = 3;
        u32 f74 = self->field_74 | 0x8000;
        self->field_74 = f74;
        self->field_1C.kind = 0;
        self->field_F4.kind = 0;
        self->field_66 = f66 & 0xFFDE;
    }
    if ((self->field_66 & 0x8061) == 0 && self->field_1C.kind == 0 &&
        self->field_F4.kind == 0)
        self->field_66 |= 0x8000;

    if ((self->field_66 & 0x20) != 0) {
        // Collision-gated: run the availability chain and jump straight to
        // step 3 when the map object and both checks pass.
        if (CfGimmick_CheckStateFlag2CC8(self->field_64) != 0 &&
            self->GimObjGateOnStateFlags() != 0 && self->GimObjGateStepAvailability() != 0) {
            GimObjActivateStepRange(self, 0, 3);
            self->field_188 = 3;
        }
    } else if (self->field_15E == 3) {
        self->field_74 |= 0x200;
        if (CfGimmick_CheckStateFlag2CC8(self->field_64) != 0) {
            self->field_74 &= ~0x8200u;
            // Duplicate-area suppression: another spawned object sharing our
            // LOD id and any area/effect id blocks the initial step-5 start.
            int uniq = 1;
            u8 lod = self->field_70[0];
            if (lod != 0) {
                for (int j = 0; j < count; ++j) {
                    cf::CfGimmickObject* o = tail[j];
                    if (o->field_70[0] != lod)
                        continue;
                    if (o->field_140 == self->field_64 ||
                        o->field_84[0].field_08 == self->field_64 ||
                        o->field_84[1].field_08 == self->field_64) {
                        uniq = 0;
                        break;
                    }
                }
            }
            if (uniq != 0 && stepInit != 0)
                GimObjActivateStepRange(self, 0, 5);
            else
                self->field_188 = 6;
        }
    }

    // Link the first container entry sharing our first LOD id as the peer
    // (+0x168, wired on both sides).
    self->field_168 = 0;
    if (self->field_70[0] != 0) {
        for (int j = 0; j < count; ++j) {
            cf::CfGimmickObject* o = tail[j];
            if (o->field_70[0] == self->field_70[0]) {
                self->field_168 = o;
                o->field_168 = self;
                break;
            }
        }
    }

    // Neither special-effect bit set means the per-frame driver starts busy.
    if ((self->field_161 & 0x4) == 0 && (self->field_161 & 0x10) == 0)
        self->field_74 |= 0x08000000;
    return self;
}

// Rebuild both collider matrices from the object's basis (+0x04) and the
// reference point (+0x10); collider A lives at +0x1C, collider B at +0xF4.
void GimObjRebuildColliders(cf::CfGimmickObject* self) {
    CfGimmick_BuildColliderMtx(&self->field_1C, self->field_04, &self->field_10);
    CfGimmick_BuildColliderMtx(&self->field_F4, self->field_04, &self->field_10);
}

cf::CfGimmickObject::~CfGimmickObject() {
    *(void**)this = (void*)lbl_eu_80534F70;
    CfGimmick_ClearManagerBinding((void*)this);
    CfGimmick_UnregisterSpawnedObject(&this->field_7C);
    __dt__Q22cf9CfGimmickFv((void*)this, 0);
    // MWCC appends the deleting-dtor prologue (null guard) and epilogue
    // (delete-flag ? operator delete(this) : skip) automatically.
}

// GimObjDriveStepMachine - step-machine driver. While the step index stays below 6,
// promote the 0x80000 busy flag to 0x40000, then dispatch through the
// field_74 0x400 gate: the sStepStateHandlers PMF table when set, otherwise the
// GimObjUpdateStepCountdowns helper (which may clear work via CfGimmick_SetGlobalFlag8) or the
// sGateStateHandlers PMF table. Stop on a 0 return and run the cleanup hook.
extern "C" void GimObjDriveStepMachine(cf::CfGimmickObject* self) {
    while (self->field_188 < 6) {
        if (self->isFlag(0x80000))
            self->setFlag(0x40000);
        if (!self->isFlag(0x400)) {
            if (GimObjUpdateStepCountdowns(self) != 0) {
                if (self->isFlag(0x200))
                    CfGimmick_SetGlobalFlag8();
                break;
            }
            if ((self->*cf::CfGimmickObject::sGateStateHandlers[self->field_188])() == 0)
                break;
            self->setFlag(0x400);
        } else {
            if ((self->*cf::CfGimmickObject::sStepStateHandlers[self->field_188])() == 0)
                break;
        }
    }
    GimObjCleanupStepMachine(self);
}

void GimObjSetBusyBit(void* self) {
    ((cf::CfGimmickObject*)self)->field_74 |= 0x10000;
}

extern "C" void GimObjClearStepBits(u8* self) {
    ((cf::CfGimmickObject*)self)->field_74 &= ~0x18000;
}

extern "C" void GimObjFinishStep(u8* self) {
    ((cf::CfGimmickObject*)self)->field_188 = 6;
    ((cf::CfGimmickObject*)self)->field_74 = 0;
}

// GimObjActivateStepRange - step-range activation. Re-seeds the step machine from the
// mode byte (+0x15E), clears the pending 0x400 state bit and gates the LOD
// re-register on the +0x162/+0x163 id bytes. Then scans the +0xA4 step table
// over [a, b): picks the last non-0.0f map-object status / area-manager id /
// sound entry, refreshes the linked map object (CfObjectMove_setAnimModeArgs) and the area
// manager attach, updates the +0x190/+0x192 sound state, and finally applies
// per-LOD frame updates to both registered LOD tasks.
void GimObjActivateStepRange(cf::CfGimmickObject* self, int a, int b) {
    if (self->field_15E == 1)
        self->field_188 = 0;
    else
        self->field_188 = 6;
    self->field_74 &= ~0x400u;

    if (self->field_162 == 9) {
        GimObjRefreshLodTasks(self, 1);
        return;
    }

    // LOD re-register selector: when +0x162 is in {4,5,6,8} the decision is
    // delegated to +0x163 (re-register only for {1,2,3,7}); otherwise it is
    // inverted (de-register for +0x163 in {4,5,6,8}).
    int sel = 1;
    u8 mode = self->field_162;
    // Range tests written as +0xfc wraps so MWCC emits addi/clrlwi/cmplwi.
    if ((u8)(mode + 0xfc) <= 2 || mode == 8) {
        u8 sub = self->field_163;
        sel = ((u8)(sub + 0xff) <= 2 || sub == 7) ? 1 : 0;
    } else {
        u8 sub = self->field_163;
        if ((u8)(sub + 0xfc) <= 2 || sub == 8)
            sel = 0;
    }

    if (sel == 0) {
        GimObjRefreshLodTasks(self, 0);
        return;
    }
    if ((self->field_161 & 0x2) != 0)
        GimObjRefreshLodTasks(self, 1);

    // Scan [a, b) for the last step with a map-object status.
    if (self->field_68 != 0) {
        u8 statusId = 0;
        u8 lodId = 0;
        for (int k = a; k < b; ++k) {
            if (self->field_A4[k].field_04 != 0) {
                statusId = self->field_A4[k].field_04;
                lodId = self->field_A4[k].field_06;
            }
        }
        if (statusId != 0) {
            u8* obj = (u8*)ArtsSelect_GetEntry(self->field_68);
            if (obj != 0) {
                // With flags 0x10000|0x8000|0x01000000 all raised the status
                // is forced to 0x24 (hidden-state override).
                u32 f = self->field_74;
                if ((f & 0x10000) != 0 && (f & 0x8000) != 0 &&
                    (f & 0x01000000) != 0)
                    CfObjectMove_setAnimModeArgs(obj, 0x24, 0, lodId, 1);
                else
                    CfObjectMove_setAnimModeArgs(obj, statusId, 0, lodId, 1);
            }
        }
    }

    // Declaration order mirrors retail's register allocation sequence.
    int sndStop = 0;   // a later step requested stopping the current sound
    u8 sndFlag = 0;    // sound flag byte of the picked step
    u16 sndId = 0;     // sound id (step field_0A)
    u16 effFlags = 0;  // effect bitmask of the picked manager step
    u8 mgrId = 0;      // area-manager id (step field_07)
    int effClear = 0;  // a later step requested detaching the current manager
    {
        for (int k = a; k < b; ++k) {
            if (self->field_A4[k].field_07 != 0) {
                if ((self->field_A4[k].field_08 & 0x20) != 0) {
                    mgrId = self->field_A4[k].field_07;
                    effFlags = self->field_A4[k].field_08;
                    effClear = 0;
                } else {
                    effClear = 1;
                    mgrId = 0;
                }
            } else if ((self->field_A4[k].field_08 & 0x44) != 0) {
                mgrId = 0;
                effClear = 1;
            }
            if (self->field_A4[k].field_0A != 0) {
                if ((self->field_A4[k].field_0E & 0x2) != 0) {
                    sndId = self->field_A4[k].field_0A;
                    sndFlag = self->field_A4[k].field_0E;
                    sndStop = 0;
                } else {
                    sndStop = 1;
                    sndId = 0;
                }
            } else if ((self->field_A4[k].field_0E & 0x1C) != 0) {
                sndStop = 1;
                sndId = 0;
            }
        }
    }

    if (mgrId != 0) {
        CfGimmick_ClearManagerBinding(self);
        cf::CfObjectModel* mgr =
            (cf::CfObjectModel*)cf::CfGameManager::createBattleActor(mgrId, 0);
        self->field_78 = mgr;
        if (mgr != 0)
            mgr->mSubObjB0 = self;
        if ((effFlags & 0x10) != 0) {
            // Attach position basis (+0x04) and the reference height so the
            // area manager tracks the gimmick.
            mgr->CfObject_setMoveTargetVec((const ml::CVec3*)self->field_04);
            mgr->CfObject_setMoveHeadAngle(self->field_10.y);
        }
    } else if (effClear != 0) {
        CfGimmick_ClearManagerBinding(self);
    }

    // The 0x18000 flag pair forces the pending sound to be dropped.
    if ((self->field_74 & 0x18000) == 0x18000) {
        sndId = 0;
        sndStop = 1;
    }
    if (sndId != 0) {
        // Defer the start: record id/kind for the step driver to fire later.
        self->field_190 = sndId;
        self->field_74 |= 0x300000;
        if ((sndFlag & 1) != 0)
            self->field_192 = 3;
        else if ((sndFlag & 0x20) != 0)
            self->field_192 = 2;
        else if ((sndFlag & 0x40) != 0)
            self->field_192 = 1;
        else
            self->field_192 = 0;
    } else if (sndStop != 0) {
        if (self->field_80 != 0) {
            CfSoundMan_ApplySlotStop(1, self->field_80, 0xa);
            self->field_80 = 0;
        }
        self->field_74 &= ~0x100000u;
    }

    // Per-LOD refresh: scan [a, b) for the last LOD control byte / frame
    // count, then dispatch the task updates on both registered LOD slots.
    for (int i = 0; i < 2; i++) {
        u8 lod = self->field_70[i];
        if (lod == 0)
            continue;
        u16 frames = 0;
        u8 flags = 0;
        u8 lastId = 0;
        for (int k = a; k < b; ++k) {
            if ((self->field_A4[k].field_05 & 0x60) != 0)
                flags = self->field_A4[k].field_05;
            if (self->field_A4[k].field_0C != 0)
                frames = self->field_A4[k].field_0C;
        }
        // Last iterated step's LOD id byte.
        if (a < b)
            lastId = self->field_A4[b - 1].field_06;
        if (lastId != 0)
            CTaskLOD::setLODObject(lod, lastId);
        // u16 -> f32 via the direct cast: MWCC emits the retail 2^52
        // double-magic idiom (lis 0x4330 stack-slot pair + lfd + fsubs).
        if (frames != 0)
            CTaskLOD::updateLODObject(lod, (f32)frames);
        if (flags == 0)
            continue;
        if ((flags & 0x8) != 0) {
            if ((flags & 0x4) != 0) {
            } else
                CTaskLOD::clearLODEntry(lod);
            CTaskLOD::attachLODObject(lod, 0);
        } else if ((flags & 0x1) != 0) {
            CTaskLOD::clearLODEntry(lod);
            CTaskLOD::detachLODObject(lod, 0);
            if ((flags & 0x10) != 0) {
                CTaskLOD::addLODEntry(lod, 0);
                CTaskLOD::attachLODObject(lod, 0);
            } else {
                CTaskLOD::addLODEntry(lod, 1);
                CTaskLOD::attachLODObject(lod, 1);
            }
        } else {
            if ((flags & 0x4) != 0) {
                CTaskLOD::detachLODObject(lod, 1);
                if ((flags & 0x10) != 0) {
                    CTaskLOD::addLODEntry(lod, 0);
                    CTaskLOD::attachLODObject(lod, 0);
                } else {
                    CTaskLOD::addLODEntry(lod, 1);
                    CTaskLOD::attachLODObject(lod, 1);
                }
            } else if ((flags & 0x30) != 0) {
                // Retail issues the rebuild call twice back-to-back.
                CTaskLOD::attachLODObject(lod, 0);
                CTaskLOD::attachLODObject(lod, 0);
            }
        }
    }
}

// Refresh the per-LOD task registrations and the linked map object.
void GimObjRefreshLodTasks(cf::CfGimmickObject* self, int mode) {
    for (int i = 0; i < 2; i++) {
        if (self->field_70[i] != 0) {
            CTaskLOD::setLODEnable(self->field_70[i], mode);
            if (mode != 0) {
                ScnData_FwdB7D9C(getScnHandle(), self->field_70[i]);
            } else {
                ScnData_FwdB7DD4(getScnHandle(), self->field_70[i]);
            }
        }
    }

    if (self->field_68 != 0) {
        ::CfGimmickObject* obj = (::CfGimmickObject*)ArtsSelect_GetEntry(self->field_68);
        if (obj != 0) {
            cf::CfGimmickObject* mapObj = (cf::CfGimmickObject*)obj;
            ((cf::CfObject*)mapObj)->setPointEnabled(mode);
            ColiSetMoveEnableFlag(mapObj->field_60C, mode);
        }
    }
}

// GimObjRefreshLodTimer - LOD timer refresh. While the object is busy (flag
// 0x10000000) or the step is 2/3 behind the field_66 0x20 gate, update the
// +0x178 LOD diff (mode != 0: countdown from the second LOD timer; mode == 0:
// snapshot the first) and raise the 0x10 working bit. Separate if-statements
// keep MWCC from folding the ==2/==3 tests into a subi range check.
void GimObjRefreshLodTimer(cf::CfGimmickObject* self, u8 lod, int mode) {
    if ((self->field_74 & 0x10000000) != 0)
        goto refresh;
    if ((self->field_66 & 0x20) == 0)
        return;
    if (self->field_188 == 2)
        goto refresh;
    if (self->field_188 != 3)
        return;
refresh:
    if ((self->field_74 & 0x10) != 0)
        return;
    if (mode != 0) {
        f32 base = CTaskLOD::getLODDistance(lod);
        f32 v = CTaskLOD::getLODLevel(lod);
        self->field_178 = v - base;
        if (self->isFlag(0x20000000))
            self->setFlag(0x40000000);
    } else {
        self->field_178 = CTaskLOD::getLODDistance(lod);
    }
    self->field_74 |= 0x10;
}

// GimObjUpdateStepCountdowns - per-frame LOD/countdown update for the step machine.
// Gates six independent countdowns on field_74 bits 0..5; each decrements a
// per-field timer by the frame delta and, on expiry, resets the field's LOD
// task alpha via func_80462E3C. Returns 1 while any work remains active.
//
// The s16->f32 conversion of field_18A uses the direct cast so MWCC emits
int GimObjUpdateStepCountdowns(cf::CfGimmickObject* self) {
    if ((self->field_74 & 0x3F) != 0) {
        int result = 0;
        f32 dt = Scn_GetFrameDelta(gmScene);

        // bit 0: +0x170 activation countdown.
        if (self->isFlag(0x1)) {
            if ((self->field_170 -= dt) <= 0.0f) {
                self->clrFlag(0x1);
            } else {
                CfGimmick_SetGlobalFlagC0042();
                result = 1;
            }
        }

        // bit 1: +0x16C LOD fade-in over field_18A frames.
        if (self->isFlag(0x2)) {
            f32 v = self->field_16C -= dt;
            if (v <= 0.0f) {
                self->clrFlag(0x2);
                for (int i = 0; i < 2; i++) {
                    if (self->field_70[i] != 0)
                        CTaskLOD::refreshLOD(self->field_70[i], 1.0f);
                }
            } else if (v / (f32)self->field_18A < 1.0f) {
                f32 alpha = 1.0f - v / (f32)self->field_18A;
                for (int i = 0; i < 2; i++) {
                    if (self->field_70[i] != 0)
                        CTaskLOD::refreshLOD(self->field_70[i], alpha);
                }
            } else {
                for (int i = 0; i < 2; i++) {
                    if (self->field_70[i] != 0)
                        CTaskLOD::refreshLOD(self->field_70[i], 0.0f);
                }
            }
            result = 1;
        }

        // bit 2: +0x16C LOD fade-out, skipped while the linked peer is busy.
        if (self->isFlag(0x4)) {
            int idle;
            if (self->field_168 != 0 && self->field_168->isFlag(0x2))
                idle = 0;
            else
                idle = 1;
            if (idle) {
                f32 v = self->field_16C -= dt;
                if (v <= 0.0f) {
                    self->clrFlag(0x4);
                    GimObjRefreshLodTasks(self, 0);
                    for (int i = 0; i < 2; i++) {
                        if (self->field_70[i] != 0)
                            CTaskLOD::refreshLOD(self->field_70[i], 1.0f);
                    }
                } else {
                    f32 alpha = v / (f32)self->field_18A;
                    for (int i = 0; i < 2; i++) {
                        if (self->field_70[i] != 0)
                            CTaskLOD::refreshLOD(self->field_70[i], alpha);
                    }
                }
            } else {
                self->clrFlag(0x4);
            }
            result = 1;
        }

        // bit 3: +0x174 countdown scrolls each LOD distance by (remaining/120)*dt.
        if (self->isFlag(0x8)) {
            f32 v = self->field_174 -= dt;
            if (v <= 0.0f) {
                self->clrFlag(0x8);
            } else {
                f32 step = v / 120.0f * dt;
                for (int i = 0; i < 2; i++) {
                    if (self->field_70[i] != 0) {
                        f32 dist = CTaskLOD::getLODDistance(self->field_70[i]);
                        f32 level = CTaskLOD::getLODLevel(self->field_70[i]);
                        f32 next = dist + step;
                        if (level <= next)
                            next -= level;
                        CTaskLOD::removeLODEntry(self->field_70[i], next);
                    }
                }
                result = 1;
            }
        }

        // bit 4: +0x178 expiry; with 0x40000000 the LODs are hidden first.
        if (self->isFlag(0x10)) {
            if ((self->field_178 -= dt) <= 0.0f) {
                u32 flags = self->field_74;
                u32 cleared = flags & ~0x10;
                self->field_74 = cleared;
                if (flags & 0x40000000) {
                    for (int i = 0; i < 2; i++) {
                        if (self->field_70[i] != 0) {
                            CTaskLOD::removeLODEntry(self->field_70[i], 0.0f);
                            CTaskLOD::attachLODObject(self->field_70[i], 0);
                        }
                    }
                    self->clrFlag(0x40000000);
                }
            }
            result = 1;
            self->clrFlag(0x40000);
        }

        // bit 5: +0x17C countdown.
        if (self->isFlag(0x20)) {
            CfGimmick_SetGlobalFlag80000();
            if ((self->field_17C -= dt) <= 0.0f)
                self->clrFlag(0x20);
            result = 1;
            self->clrFlag(0x40000);
        }
        return result;
    }
    return 0;
}

// GimObjUpdateStep - per-step gimmick update. The +0xA4 step table (indexed by
// field_188, 16 bytes per entry) drives: a +0x170 activation countdown,
// camera events (CamEvtProgramEventCam), per-LOD frame updates (GimObjApplyLodFrame), the
// +0x68 map-object status (CfObjectMove_setAnimModeArgs), a player-control reset (getPlayer
// slot 0x110 -> movePcCondFullReset), the area-manager attach (createBattleActor with
// vtable slots 0x9C/0xC4) and the step sound (CfSoundMan_ApplySlotStop / playActorSound /
// CfGimmick_PlaySoundAtPosScaled / CfGimmick_PlaySoundAtPos, plus the CfSoundMan_TouchSlotById volume slot).

void GimObjUpdateStep(cf::CfGimmickObject* self) {
    CfGimmickObjectStep* step = &self->field_A4[self->field_188];
    if (!self->isFlag(0x08000000)) {
        if (step->field_00 != 0) {
            self->setFlag(0x1);
            self->field_170 = step->field_00;
        }
        if (step->field_02 != 0) {
            CamEvtProgramEventCam(step->field_02);
            if (self->field_161 & 0x20)
                CfGimmick_SetGlobalFlag400000();
        }
    }

    for (int i = 0; i < 2; i++) {
        u8 lod = self->field_70[i];
        if (lod != 0)
            GimObjApplyLodFrame(self, lod, (const CfGimmickLodFrame*)step);
    }

    if (step->field_04 != 0 && self->field_68 != 0) {
        u8* obj = (u8*)ArtsSelect_GetEntry(self->field_68);
        if (obj != 0)
            CfObjectMove_setAnimModeArgs(obj, step->field_04, 0, step->field_06, 1);
    }

    if (step->field_08 & 0x4) {
        CfGimmick_ClearManagerBinding(self);
    } else if ((step->field_08 & 0x40) && self->field_78 != 0) {
        self->field_180 = 30.0f;
    }
    if (step->field_08 & 0x1)
        self->setFlag(0x80000);
    else if (step->field_08 & 0x2)
        self->clrFlag(0x80000);

    if (step->field_08 & 0x80) {
        for (int i = 1; i < 3; i++) {
            cf::CfObjectMove* pc = cf::CfGameManager::getPlayer(i);
            if (pc != NULL) {
                void* task = pc->CfObject_getCurrentTarget();
                if (task != NULL)
                    movePcCondFullReset(&static_cast<CTaskGame*>(task)->unk8C, 1);
            }
        }
    }

    if (step->field_07 != 0) {
        CfGimmick_ClearManagerBinding(self);
        cf::CfObjectModel* mgr =
            (cf::CfObjectModel*)cf::CfGameManager::createBattleActor(step->field_07, 0);
        self->field_78 = mgr;
        if (mgr != 0) {
            mgr->mSubObjB0 = self;
            if (step->field_08 & 0x10) {
                self->field_78->CfObject_setMoveTargetVec((const ml::CVec3*)self->field_04);
                self->field_78->CfObject_setMoveHeadAngle(self->field_10.y);
            }
        }
    }

    u8 sndFlags = step->field_0E;
    if (sndFlags & 0x1C) {
        if (self->field_80 != 0) {
            if (sndFlags & 0x4)
                CfSoundMan_ApplySlotStop(1, self->field_80, 0xa);
            else if (sndFlags & 0x8)
                CfSoundMan_ApplySlotStop(1, self->field_80, 0x1e);
            else if (sndFlags & 0x10)
                CfSoundMan_ApplySlotStop(1, self->field_80, 0x3c);
            self->field_80 = 0;
        }
        self->clrFlag(0x100000);
    }

    if (step->field_0A != 0) {
        if (self->field_80 != 0)
            CfSoundMan_ApplySlotStop(1, self->field_80, 0xa);
        if (CfSoundMan_IsRecordActive(1) != 0) {
            u8 f = step->field_0E;
            if (f & 0x1) {
                self->field_80 = cf::CfSoundMan::playActorSound(1, step->field_0A, 0, 0, 1.0f);
            } else {
                if (f & 0x20)
                    self->field_80 = CfGimmick_PlaySoundAtPosScaled(step->field_0A, self->field_04, 240.0f);
                else if (f & 0x40)
                    self->field_80 = CfGimmick_PlaySoundAtPosScaled(step->field_0A, self->field_04, 120.0f);
                else
                    self->field_80 = CfGimmick_PlaySoundAtPos(step->field_0A, self->field_04);
                if (self->field_80 != 0xFFFF && (step->field_0E & 0x2))
                    CfSoundMan_WriteSlotGain(1, self->field_80, 0x10);
            }
            if (gGimmickPartyFlags & 0x8)
                self->setFlag(0x800000);
        } else {
            self->clrFlag(0x600000);
            self->field_190 = step->field_0A;
            self->setFlag(0x100000);
            u8 f = step->field_0E;
            if (f & 0x1) {
                self->field_192 = 3;
            } else {
                if (f & 0x20)
                    self->field_192 = 2;
                else if (f & 0x40)
                    self->field_192 = 1;
                else
                    self->field_192 = 0;
                if (step->field_0E & 0x2)
                    self->setFlag(0x200000);
            }
        }
    }
    self->clrFlag(0x20000000);
}

// GimObjApplyLodFrame - per-LOD frame update. Seeded from a +0x0C frame count,
// then dispatched on the +0x05 flag byte: 0x4/0x2 re-register the LOD task,
// 0x1/0x2 raise a LOD timer, 0x30 rebuilds the LOD2 range and 0x8 flips the
// LOD register mode. A +0x06 id byte change refreshes the +0x194 slot.
void GimObjApplyLodFrame(cf::CfGimmickObject* self, u8 lod,
                   const CfGimmickLodFrame* frame) {
    if (frame->field_0C != 0)
        // u16 -> f32 via the direct cast: MWCC emits the retail 2^52
        // double-magic idiom (lis 0x4330 stack-slot pair + lfd + fsubs).
        CTaskLOD::updateLODObject(lod, (f32)frame->field_0C);
    u8 flags = frame->field_05;
    if ((flags & ~0x40) != 0) {
        if (flags & 0x4) {
            if (flags & 0x2)
                CTaskLOD::removeLODEntry(lod, 0.0f);
            else
                CTaskLOD::clearLODEntry(lod);
            CTaskLOD::attachLODObject(lod, 0);
        } else if (flags & 0x1) {
            CTaskLOD::detachLODObject(lod, 0);
            CTaskLOD::attachLODObject(lod, 1);
            GimObjRefreshLodTimer(self, lod, 1);
        } else if (flags & 0x2) {
            CTaskLOD::detachLODObject(lod, 1);
            CTaskLOD::attachLODObject(lod, 1);
            GimObjRefreshLodTimer(self, lod, 0);
        } else if (flags & 0x30) {
            CTaskLOD::attachLODObject(lod, 0);
            if (flags & 0x20) {
                // Start the +0x174 distance scroll and step both LODs once.
                self->setFlag(0x8);
                self->field_174 = 120.0f;
                for (int i = 0; i < 2; i++) {
                    u8* id = &self->field_70[i];
                    if (*id != 0) {
                        f32 dist = CTaskLOD::getLODDistance(*id);
                        f32 level = CTaskLOD::getLODLevel(*id);
                        f32 next = dist + 1.0f;
                        if (level <= next)
                            next -= level;
                        CTaskLOD::removeLODEntry(*id, next);
                    }
                }
            }
        }
        if (flags & 0x8)
            CTaskLOD::addLODEntry(lod, 0);
        else
            CTaskLOD::addLODEntry(lod, 1);
    }
    if (self->field_194 != frame->field_06) {
        self->field_194 = frame->field_06;
        CTaskLOD::setLODObject(lod, frame->field_06);
    }
}

// GimObjProbePartySlots - party-membership gate. With the 0x8000 flag of +0x152 set,
// returns 1 when any flagged character slot (bits 0..14) IS registered in the
// party (CtrlObjectParam_HasSlotValue != 0); otherwise returns 1 when any flagged slot is
// NOT registered. field_152 is re-read every iteration because the party
// queries may mutate it.
int GimObjProbePartySlots(cf::CfGimmickObject* self) {
    u16 flags = self->field_152;
    if (flags != 0) {
        if ((flags & 0x8000) != 0) {
            for (int i = 0; i < 15; i++) {
                if ((self->field_152 & (1 << i)) != 0 &&
                    CtrlObjectParam_HasSlotValue(CtrlObjectParam_GetSlotTableBase(), i + 1) != 0)
                    return 1;
            }
        } else {
            for (int i = 0; i < 15; i++) {
                if ((self->field_152 & (1 << i)) != 0 &&
                    CtrlObjectParam_HasSlotValue(CtrlObjectParam_GetSlotTableBase(), i + 1) == 0)
                    return 1;
            }
        }
    }
    return 0;
}

// GimObjDispatchStateRefresh - state refresh dispatcher. The u8 argument selects a
// per-state re-init: cases 1..3 arm a +0x16C countdown (flag 0x2) and heal
// the linked map object, cases 4..6 arm the peer-gated countdown (flag 0x4),
// and cases 7/8 refresh the LOD registrations. Uses a jump table.
void GimObjDispatchStateRefresh(cf::CfGimmickObject* self, u8 arg) {
    // Retail emits an explicit equality test before the switch bounds check,
    // so state 0 must be guarded here instead of folded in as a case label.
    if (arg == 0)
        return;
    switch (arg) {
    case 1:
    case 9:
        self->field_18A = 30;
        self->field_74 |= 2;
        if (self->field_68 != 0) {
            ::CfGimmickObject* obj =
                (::CfGimmickObject*)ArtsSelect_GetEntry(self->field_68);
            if (obj != 0) {
            }
        }
        GimObjRefreshLodTasks(self, 1);
        break;
    case 2:
        self->field_18A = 60;
        self->field_74 |= 2;
        if (self->field_68 != 0) {
            ::CfGimmickObject* obj =
                (::CfGimmickObject*)ArtsSelect_GetEntry(self->field_68);
            if (obj != 0) {
            }
        }
        GimObjRefreshLodTasks(self, 1);
        break;
    case 3:
        self->field_18A = 90;
        self->field_74 |= 2;
        if (self->field_68 != 0) {
            ::CfGimmickObject* obj =
                (::CfGimmickObject*)ArtsSelect_GetEntry(self->field_68);
            if (obj != 0) {
            }
        }
        GimObjRefreshLodTasks(self, 1);
        break;
    case 4:
        // Peer-busy gate written as a materialized 0/1 flag: retail builds
        // the condition into r0 (li/b/li chain) before testing it.
        {
            register int run =
                self->field_168 == 0 || (self->field_168->field_74 & 2) == 0;
            if (run != 0) {
                self->field_18A = 30;
                self->field_74 |= 4;
                if (self->field_68 != 0) {
                    ::CfGimmickObject* obj =
                        (::CfGimmickObject*)ArtsSelect_GetEntry(self->field_68);
                    if (obj != 0) {
                        (void)obj;
                    }
                }
                GimObjRefreshLodTasks(self, 1);
                self->field_16C = (f32)self->field_18A;
            }
        }
        break;
    case 5:
        {
            register int run =
                self->field_168 == 0 || (self->field_168->field_74 & 2) == 0;
            if (run != 0) {
                self->field_18A = 60;
                self->field_74 |= 4;
                if (self->field_68 != 0) {
                    ::CfGimmickObject* obj =
                        (::CfGimmickObject*)ArtsSelect_GetEntry(self->field_68);
                    if (obj != 0) {
                        (void)obj;
                    }
                }
                GimObjRefreshLodTasks(self, 1);
                self->field_16C = (f32)self->field_18A;
            }
        }
        break;
    case 6:
        {
            register int run =
                self->field_168 == 0 || (self->field_168->field_74 & 2) == 0;
            if (run != 0) {
                self->field_18A = 90;
                self->field_74 |= 4;
                if (self->field_68 != 0) {
                    ::CfGimmickObject* obj =
                        (::CfGimmickObject*)ArtsSelect_GetEntry(self->field_68);
                    if (obj != 0) {
                        (void)obj;
                    }
                }
                GimObjRefreshLodTasks(self, 1);
                self->field_16C = (f32)self->field_18A;
            }
        }
        break;
    case 7:
        GimObjRefreshLodTasks(self, 1);
        break;
    case 8:
        {
            register int run =
                self->field_168 == 0 || (self->field_168->field_74 & 2) == 0;
            if (run != 0)
                GimObjRefreshLodTasks(self, 0);
        }
        break;
    }
}

// Counts players on the fight list whose +0x456C high nybble matches `id`.
// Written as a static helper so both recount sites inline identically: the
// manager stays in r3 like an incoming parameter while the sentinel head
// loads into a fresh register (retail keeps those distinct).
static int cfCountMatchingPlayers(CfGimmickList* mgr, int found) {
    CfGimmickListNode* node = mgr->head->next;
    int count = 0;
    // Fight list always holds the sentinel, so retail emits this without a
    // pre-test branch.
    do {
        char* obj = (char*)node->object;
        if (obj != NULL)
            obj -= 0x3E9C;
        if ((u32)(((CfPlayerIdView*)obj)->id456C >> 4) == (u32)found)
            count++;
        node = node->next;
    } while (node != mgr->head);
    return count;
}

// GimObjScanIdTable - availability scan for the +0x14A id table. With the 0x2000
// flag set, counts how many live players with a matching id (high nibble of
// the +0x456C byte, low nibble = bit index into field_184) remain; the
// 0x400000 flag is raised while any remain. When the count drops to 0.0f the
// table scan index (field_18C) advances to the next non-0.0f entry, the id is
// spawned via CPartsChange_SpawnById, and a clean end of the table clears 0x2000 /
// 0x400000 and raises 0x80000000 ("done").
int GimObjScanIdTable(cf::CfGimmickObject* self, u16* table) {
    u32 flags = self->field_74;
    if ((flags & 0x80000000) != 0)
        return 1;

    int found = 0;
    for (int i = self->field_18C; i < 3; i++) {
        if (table[i] != 0) {
            found = table[i];
            break;
        }
    }
    if (found == 0)
        goto done_reset;

    if ((flags & 0x2000) != 0) {
        if (self->field_196 <= 0) {
            // Recount the matching players and (re)arm both counters.
            int count = cfCountMatchingPlayers(getReslistB48(), found);
            self->field_196 = (s16)count;
            self->field_198 = (s16)count;
            self->field_184 = 0;
            return 0;
        }
        // Count down the matching players; `remaining` tracks every id match
        // (decremented before the hp query), field_196 only the freshly dead.
        CfGimmickList* list = getReslistB48();
        CfGimmickListNode* node = list->head->next;
        int remaining = self->field_196;
        while (node != list->head) {
            // List objects point 0x3E9C into the player base; the null case
            // keeps the raw node object and dereferences the offset anyway.
            CfPlayerBase* base = static_cast<CfPlayerBase*>((CfPlayerSpot*)node->object);
            // Nibble is read unconditionally (kept in a saved reg across the
            // vtable call); the high nybble selects matching players.
            u32 nibble = ((CfPlayerIdView*)base)->id456C & 0xF;
            // Signed compare here (retail cmpw), unlike the recount loops.
            if (((CfPlayerIdView*)base)->id456C >> 4 == found) {
                remaining--;
                f32 hp = 0.0f; // base->getHP();
                if (hp <= 0.0f) {
                    u32 bits = self->field_184;
                    u32 bit = 1u << nibble;
                    if ((bits & bit) == 0) {
                        self->field_184 = bits | bit;
                        self->field_196 = (s16)(self->field_196 - 1);
                    }
                }
            }
            node = node->next;
        }
        if (remaining > 0)
            self->field_74 |= 0x04000000;
        if (self->field_196 >= 1)
            goto state9190;
        // Table exhausted: advance field_18C to the next non-0.0f entry.
        // The reset tail is duplicated here in retail (not a shared block).
        {
            int newIndex = self->field_18C + 1;
            int foundFlag = 1;
            for (int i = newIndex; i < 3; i++) {
                if (table[i] != 0) {
                    self->field_18C = (s16)i;
                    found = table[i];
                    foundFlag = 0;
                    break;
                }
            }
            if (foundFlag != 0) {
                self->field_18C = 0;
                self->field_184 = 0;
                self->field_74 =
                    (self->field_74 & 0xFBFFDFFF) | 0x80000000;
                return 1;
            }
            goto spawn;
        }
state9190:
        {
            int cur = self->field_196;
            // True path jumps past the rename call so the shared return-0
            // tail lands after it (retail layout).
            if (self->field_198 == cur || remaining != cur)
                goto skip_rename;
        }
        CPartsChange_FireIdEffect(found);
        self->field_196 = self->field_198;
        self->field_184 = 0;
        return 0;
skip_rename:
        return 0;
    }
spawn:
    self->field_74 |= 0x2000;
    if (CPartsChange_SpawnById(found) == 0)
        goto done_reset;
    {
        int count = cfCountMatchingPlayers(getReslistB48(), found);
        self->field_196 = (s16)count;
        self->field_198 = (s16)count;
        self->field_184 = 0;
    }
    return 0;
done_reset:
    self->field_18C = 0;
    self->field_74 = (self->field_74 & 0xFBFFDFFF) | 0x80000000;
    return 1;
}

// GimObjTickStepCountdown - countdown/activation step. While flag 0x4000 is set,
// decrement +0x170 by the scene allocator's frame delta and keep returning 1
// sound for the old handle, refresh the handle via CfGimmick_PlaySoundAtPos and return 1.
int GimObjTickStepCountdown(cf::CfGimmickObject* self) {
    if (self->field_158 != 0) {
        CfGimmick_SetGlobalFlag80000();
        if (self->isFlag(0x4000)) {
            self->field_170 -= Scn_GetFrameDelta(gmScene);
            if (self->field_170 > 0.0f)
                return 1;
            self->clrFlag(0x4000);
        } else {
            self->setFlag(0x4000);
            self->field_170 = 30.0f;
            if (self->field_80 != 0xFFFF)
                CfSoundMan_ApplySlotStop(1, self->field_80, 0xa);
            self->field_80 = CfGimmick_PlaySoundAtPos(self->field_158, self->field_04);
            if (gGimmickPartyFlags & 0x8)
                self->setFlag(0x800000);
            return 1;
        }
    }
    return 0;
}

// GimObjCleanupStepMachine - step-machine cleanup: resolves the +0x6A area registration
// (CfGimmick_UpdateProximity / CfGimmick_UnregisterSpawnedObject), runs the +0x180 effect countdown
// (Scn_GetFrameDelta delta; on expiry notify CfGimmick_ClearManagerBinding, otherwise scale the
// remaining time into setChildV40__'s position vector), and plays / refreshes
// the step sound selected by field_192 (playActorSound for kind 3,
// CfGimmick_PlaySoundAtPosScaled for kinds 2/1, CfGimmick_PlaySoundAtPos otherwise). The sound-slot
// volume (CfSoundMan_TouchSlotById +0x1C) is forced to 0/1 by the global 0x8 flag.
void GimObjCleanupStepMachine(cf::CfGimmickObject* self) {
    if (self->isFlag(0x40000) && !(gGimmickPartyFlags & 0x8)) {
        CfGimmick_UpdateProximity(&self->field_7C, (const ml::CVec3*)self->field_04, self->field_6A, 5.0f, 0, 0);
        self->clrFlag(0x40000);
    } else {
        CfGimmick_UnregisterSpawnedObject(&self->field_7C);
    }

    if (self->field_180) {
        if (self->field_78 != 0) {
            self->field_180 -= Scn_GetFrameDelta(gmScene);
            if (self->field_180 <= 0.0f) {
                self->field_180 = 0.0f;
                CfGimmick_ClearManagerBinding(self);
            } else {
                f32 v[4];
                v[3] = self->field_180 / 30.0f;
                v[0] = 1.0f;
                v[1] = 1.0f;
                v[2] = 1.0f;
                setChildV40__(self->field_78, v);
            }
        } else {
            self->field_180 = 0.0f;
        }
    }

    if (self->isFlag(0x100000) && CfSoundMan_IsRecordActive(1) != 0) {
        u32 flags = self->field_74;
        u32 cleared = flags & ~0x100000;
        self->field_74 = cleared;
        if (flags & 0x400000) {
            self->field_74 = cleared & ~0x400000;
            if (gGimmickInitFlags == 0)
                gGimmickInitFlags = cf::CfSoundMan::playActorSound(1, 0xcb, 0, 0, 1.0f);
        } else {
            switch ((u32)self->field_192) {
            case 3:
                self->field_80 = cf::CfSoundMan::playActorSound(1, self->field_190, 0, 0, 1.0f);
                break;
            default:
                if (self->field_192 == 2)
                    self->field_80 = CfGimmick_PlaySoundAtPosScaled(self->field_190, self->field_04, 240.0f);
                else if (self->field_192 == 1)
                    self->field_80 = CfGimmick_PlaySoundAtPosScaled(self->field_190, self->field_04, 120.0f);
                else
                    self->field_80 = CfGimmick_PlaySoundAtPos(self->field_190, self->field_04);
                if (self->isFlag(0x200000) && self->field_80 != 0xFFFF)
                    CfSoundMan_WriteSlotGain(1, self->field_80, 0x10);
                break;
            }
        }
        if (gGimmickPartyFlags & 0x8)
            self->setFlag(0x800000);
    }

    if (self->isFlag(0x800000)) {
        if (self->field_80 != 0) {
            cf::CfSoundSlot* slot = CfSoundMan_TouchSlotById(self->field_80);
            if (slot != 0) {
                if (gGimmickPartyFlags & 0x8) {
                    slot->field_0x1C = 0.0f;
                } else {
                    slot->field_0x1C = 1.0f;
                    self->clrFlag(0x800000);
                }
            } else {
                self->field_80 = 0;
                self->clrFlag(0x800000);
            }
        } else {
            self->clrFlag(0x800000);
        }
    }
}
// Name-post gate shared by GimObjGateOnStateFlags / GimObjGateStepAvailability /
// GimObjTickStepGate: while a posted name (0x20000) is up, wait for the message
// system; otherwise post the area name once the party id is loaded. True while busy.
inline bool cf::CfGimmickObject::pollNamePost(u16 id) {
    if (isFlag(0x20000)) {
        if (CfGimmick_IsMessageSystemBusy() != 0)
            return true;
        clrFlag(0x20000);
    } else if (CfGimmick_CheckPartyIdLoaded(this, field_7C.field_00) != 0) {
        CfGimmick_PostGimmickName(id);
        setFlag(0x20000);
        return true;
    }
    return false;
}

int cf::CfGimmickObject::GimObjGateOnStateFlags() {
    u16 id = field_6A;
    if (id != 0 && isFlag(0x80000) && pollNamePost(id))
        return 0;
    if (field_6E != 0) {
        u32 seq = cf::CfGameManager::getQueuedFileEventCount();
        if (field_6C > seq || seq > field_6E)
            return 0;
    }
    if (field_13C != 0 && field_13E != cf::CfGameManager::getResourceFromTable(field_13C))
        return 0;
    if (field_140 != 0 && CfGimmick_CheckStateFlag2CC8(field_140) == 0)
        return 0;
    if (field_142 != 0 && CfGimmick_CheckStateFlag1D44(field_142) == 0)
        return 0;
    if (field_15F != 0 || field_160 != 0) {
        u16 t = CfT_FrameCountA();
        if (field_15F > field_160) {
            if (field_160 < t && t < field_15F)
                return 0;
        } else {
            if (field_15F > t && t > field_160)
                return 0;
        }
    }
    u8 f = field_161;
    if ((f & 0x10) && !(f & 0x4))
        setFlag(0x80000);
    return 1;
}

// GimObjGateStepAvailability - availability gate for the +0x156 area id (mirrors
// GimObjGateOnStateFlags's first block), then scans both +0x84 area tables against
// the scenario/sequence windows, and finally the +0x74 party flags: while
// the 0x8000/0x10000 bits are raised and the global 0x4 bit is clear, the
// step machine is (re)initialized via GimObjActivateStepRange.
int cf::CfGimmickObject::GimObjGateStepAvailability() {
    u16 id = field_156;
    if (id != 0 && isFlag(0x80000) && pollNamePost(id))
        return 0;
    for (int i = 0; i < 2; i++) {
        CfGimmickObjectArea* area = &field_84[i];
        if (area->field_06 != 0) {
            u32 seq = cf::CfGameManager::getQueuedFileEventCount();
            if (area->field_04 > seq || seq > area->field_06)
                return 0;
        }
        if (area->field_00 != 0 && area->field_02 != cf::CfGameManager::getResourceFromTable(area->field_00))
            return 0;
        if (area->field_08 != 0 && CfGimmick_CheckStateFlag2CC8(area->field_08) == 0)
            return 0;
        if (area->field_0A != 0 && CfGimmick_CheckStateFlag1D44(area->field_0A) == 0)
            return 0;
        if (area->field_0C != 0 && CItem_findRecByFamily(area->field_0C) == 0)
            return 0;
    }
    if (GimObjProbePartySlots(this) != 0)
        return 0;
    if (isFlag(0x8000)) {
        if (isFlag(0x10000) && !(gGimmickPartyFlags & 0x4)) {
            GimObjActivateStepRange(this, 0, 5);
            clrFlag(0x18000);
            CfGimmick_TriggerSound2CC8(field_64, 1);
        }
        return 0;
    }
    return 1;
}

// GimObjTickStepGate - per-frame update. Party membership (GimObjProbePartySlots) puts
// the step machine into state 1; while the +0x15E mode byte is active the
// +0x6C..0x6E and per-area +0x04/0x06 sequence windows must contain the
// current scenario sequence. The +0x66 flags then drive the spawn/effect
// gate (CfGimmick_QueryTrigger) and, on the fail path, the +0x6A area registration
// retry (CfGimmick_IsMessageSystemBusy / CfGimmick_CheckPartyIdLoaded).
int cf::CfGimmickObject::GimObjTickStepGate() {
    if (GimObjProbePartySlots(this) != 0) {
        field_188 = 1;
        return 0;
    }
    if (field_15E == 1) {
        if (field_6E != 0) {
            u32 seq = cf::CfGameManager::getQueuedFileEventCount();
            if (field_6C > seq || seq > field_6E) {
                field_188 = 0;
                return 0;
            }
        }
        for (int i = 0; i < 2; i++) {
            CfGimmickObjectArea* area = &field_84[i];
            if (area->field_06 != 0) {
                u32 seq = cf::CfGameManager::getQueuedFileEventCount();
                if (area->field_04 > seq || seq > area->field_06) {
                    field_188 = 0;
                    return 0;
                }
            }
        }
    }
    if (CfGimmick_QueryTrigger(field_66, &field_1C, (const ml::CVec3*)field_04, &field_10.x,
                               field_7C.field_00) != 0) {
        for (int i = 0; i < 2; i++) {
            CfGimmickObjectArea* area = &field_84[i];
            if (area->field_0C != 0 && area->field_0E != 0)
                CItem_consumeFamilyCnt(area->field_0C, 1);
        }
        if (field_161 & 0x8)
            clrFlag(0xC0000);
        if (field_66 & 0x20)
            CfGimmick_TriggerSound2CC8(field_64, 1);
        return 1;
    }
    if (field_66 & 0x4) {
        if (field_6A != 0 && isFlag(0x80000))
            pollNamePost(field_6A);
    }
    return 0;
}
// GimObjDriveSpawnEffects - spawn/effect driver. Runs the field_66 gate: 0x20 =
// collision check via CfGimmick_QueryTrigger (success re-registers the map object),
// otherwise a jumptable_eu_80535830[idx] checker is run against either the
// reference point, the object list (getReslistB48 / getReslistB68) or the
// players (slot 0xAC spot). The +0x74 flag 0x800 tail then drives the
// field_164 state machine (availability table / id-table effects).
int cf::CfGimmickObject::GimObjDriveSpawnEffects() {
    if (GimObjProbePartySlots(this) != 0)
        return 1;

    int result = 1;
    u16 mode = field_66;
    if (mode & 0x20) {
        if (CfGimmick_QueryTrigger(mode, &field_1C, (const ml::CVec3*)field_04, &field_10.x,
                                   field_7C.field_00) != 0) {
            result = 1;
            CfGimmick_TriggerSound2CC8(field_64, 0);
        } else {
            result = 0;
        }
    } else if (mode != 0 && field_F4.kind != 0) {
        if (mode & 0x1) {
            if (jumptable_eu_80535830[field_F4.kind](&field_F4, &gGimmickAnchorPoint,
                                                     (const ml::CVec3*)field_04) != 0)
                result = 0;
        } else if (mode & 0xC0) {
            CfGimmickList* list = getReslistB48();
            for (CfGimmickListNode* n = list->head->next; n != list->head; n = n->next) {
                if (jumptable_eu_80535830[field_F4.kind](&field_F4, n->object->CfObject_getPosVector(),
                                                         (const ml::CVec3*)field_04) != 0) {
                    result = 0;
                    break;
                }
            }
            if ((field_66 & 0x80) && result != 0) {
                if (field_66 & 0x10) {
                    cf::CfObjectMove* pc = cf::CfGameManager::getPlayer(0);
                    if (pc != 0 &&
                        jumptable_eu_80535830[field_F4.kind](&field_F4, pc->CfObject_getPosVector(),
                                                             (const ml::CVec3*)field_04) != 0)
                        result = 0;
                } else {
                    for (int i = 0; i < 3; i++) {
                        cf::CfObjectMove* pc = cf::CfGameManager::getPlayer(i);
                        if (pc != 0 &&
                            jumptable_eu_80535830[field_F4.kind](&field_F4, pc->CfObject_getPosVector(),
                                                                 (const ml::CVec3*)field_04) != 0) {
                            result = 0;
                            break;
                        }
                    }
                }
            }
        } else if (gGimmickPartyFlags & 0x4) {
            CfGimmickList* list = getReslistB68();
            for (CfGimmickListNode* n = list->head->next; n != list->head; n = n->next) {
                if (jumptable_eu_80535830[field_F4.kind](&field_F4, n->object->CfObject_getPosVector(),
                                                         (const ml::CVec3*)field_04) != 0) {
                    result = 0;
                    break;
                }
            }
        } else if (mode & 0x10) {
            cf::CfObjectMove* pc = cf::CfGameManager::getPlayer(0);
            if (pc != 0 &&
                jumptable_eu_80535830[field_F4.kind](&field_F4, pc->CfObject_getPosVector(),
                                                     (const ml::CVec3*)field_04) != 0)
                result = 0;
        } else {
            for (int i = 0; i < 3; i++) {
                cf::CfObjectMove* pc = cf::CfGameManager::getPlayer(i);
                if (pc != 0 &&
                    jumptable_eu_80535830[field_F4.kind](&field_F4, pc->CfObject_getPosVector(),
                                                         (const ml::CVec3*)field_04) != 0) {
                    result = 0;
                    break;
                }
            }
        }
    }

    if (isFlag(0x800)) {
        if (gmPauseFlags & 0x20)
            return 0;
        if (field_164 == 1) {
            if (GimObjScanIdTable(this, field_144) == 0) {
                if (isFlag(0x4000000) && result != 0) {
                    u8 kind = field_C9;
                    u32 flags = field_74;
                    u32 cleared = flags & ~0x4000000;
                    field_74 = cleared;
                    if (kind & ~0x40) {
                        field_74 = cleared | 0x38000000;
                        return 1;
                    }
                    field_188--;
                }
                return 0;
            }
            clrFlag(0x80000000);
            result = 1;
        } else if (field_164 == 2) {
            if (!isFlag(0x2000000)) {
                field_18C = 0;
                for (int i = 0; i < 3; i++) {
                    if (field_144[i] != 0)
                        CPartsChange_SpawnById(field_144[i]);
                }
                setFlag(0x2000000);
                return 0;
            }
            if (field_6E != 0) {
                u32 seq = cf::CfGameManager::getQueuedFileEventCount();
                if (field_6C <= seq && seq <= field_6E)
                    return 0;
            }
            if (field_13C != 0 && field_13E == cf::CfGameManager::getResourceFromTable(field_13C))
                return 0;
            for (int i = 0; i < 2; i++) {
                CfGimmickObjectArea* area = &field_84[i];
                if (area->field_06 != 0) {
                    u32 seq = cf::CfGameManager::getQueuedFileEventCount();
                    if (area->field_04 <= seq && seq <= area->field_06)
                        return 0;
                }
                if (area->field_00 != 0 && area->field_02 == cf::CfGameManager::getResourceFromTable(area->field_00))
                    return 0;
            }
            CfPlayerBase* found[10];
            u32 id;
            for (int i = 0; i < 3; i++) {
                if ((id = field_144[i]) != 0) {
                    int count = 0;
                    CfPlayerBase* base;
                    CfGimmickListNode* head = getReslistB48()->head;
                    for (CfGimmickListNode* n = head->next; n != head; n = n->next) {
                        base = static_cast<CfPlayerBase*>((CfPlayerSpot*)n->object);
                        if (base->id456C >> 4 == id) {
                            found[count++] = base;
                            if (count >= 10)
                                break;
                        }
                    }
                    for (int j = 0; j < count; j++) {
                        CfPlayerBase* base = found[j];
                        base->field_3F04 |= 0x40;
                        base->field_3F08 |= 0x08000000;
                        reinterpret_cast<cf::CfGameManager*>(static_cast<CfPlayerSpot*>(base))->clearPlayerEffect();
                    }
                }
            }
        } else if (!isFlag(0x2000000)) {
            field_18C = 0;
            for (int i = 0; i < 3; i++) {
                if (field_144[i] != 0)
                    CPartsChange_SpawnById(field_144[i]);
            }
            setFlag(0x2000000);
        }
    }
    return result;
}

int cf::CfGimmickObject::GimObjStepDone() {
    return 1;
}

// Fire CPartsChange_FireIdEffect for the first three nonzero entries of the
// +0x144 id table (GimObjRefreshStepState / GimObjTickSpawnSteps).

static inline void fireTable144(cf::CfGimmickObject* o) {
    for (int i = 0; i < 3; i++) {
        u16 id = o->field_144[i];
        if (id != 0)
            CPartsChange_FireIdEffect(id);
    }
}

// Busy-gate: an object flagged busy in field_74 (bit 12) with the global
// busy bit (gmPauseFlags bit 5) set, or whose +0x14A table fails
// GimObjScanIdTable, is NOT available (returns 0).
int cf::CfGimmickObject::GimObjCheckStepBusy() {
    if (field_74 & 0x1000) {
        if (gmPauseFlags & 0x20)
            return 0;
        if (GimObjScanIdTable(this, field_14A) == 0)
            return 0;
    }
    return 1;
}

// Advance the +0x188 step counter (down while flagged busy, up otherwise,
// clamped to 0..6), clearing the working bits on the way out.
int cf::CfGimmickObject::GimObjAdvanceStep() {
    GimObjUpdateStep(this);
    if (isFlag(0x08000000)) {
        clrFlag(0x08000000);
        field_188--;
        if (field_188 < 0)
            field_188 = 0;
    } else {
        field_188++;
        if (field_188 > 6)
            field_188 = 6;
    }
    clrFlag(0x400);
    return 1;
}

// GimObjDriveStepActivation - per-frame step/activation driver (continuation of
// GimObjAdvanceStep's step-machine). Runs the countdown via GimObjTickStepCountdown; when
// it expires, re-seeds the +0x17C timer from +0x15A, refreshes the area
// checks (GimObjDispatchStateRefresh / GimObjUpdateStep), sets the busy bits and advances
// the +0x188 step counter (down while busy, up otherwise, clamped 0..6).
int cf::CfGimmickObject::GimObjDriveStepActivation() {
    if (GimObjTickStepCountdown(this) != 0) {
        if (field_C4 != 0)
            CfGimmick_SetGlobalFlagC0002();
        return 0;
    }
    if (field_15A != 0) {
        field_17C = field_15A;
        setFlag(0x20);
    }
    GimObjDispatchStateRefresh(this, field_162);
    GimObjUpdateStep(this);
    if (isFlag(0x100)) {
        reinterpret_cast<cf::CfGimmick*>(this)->setGlobalFlag80AndValue(1, 1);
        setFlag(0x500000);
    }
    u32 flags = field_74;
    if ((flags & 0x200) && !(flags & 0x08000000) && (flags & 0x3F) != 0)
        CfGimmick_SetGlobalFlag8();
    if (isFlag(0x08000000)) {
        clrFlag(0x08000000);
        field_188--;
        if (field_188 < 0)
            field_188 = 0;
    } else {
        field_188++;
        if (field_188 > 6)
            field_188 = 6;
    }
    clrFlag(0x400);
    return 1;
}

// GimObjTickCountdownSteps - per-frame gimmick update. The +0x15C value seeds a
// countdown in +0x17C (0x80 flag raised while it runs); the 0x200 gate
// funnels busy objects through CfGimmick_SetGlobalFlag8. Afterwards the +0x66 0x20 gate
// runs GimObjTickStepCountdown, the +0x163 id refreshes the LOD registration
// (GimObjDispatchStateRefresh), the field_161 0x40 / global 0x4 combo resets the step
// machine (GimObjActivateStepRange), and GimObjUpdateStep drives the step table. The
// +0x188 counter advances like GimObjTickSpawnSteps's (down while the 0x08000000
// busy flag is set, up otherwise, clamped 0..6); the 0x200/0x400/0x80/
// 0x2000000 work flags are cleared on the way out.
int cf::CfGimmickObject::GimObjTickCountdownSteps() {
    if (field_15C != 0) {
        CfGimmick_SetGlobalFlag80000();
        if (isFlag(0x80)) {
            field_17C -= Scn_GetFrameDelta(gmScene);
            if (field_17C > 0.0f) {
                u32 flags = field_74;
                if ((flags & 0x200) && !(flags & 0x08000000))
                    CfGimmick_SetGlobalFlag8();
                return 0;
            }
            field_17C = 0.0f;
        } else {
            field_17C = field_15C;
            setFlag(0x80);
            u32 flags = field_74;
            if ((flags & 0x200) && !(flags & 0x08000000))
                CfGimmick_SetGlobalFlag8();
            return 0;
        }
    }
    if ((field_66 & 0x20) && GimObjTickStepCountdown(this) != 0)
        return 0;
    GimObjDispatchStateRefresh(this, field_163);
    if ((field_161 & 0x40) && (gGimmickPartyFlags & 0x4)) {
        GimObjActivateStepRange(this, 0, 5);
        clrFlag(0x02000480);
        return 0;
    }
    GimObjUpdateStep(this);
    if (isFlag(0x100)) {
        reinterpret_cast<cf::CfGimmick*>(this)->setGlobalFlag80AndValue(0, 0);
        if (gGimmickInitFlags != 0) {
            CfSoundMan_ApplySlotStop(1, gGimmickInitFlags, 0xa);
            gGimmickInitFlags = 0;
        }
    }
    u32 flags = field_74;
    if ((flags & 0x200) && !(flags & 0x08000000) && (flags & 0x3F) != 0)
        CfGimmick_SetGlobalFlag8();
    if (isFlag(0x08000000)) {
        clrFlag(0x08000000);
        field_188--;
        if (field_188 < 0)
            field_188 = 0;
    } else {
        field_188++;
        if (field_188 > 6)
            field_188 = 6;
    }
    clrFlag(0x02000480);
    return 1;
}

// GimObjTickSpawnSteps - per-frame gimmick update (sibling of GimObjTickCountdownSteps). The
// +0x150 field seeds a short countdown in +0x18E (0x40 flag raised while it
// runs; 0x200 funnels busy objects into CfGimmick_SetGlobalFlag8). Then the +0x64 map
// object is (re)spawned if missing, GimObjUpdateStep drives the step table, and
// the +0x188 step counter advances (down while the 0x08000000 busy flag is
// set, up otherwise, clamped 0..6). The 0x200/0x400/0x8000/0x10000 work
// flags are cleared on the way out.
int cf::CfGimmickObject::GimObjTickSpawnSteps() {
    if (field_150 != 0) {
        CfGimmick_SetGlobalFlag80000();
        if (isFlag(0x200))
            CfGimmick_SetGlobalFlag8();
        if (isFlag(0x40)) {
            if (--field_18E <= 0)
                clrFlag(0x40);
            else
                return 0;
        } else {
            field_18E = (s16)field_150;
            setFlag(0x40);
            return 0;
        }
    }
    if (CfGimmick_CheckStateFlag2CC8(field_64) == 0) {
        UIWin_BuildFlagBufRec(6, field_64, 0);
        CItem_createBoxContents(field_64);
    }
    if (field_64 != 0 && !(field_66 & 0x20))
        CfGimmick_TriggerSound2CC8(field_64, 1);
    GimObjUpdateStep(this);
    int result = 0;
    if (isFlag(0x1000)) {
        if (isFlag(0x08000000)) {
            clrFlag(0x08000000);
            field_188--;
            if (field_188 < 0)
                field_188 = 0;
        } else {
            field_188++;
            if (field_188 > 6)
                field_188 = 6;
        }
        result = 1;
    } else if (field_15E == 1) {
        if (field_161 & 0x80)
            field_188 = 2;
        else
            field_188 = 0;
        if (isFlag(0x800) && field_164 == 1)
            fireTable144(this);
    } else {
        field_188 = 6;
    }
    clrFlag(0x18600);
    return result;
}

// GimObjRefreshStepState - state refresh. Set the +0x188 step from the +0x15E mode
// byte (2 when +0x161 bit 7 is set, else 0; 6 when not active), fire the
// id-table effects (CPartsChange_FireIdEffect) for the +0x14A / +0x144 entries when the
// matching field_74 bits are raised, then clear the 0x80000000/0x400 work
// flags and report "not busy".
int cf::CfGimmickObject::GimObjRefreshStepState() {
    if (field_15E == 1) {
        if (field_161 & 0x80)
            field_188 = 2;
        else
            field_188 = 0;
        if (field_74 & 0x1000) {
            for (int i = 0; i < 3; i++) {
                u16 id = field_14A[i];
                if (id != 0)
                    CPartsChange_FireIdEffect(id);
            }
        }
        if ((field_74 & 0x800) && field_164 == 1)
            fireTable144(this);
    } else {
        field_188 = 6;
    }
    field_74 &= ~0x80000400;
    return 0;
}

// absorb: removed for build fix
