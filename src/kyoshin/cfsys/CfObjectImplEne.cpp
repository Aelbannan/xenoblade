// Auto-scaffolded catalog TU for kyoshin/cfsys/CfObjectImplEne
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cfsys/CfObjectImplEne.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CPartsChange.hpp"  // CPartsChange_GetSlotEntryAt (real owner)
#include "kyoshin/cf/object/CfObjectMoveApi.hpp"
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::isGlobalCamFlagSet (static member)
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "kyoshin/CfEnumListHolder.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"

extern "C" void __dt__Q22cf15CfObjectImplEneFv();

extern "C" int MoveImplEne_SyncTargetArrow(cf::CfObjectImplEneObj* self, int flag);
extern "C" int MoveImplEne_RunSharedUpdate0(void* self);
extern "C" void MoveImplEne_MatchTokenRelease(cf::CfObjectImplEneObj* self, u32 arg);

// The retail .sdata pointer owns this string; define it here so the emitted
// small-data address matches the object that strstr reads in the original.
// name-guess: sole .sdata pointer defined in this TU, read only by the token-name strstr.
const char* sEneTokenName = "en0153";

// Runs the per-frame update: prepares via initFields__Q22cf16CfObjectImplMoveFv, dispatches vtable
// slot 0xe4, feeds the result + sub-fields into CharEffInit, pushes the
// +0x28 sub-object into attachOwner, and finally triggers vtable slot 0x30
// when the +0x14 object's +0x70 token formats to the token name.
void MoveImplEne_InitFieldsToken(cf::CfObjectImplEneObj* self) {
    initFields__Q22cf16CfObjectImplMoveFv(self);
    CharEffInit(self->vfE4(), self->field_14, self->field_18);
    attachOwner(self->field_28, self->field_14);

    cf::CfObjectImplEne14* p = static_cast<cf::CfObjectImplEne14*>(self->field_14);
    if (p != 0) {
        ml::FixStr<64> buf(true);
        if (Tok_FormatStr(buf, p->field_70, 0, 0) != 0) {
            if (strstr(buf.mString, sEneTokenName) != 0) {
                self->vf30(0x400, 1);
            }
        }
    }
}

void* MoveImplEne_GetField6CPtr(void* self) {
    return &static_cast<cf::CfObjectImplEneObj*>(self)->field_6C;
}

// Releases the effect token at +0x36C (if set) and clears it, then forwards
// to resetFull__Q22cf16CfObjectImplMoveFv.
void MoveImplEne_ReleaseTokenReset(cf::CfObjectImplEneObj* self) {
    u32 v = self->field_36C;
    if (v != 0) {
        schedClearFlag15Update((void*)v);
        self->field_36C = 0;
    }
    resetFull__Q22cf16CfObjectImplMoveFv(self);
}

// Per-frame AI update: checks the battle-actor flag at +0x45CA (bit 1), then
// walks a 4-step guard chain (actor id / enemy state / sub-object / battle
// flag) into a "sync" flag passed to syncEffectState__Q22cf16CfObjectImplMoveFb. Manages the effect token
// at +0x36C, mirrors the enemy angle into field_C4->+0x50C, dispatches the
// self vtable slots 0xe4/0x40, and finally runs the shared MoveImplEne_SyncTargetArrow
// update with the player-controlled flag set.
void MoveImplEne_TickBattleAI(cf::CfObjectImplEneObj* self) {
    updateState__Q22cf16CfObjectImplMoveFv(self);
    if (self->field_14 == 0) return;

    cf::CfImplEneBattleObj* battleObj;
    int syncOk = 0;
    int subOk = 0;
    int stateOk = 0;
    int actorOk = 0;
    cf::CfObjectImplEneFlag* flags = (cf::CfObjectImplEneFlag*)getEffOwner____FPv(self->field_14);
    if ((flags->field_45CA & 2) == 0) {
        battleObj = (cf::CfImplEneBattleObj*)self->field_18;
        int id = *(int*)battleObj->field_04->bf30();
        if (testActorStatus(battleObj, &id, 0x803) == 0) actorOk = 1;
    }
    if (actorOk != 0) {
        cf::CfImplEneBattleObj* battleObj = (cf::CfImplEneBattleObj*)self->field_18;
        if (battleObj->bhBC() == 0) stateOk = 1;
    }
    if (stateOk != 0) {
        cf::CfImplEneBattleObj* battleObj = (cf::CfImplEneBattleObj*)self->field_18;
        if (battleObj->mSub.sf4C() == 0) subOk = 1;
    }
    if (subOk != 0) {
        cf::CfImplEneBattleObj* battleObj = (cf::CfImplEneBattleObj*)self->field_18;
        if (!(battleObj->field_3374 & 0x08000000)) syncOk = 1;
    }

    syncEffectState__Q22cf16CfObjectImplMoveFb(self, syncOk);
    if (syncOk != 0 || ((cf::CfObjectImplEne14*)self->field_14)->field_C4 == 0) {
        if (self->field_36C != 0) {
            schedClearFlag15Update((void*)self->field_36C);
            self->field_36C = 0;
        }
    }
    if (((cf::CfObjectImplEne14*)self->field_14)->field_C4 != 0) {
        cf::CfImplEneBattleObj* battleObj = (cf::CfImplEneBattleObj*)self->field_18;
        ((cf::CfObjectImplEneC4*)((cf::CfObjectImplEne14*)self->field_14)->field_C4)->field_50C =
            battleObj->bfD8();
    }
    cf::CfObjectImplEneE4* e4 = (cf::CfObjectImplEneE4*)self->vfE4();
    e4->e10();
    updatePosition(self->field_28);
    if (((cf::CfObjectImplEne14*)self->field_14)->field_90 != 0) {
        if (self->vf40(0x400) != 0) {
            ((cf::CfObjectImplEne98*)((cf::CfObjectImplEne14*)self->field_14)->field_98)->n5C(
                0.02f);
        }
    }
    MoveImplEne_SyncTargetArrow(self, 1);
}

// Battle-actor per-frame logic: reacts to the actor's own state id (vtable
// 0x30 of the +0x4 sub-object) via testActorStatus flag queries, issues battle-
// cmd removals (dispatchItemLoad) and action triggers, and performs the 0x968
// death handling by iterating the enum list and refreshing every unit.
void MoveImplEne_TickBattleState(cf::CfObjectImplEneObj* self) {
    onBattleChange__Q22cf16CfObjectImplMoveFv(self);
    cf::CfImplEneBattleObj* battleObj = (cf::CfImplEneBattleObj*)self->field_18;

    int doReset = 0;
    int resetOk = 0;
    if (!(battleObj->field_3374 & 0x100) && battleObj->field_3F60 != 0) resetOk = 1;
    if (resetOk != 0 && (((cf::CfImplEneField3F60*)(u32)battleObj->field_3F60)->field_4EC & 0x80)) doReset = 1;
    if (doReset != 0) {
        battleObj->bg18(0.0f);
    }
    if (battleObj->bg2C() == 0.0f) return;

    // Address-taken id slots (testActorStatus out values); order matters for
    // the retail stack layout (0x30 down to 0x10).
    int idA;
    int idB;
    int idC;
    int idD;
    int idE;
    int idF;
    int idG;
    int idH;
    int idI;
    if (testActorStatus(battleObj, &idA, 0x1e) != 0) {
        if (*(float*)battleObj->bh34() > 0.0f) {
            CfObjectMove_setMoveSpeed(&battleObj->mSub, 20.0f);
        }
        f32 f31 = battleObj->mSub.sg6C();
        if (cf::CfGameManager::isGlobalCamFlagSet(0x04000000) == 0 && f31 == 1.0f &&
            battleObj->mSub.sh10(2) == 0) {
            battleObj->field_3F04 |= 0x40;
        }
        return;
    }

    if (testActorStatus(battleObj, &idB, 0x1c) != 0) {
        // Player: drive the actor by its battle-cmd flags.
        if (cf::CfGameManager::isGlobalCamFlagSet(0x04000000) != 0) return;
        if (*(float*)battleObj->bh34() > 1.0f) {
            if (testActorStatus(battleObj, &idC, 0x20000000) == 0) {
                if (battleObj->bi44() != 0) {
                    UIWin_CreateItemMulti(battleObj->bi44(), 0, 0, 0, 0, 1, 0, 1, 0);
                }
                dispatchItemLoad(battleObj, 0x20000000);
            }
        }
        if (*(float*)battleObj->bh34() > 0.0f) {
            if (testActorStatus(battleObj, &idD, 0x40000000) == 0) {
                UIWin_BuildFlagBuf(1, battleObj->field_3F28, 0);
                dispatchItemLoad(battleObj, 0x40000000);
            }
        }
        if (battleObj->mSub.sf0C(0x400) == 0) {
            cf::CfImplEneField3F60* f = (cf::CfImplEneField3F60*)(u32)battleObj->field_3F60;
            if (f != 0) {
                if (f->g80(0) != 0) {
                    battleObj->bh30();
                    battleObj->mSub.sf08(0x400);
                    if (testActorStatus(battleObj, &idE, 0x20000000) == 0) {
                        if (battleObj->bi44() != 0) {
                            UIWin_CreateItemMulti(battleObj->bi44(), 0, 0, 0, 0, 1, 0, 1, 0);
                        }
                        dispatchItemLoad(battleObj, 0x20000000);
                    }
                }
            }
            return;
        }

        // Waiting: interrupt the current command when the timer is up.
        f32 f31 = *(float*)battleObj->bh34();
        if (battleObj->bfE0() == 1) {
            if (f31 > 0.0f) dispatchItemLoad(battleObj, 0x1e);
        } else if (battleObj->bfE0() == 2) {
            if (f31 > 0.0f) dispatchItemLoad(battleObj, 0x1e);
        } else {
            if (f31 > 0.0f) dispatchItemLoad(battleObj, 0x1e);
        }
        return;
    }

    // Enemy: nothing is in progress - resolve the 0x968 death sequence.
    if (battleObj->bg28() > 0.0f) return;
    if (testActorStatus(battleObj, &idF, 0x1c) != 0) return;
    if (testActorStatus(battleObj, &idG, 0x1a) != 0) return;
    if (testActorStatus(battleObj, &idH, 0x19) != 0) return;
    if (testActorStatus(battleObj, &idI, 0x04000000) != 0) {
        CfObjectMove_setAnimModeArgs((u8*)&battleObj->mSub, 5, 0, -1, 1);
        if (battleObj->field_3F60 == 0) dispatchItemLoad(battleObj, 0x1c);
        return;
    }
    dispatchItemLoad(battleObj, 0x04000000);
    CfObjectMove_setAnimModeArgs((u8*)&battleObj->mSub, 5, 0, -1, 1);
    if (battleObj->field_3F60 == 0) dispatchItemLoad(battleObj, 0x1c);

    // If a live vision target matches, run the removal sequence.
    cf::CfImplEneTarget* tgt =
        (cf::CfImplEneTarget*)cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
    if (!(cf::CfGameManager::isGlobalCamFlagSet(0x04000000) != 0 && tgt != 0 &&
          (tgt->field_04 == battleObj->field_3F10 || tgt->field_00 == battleObj->field_3F10))) {
        CfObjectMove_setRegionAttached(&battleObj->mSub, 0);
        self->vf100();
        CBattleMan_BumpUnk94Key(cf::CBattleManager::getInstance(), battleObj->field_3F28);
        spreadChainArtsHits(cf::CBattleManager::getInstance(), battleObj, 0, 0);
        unregisterBattleActor(cf::CBattleManager::getInstance(), battleObj);
        CPartsChange_ResetBattleEntry(battleObj, doReset, ((battleObj->field_3374 >> 5) & 1) ^ 1);
    }

    // Death id 0x968: refresh every tracked unit in the enum list.
    if (battleObj->field_3F28 == 0x968) {
        CfEnumListHolder holder;
        startEnumObjects(holder.get(), 0x80000000, 0);
        for (u32 i = 0; i < ((cf::CfEnumList*)holder.get())->field_620; i++) {
            void* obj = MapFx_ResolveOwner(getObjectAt(holder.get(), i));
            if (obj != 0) {
                ((cf::CfImplEneBattleObj*)obj)->bg18(0.0f);
            }
        }
    }
}

int MoveImplEne_RunSharedUpdate0(void* self) { return MoveImplEne_SyncTargetArrow((cf::CfObjectImplEneObj*)self, 0); }

// Plays a sound based on `kind` when the battle object's +0x3F60 id matches.
// Extra params p4/p5/p6 are live-in from the virtual call site; driveTransition__Q22cf16CfObjectImplMoveFPvUlUlUlUl
// forwards them (all still in their argument registers).
void MoveImplEne_PlayKindSound(cf::CfObjectImplEneObj* self, u32 id, u32 kind, u32 p4, u32 p5, u32 p6) {
    if (id != ((cf::CfImplEneBattleObj*)self->field_18)->field_3F60) return;
    driveTransition__Q22cf16CfObjectImplMoveFPvUlUlUlUl(self, id, kind, p4, p5, p6);
    switch (kind) {
    case 7:
    case 0xb:
    case 5:
    case 0x31:
    case 2:
        CfSoundMan_StopSlotByMode(0, 0x1bb, 0);
        break;
    case 0x11:
        cf::CfSoundMan::playActorSound(0, 0x1bb, 0, 0, 1.0f);
        break;
    }
}

extern "C" void sweepReposition__Q22cf16CfObjectImplMoveFv(void* self);
extern "C" void syncBattleRoster__Q22cf16CfObjectImplMoveFPv(void* self);
void MoveImplEne_SweepReposition(void* self) { sweepReposition__Q22cf16CfObjectImplMoveFv(self); }
void MoveImplEne_SyncBattleRoster(void* self) { syncBattleRoster__Q22cf16CfObjectImplMoveFPv(self); }

// Scans the battle actor's up-to-16 timeline entries; for each entry not
// already tracked by the battle manager, applies the shared action from
// vtable[0x4C] of the own sub-object and counts it.
int MoveImplEne_ScanTimelineCount(cf::CfObjectImplEneObj* self) {
    void* base = self->field_18;
    if (base != 0) base = &static_cast<cf::CfImplEneBattleObj*>(base)->mSub;
    void* obj = getEffOwner____FPv(base);

    cf::CfObjectImplEneActor* actor = (cf::CfObjectImplEneActor*)lookupCA0By45C0(obj);
    int count = 0;
    if (actor != 0 && (actor->field_A0 & 1) != 0) {
        void* v = ((cf::CfImplEneBattleObj*)self->field_18)->mSub.sf4C();
        void* src = MapFx_ResolveOwner(findObjectById((int)v));
        for (int i = 0; i < 0x10; i++) {
            cf::CfImplEneBattleObj* p =
                (cf::CfImplEneBattleObj*)getEffOwner____FPv((void*)findObjectById((int)CPartsChange_GetSlotEntryAt(actor, i)));
            if (p == 0) continue;
            if (p == (cf::CfImplEneBattleObj*)self->field_18) continue;
            if (CBattleMan_ListHasValue(cf::CBattleManager::getInstance(), (unsigned int)(void*)p) != 0) continue;
            if (p->field_3F34 == 0) continue;
            if (p->field_3F60 == 0) continue;
            registerBattleActor(cf::CBattleManager::getInstance(), p);
            p->bhC4((int)src, 1.0f, 0.0f, 0.0f);
            count++;
        }
    }
    return count;
}

// Shared battle-object update driven by MoveImplEne_TickBattleAI: guards on the battle
// manager state and the enemy sub-object, builds a horizontal direction
// toward the current target, and spawns/updates an arrow effect token at
// +0x36C. Returns 1 while engaged, 0 when the guard chain fails.
int MoveImplEne_SyncTargetArrow(cf::CfObjectImplEneObj* self, int flag) {
    if (Scn_GetFrameDelta(gmScene) == 0.0f) return 0;

    cf::CfImplEneBattleObj* battleObj = (cf::CfImplEneBattleObj*)self->field_18;
    if (battleObj->bhBC() != 0) goto fail;
    if (battleObj->field_3374 & 0x800) goto fail;
    if (CBattleMan_ListHasValue(cf::CBattleManager::getInstance(), (unsigned int)(void*)battleObj) == 0) goto fail;

    cf::CfImplEneBattleObj* enemy = (cf::CfImplEneBattleObj*)MapFx_ResolveOwner(
        findObjectById((int)battleObj->mSub.sf4C()));
    if (enemy == 0) goto fail;
    if (enemy->field_3F34 == 0) goto fail;
    cf::CfObjectImplEne14* self14 = (cf::CfObjectImplEne14*)self->field_14;
    if (self14->field_98 == 0) goto fail;

    cf::CfImplEnePos* t1 = (cf::CfImplEnePos*)enemy->mSub.sg28();
    cf::CfImplEnePos* t2 = (cf::CfImplEnePos*)self14->v128();
    if (t1 == 0 || t2 == 0) goto fail;

    // Positions of both targets, then the horizontal direction t2 -> t1.
    ml::CVec3 t1pos(t1->field_0C, t1->field_1C, t1->field_2C);
    ml::CVec3 t2pos(t2->field_0C, t2->field_1C, t2->field_2C);
    ml::CVec3 diff(t1pos.x - t2pos.x, t1pos.y - t2pos.y, t1pos.z - t2pos.z);
    ml::CVec3 dir(diff.x, 0.0f, diff.z);

    // isZero-style guard on the horizontal offset (epsilon from sdata2).
    bool temp = false;
    if (ml::math::abs(dir.x) <= ml::epsilon && ml::math::abs(dir.y) <= ml::epsilon) {
        temp = true;
    }
    bool result = false;
    if (temp && ml::math::abs(dir.z) <= ml::epsilon) result = true;
    if (result) {
        dir.set(0.0f, 0.0f, 1.0f);
    } else {
        if (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z == 0.0f) {
            dir = ml::CVec3::zero;
        } else {
            PSVECNormalize(dir, dir);
        }
    }

    dir.x *= 0.52f;
    dir.y *= 0.52f;
    dir.z *= 0.52f;

    ml::CVec3 v8(t1pos.x - dir.x, t1pos.y - dir.y, t1pos.z - dir.z);
    f32 rot[3] = {v8.x, v8.y, v8.z};
    f32 angle = 0.024543693f * nw4r::math::Atan2FIdx(dir.x, dir.z);

    // Create the direction-arrow effect once per engagement.
    if (self->field_36C == 0 && flag != 0 && self14->field_C4 != 0) {
        void* effect = EffRoot_AddSchedReq(lbl_eu_8065FC18,
                                     CfRes_findEntryById(CfRes_getInstPtr224(), 0x70100000),
                                     gmScene, 0xa5, 0, 0);
        self->field_36C = (u32)effect;
        if (effect != 0) {
            void* parent = self;
            if (self != 0) parent = &self->field_68;
            schedAttachChildSlot(effect, parent);
        }
    }

    // While engaged, keep the arrow's rotation and mode in sync.
    if (self->field_36C != 0 && flag == 0) {
        CEffectInst* effect = (CEffectInst*)self->field_36C;
        f32 rotScaled[3] = {0.0f, angle, 0.0f};
        effect->mMode =
            (s32)((((cf::CfImplEneField3F34*)(u32)battleObj->field_3F34)->field_7A4 >> 27) & 1);
        effect->mRot[0] = *(s32*)&rot[0];
        effect->mRot[1] = *(s32*)&rot[1];
        effect->mRot[2] = *(s32*)&rot[2];
        effect->mRotScaled[0] = *(s32*)&rotScaled[0];
        effect->mRotScaled[1] = *(s32*)&rotScaled[1];
        effect->mRotScaled[2] = *(s32*)&rotScaled[2];
        f32 dt = simGetLeafDist7B0((CScnItemModel*)battleObj->field_3F34);
        ((CSchedule*)effect)->Update(dt);
        schedReleaseAllItems(effect);
    }
    return 1;

fail:
    if (self->field_36C != 0) {
        schedClearFlag15Update((void*)self->field_36C);
        self->field_36C = 0;
    }
    return 0;
}

void MoveImplEne_MatchTokenRelease(cf::CfObjectImplEneObj* self, u32 arg) {
    u32 v = self->field_36C;
    if (v == arg) {
        void* p = (u8*)self;
        if (self != 0) p = &static_cast<cf::CfObjectImplEneObj*>(self)->field_68;
        schedDetachChildSlot((void*)v, p);
        self->field_36C = 0;
    }
}

cf::CfObjectImplEne::~CfObjectImplEne() {}

void MoveImplEne_Thunk0A58mC(void* self) { ((void(*)(void*))MoveImplEne_RunSharedUpdate0)((char*)self - 0xc); }

void MoveImplEne_ThunkDtormC(void* self) { ((void(*)(void*))__dt__Q22cf15CfObjectImplEneFv)((char*)self - 0xc); }

void MoveImplEne_ThunkDtorm10(void* self) { ((void(*)(void*))__dt__Q22cf15CfObjectImplEneFv)((char*)self - 0x10); }

void MoveImplEne_Thunk1020m68(void* self) { ((void(*)(void*))MoveImplEne_MatchTokenRelease)((char*)self - 0x68); }

void MoveImplEne_ThunkDtorm68(void* self) { ((void(*)(void*))__dt__Q22cf15CfObjectImplEneFv)((char*)self - 0x68); }
