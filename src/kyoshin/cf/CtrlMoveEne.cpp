// Auto-scaffolded catalog TU for kyoshin/cf/CtrlMoveEne
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "monolib/coli/code_804B2FF0.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // canonical getInstance/initPadSubSystem
#include "kyoshin/cf/CfMapItemManager.hpp"
#include <stddef.h>
#include "monolib/scn/CScn.hpp"

#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/cf/CtrlMoveEne.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/CtrlActApi.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

// From CtrlNpc.cpp (do not include CtrlNpc.hpp here - its C-ABI decls
// clash with CtrlMoveEne.hpp on ColiSetAxisBlockInverse / scnImN4DynStart).

void CtrlMoveEne_ResetMoveState(cf::CtrlMoveEne* self, cf::CFunc8008D444Obj* obj, int flag);

// Rate selectors indexed by the bdat move state (+0x50 / +0x5C): each one
// writes the next state timer and the move rate.
static void (cf::CtrlMoveEne::*sRateSelectors[])(u32* timer, f32* rate) = {
    &cf::CtrlMoveEne::RateZeroFlat,
    &cf::CtrlMoveEne::RateDivisorSlot0,
    &cf::CtrlMoveEne::RateDivisorSlot12C,
    &cf::CtrlMoveEne::RateDivisorSlot258,
    &cf::CtrlMoveEne::RateDivisorSlot384,
    &cf::CtrlMoveEne::RateUnitFlat,
    &cf::CtrlMoveEne::RateUnitSlot12C,
    &cf::CtrlMoveEne::RateUnitSlot258,
    &cf::CtrlMoveEne::RateUnitSlot384,
    &cf::CtrlMoveEne::RateRandGate50Slot0,
    &cf::CtrlMoveEne::RateRandGate46Slot12C,
    &cf::CtrlMoveEne::RateRandGate3CSlot258,
    &cf::CtrlMoveEne::RateRandGate32Slot384,
    &cf::CtrlMoveEne::RateSelectDuel50,
    &cf::CtrlMoveEne::RateSelectTriple5A3C,
};

// Enemy move-controller constructor:
// ctor, installs the +0x48 vtable
// halfword / vector fields, seeds field_0x18A from mtRand(60), installs the
// +0x12C dispatch hook, forwards the move sub-object's +0xCC result to
// field_0x4C and raises the +0x800 flag.
cf::CtrlMoveEne::CtrlMoveEne(cf::CtrlEnemy* owner) : CCtrlMoveBase(owner) {
    setVtable(lbl_eu_805279FC);
    mMoveHook = 0;
    field_0x17C = 0;
    field_0x180 = 0;
    field_0x184 = 0;
    field_0x186 = 0;
    field_0x190 = 0;
    field_0x192 = 0;
    field_0x168 = 0.0f;
    field_0x178 = 0.0f;
    field_0x196 = 0;
    field_0x198 = 0;
    mVec138 = ml::CVec3::zero;
    mVec144 = ml::CVec3::zero;
    field_0x160 = 10.0f;
    field_0x164 = 0.0f;
    field_0x19C = 0.0f;
    field_0x18A = (u16)ml::math::mtRand(0x3c);
    startMoveHeading();
    mFloatParam1 = 0.0f;
    field_0x170 = 0.699999988079071f;
    field_0x174 = 0.699999988079071f;
}

// Move-hook switches. -inline auto folds each one into its callers; the
// out-of-line copies are dead-stripped from retail. Evidence: retail .data
// keeps their ptmf constants (UpdateMoveHeading, UpdatePursuit, StepMoveList,
// UpdateFleeWander, RunMoveStateMachine) between the ctor's constant and
// CheckActorState's speed table, ahead of the inlined copies' constants.
// name-guess: startMoveHeading / startPursuit / startMoveList /
// startFleeWander / startStateMachine
void cf::CtrlMoveEne::startMoveHeading() {
    maskMoveBaseFlags((void*)this);
    mMoveHook = &cf::CtrlMoveEne::UpdateMoveHeading;
    field_0x4C = mpDataPtr->mPosObj->CfObject_getMoveHeadAngle();
    field_0x180 |= 0x800;
}

void cf::CtrlMoveEne::startPursuit() {
    maskMoveBaseFlags((void*)this);
    mMoveHook = &cf::CtrlMoveEne::UpdatePursuit;
}

void cf::CtrlMoveEne::startMoveList() {
    maskMoveBaseFlags((void*)this);
    mMoveHook = &cf::CtrlMoveEne::StepMoveList;
}

void cf::CtrlMoveEne::startFleeWander() {
    maskMoveBaseFlags((void*)this);
    mMoveHook = &cf::CtrlMoveEne::UpdateFleeWander;
}

void cf::CtrlMoveEne::startStateMachine() {
    maskMoveBaseFlags((void*)this);
    mMoveHook = &cf::CtrlMoveEne::RunMoveStateMachine;
}

// Dispatches the +0x12C move hook when the movement sub-object's +0x8C slot
// reports a nonzero rate, the +0x12C hook is set, and CtrlMoveEne_CheckKeepMoving accepts.
extern "C" void CtrlMoveEne_DispatchMoveHook(cf::CtrlMoveEne* self) {
    if (self->mpDataPtr->mPosObj->CfObject_getMoveSpeedRate() != 0.0f) {
        moveBaseSyncVel((cf::CCtrlMoveBase*)self);
        CtrlMoveEne_TickMoveControl(self);
        if (__ptmf_test(&self->mMoveHook) != 0) {
            if (CtrlMoveEne_CheckKeepMoving(self) != 0) {
                (self->*self->mMoveHook)();
            }
        }
    }
}

// The +0x3E9C embedded sub-object of the enemy battle object, as
// CtrlMoveEne_UpdateBattleAI calls it (vtable slots 0x0C/0x4C/0x50/0x8C/0xAC/0x110/0x150).
static cf::CFunc8008A2C8Sub* A2C8Sub(cf::CFunc8008B580Obj* obj) {
    return (cf::CFunc8008A2C8Sub*)&obj->mSub2;
}
// CtrlMoveEne_UpdateBattleAI's word copy of the base position (+0x0C) into mVec144
// (plus the move-sub height into +0x148, matching the retail store order).
static void CopyVecWords(ml::CVec3& dst, const ml::CVec3& src) {
    *(u32*)&dst.x = *(u32*)&src.x;
    *(u32*)&dst.y = *(u32*)&src.y;
    *(u32*)&dst.z = *(u32*)&src.z;
}

static void A2C8CopyPos(cf::CtrlMoveEne* view,
                        cf::CFunc8008B580Obj* obj) {
    CopyVecWords(view->mVec144, view->field_0x00);
    *(u32*)&view->mVec144.y =
        *(u32*)&reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_getPosVector()->y;
}

// Enemy move-controller per-frame update (retail CtrlMoveEne_UpdateBattleAI): the big
// battle-AI driver. It refreshes the controller state, orients the velocity
// toward the move-sub heading, runs the battle-object busy/HP gate, dispatches
// CtrlMoveEne_CheckActorState for the actor-word checks, runs the approach/ground-probe
// chain (actor lookup via findObjectById__Fi / MapFx_ResolveOwner, the collision
// height-band scan, the +0x192 timer), then the heading / +0x178 / +0x168
// pursuit gates, the player proximity scan and the mVec144 commit, the
// +0x8000 / +0x4 / +0x5 flag paths and finally the +0x31 battle event.
extern "C" void CtrlMoveEne_UpdateBattleAI(cf::CtrlMoveEne* self) {
    cf::CtrlMoveEne* view = self;
    moveBaseSyncVel((cf::CCtrlMoveBase*)self);
    view->field_0x17C &= 0x7F613E7F;
    if ((view->field_0x17C & 0x1000u) == 0) {
        if ((view->field_0x17C & 0x08000000u) == 0) {
            // Face the move-sub heading.
            cf::CFunc8008FE8CSub* sub =
                (cf::CFunc8008FE8CSub*)self->mpDataPtr->mPosObj;
            f32 h = reinterpret_cast<cf::CfObject*>(sub)->CfObject_getMoveHeadAngle();
            view->mVelocity.z =
                nw4r::math::CosFIdx(40.7436637878418f * h);
            view->mVelocity.x =
                nw4r::math::SinFIdx(40.7436637878418f * h);
            view->mVelocity.y = 0.0f;
        }
        s16 t = (s16)(view->field_0x198 + 1);
        view->field_0x198 = t;
        view->field_0x17C |= 0x08000000;
        if (t > 0x12C) {
            view->field_0x198 = 0x12C;
        }
        cf::CFunc8008B580Obj* obj = (cf::CFunc8008B580Obj*)(
            self->mpDataPtr->mPosObj
                ? (u8*)self->mpDataPtr->mPosObj - 0x3E9C
                : 0);
        cf::CActorParam* actor = (cf::CActorParam*)obj;
        cf::CFunc8008A2C8F60* f60 =
            (cf::CFunc8008A2C8F60*)obj->field_3F60;
        if (actor->CActorParam_isBattleLocked() != 0 && actor->CActorParam_getHp() <= 0.0f) {
            if (f60 != 0 && (self->field_0x180 & 0x8u) != 0) {
                view->field_0x17C &= ~0x8000u;
                setSnapFlags(f60, 0, 1, 0.0f);
                reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_setMoveBusyState(0);
            }
            return;
        }
        int skipMark = 0;
        if (f60 != 0) {
            int actorStateOk = 1;
            u32 w = ((cf::CFunc8008B580Word*)obj->field_04->getStateData())->field_0;
            if (testActorStatus(obj, &w, 0xA) == 0) {
                u32 w2 = ((cf::CFunc8008B580Word*)obj->field_04->getStateData())->field_0;
                if (testActorStatus(obj, &w2, 0x9) == 0) {
                    actorStateOk = 0;
                }
            }
            CtrlMoveEne_CheckActorState(self, obj, 1, actorStateOk);
            u32 f180 = self->field_0x180;
            if ((f180 & 0x1C000000u) != 0) {
                if ((f180 & 0x8u) != 0) {
                    view->field_0x17C &= ~0x8000u;
                    u32 w3 = ((cf::CFunc8008B580Word*)obj->field_04->getStateData())->field_0;
                    if (testActorStatus(obj, &w3, 0x1C) != 0) {
                        setSnapFlags(f60, 0, 1, 0.0f);
                        reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_setMoveBusyState(0);
                    } else if ((view->field_0x17C & 0x800000u) != 0) {
                        setSnapFlags(f60, 0, 1, 0.0f);
                        reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_setMoveBusyState(0);
                    } else {
                        // Approach: resolve the action source and probe.
                        reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_setMoveBusyState(1);
                        // +0x4C on Move subobject is CObjectParam::UVF5 (Fv id getter).
                        void* src = (void*)findObjectById__Fi(
                            reinterpret_cast<cf::CObjectParam*>(A2C8Sub(obj))
                                ->CObjectParam_getSelfObjectId());
                        cf::CFunc8008B580Obj* owner =
                            (cf::CFunc8008B580Obj*)MapFx_ResolveOwner(src);
                        if (owner != 0) {
                            ml::CVec3* p =
                                reinterpret_cast<cf::CfObject*>(&owner->mSub2)->CfObject_getPosVector();
                            f32 f31 = 1.5f + p->y;
                            u16 d74 =
                                ((cf::CFunc8008E760Data*)self->mpDataPtr)
                                    ->field_74;
                            int usePosY = 0;
                            if ((d74 & 1u) != 0) {
                                cf::CFunc8008A2C8F60* f3 =
                                    (cf::CFunc8008A2C8F60*)
                                        owner->field_3F60;
                                if (f3 != 0) {
                                    if ((f3->field_4EC & 0x2u) != 0) {
                                        f31 = 3.0f +
                                              reinterpret_cast<cf::CfObject*>(&owner->mSub2)->CfObject_getPosVector()
                                                  ->y;
                                    } else if ((f3->field_C & 0x2u) == 0) {
                                        usePosY = 1;
                                    }
                                }
                                view->field_0x164 = f31;
                                view->field_0x192 = 0x3C;
                            } else {
                                // Collision height-band scan.
                                ml::CVec3* pa =
                                    reinterpret_cast<cf::CfObject*>(&owner->mSub2)->CfObject_getPosVector();
                                ml::CVec3* pb =
                                    reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_getPosVector();
                                f32 f28 = 3.0f + pb->y;
                                s16 t192 = (s16)(view->field_0x192 - 1);
                                view->field_0x192 = t192;
                                if (t192 > 0) {
                                    f31 = view->field_0x164;
                                } else {
                                    ml::CVec3 vec(0.0f,
                                                 3.0f,
                                                 0.0f);
                                    ml::CVec3 probe =
                                        *reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_getPosVector() +
                                        vec;
                                    typedef int (*BE398GroundProbe)(
                                        void*, u32, u32, u32, f32, f32);
                                    if (((BE398GroundProbe)ScnRes_VertRayForward_E398)(  // DEBT(callcast): C symbol; retail callers use several incompatible arities / GPR-vs-FPR arg views
                                            &probe, 0x4A11, 0, 1,
                                            -12.0f,
                                            0.707099974155426f) != 0) {
                                        f32 f30 = pb->y - 20.0f;
                                        int probeHit = 0;
                                        for (int i = 0;
                                             i < ScnRes_GetEntryCount_E4AC(); i++) {
                                            if (((ml::CVec3*)ScnRes_GetEntryHead2_E520(
                                                     i))
                                                    ->y <
                                                0.0f) {
                                                continue;
                                            }
                                            ml::CVec3* c =
                                                (ml::CVec3*)ScnRes_GetEntryPtr_E50C(i);
                                            f32 py = reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_getPosVector()
                                                         ->y;
                                            if (c->y > py &&
                                                c->y < f28) {
                                                f28 = c->y;
                                            }
                                        }
                                        for (int i = 0;
                                             i < ScnRes_GetEntryCount_E4AC(); i++) {
                                            if (((ml::CVec3*)ScnRes_GetEntryHead2_E520(
                                                     i))
                                                    ->y <=
                                                0.0f) {
                                                continue;
                                            }
                                            f32 cy =
                                                ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))
                                                    ->y;
                                            if (cy > f30 && cy < f28) {
                                                probeHit = 1;
                                                f30 = cy;
                                            }
                                        }
                                        if (probeHit != 0) {
                                            view->field_0x164 =
                                                1.0f + f30;
                                        } else {
                                            view->field_0x164 = f31;
                                        }
                                    } else {
                                        view->field_0x164 = f31;
                                    }
                                    view->field_0x192 = 0x3C;
                                }
                            }
                            if (actorStateOk != 0) usePosY = 1;
                            if (usePosY != 0) {
                                f31 = reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_getPosVector()
                                          ->y;
                            }
                            setSnapFlags(f60, 1, 0, f31);
                        }
                        writeMoveSlotFloat((void*)self, 20.0f);
                    }
                }
            }
        a2c8_b2c4:
            u32 f180b = self->field_0x180;
            if ((f180b & 0x08000000u) != 0) {
                f60->field_C |= 0x2000;
            } else if ((f180b & 0x04000000u) != 0) {
                f60->field_C |= 0x4000;
            }
            if ((self->field_0x180 & 0x40u) != 0) {
                f60->field_4EC |= 4;
            }
            // Heading / pursuit gates.
            f32 f29 = reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_getMoveSpeedRate();
            f32 f31 = Scn_GetFrameDelta(gmScene) * f29;
            int resetTimer = 0;
            if (actorStateOk != 0) {
                obj->field_4550 |= 0x200;
                cf::CActorParam_UnkStruct1* sub2 =
                    (cf::CActorParam_UnkStruct1*)actor->CActorParam_getMoveRecord();
                if (sub2 != 0) {
                    cf::CActorParam_UnkStruct2* w50 = sub2->unk50;
                    if (w50 != 0) {
                        u16 w = w50->field_3C;
                        resetTimer = (w == 1 || w == 2) ? 1 : 0;
                    }
                }
            } else {
                obj->field_4550 &= ~0x200u;
            }
            if ((view->field_0x17C & 0x02000000u) != 0) {
                f32 f1;
                if ((f60->field_4EC & 1u) != 0) {
                    view->field_0x19C = 0.0f;
                    f1 = 0.699999988079071f;
                } else {
                    f1 = view->field_0x19C + f31;
                    view->field_0x19C = f1;
                    if (f1 >= 90.0f) {
                        if (f1 >= 150.0f) {
                            view->field_0x17C &= 0xFC7FFFFF;
                            view->field_0x19C = 0.0f;
                        }
                        f1 = view->field_0x170;
                    } else {
                        f1 = 0.699999988079071f;
                    }
                }
                view->field_0x174 =
                    0.10000000149011612f * (f1 - view->field_0x174) +
                    view->field_0x174;
            } else {
                view->field_0x174 =
                    0.10000000149011612f *
                        (view->field_0x170 - view->field_0x174) +
                    view->field_0x174;
                if (actorStateOk != 0) {
                    view->field_0x19C = 0.0f;
                    ml::CVec3* pp =
                        reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_getPosVector();
                    view->mVec138.x = *(u32*)&pp->x;
                    view->mVec138.y = *(u32*)&pp->y;
                    view->mVec138.z = *(u32*)&pp->z;
                } else if ((f60->field_4EC & 1u) != 0) {
                    ml::CVec3* pp =
                        reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_getPosVector();
                    ml::CVec3* me =
                        self->mpDataPtr->mPosObj
                            ? (ml::CVec3*)0
                            : (ml::CVec3*)0;
                    (void)me;
                    f32 dx = *(f32*)&view->mVec138.x - pp->x;
                    f32 dz = *(f32*)&view->mVec138.z - pp->z;
                    f32 d2 = dx * dx + dz * dz;
                    if (d2 <= 4.0f) {
                        f32 f1 = view->field_0x19C + f31;
                        view->field_0x19C = f1;
                        if (f1 > 60.0f) {
                            view->field_0x19C = 60.0f;
                            view->field_0x17C |= 0x02000000;
                        }
                    } else {
                        view->mVec138.x = *(u32*)&pp->x;
                        view->mVec138.y = *(u32*)&pp->y;
                        view->mVec138.z = *(u32*)&pp->z;
                        view->field_0x19C = 0.0f;
                    }
                } else {
                    f32 f1 = view->field_0x19C - f31;
                    view->field_0x19C = f1;
                    if (f1 < 0.0f) {
                        view->field_0x19C = 0.0f;
                    }
                }
            }
            view->mFloatParam2 = 0.10000000149011612f;
            if ((self->field_0x180 & 0x2u) != 0) {
                view->field_0x17C &= 0xF9FFFFFF;
                return;
            }
            if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x400) != 0) return;
            cf::CFunc8008A2C8BMan* bm = (cf::CFunc8008A2C8BMan*)
                cf::CBattleManager::getInstance();
            u8 b1aa = bm->field_1AA;
            if (b1aa >= 1 && b1aa <= 0x18) return;
            // Battle-state / damage gate.
            f32 f29b = reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_getMoveSpeedRate();
            f32 f28 = Scn_GetFrameDelta(gmScene) * f29b;
            if (f28 == 0.0f) {
                f28 = 1.0f;
            }
            int r0 = 0;
            u32 f4ec = f60->field_4EC;
            if ((f4ec & 0x100u) != 0 && (f4ec & 0x40000u) != 0) {
                f32 hp = actor->CActorParam_getHp();
                actor->CActorParam_addHp(-hp);
                r0 = 1;
            } else if ((f4ec & 0x100000u) != 0) {
                view->field_0x17C |= 0x40000000;
                view->field_0x178 = 0.0f;
                if (((cf::CFunc8008B580F60*)f60)->field_532 >= 100) {
                    f32 hp = actor->CActorParam_getHp();
                    actor->CActorParam_addHp(-hp);
                }
                r0 = 1;
            } else {
                r0 = (f4ec & 0x40000u) != 0 ? 1 : 0;
            }
            if (r0 != 0) return;
            int commitMove = 1;
            if ((view->field_0x17C & 0x04000000u) != 0) {
                view->field_0x17C &= 0xFC7FFFFF;
                commitMove = 0;
                skipMark = 1;
            } else if ((f60->field_4EC & 0x100u) == 0 ||
                       (obj->field_3374 & 0x100000u) != 0) {
                if ((view->field_0x17C & 0x4u) != 0) {
                    void* b89 = lookupCA0ById(obj->field_45C0);
                    if (b89 != 0 && CPartsChange_ResolveLinkedObj() != 0) {
                        cf::CFunc8008B580Obj* ro =
                            (cf::CFunc8008B580Obj*)CPartsChange_ResolveLinkedObj();
                        if (ro->field_3F60 != 0) {
                            // mSub2 = Move at +0x3E9C; +0x110 = CfObject::UVF48 -> void*.
                            cf::CFunc80091864Target* tgt =
                                static_cast<cf::CFunc80091864Target*>(
                                    reinterpret_cast<cf::CfObject*>(&ro->mSub2)
                                        ->CfObject_getCurrentTarget());
                            if (tgt != 0 &&
                                (tgt->field_200 & 0x08000000u) != 0) {
                                view->field_0x196 = 0;
                                int r0b = 0;
                                if ((self->field_0x180 & 0x40u) != 0) {
                                    if (f60->field_4F8 > 0.0f) {
                                        r0b = 1;
                                    } else {
                                        CopyVecWords(view->mVec144, view->field_0x00);
                                        *(u32*)&view->mVec144.y =
                                            reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_getPosVector()
                                                    ->y;
                                        r0b = 0;
                                    }
                                } else if ((self->field_0x180 & 0x8u) !=
                                           0) {
                                    r0b = 1;
                                } else if ((f60->field_4EC & 0x2u) == 0) {
                                    r0b = 1;
                                } else {
                                    CopyVecWords(view->mVec144, view->field_0x00);
                                    r0b = 0;
                                }
                                if (r0b != 0) return;
                                commitMove = 0;
                            } else {
                                s16 t = (s16)(view->field_0x196 + 1);
                                view->field_0x196 = t;
                                if (t >= 0x1E) commitMove = 0;
                            }
                        }
                    }
                }
                if ((view->field_0x17C & 0x40000000u) != 0) {
                    f32 f1 = view->field_0x178 + f28;
                    view->field_0x178 = f1;
                    if (f1 >= 90.0f) {
                        if (f1 <= 900.0f) {
                            view->field_0x178 = 0.0f;
                            view->field_0x17C &= 0xBFFFFFFF;
                            return;
                        }
                    } else {
                        return;
                    }
                }
                // Player proximity scan.
                void* pl = getPlayer__Q22cf13CfGameManagerFi(0);
                if (pl != 0) {
                    void* c4 = static_cast<cf::CfObjectMove*>(pl)->mTarget[0];
                    if (c4 != 0 &&
                        (*(u16*)((u8*)c4 + 0x530) & 1u) != 0) {
                        commitMove = 0;
                    }
                }
                if ((self->field_0x180 & 0x40u) != 0) {
                    if (resetTimer != 0) {
                        view->field_0x168 = 0.0f;
                    } else {
                        cf::CFunc8008B580Obj* obj2 =
                            (cf::CFunc8008B580Obj*)(
                                self->mpDataPtr->mPosObj
                                    ? (u8*)self->mpDataPtr->mPosObj -
                                          0x3E9C
                                    : 0);
                        if (((cf::CBattleState*)((u8*)obj2 + 8))->CBattleState_isStatusActive(6) != 0 ||
                            ((cf::CBattleState*)((u8*)obj2 + 8))->CBattleState_isStatusActive(7) != 0 ||
                            ((cf::CBattleState*)((u8*)obj2 + 8))->CBattleState_isStatusActive(0xC) != 0) {
                            resetTimer = 1;
                        }
                        if (resetTimer == 0) {
                            f32 f1 = view->field_0x168 + f28;
                            view->field_0x168 = f1;
                            if (f1 >= 600.0f) {
                                CopyVecWords(view->mVec144, view->field_0x00);
                                *(u32*)&view->mVec144.y =
                                    reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_getPosVector()
                                            ->y;
                                commitMove = 0;
                            }
                        }
                    }
                } else {
                    if (resetTimer == 0 &&
                        (((cf::CFunc8008E760Data*)self->mpDataPtr)
                             ->field_74 &
                         0x20u) != 0) {
                        f32 f1 = view->field_0x168 + f28;
                        view->field_0x168 = f1;
                        if (f1 >= 900.0f) commitMove = 0;
                    } else {
                        view->field_0x168 = 0.0f;
                    }
                }
            }
            if (getUnk80664658()->mFlags & 0x10000u) {
                commitMove = 0;
            }
            if (commitMove != 0) {
                // Commit the +0x144 target / proximity decision.
                ml::CVec3* pos =
                    reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_getPosVector();
                f32 dx = *(f32*)&view->mVec144.x - pos->x;
                f32 dz = *(f32*)&view->mVec144.z - pos->z;
                f32 d2 = dx * dx + dz * dz;
                f32 th;
                int sel;
                if ((view->field_0x17C & 0x800u) != 0) {
                    if ((view->field_0x17C & 0x10u) != 0) {
                        th = 10000.0f;
                        sel = 1;
                    } else {
                        th = 2500.0f;
                        sel = 0;
                    }
                } else {
                    if ((view->field_0x17C & 0x10u) != 0) {
                        th = 57600.0f;
                        sel = 1;
                    } else {
                        sel = 0;
                        th = view->field_0x16C;
                    }
                }
                if ((self->field_0x180 & 0x4u) != 0 || d2 >= th) {
                    commitMove = 0;
                    if (sel != 1) {
                        if ((self->field_0x180 & 0x100u) != 0) {
                            sel = 2;
                        }
                        if ((self->field_0x180 & 0x400u) != 0) {
                            f28 = view->field_0x16C;
                        } else {
                            f28 = cf::lbl_eu_804FB9C8[sel];
                        }
                        f32 f29z = 0.0f;
                        for (int i = 0; i < 3; i++) {
                            void* p =
                                getPlayer__Q22cf13CfGameManagerFi(i);
                            if (p == 0) continue;
                            cf::CFunc8008B580Obj* pobj =
                                (cf::CFunc8008B580Obj*)((u8*)p - 0x3E9C);
                            if (((cf::CActorParam*)pobj)->CActorParam_getHp() <= f29z) continue;
                            ml::CVec3* pa =
                                reinterpret_cast<cf::CfObject*>(&pobj->mSub2)->CfObject_getPosVector();
                            ml::CVec3* pb =
                                reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_getPosVector();
                            f32 pdx = pa->x - pb->x;
                            f32 pdz = pa->z - pb->z;
                            if (pdx * pdx + pdz * pdz < f28) {
                                commitMove = 1;
                                break;
                            }
                        }
                        if (commitMove == 0) {
                            f32 f30 = cf::lbl_eu_804FB9C8[0];
                            f32 f31b = cf::lbl_eu_804FB9C8[1];
                            int timerActive = 0;
                            for (int i = 1; i < 3; i++) {
                                void* p =
                                    getPlayer__Q22cf13CfGameManagerFi(i);
                                if (p == 0) continue;
                                cf::CFunc8008B580Obj* pobj =
                                    (cf::CFunc8008B580Obj*)((u8*)p -
                                                            0x3E9C);
                                if (((cf::CActorParam*)pobj)->CActorParam_getHp() <= 0.0f) {
                                    continue;
                                }
                                ml::CVec3* pa =
                                    reinterpret_cast<cf::CfObject*>(&pobj->mSub2)->CfObject_getPosVector();
                                ml::CVec3* pb =
                                    reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_getPosVector();
                                f32 pdx = pa->x - pb->x;
                                f32 pdz = pa->z - pb->z;
                                f32 pd2 = pdx * pdx + pdz * pdz;
                                if (pd2 < f30) {
                                    commitMove = 1;
                                    timerActive = 0;
                                    break;
                                }
                                if (pd2 < f31b) commitMove = 1;
                            }
                            if (timerActive != 0) {
                                view->field_0x190 =
                                    view->field_0x190 + 1;
                                if (view->field_0x190 >= 0x1C2) {
                                    commitMove = 0;
                                }
                            } else {
                                view->field_0x190 = 0;
                            }
                        }
                    }
                }
            }
            if (commitMove != 0) {
                int r0b = 0;
                if ((self->field_0x180 & 0x40u) != 0) {
                    if (f60->field_4F8 > 0.0f) {
                        r0b = 1;
                    } else {
                        CopyVecWords(view->mVec144, view->field_0x00);
                        *(u32*)&view->mVec144.y =
                            reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_getPosVector()
                                    ->y;
                        r0b = 0;
                    }
                } else if ((self->field_0x180 & 0x8u) != 0) {
                    r0b = 1;
                } else if ((f60->field_4EC & 0x2u) == 0) {
                    r0b = 1;
                } else {
                    CopyVecWords(view->mVec144, view->field_0x00);
                    r0b = 0;
                }
                if (r0b != 0) return;
            }
            if (skipMark == 0 && (view->field_0x17C & 0x4u) != 0) {
                // Mark the party targets with the +0x08000000 flag.
                void* b89 = lookupCA0ById(obj->field_45C0);
                if (b89 != 0) {
                    s16 cnt = *(s16*)((u8*)b89 + 0xA2);
                    for (int i = 0; i < cnt; i++) {
                        void* cand = (void*)CPartsChange_GetEnemySlotAt(b89, i);
                        if (cand != 0) {
                            cf::CFunc8008B580Obj* ro =
                                (cf::CFunc8008B580Obj*)cand;
                            cf::CFunc80091864Target* tgt =
                                static_cast<cf::CFunc80091864Target*>(
                                    reinterpret_cast<cf::CfObject*>(&ro->mSub2)
                                        ->CfObject_getCurrentTarget());
                            if (tgt != 0) {
                                u32 w = tgt->field_200;
                                if ((w & 0x08000000u) != 0) {
                                    tgt->field_200 = w | 0x40000000;
                                }
                            }
                        }
                    }
                }
            }
            CtrlMoveEne_ResetMoveState(self, (cf::CFunc8008D444Obj*)obj, 1);
            if (f60 != 0) {
                u32 w = ((cf::CFunc8008B580Word*)obj->field_04->getStateData())->field_0;
                if (testActorStatus(obj, &w, 0x10) != 0 ||
                    testActorStatus(obj, &w, 0xA) != 0 ||
                    testActorStatus(obj, &w, 0x9) != 0) {
                    CfObjectMove_setAnimModeArgs((u8*)(&obj->mSub2), 0x31, 0, -1, 1);
                }
            }
            void* bm2 = cf::CBattleManager::getInstance();
            unregisterBattleActor(bm2, obj);
            return;
        }
        return;
    }
    if ((view->field_0x17C & 0x4000u) != 0) {
        view->field_0x17C &= ~0x6000u;
        cf::CFunc8008B580Obj* obj2 = (cf::CFunc8008B580Obj*)(
            self->mpDataPtr->mPosObj
                ? (u8*)self->mpDataPtr->mPosObj - 0x3E9C
                : 0);
        // +0x0C on Move = CObjectState::UVF2(mask).
        if (reinterpret_cast<cf::CObjectState*>(&obj2->mSub2)
                ->checkStateFlags(0x200) == 0) {
            obj2->field_3374 &= 0xFBFFFFFF;
            view->field_0x17C &= 0xEFFFFFFF;
        }
    }
}


void* cf::CActorParam::CActorParam_getMoveRecord() { return (void*)&this->unk3298; }

extern "C" void CtrlMoveEne_UpdateBattleMove(cf::CtrlMoveEne* self) {
    cf::CtrlMoveEne* v = self;
    moveBaseSyncVel((cf::CCtrlMoveBase*)self);
    u32 flags = self->field_0x17C & 0x7F613E7Fu;
    self->field_0x17C = flags;
    if ((flags & 0x1000u) != 0) return;
    if ((flags & 0x08000000u) == 0) {
        // Face the +0xCC heading: velocity = {sin, 0, cos} of the scaled index.
        f32 cz = nw4r::math::CosFIdx(
            40.7436637878418f * self->mpDataPtr->mPosObj->CfObject_getMoveHeadAngle());
        v->mVelocity.x = nw4r::math::SinFIdx(
            40.7436637878418f * self->mpDataPtr->mPosObj->CfObject_getMoveHeadAngle());
        v->mVelocity.y = 0.0f;
        v->mVelocity.z = cz;
    }
    s16 t = self->field_0x198;
    u32 f17c = self->field_0x17C | 0x08000000u;
    self->field_0x198 = t + 1;
    self->field_0x17C = f17c;
    if (self->field_0x198 > 300) {
        self->field_0x198 = 300;
    }
    cf::CfObj3F60View* f60;
    cf::CFunc8008B580Obj* obj =
        (cf::CFunc8008B580Obj*)self->mpDataPtr->mPosObj;
    if (obj != 0) {
        obj = (cf::CFunc8008B580Obj*)((u8*)obj - 0x3E9C);
    }
    cf::CActorParam* actor = (cf::CActorParam*)obj;
    f60 = obj->field_3F60;
    if (actor->CActorParam_isBattleLocked() != 0 && actor->CActorParam_getHp() <= 0.0f) {
        if (f60 == 0) return;
        if ((self->field_0x180 & 0x8u) == 0) return;
        self->field_0x17C &= ~0x10000u;
        setSnapFlags(f60, 0, 1, 0.0f);
        ((cf::CfObject*)&obj->mSub2)->CfObject_setMoveBusyState(0);
        return;
    }
    if (f60 == 0) return;
    CtrlMoveEne_CheckActorState(self, obj, 1, 0);
    if ((self->field_0x180 & 0x38u) != 0) {
        if ((self->field_0x180 & 0x8u) != 0) {
            // Death/forced-stop states: clear the +0x10000 move flag, then
            // check the bdat action columns 0x1C / 0x805 / 0x18 (each with a
            // fresh state word); on a hit kill the enemy via the flag object
            // and the sub-object's +0x150 slot.
            self->field_0x17C &= ~0x10000u;
            u32 w1 = ((cf::CFunc8008B580Word*)obj->field_04->getStateData())->field_0;
            if (testActorStatus(obj, &w1, 0x1C) != 0) {
                setSnapFlags(f60, 0, 1, 0.0f);
                ((cf::CfObject*)&obj->mSub2)->CfObject_setMoveBusyState(0);
            } else {
                u32 w2 = ((cf::CFunc8008B580Word*)obj->field_04->getStateData())->field_0;
                u32 w3;
                if (testActorStatus(obj, &w2, 0x805) != 0 ||
                    (w3 = ((cf::CFunc8008B580Word*)obj->field_04->getStateData())->field_0,
                     testActorStatus(obj, &w3, 0x18)) != 0) {
                    setSnapFlags(f60, 0, 1, 0.0f);
                    ((cf::CfObject*)&obj->mSub2)->CfObject_setMoveBusyState(0);
                }
            }
        }
        // Mirror the +0x10 / +0x20 flags into the battle sub-object.
        if ((self->field_0x180 & 0x10u) != 0) {
            f60->field_C |= 0x2000;
        } else if ((self->field_0x180 & 0x20u) != 0) {
            f60->field_C |= 0x4000;
        }
    }
    u32 f4ec = f60->field_4EC;
    if ((f4ec & 0x80u) != 0 && (f4ec & 0x40000u) != 0) {
        // Poison-style drain: subtract the full HP.
        actor->CActorParam_addHp(-actor->CActorParam_getHp());
    } else if ((f4ec & 0x100000u) != 0) {
        self->field_0x178 = 0.0f;
        self->field_0x17C |= 0x40000000u;
        if (((cf::CFunc8008B580F60*)f60)->field_532 >= 100) {
            actor->CActorParam_addHp(-actor->CActorParam_getHp());
        }
    }
    obj->field_4550 &= ~0x200u;
    self->mFloatParam2 = 0.10000000149011612f;
}

// Trampoline: CtrlMoveEne_ForwardBaseRefresh forwards to the base refresh helper (retail
// references the unmangled C-ABI name, hence the extern "C" decl).
struct CCtrlMoveNpc;
extern "C" void moveBaseUnlink(void* self);
extern "C" void CtrlMoveEne_ForwardBaseRefresh(CCtrlMoveNpc* self) { moveBaseUnlink(self); }

// Flag-guarded set of the +0x8000 flag bit and the +0x15C actor id; returns
// 0 when the +0x2 bit is set (1 otherwise).
extern "C" int CtrlMoveEne_TryLatchTargetActor(cf::CtrlMoveEne* self, int arg) {
    u32 flags = self->field_0x17C;
    if (flags & 0x2u) {
        self->field_0x17C = flags | 0x8000u;
        self->field_0x15C = arg;
        return 0;
    }
    return 1;
}

// Sets the +0x04000000 flag bit when the +0x08000000 bit is already set.
extern "C" void CtrlMoveEne_MarkActiveSteady(cf::CtrlMoveEne* self) {
    if (self->field_0x17C & 0x08000000u) {
        self->field_0x17C |= 0x04000000u;
    }
}

// Clears the +0x4000 flag bit and resolves the +0x15C actor id; returns 1
// only when the id resolves to a live action source.
extern "C" int CtrlMoveEne_ConsumeTargetResolve(cf::CtrlMoveEne* self) {
    u32 flags = self->field_0x17C;
    if (flags & 0x4000u) {
        self->field_0x17C = flags & ~0x4000u;
        if (findObjectById(self->field_0x15C) != 0) {
            return 1;
        }
    }
    return 0;
}

// Enemy approach probe (retail CtrlMoveEne_ProbeApproachPoint): picks a candidate point around
// `other` at a random walk distance interpolated between f2 and f1 (or along
// the move sub's +0xCC heading when arg is set), and accepts it only when the
// XZ distance to the move sub stays at/above (lbl_80666610 * f1). With the
// +0x8 flag it adopts the point and returns the normalized direction to the
// move sub; otherwise it runs a ground probe and a height-band scan to pick
// the fall height, gates on the +0x40 flag and the target's +0x508 height,
// then re-probes before committing.
// noinline keeps CtrlMoveEne_UpdateFleeWander's call site an opaque bl (retail has one): with
// a visible body -ipa file would transform the `!= 0` test at the call site.
int CtrlMoveEne_ProbeApproachPoint(cf::CtrlMoveEne* self,
                                       ml::CVec3* out,
                                       cf::CtrlMoveEne* other, f32 f1,
                                       f32 f2, int arg) {
    cf::CfObjectMove* sub =
        static_cast<cf::CfObjectMove*>(self->mpDataPtr->mPosObj);
    // Random walk distance interpolated between f2 and f1.
    f32 dist = f2 + f1 * (0.005f * (f32)ml::math::mtRand(0xC9));
    // Heading index: the move sub's own heading, or a random half-turn.
    f32 ang;
    if (arg != 0) {
        ang = ((cf::CfObject*)sub)->CfObject_getMoveHeadAngle();
    } else {
        ang = (f32)ml::math::mtRand(0x168) * ml::deg2rad;
    }
    // Candidate point around `other` at angle ang, radius dist.
    ml::CVec3 pos;
    pos.x = dist * nw4r::math::SinFIdx(40.7436637878418f * ang) +
            ((ml::CVec3*)other)->x;
    pos.y = ((ml::CVec3*)other)->y;
    pos.z = dist * nw4r::math::CosFIdx(40.7436637878418f * ang) +
            ((ml::CVec3*)other)->z;
    // Reject points inside the keep-away radius around the move sub.
    ml::CVec3 diff;
    nw4r::math::VEC3Sub(diff, pos, *((cf::CfObject*)sub)->CfObject_getPosVector());
    f32 th = 0.30000001192092896f * f1;
    if (diff.x * diff.x + diff.z * diff.z >= th * th) {
        cf::CtrlMoveEne* v = self;
        if ((self->field_0x180 & 0x8u) != 0) {
            // Adopt the point; return the normalized direction to the sub.
            v->mPosition = pos;
            self->field_0x17C |= 0x20;
            *out = v->mPosition - *((cf::CfObject*)sub)->CfObject_getPosVector();
            if (out->x == 0.0f && out->y == 0.0f &&
                out->z == 0.0f) {
                return 1;
            }
            if (out->x * out->x + out->y * out->y + out->z * out->z ==
                0.0f) {
                *out = ml::CVec3::zero;
            } else {
                PSVECNormalize(*out, *out);
            }
            return 1;
        }
        // Ground probe at the candidate point.
        pos.y += 10.0f;
        typedef int (*BE398GroundProbe2)(void*, u32, u32, u32, f32, f32);
        if (((BE398GroundProbe2)ScnRes_VertRayForward_E398)(&pos, 0x4a11, 0, 1,  // DEBT(callcast): C symbol; retail callers use several incompatible arities / GPR-vs-FPR arg views
                                               -20.0f,
                                               0.707099974155426f) == 0) {
            return 0;
        }
        // Height-band scan over the collision-list objects near the candidate.
        f32 lo = ((ml::CVec3*)other)->y - 100.0f;
        f32 hi = 100.0f + ((ml::CVec3*)other)->y;
        int found = 0;
        int any = 0;
        f32 best = 10000.0f;
        int sel;
        u32 i;
        for (i = 0; i < (u32)ScnRes_GetEntryCount_E4AC(); i++) {
            if (((ml::CVec3*)ScnRes_GetEntryHead2_E520(i))->y >= 0.0f) {
                any = 1;
                if (ScnRes_EntryFlagThunk_E5A4(0x40000, (int)i) != 0) {
                    if (hi >= ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y) {
                        sel = (int)i;
                        found = 1;
                        hi = ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y;
                    }
                } else {
                    f32 y = ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y;
                    f32 d = ml::math::abs(y - ((ml::CVec3*)other)->y);
                    if (best >= d) {
                        best = d;
                        lo = ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y;
                    }
                }
            }
        }
        if (found && hi >= lo) {
            f32 low = hi - 100.0f;
            for (int j = 0; j < ScnRes_GetEntryCount_E4AC(); j++) {
                if (sel != j && hi > ((ml::CVec3*)ScnRes_GetEntryPtr_E50C((u32)j))->y
                    && low < ((ml::CVec3*)ScnRes_GetEntryPtr_E50C((u32)j))->y) {
                    low = ((ml::CVec3*)ScnRes_GetEntryPtr_E50C((u32)j))->y;
                }
            }
            f32 span = hi - low;
            f32 lim = 0.30000001192092896f;
            if ((self->field_0x180 & 0x40u) != 0) {
                if (sub->mTarget[0] != 0) {
                    lim = 0.5f *
                          ((cf::CFunc8008B9C0Target*)sub->mTarget[0])->field_0x508;
                }
                if (span <= lim) return 0;
            } else {
                if (sub->mTarget[0] != 0) {
                    lim = 1.5f *
                          ((cf::CFunc8008B9C0Target*)sub->mTarget[0])->field_0x508;
                }
                if (span > lim) return 0;
            }
        } else {
            if ((self->field_0x180 & 0x40u) != 0) return 0;
        }
        if (any) {
            pos.y = lo;
            if (moveBaseQuery((cf::CCtrlMoveBase*)self, &pos) != 0) {
                if (moveBaseUpdate(self, out, &pos, 0, 0) != 0) {
                    v->mPosition = pos;
                    self->field_0x17C |= 0x20;
                    return 1;
                }
            }
        }
    }
    return 0;
}

// Enemy move-controller actor-state check (retail CtrlMoveEne_CheckActorState):
// latches the +0x170/+0x174 speed scale from the actor's speed class once,
// and (when `active`) re-resolves the linked party position, evaluates the
// actor-status words and the ground probe ahead of the heading, then mirrors
// the result into the +0x3F60 flag object and the +0x455A motion id.
void CtrlMoveEne_CheckActorState(
    cf::CtrlMoveEne* self, void* objRaw, int active, u32 keep) {
    cf::CFunc8008B580Obj* obj = (cf::CFunc8008B580Obj*)objRaw;
    int level = (int)(2.0f * obj->field_44D8);
    if (level > 19) {
        level = 19;
    }
    int keepFlag = (keep == 0);
    cf::CFunc8008A2C8F60* f60 = (cf::CFunc8008A2C8F60*)obj->field_3F60;
    int mode = 10;
    int canMove = 1;
    int locked = 0;
    if ((self->field_0x17C & 0x01000000u) == 0) {
        self->field_0x17C |= 0x01000000;
        s32 speedClass = obj->field_15E4;
        if (1 <= speedClass && speedClass <= 6) {
            static f32 sSpeedClassScale[] = {0.7f, 0.7f, 0.7f, 2.0f, 4.5f, 4.5f};
            self->field_0x170 = sSpeedClassScale[speedClass - 1];
        } else {
            self->field_0x170 = 0.7f;
        }
        self->field_0x174 = self->field_0x170;
    }
    if (active != 0) {
        if ((self->field_0x180 & 0x80u) != 0) {
            self->field_0x17C |= 0x800;
        }
        if ((self->field_0x17C & 0x200u) != 0) {
            int done = 1;
            void* b89 = lookupCA0ById(obj->field_45C0);
            if (b89 != 0) {
                cf::CFunc8008B580Obj* player =
                    (cf::CFunc8008B580Obj*)CPartsChange_ResolveLinkedObj();
                if (player != 0) {
                    if (player->field_3F60 != 0 && f60 != 0) {
                        u16 esc = obj->field_45C4;
                        if (esc == 0) esc = 1;
                        f32 f31 = ((cf::CFunc8008E760B89*)b89)->field_8C;
                        u32 seedOrCount = obj->field_45C6;
                        if (esc == 1) {
                            seedOrCount = self->field_0x5C;
                        } else {
                            f31 += obj->field_44D8;
                        }
                        ml::CVec3 pos = *reinterpret_cast<cf::CfObject*>(&player->mSub2)->CfObject_getPosVector();
                        f32 head = reinterpret_cast<cf::CfObjectActor*>(player)
                                       ->CfObject_getMoveHeadAngle();
                        ml::CVec3 target;
                        cf::CFunc8008E760PartyInfo info;
                        InitRecord(&info, &pos, head, esc, seedOrCount, f31,
                                   obj->field_44D8 + player->field_44D8);
                        info.field_2D = 0;
                        CPartsChange_ProcessPartyInfo(&info, &target);
                        self->field_0x58 &= ~4;
                        reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_setMoveTargetVec(&target);
                    } else {
                        done = 0;
                    }
                }
            }
            if (done != 0) {
                self->field_0x17C &= ~0x200u;
            }
        }
        if ((self->field_0x180 & 0x8u) != 0) {
            u32 st1;
            u32 st2;
            if (testActorStatus(obj, &(st1 = ((cf::CFunc8008B580Word*)obj->field_04->getStateData())->field_0), 0x805) != 0 ||
                testActorStatus(obj, &(st2 = ((cf::CFunc8008B580Word*)obj->field_04->getStateData())->field_0), 0x18) != 0) {
                self->field_0x17C |= 0x00800000;
                canMove = 1;
            } else {
                canMove = 0;
            }
        } else if ((f60->field_4EC & 0x2u) != 0) {
            canMove = 0;
        } else {
            u32 w = ((cf::CFunc8008B580Word*)obj->field_04->getStateData())->field_0;
            if (testActorStatus(obj, &w, 0x19) != 0) {
                self->field_0x17C &= ~0x400u;
                mode = 1;
                canMove = 0;
                locked = 1;
            }
        }
        if ((self->field_0x180 & 0x48u) == 0 && canMove != 0 &&
            self->mpDataPtr->field_0x14 >= 0.1f) {
            if ((self->field_0x17C & 0x400u) != 0) {
                if (--self->field_0x194 <= 0) {
                    self->field_0x194 = 0;
                    self->field_0x17C &= ~0x400u;
                }
                if ((f60->field_4EC & 0x40000u) == 0) {
                    keepFlag = 0;
                }
                self->mpDataPtr->field_0x14 = 0.0f;
            } else {
                f32 c = nw4r::math::CosRad(self->mpDataPtr->field_0x0C);
                f32 s = nw4r::math::SinRad(self->mpDataPtr->field_0x0C);
                int fall = 1;
                ml::CVec3 dir(s, 1.0f, c);
                ml::CVec3 probe;
                probe = *reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_getPosVector() + dir;
                if (ScnRes_VertRayForward_E398(&probe, 0x4A11, 0, 0, -8.0f,
                                               lbl_eu_8066AF20) != 0 &&
                    ((ml::CVec3*)ScnRes_GetEntryHead2_E520(0))->y > 0.0f) {
                    fall = 0;
                }
                if ((self->field_0x180 & 0x200u) != 0 && fall == 0) {
                    f32 ground = ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(0))->y;
                    if (reinterpret_cast<cf::CfObject*>(&obj->mSub2)->CfObject_getPosVector()->y - ground >= 1.1f) {
                        fall = 1;
                    }
                }
                if (fall != 0) {
                    if ((f60->field_4EC & 0x40000u) == 0) {
                        self->field_0x194 = 15;
                        keepFlag = 0;
                        self->field_0x17C |= 0x400;
                    }
                    self->mpDataPtr->field_0x14 = 0.0f;
                } else if ((self->field_0x180 & 0x100u) != 0 &&
                           ((ml::CVec3*)ScnRes_GetEntryHead2_E520(0))->y < 0.89f) {
                    self->mpDataPtr->field_0x14 = 0.0f;
                }
            }
        }
    } else if ((self->field_0x180 & 0x8u) != 0 || (f60->field_4EC & 0x2u) != 0) {
        canMove = 0;
    }
    if (canMove != 0) {
        f60->field_4EC |= 0x200;
    } else {
        f60->field_4EC &= ~0x200u;
    }
    if (keepFlag != 0) {
        f60->field_4EC |= 0x800;
    } else {
        f60->field_4EC &= ~0x800u;
    }
    f60->field_536 = mode;
    if (locked != 0) {
        f60->field_C |= 0x00800000;
    } else {
        f60->field_C &= ~0x00800000u;
    }
    f60->field_494 = self->field_0x174;
    f60->field_490 = 2.0f * self->field_0x174;
    if ((self->field_0x17C & 0x40u) != 0) {
        obj->field_455A = 0x10E;
    } else if ((self->field_0x17C & 0x4u) != 0 && (f60->field_4EC & 0x400u) == 0) {
        obj->field_455A = level + 0xD2;
    } else {
        obj->field_455A = level + 0xE6;
    }
}

// Enemy movement-controller per-frame update (retail CtrlMoveEne_TickMoveControl): recovers
// the battle object from the move data's +0x28 sub-object, stores the +0x3C
// target constant, dispatches CtrlMoveEne_ResetMoveState while the +0x198 timer is at/over
// 90 with the +0x08000000 flag set and the +0x1000 / +0x2 bits clear, clears
// the +0x40000000/+0x10000000/+0x08000000/+0x04000000/+0x400 flag bits,
// forwards the +0x1000 bit to CtrlMoveEne_CheckActorState and mirrors the +0x180 flag bits
// into the +0x3F60 sub-object.
// noinline keeps CtrlMoveEne_DispatchMoveHook's call site an opaque bl (retail has one).
void CtrlMoveEne_TickMoveControl(cf::CtrlMoveEne* self) {
    cf::CFunc8008D444Obj* obj =
        (cf::CFunc8008D444Obj*)self->mpDataPtr->mPosObj;
    if (obj != 0) obj = (cf::CFunc8008D444Obj*)((u8*)obj - 0x3E9C);
    self->mFloatParam2 = 0.10000000149011612f;
    if ((self->field_0x17C & 0x08000000u) != 0 &&
        (self->field_0x17C & 0x1000u) == 0 &&
        self->field_0x198 >= 90 && (self->field_0x180 & 0x2u) == 0) {
        CtrlMoveEne_ResetMoveState(self, obj, 0);
    }
    // Reload after the opaque call: retail re-reads +0x17C from memory.
    u32 newFlags = self->field_0x17C & ~0x5C000000u & ~0x400u;
    self->field_0x17C = newFlags;
    self->field_0x198 = 0;
    self->field_0x190 = 0;
    if (obj->field_3F60 != 0) {
        cf::CfObj3F60View* f60 = obj->field_3F60;
        CtrlMoveEne_CheckActorState(self, obj, 0, (newFlags >> 12) & 1u);
        if ((self->field_0x180 & 0x38u) != 0) {
            if ((self->field_0x180 & 0x8u) != 0) {
                if ((self->field_0x17C & 0x10000u) == 0) {
                    setSnapFlags(f60, 1, 1, self->field_0x160);
                    writeMoveSlotFloat((void*)self, 20.0f);
                } else {
                    setSnapFlags(f60, 0, 1, 0.0f);
                }
            }
            if ((self->field_0x180 & 0x10u) != 0) {
                f60->field_C |= 0x2000;
            } else if ((self->field_0x180 & 0x20u) != 0) {
                f60->field_C |= 0x4000;
            }
        }
        if ((self->field_0x180 & 0x40u) != 0) {
            f60->field_4EC |= 4;
        }
    }
}

// Enemy move-controller pursuit step (retail CtrlMoveEne_CheckPursuitStop):
// routes toward the controller position (or the +0x150 detour point while
// the +0x40000 flag is set) and writes the move direction to `out`. With the
// +0x20000 flag it probes a side-step around the obstacle and, when the
// collision walk and route accept it, latches the detour point and turns the
// move sub toward it (returns 1). Otherwise it steps the +0x18A probe timer
// and turns the move sub when the heading is off by more than pi/4.
extern "C" int CtrlMoveEne_CheckPursuitStop(cf::CtrlMoveEne* self, ml::CVec3* out, f32 dist) {
    ml::CVec3* target = &self->mPosition;
    cf::CfObject* sub = self->mpDataPtr->mPosObj;
    if ((self->field_0x17C & 0x40000u) != 0) {
        f32 dx = self->mVec150.x - sub->CfObject_getPosVector()->x;
        f32 dz = self->mVec150.z - sub->CfObject_getPosVector()->z;
        if (dx * dx + dz * dz <= 1.0f) {
            self->field_0x17C &= ~0x40000u;
        } else {
            target = &self->mVec150;
        }
    }
    int moved;
    if (moveBaseRoute(self, target, 1) != 0) {
        moveBaseChase(self, out, target);
        moved = 1;
    } else {
        moved = moveBaseUpdate(self, out, target, 1, 0);
    }
    if (moved != 0) {
    if ((self->field_0x17C & 0x20000u) != 0) {
        // Side-step probe: perpendicular to the move direction, alternating
        // sides with the timer parity and widening with the timer.
        ml::CVec3 base(sub->CfObject_getPosVector()->x,
                       0.5f + sub->CfObject_getPosVector()->y,
                       sub->CfObject_getPosVector()->z);
        f32 heading = nw4r::math::Atan2Rad(out->x, out->z) +
                      ml::halfpi * ((self->field_0x18A & 1) ? 1.0f : -1.0f);
        f32 c = nw4r::math::CosRad(heading);
        f32 s = nw4r::math::SinRad(heading);
        ml::CVec3 dir(s, 0.0f, c);
        ml::CVec3 offset = dir * (dist + (f32)(self->field_0x18A >> 1));
        ml::CVec3 dest;
        ml::CVec3::add(dest, base, offset);
        if (ColiWalkSegment(sEneColiProbe, static_cast<cf::CfObjectMove*>(sub)->_60C_region,
                            &base, &dest, 2, 1, sEneColiProbeBuffer) == 0) {
            ml::CVec3 route;
            ml::CVec3::add(route, *sub->CfObject_getPosVector(), offset);
            if (moveBaseRoute(self, &route, 1) != 0) {
                ml::CVec3 detour;
                ml::CVec3::add(detour, *sub->CfObject_getPosVector(), offset);
                self->mVec150 = detour;
                self->field_0x17C = (self->field_0x17C | 0x40000) & ~0x20000u;
                self->field_0x18A = 30;
                f32 ang = nw4r::math::Atan2Rad(dir.x, dir.z);
                cf::CfObjectMove* moveSub = static_cast<cf::CfObjectMove*>(self->mpDataPtr->mPosObj);
                ((cf::CfObject*)moveSub)->CfObject_setMoveHeadAngle(ang);
                if (moveSub->mTarget[0] != 0 && moveSub->mSubObj98 != 0 &&
                    (moveSub->mSubObj98->field_7A4 & 0x10000u) == 0) {
                    CfObjectMove_setAnimModeArgs((u8*)(moveSub), 3, 0, -1, 1);
                    ((cf::CfObject*)moveSub)->setStateBitFlag(4);
                    self->field_0x17C |= 1;
                }
                *out = dir;
                self->mVelocity = *out;
                self->mpDataPtr->field_0x14 = 0.0f;
                return 1;
            }
        }
        self->field_0x18A--;
    } else if (self->field_0x18A-- == 0) {
        if ((self->field_0x17C & 0x80000u) != 0) {
            // Stuck: sweep straight down from just above the position.
            ml::CVec3 up(0.0f, 0.5f, 0.0f);
            ml::CVec3 probe;
            ml::CVec3::add(probe, self->mPosition, up);
            if (Coli_SweepSegNodes(sEneColiProbe, static_cast<cf::CfObjectMove*>(sub)->_60C_region,
                                   &probe, 2, 1) != 0) {
                self->field_0x186 = 600;
            }
            self->field_0x18A = 15;
            self->field_0x17C &= ~0x80000u;
        } else {
            // Probe straight ahead along the move direction.
            ml::CVec3 base(sub->CfObject_getPosVector()->x,
                           0.5f + sub->CfObject_getPosVector()->y,
                           sub->CfObject_getPosVector()->z);
            ml::CVec3 offset = *out * dist;
            ml::CVec3 dest;
            ml::CVec3::add(dest, base, offset);
            if (ColiWalkSegment(sEneColiProbe, static_cast<cf::CfObjectMove*>(sub)->_60C_region,
                                &base, &dest, 2, 1, sEneColiProbeBuffer) != 0) {
                self->field_0x18A = 9;
                self->field_0x17C |= 0x20000;
            } else {
                self->field_0x18A = 15;
            }
            if (self->field_0x186 >= 100) {
                self->field_0x17C |= 0x80000;
            }
        }
    }
    f32 want = nw4r::math::Atan2Rad(out->x, out->z);
    f32 head = sub->CfObject_getMoveHeadAngle();
    if (want < 0.0f) want += ml::tau;
    if (head < 0.0f) head += ml::tau;
    if (ml::math::abs(want - head) >= ml::quarterpi) {
        cf::CfObjectMove* moveSub = static_cast<cf::CfObjectMove*>(self->mpDataPtr->mPosObj);
        ((cf::CfObject*)moveSub)->CfObject_setMoveHeadAngle(want);
        if (moveSub->mTarget[0] != 0 && moveSub->mSubObj98 != 0 &&
            (moveSub->mSubObj98->field_7A4 & 0x10000u) == 0) {
            CfObjectMove_setAnimModeArgs((u8*)(moveSub), 3, 0, -1, 1);
            ((cf::CfObject*)moveSub)->setStateBitFlag(4);
            self->field_0x17C |= 1;
        }
    }
    } else {
        self->field_0x17C &= ~0x60000u;
    }
    return 0;
}

// Enemy move-controller direction/turn helper (retail CtrlMoveEne_TrackMoveTarget): while the
// +0x40000 flag is set, re-approaches the +0x150 target point (or resets the
// +0x18A timer and clears the flag once the move sub is within reach); then
// computes the direction to the move sub into `out`. With the +0x20000 flag it
// probes the collision system at the sub position plus a heading-scaled offset
// and, on success, latches the probe point as the new target; otherwise it
// steps the timer and retries after a delay.
void CtrlMoveEne_TrackMoveTarget(cf::CtrlMoveEne* self, ml::CVec3* out, f32 f1) {
    cf::CtrlMoveEne* v = self;
    cf::CfObject* sub = self->mpDataPtr->mPosObj;
    if ((v->field_0x17C & 0x40000u) != 0) {
        f32 dx = v->mVec150.x - sub->CfObject_getPosVector()->x;
        f32 dz = v->mVec150.z - sub->CfObject_getPosVector()->z;
        if (dx * dx + dz * dz <= 1.0f) {
            v->field_0x18A = 0x3c;
            v->field_0x17C &= ~0x60000u;
        } else {
            if (moveBaseUpdate(self, out, &v->mVec150, 0, 0) != 0) {
                u16 t = v->field_0x18A;
                v->field_0x18A = t - 1;
                if (t == 0) {
                    v->field_0x18A = 0x3c;
                    v->field_0x17C &= ~0x60000u;
                    return;
                }
            }
            v->field_0x18A = 0x3c;
            v->field_0x17C &= ~0x60000u;
            return;
        }
    }
    if (moveBaseRoute(self, &v->mPosition, 1) != 0) {
        // Direction from the move sub to the controller position (fresh access
        // to the move sub, matching the retail lwz/lwz reload here).
        *out = v->mPosition -
               *self->mpDataPtr->mPosObj->CfObject_getPosVector();
        if (out->x != 0.0f || out->y != 0.0f ||
            out->z != 0.0f) {
            if (out->x * out->x + out->y * out->y + out->z * out->z ==
                0.0f) {
                *out = ml::CVec3::zero;
            } else {
                PSVECNormalize(*out, *out);
            }
        }
    } else {
        moveBaseUpdate(self, out, &v->mPosition, 0, 0);
    }
    if ((v->field_0x17C & 0x20000u) != 0) {
        // Probe the ground ahead: sub position plus a heading/rand-scaled
        // offset, gated on the +0x20000 flag and the +0x18A timer parity.
        ml::CVec3 tgt;
        tgt.x = sub->CfObject_getPosVector()->x;
        tgt.y = 0.5f + sub->CfObject_getPosVector()->y;
        tgt.z = sub->CfObject_getPosVector()->z;
        f32 ang = nw4r::math::Atan2FIdx(out->x, out->z);
        f32 f4 = 0.02454369328916073f * ang;
        f32 f5 = (v->field_0x18A & 1) ? 1.0f : -1.0f;
        f32 r = (f32)((v->field_0x18A >> 1) & 0x7FFF);
        f32 f29 = ml::halfpi * ((1.0f + r) * f5) + f4;
        // Heading direction: cosine first (survives the sine call in f30),
        // then the sine; the probe offset is the scaled direction.
        f32 cos = nw4r::math::CosFIdx(40.7436637878418f * f29);
        f32 sin = nw4r::math::SinFIdx(40.7436637878418f * f29);
        ml::CVec3 dir;
        dir.x = sin;
        dir.y = 0.0f;
        dir.z = cos;
        ml::CVec3 scaled = dir * (1.5f + f1);
        ml::CVec3 dest = tgt + scaled;
        if (ColiWalkSegment(sEneColiProbe, static_cast<cf::CfObjectMove*>(sub)->_60C_region, &tgt, &dest, 2, 1,
                          sEneColiProbeBuffer) == 0) {
            ml::CVec3 dest2 = *sub->CfObject_getPosVector() + scaled;
            if (moveBaseRoute(self, &dest2, 1) != 0) {
                v->mVec150 = *sub->CfObject_getPosVector() + scaled;
                v->field_0x17C = (v->field_0x17C | 0x40000) & ~0x20000u;
                v->field_0x18A = 0x96;
                return;
            }
        }
        u16 t = v->field_0x18A + 1;
        v->field_0x18A = t;
        if (t >= 3) {
            v->field_0x18A = 0x3c;
            v->field_0x17C &= ~0x60000u;
        }
    } else {
        u16 t = v->field_0x18A;
        v->field_0x18A = t - 1;
        if (t == 0) {
            // Timer expired: probe the ground at the sub position plus the
            // out direction scaled by f1; latch the +0x20000 flag on success.
            ml::CVec3 tgt;
            tgt.x = sub->CfObject_getPosVector()->x;
            tgt.y = 0.5f + sub->CfObject_getPosVector()->y;
            tgt.z = sub->CfObject_getPosVector()->z;
            ml::CVec3 scaled = *out * f1;
            ml::CVec3 dest = tgt + scaled;
            if (ColiWalkSegment(sEneColiProbe, static_cast<cf::CfObjectMove*>(sub)->_60C_region, &tgt, &dest,
                              2, 1, sEneColiProbeBuffer) != 0) {
                v->field_0x18A = 0;
                v->field_0x17C |= 0x20000;
            } else {
                v->field_0x18A = 0x1e;
            }
        }
    }
}

// Enemy movement-controller setup: zeroes the +0x168/+0x178/+0x19C floats and
// the +0x184/+0x190/+0x192/+0x196 halfwords, sets +0x1000 and clears the
// +0x04604810 bits of the +0x17C flags, forwards the enable flag to the battle
// object's embedded move sub-object (or sets +0x2000), then raises the
// +0x08000000 battle flag, clears +0x200 of the +0x4550 word and refreshes the
// movement data block.
void CtrlMoveEne_ResetMoveState(cf::CtrlMoveEne* self, cf::CFunc8008D444Obj* obj, int flag) {
    u32 flags = self->field_0x17C;
    self->field_0x168 = 0.0f;
    self->field_0x17C = (flags | 0x1000) & 0xB9FFB7EF;
    self->field_0x178 = 0.0f;
    self->field_0x19C = 0.0f;
    self->field_0x184 = 0;
    self->field_0x190 = 0;
    self->field_0x192 = 0;
    self->field_0x196 = 0;
    maskMoveChildFlags((maskMoveChildFlags_obj*)self);
    if (flag != 0) {
        reinterpret_cast<cf::CObjectState*>(&obj->mSub)->setStateBitMask(0x200);
    } else {
        self->field_0x17C |= 0x2000;
    }
    obj->field_3374 |= 0x08000000;
    obj->field_4550 &= ~0x200u;
    ctrlActClearState30(self->mpDataPtr);
    ctrlActUpdateData70(self->mpDataPtr);
}

// Zeroes the +0x1928 move-data slots of the battle object (retail emits the
// 48-store block inline at each of the four call sites in CtrlMoveEne_CheckKeepMoving).
static inline void D51CZeroSlots(cf::CFunc8008D51CObj* obj) {
    for (int i = 0; i < 8; i++) {
        cf::CFunc8008D51CSlot& s = obj->slots[i];
        s.w14 = 0;
        s.f0 = 0.0f;
        s.f4 = 0.0f;
        s.f8 = 0.0f;
        s.fC = 0.0f;
        s.f10 = 0.0f;
    }
}

// Enemy move-controller hook gate (retail CtrlMoveEne_CheckKeepMoving, called by the +0x12C
// move hook dispatch): returns nonzero while the controller should keep
// running its move. The +0x1000 flag gates the whole body; with the +0x2 bit
// set it tracks the battle state via the +0x8C slot and resets the battle
// object when the +0x168 accumulator crosses the threshold; otherwise it runs
// the close-range / approach logic against the +0x144 target point and the
// +0x3F60 flag object, then handles the +0x100 / +0x200 timer flags.
int CtrlMoveEne_CheckKeepMoving(cf::CtrlMoveEne* self) {
    cf::CtrlMoveEne* view = self;
    cf::CFunc8008D51CObj* obj = (cf::CFunc8008D51CObj*)(
        self->mpDataPtr->mPosObj
            ? (u8*)self->mpDataPtr->mPosObj - 0x3E9C
            : 0);
    cf::CfObj3F60View* f60 = obj->field_3F60;
    int keepMoving = 1;
    if ((view->field_0x17C & 0x8u) != 0 && f60 != 0) {
        if (getAnimModelId((void*)f60) == 0x66) {
            keepMoving = 0;
        } else {
            view->field_0x17C &= ~0x8u;
        }
    }
    if ((view->field_0x17C & 0x1000u) == 0) goto d51c_938;
    if ((view->field_0x17C & 0x20000000u) != 0) {
        // Battle-state track: refresh the +0x168 accumulator, then reset the
        // battle object once it crosses the threshold.
        self->mpDataPtr->field_0x14 =
            0.0f;
        if (f60 != 0 && (self->field_0x180 & 0x8u) != 0) {
            if (view->field_0x18E != 0) {
                setSnapFlags(f60, 0, 1, 0.0f);
                setAnimPosVec(f60, &ml::CVec3::zero);
                reinterpret_cast<cf::CfObject*>(&obj->mSub)->CfObject_setMoveBusyState(1);
                reinterpret_cast<cf::CfObject*>(&obj->mSub)->CfObject_setMoveTargetVec(&view->mVec144);
            } else {
                setSnapFlags(f60, 1, 0, view->mVec144.y);
            }
        }
        f32 f31 = reinterpret_cast<cf::CfObject*>(&obj->mSub)->CfObject_getMoveSpeedRate();
        view->field_0x168 =
            Scn_GetFrameDelta(gmScene) * f31 + view->field_0x168;
        if (view->field_0x168 >= 150.0f) {
            view->field_0x17C &= 0xDDFFC7FF;
            D51CZeroSlots(obj);
            reinterpret_cast<cf::CObjectParam*>(&obj->mSub)->CObjectParam_signalActionEnd(0);
            if (((cf::CActorParam*)obj)->CActorParam_isBattleLocked() == 0) {
                dispatchItemLoad(obj, 3);
            }
            view->field_0x168 = 0.0f;
            maskMoveChildFlags((maskMoveChildFlags_obj*)self);
            view->field_0x19C = 0.0f;
            view->field_0x184 = 0;
            CPartsChange_ClearElemTimerForObj(obj);
            self->mpDataPtr->field_0x14 =
                0.0f;
        }
        keepMoving = 0;
        goto d51c_97c;
    }
    // Bit-2 clear: run the approach / close-range logic.
    view->field_0x168 = 0.0f;
    if (f60 == 0) goto d51c_780;
    view->field_0x174 = 0.10000000149011612f *
                            (0.699999988079071f - view->field_0x174) +
                        view->field_0x174;
    view->field_0x17C &= ~0x8000u;
    obj->field_455A = 0xF9;
    obj->field_3374 |= 0x08000000;
    ml::CVec3 z(0.0f, 0.0f, 0.0f);
    u16 f184 = view->field_0x184;
    view->field_0x184 = f184 + 1;
    if (f184 < 0x12C && (f60->field_4EC & 0x40000u) != 0) {
        // Close: turn toward the +0x144 target point and engage the move.
        cf::CFunc8008D51CSub* sub2 = &obj->mSub;
        ml::CVec3 diff = view->mVec144 - *reinterpret_cast<cf::CfObject*>(sub2)->CfObject_getPosVector();
        f32 th = (view->field_0x18E != 0) ? 0.25f
                                          : 1.0f;
        if (diff.x * diff.x + diff.y * diff.y + diff.z * diff.z <= th) {
            if (view->field_0x18E != 0) {
                reinterpret_cast<cf::CfObject*>(sub2)->CfObject_setMoveTargetVec(&view->mVec144);
            }
            self->mpDataPtr->field_0x14 =
                0.0f;
            view->field_0x17C |= 0x20000000;
            D51CZeroSlots(obj);
            reinterpret_cast<cf::CObjectParam*>(sub2)->CObjectParam_signalActionEnd(0);
            if (((cf::CActorParam*)obj)->CActorParam_isBattleLocked() == 0) {
                dispatchItemLoad(obj, 3);
            }
            view->field_0x168 = 0.0f;
            if ((self->field_0x180 & 0x8u) != 0 &&
                view->field_0x18E != 0) {
                cf::CfObj3F60View* w = obj->field_3F60;
                if (w != 0) {
                    setSnapFlags(w, 0, 1, 0.0f);
                    setAnimPosVec(w, &ml::CVec3::zero);
                }
                reinterpret_cast<cf::CfObject*>(sub2)->CfObject_setMoveBusyState(1);
            }
        } else {
            // Far: flee / close in with the +0x180 & 8 flag set.
            if ((self->field_0x180 & 0x8u) != 0) {
                ml::CVec3 dir = view->mVec144 -
                                *reinterpret_cast<cf::CfObject*>(sub2)->CfObject_getPosVector();
                if (dir.x != 0.0f ||
                    dir.y != 0.0f ||
                    dir.z != 0.0f) {
                    if (dir.x * dir.x + dir.y * dir.y +
                            dir.z * dir.z == 0.0f) {
                        dir = ml::CVec3::zero;
                    } else {
                        PSVECNormalize(dir, dir);
                    }
                }
                setSnapFlags(f60, 1, 1, view->mVec144.y);
                if (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z >
                    0.25f) {
                    f32 rate = 40.0f /
                               *(float*)reinterpret_cast<cf::CfObject*>(sub2)->CfObject_getMoveRateScale();
                    setMoveFacing((cf::CCtrlMoveBase*)self, &dir, rate);
                } else {
                    self->mpDataPtr->field_0x14 =
                        0.0f;
                }
            } else {
                ml::CVec3 dir;
                moveBaseUpdate(self, &dir, &view->mVec144, 1, 0);
                f32 rate = 40.0f /
                           *(float*)reinterpret_cast<cf::CfObject*>(sub2)->CfObject_getMoveRateScale();
                setMoveFacing((cf::CCtrlMoveBase*)self, &dir, rate);
            }
        }
    } else {
        // Timer / flag gate: reset the object and hand off to the +0x150 slot.
        reinterpret_cast<cf::CfObject*>(&obj->mSub)->CfObject_setMoveTargetVec(&view->mVec144);
        self->mpDataPtr->field_0x14 =
            0.0f;
        view->field_0x17C |= 0x20000000;
        D51CZeroSlots(obj);
        reinterpret_cast<cf::CObjectParam*>(&obj->mSub)->CObjectParam_signalActionEnd(0);
        if (((cf::CActorParam*)obj)->CActorParam_isBattleLocked() == 0) {
            dispatchItemLoad(obj, 3);
        }
        view->field_0x168 = 0.0f;
        if ((self->field_0x180 & 0x8u) != 0 && view->field_0x18E != 0) {
            cf::CfObj3F60View* w = obj->field_3F60;
            if (w != 0) {
                setSnapFlags(w, 0, 1, 0.0f);
                setAnimPosVec(w, &ml::CVec3::zero);
            }
            reinterpret_cast<cf::CfObject*>(&obj->mSub)->CfObject_setMoveBusyState(1);
        }
    }
    goto d51c_918;

d51c_780:
    // No flag object: reset and hand off.
    reinterpret_cast<cf::CfObject*>(&obj->mSub)->CfObject_setMoveTargetVec(&view->mVec144);
    self->mpDataPtr->field_0x14 =
        0.0f;
    view->field_0x17C |= 0x20000000;
    D51CZeroSlots(obj);
    reinterpret_cast<cf::CObjectParam*>(&obj->mSub)->CObjectParam_signalActionEnd(0);
    if (((cf::CActorParam*)obj)->CActorParam_isBattleLocked() == 0) {
        dispatchItemLoad(obj, 3);
    }
    view->field_0x168 = 0.0f;
    if ((self->field_0x180 & 0x8u) != 0 && view->field_0x18E != 0) {
        cf::CfObj3F60View* w = obj->field_3F60;
        if (w != 0) {
            setSnapFlags(w, 0, 1, 0.0f);
            setAnimPosVec(w, &ml::CVec3::zero);
        }
        reinterpret_cast<cf::CfObject*>(&obj->mSub)->CfObject_setMoveBusyState(1);
    }
    goto d51c_918;

d51c_918:
    reinterpret_cast<cf::CObjectParam*>(&obj->mSub)->CObjectParam_signalActionEnd(0);
    keepMoving = 0;
    goto d51c_97c;

d51c_938:
    // Bit-2 / +0x1000 clear: copy the sub position to +0x144 and ease the
    // +0x174 heading toward +0x170.
    {
        ml::CVec3* pos = reinterpret_cast<cf::CfObject*>(&obj->mSub)->CfObject_getPosVector();
        *(u32*)&view->mVec144.x = *(u32*)&pos->x;
        *(u32*)&view->mVec144.y = *(u32*)&pos->y;
        *(u32*)&view->mVec144.z = *(u32*)&pos->z;
        view->field_0x174 = 0.10000000149011612f *
                                (view->field_0x170 - view->field_0x174) +
                            view->field_0x174;
    }
    // fallthrough to the +0x100 / +0x200 timer flags

d51c_97c:
    if ((view->field_0x17C & 0x80u) != 0) {
        if ((view->field_0x17C & 0x100u) != 0) {
            s16 t = (s16)(view->field_0x188 - 1);
            view->field_0x188 = (s16)t;
            if (t <= 0) {
                view->field_0x17C &= ~0x180u;
                if (f60 != 0) {
                    startAnimSlot(reinterpret_cast<CActParamAnim*>(f60), 1, 0, 2, 0);
                }
            }
        } else {
            view->field_0x17C |= 0x100;
            view->field_0x188 =
                (s16)((ml::math::mtRand(0x3C) + 0x1E) * 0x1E);
            if (f60 != 0) {
                startAnimSlot(reinterpret_cast<CActParamAnim*>(f60), 1, 0, 0, 0);
            }
        }
        keepMoving = 0;
    }
    return keepMoving;
}


u32* cf::CfObjectMove::CfObject_getMoveRateScale() { return (u32*)&this->mField6E4; }

// Enemy movement-controller (re)initialisation (retail CtrlMoveEne_InitMoveHook): picks a
// state from a bdat column, installs the matching move hook, seeds the +0x4C
// word via the embedded sub-object's vtable +0xC4 slot with a rand angle, then
// stores the movement-rate divisor and a level-derived value into +0x58/+0x5C.
void cf::CtrlMoveEne::InitMoveHook() {
    cf::CfObjectEne* ene = static_cast<cf::CfObjectEne*>(mpDataPtr->mPosObj);
    *(u32*)&field_0x4C = 0;
    BdatValue row;
    row.w = ene->getEneBdatColumn("move_type");
    int state = row.b;
    if (state >= 15) {
        state -= 15;
        if (state >= 2) {
            state = 0;
        }
        field_0x50 = state;
        startFleeWander();
        field_0x18C = 2;
    } else {
        startPursuit();
        field_0x50 = state;
        if (state == 0) {
            startMoveHeading();
        } else {
            field_0x18C = 2;
            f32 deg = ml::math::mtRand(360);
            f32 angle = deg * ml::deg2rad;
            ene->CfObject_setMoveHeadAngle(angle);
            *(u32*)&field_0x4C |= 4;
        }
    }
    field_0x54 = 0;
    *(f32*)&field_0x58 = getMoveRate();
    BdatValue row2;
    row2.w = ene->getEneBdatColumn("rndwalkR");
    if (row2.h != 0) {
        *(f32*)&field_0x5C = (f32)row2.h;
    } else {
        *(f32*)&field_0x5C = 30.0f;
    }
}

// Enemy move-controller (re)initialisation (retail CtrlMoveEne_InitMoveList): installs
// the +0x13C dispatch hook, reads a match id and a state byte from bdat
// columns, seeds the +0x5C state / +0x60 timer, scans the move-table rows for
// the match id and fills either the +0x4C..+0x70 fields (flag row) or one of
// the +0x78 move-list entries, then installs the +0x148 hook or dispatches the
// state record and commits the entry count / scaled timer.
void cf::CtrlMoveEne::InitMoveList() {
    cf::CtrlMoveEne* view = this;
    cf::CfObjectEne* ene = static_cast<cf::CfObjectEne*>(mpDataPtr->mPosObj);
    startMoveList();
    BdatValue match;
    match.w = ene->getEneBdatColumn("routeID");
    int matchId = match.h;
    view->field_0x58 = 0;
    view->field_0x5A = 0;
    view->field_0x70 = 0;
    view->field_0x64 = 0.0f;
    view->field_0x68 = 0.0f;
    int state = BdatValue::toU8(ene->getEneBdatColumn("move_type"));
    if (state >= 0xF) {
        state = 0;
    }
    view->field_0x5C = state;
    view->mStepTimer = 0;
    view->field_0x72 = 0;
    // Movement-rate divisor: slot 0x1D8 over slot 0x138 when the denominator probe
    // is nonzero (both slots re-probed fresh, matching the retail reloads).
    f32 rate = this->getMoveRate();
    view->mStepTimer = (s32)rate;
    int count = cf::CfGameManager::initPadSubSystem();
    int idx = 0;
    cf::CfMoveSubEntry* entry = view->mMoveEntries;
    for (int i = 0; i < count; i++) {
        if (BdatValue::toU16(ene->getEneBdatByIndex("routeID", i)) == matchId && idx < 8) {
            int flags = BdatValue::toU16(ene->getEneBdatByIndex("p_type", i));
            if ((flags & 0x200u) != 0) {
                // Flag row: direct target fields instead of a move-list entry.
                view->field_0x4C = (f32)BdatValue::toS16(ene->getEneBdatByIndex("posX", i));
                *(f32*)&view->field_0x50 = (f32)BdatValue::toS16(ene->getEneBdatByIndex("posY", i));
                *(f32*)&view->field_0x54 = (f32)BdatValue::toS16(ene->getEneBdatByIndex("posZ", i));
                view->field_0x17C |= 0x2;
                view->field_0x70 |= 0x8;
                if ((flags & 0x8u) != 0) {
                    view->field_0x70 |= 0x10;
                }
                if ((flags & 0x10u) != 0) {
                    view->field_0x70 |= 0x20;
                }
            } else {
                // Move-list row: fill the next +0x78 entry (0x14 bytes).
                entry->field_0xC = flags;
                entry->field_0x0 = (f32)BdatValue::toS16(ene->getEneBdatByIndex("posX", i));
                entry->field_0x4 = (f32)BdatValue::toS16(ene->getEneBdatByIndex("posY", i));
                entry->field_0x8 = (f32)BdatValue::toS16(ene->getEneBdatByIndex("posZ", i));
                // Column +0x31 is a byte gate: any nonzero value marks the
                // entry's flags halfword with bit 0x8000.
                if (BdatValue::toU8(ene->getEneBdatByIndex("line_type", i)) != 0) {
                    entry->field_0xC |= 0x8000;
                }
                entry->field_0xE = BdatValue::toU8(ene->getEneBdatByIndex("wait_time", i));
                entry->field_0xF = BdatValue::toU8(ene->getEneBdatByIndex("pat_time", i));
                entry->field_0x10 = (f32)BdatValue::toU8(ene->getEneBdatByIndex("patR", i));
                idx++;
                entry++;
            }
        }
    }
    if (view->field_0x5C == 0) {
        view->field_0x5C = 1;
    }
    if (idx == 0 || view->field_0x5C == 0) {
        // No matching row: fall back to the +0x148 hook and the +0xCC heading.
        view->field_0x6C = 0.0f;
        startMoveHeading();
    } else {
        // Dispatch the state record and commit the entry count / scaled timer.
        (this->*sRateSelectors[view->field_0x5C])(
            &view->mStepTimer, &view->field_0x6C);
        view->field_0x58 = (u16)idx;
        view->field_0x18C = 1;
        view->mStepTimer = view->mMoveEntries[0].field_0xE * 30;
    }
}

// Enemy move-controller (re)initialisation (retail CtrlMoveEne_InitBattleMove): the big
// setup split between the battle-state probe (r28) and the plain path. When
// the +0x3F00 bit-26 state is clear and lookupCA0BySelf reports the object
// inactive, the plain path installs the +0x16C hook, seeds the +0x58/+0x5A/
// +0x5C counters, runs the actor-id lookup / party-info probe, copies the
// battle position and computes the movement-rate divisor. The active path
// installs one of the +0x154 / +0x160 hooks or dispatches CtrlMoveEne_InitMoveHook /
// CtrlMoveEne_InitMoveList by the +0x58 bdat column. The shared tail then resolves the
// +0x18E mode from the parts element, computes the +0x160/+0x16C scale
// values from the bdat columns and commits the position to mVec144.
void CtrlMoveEne_InitBattleMove(cf::CtrlMoveEne* self) {
    cf::CtrlMoveEne* view = self;
    cf::CfObject* sub = self->mpDataPtr->mPosObj;
    // Retail branches around the subtraction only (no null-materialising
    // select): obj stays null when the move-sub pointer is null.
    cf::CFunc8008E760Obj* obj = (cf::CFunc8008E760Obj*)sub;
    if (obj != 0) {
        obj = (cf::CFunc8008E760Obj*)((u8*)obj - 0x3E9C);
    }
    int active;
    if ((obj->field_3F00 & 0x04000000u) != 0) {
        active = 1;
    } else {
        active = (lookupCA0BySelf(obj) == 0);
    }
    view->field_0x17C = 0;
    view->field_0x18C = 0;
    if ((obj->field_3374 & 0x800u) != 0) {
        // MWCC forwards the just-stored zero into this read-modify-write
        // (retail: ori r0, <zero reg>, 0x40).
        view->field_0x17C |= 0x40;
    }
    BdatValue row53;
    row53.w = ((cf::CfObjectEne*)obj)->getEneBdatColumn("snap");
    if (row53.b == 0) {
        self->field_0x180 |= 1;
    }
    if (active != 0) {
        // Battle state active: pick the hook / init path from the flags.
        if ((view->field_0x17C & 0x40u) != 0) {
            self->startMoveHeading();
            self->field_0x180 &= ~0x80000u;
        } else {
            BdatValue row58;
            row58.w = ((cf::CfObjectEne*)obj)->getEneBdatColumn("pop_type");
            u8 v58 = row58.b;
            if ((v58 & 1) != 0) {
                self->InitMoveHook();
            } else if ((v58 & 4) != 0) {
                self->InitMoveList();
            } else {
                self->startMoveHeading();
            }
        }
    } else {
        // Inactive: seed the counters and run the party-position probe.
        self->startStateMachine();
        view->field_0x58 = 0;
        view->field_0x5A = (u16)(ml::math::mtRand() & 0xF);
        view->field_0x5C = (u32)(ml::math::mtRand() & 0xFFFF);
        void* b89 = lookupCA0ById(obj->field_45C0);
        if (b89 != 0) {
            cf::CFunc8008E760BattleObj* player =
                (cf::CFunc8008E760BattleObj*)CPartsChange_ResolveLinkedObj();
            if (player != 0) {
                // +0x5B4 = CfObjectActor::UVF6 -> float; +0xC4 = CfObject::UVF29(float).
                // First call leaves f1 live into UVF29 (retail Fv on both).
                {
                    f32 h = reinterpret_cast<cf::CfObjectActor*>(player)
                                ->CfObject_getMoveHeadAngle();
                    reinterpret_cast<cf::CfObject*>(&obj->mSub)
                        ->CfObject_setMoveHeadAngle(h);
                }
                u16 esc = obj->field_45C4;
                if (esc == 0) esc = 1;
                f32 f31 = ((cf::CFunc8008E760B89*)b89)->field_8C;
                u32 seedOrCount = obj->field_45C6;
                if (esc == 1) {
                    seedOrCount = view->field_0x5C;
                } else {
                    f31 += obj->field_44D8;
                }
                ml::CVec3 tmp20 = *reinterpret_cast<cf::CfObject*>(&player->mSub)->CfObject_getPosVector();
                f32 f1 = reinterpret_cast<cf::CfObjectActor*>(player)
                             ->CfObject_getMoveHeadAngle();
                f32 sum = obj->field_44D8 + player->field_44D8;
                cf::CFunc8008E760PartyInfo info;
                InitRecord(&info, &tmp20, f1, esc, seedOrCount, f31, sum);
                if ((self->field_0x180 & 1) != 0) info.field_2D = 0;
                int r = CPartsChange_ProcessPartyInfo(&info, &view->mPosition);
                if ((obj->field_3374 & 0x100u) != 0) {
                    view->field_0x58 |= 4;
                    view->mPosition.y = reinterpret_cast<cf::CfObject*>(&obj->mSub)->CfObject_getPosVector()->y;
                    reinterpret_cast<cf::CfObject*>(&obj->mSub)->CfObject_setMoveTargetVec(reinterpret_cast<const ml::CVec3*>(&view->mPosition));
                } else if (r != 0) {
                    view->field_0x58 |= 4;
                    reinterpret_cast<cf::CfObject*>(&obj->mSub)->CfObject_setMoveTargetVec(reinterpret_cast<const ml::CVec3*>(&view->mPosition));
                }
                if ((self->field_0x180 & 1) != 0) view->field_0x17C |= 0x200;
            }
        }
        // Commit the battle position and the movement-rate divisor.
        const u32* pw = (const u32*)reinterpret_cast<cf::CfObject*>(&obj->mSub)->CfObject_getPosVector();
        *(u32*)&view->field_0x4C = pw[0];
        view->field_0x50 = pw[1];
        view->field_0x54 = pw[2];
        f32 f1 = self->getMoveRate();
        view->field_0x60 = f1;
        view->field_0x64 = 0.0f;
        view->field_0x70 = 0;
        view->field_0x72 = 0;
        view->field_0x76 = 0;
        view->field_0x17C |= 0x80000004u;
        view->field_0x18C = 3;
    }
    // Shared tail: resolve the mode byte and the scale values.
    view->field_0x18E = 0;
    BdatValue row61;
    row61.w = ((cf::CfObjectEne*)obj)->getEneBdatColumn("posATR");
    u8 mode = row61.b;
    if ((obj->field_3374 & 0x100u) != 0) {
        self->field_0x180 |= 0x8;
        s16 m = (s16)view->field_0x18C;
        if (m != 1 && m != 2) {
            void* p = CPartsChange_FindPartsElem((void*)CPartsChange_GetActorTable(), obj);
            if (p != 0 && (*(u8*)((u8*)p + 0x24) & 0xB0) != 0) {
                self->field_0x17C |= 0x10000;
                u8 b24 = *(u8*)((u8*)p + 0x24);
                if ((b24 & 0x10) != 0) view->field_0x18E = 1;
                else if ((b24 & 0x20) != 0) view->field_0x18E = 2;
                else view->field_0x18E = 3;
            }
        }
        BdatValue conv160;
        conv160.w = ((cf::CfObjectEne*)obj)->getEneBdatColumn("p_type");
        f32 f160 = (f32)conv160.s;
        view->field_0x160 = f160;
        if (mode == 1) view->field_0x160 = f160 * 0.10000000149011612f;
        else if (mode == 2) view->field_0x160 = f160 * 0.009999999776482582f;
        view->field_0x164 = view->field_0x160;
    }
    if (mode == 5) self->field_0x180 |= 0x200;
    if ((obj->field_3374 & 0x10000u) != 0) self->field_0x180 |= 0x40;
    void* fp = getFP(obj->field_3F14);
    u32 bval = getBdatStringColumnValue(fp, "avoid",
                                        obj->field_3F28);
    BdatValue rowC;
    rowC.w = bval;
    u8 v = rowC.b;
    view->field_0x16C = (f32)v;
    if (mode == 3 || v == 0xFF) self->field_0x180 |= 0x2;
    else if (v == 0xFE) self->field_0x180 |= 0x4;
    else if (v == 0xFD) self->field_0x180 |= 0x80;
    else if (v == 0xFC) {
        self->field_0x180 |= 0x100;
        view->field_0x16C = 70.0f;
    } else if (v == 0xFB) {
        self->field_0x180 |= 0x400;
        view->field_0x16C = 80.0f;
    }
    f32 f16C = view->field_0x16C;
    if (f16C >= 5.0f) view->field_0x16C = f16C * f16C;
    else view->field_0x16C = 2500.0f;
    if ((obj->field_3374 & 0x200u) != 0) self->field_0x180 |= 0x10;
    if ((obj->field_3374 & 0x400u) != 0) self->field_0x180 |= 0x20;
    const u32* pw2 = (const u32*)reinterpret_cast<cf::CfObject*>(&obj->mSub)->CfObject_getPosVector();
    *(u32*)&view->field_0x00.x = pw2[0];
    *(u32*)&view->field_0x00.y = pw2[1];
    *(u32*)&view->field_0x00.z = pw2[2];
    if ((self->field_0x180 & 0x40) != 0) {
        BdatValue conv4;
        conv4.w = ((cf::CfObjectEne*)obj)->getEneBdatColumn("p_type");
        f32 f4 = (f32)conv4.s;
        *(f32*)&view->field_0x00.y = f4;
        if (mode == 1) *(f32*)&view->field_0x00.y = f4 * 0.10000000149011612f;
        else if (mode == 2) *(f32*)&view->field_0x00.y = f4 * 0.009999999776482582f;
    }
    CopyVecWords(view->mVec144, view->field_0x00);
    if (mode == 4) {
        ((cf::CFunc8008E760Data*)self->mpDataPtr)->field_74 |= 0x2000;
    }
}


void cf::CtrlMoveEne::UpdateMoveHeading() {
    cf::CtrlMoveEne* v = this;
    // Battle-start pulse: with the +0x18E mode, +0x8 flag and no +0x10000 flag,
    // dismiss the +0xC4 target icon and refresh the move sub's +0x150 slot.
    if (v->field_0x18E != 0 && (this->field_0x180 & 0x8u) != 0 &&
        (this->field_0x17C & 0x10000u) == 0) {
        void* c4 =
            static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj)->mTarget[0];
        if (c4 != 0) {
            setSnapFlags(c4, 0, 1, 0.0f);
            this->mpDataPtr->mPosObj->CfObject_setMoveBusyState(1);
        }
    }
    // Clear the +1 state flag when the target is gone / the +0x10000 talk
    // state bit is set in the +0x98 object; a live talk state makes the sub's
    // +0xC4 slot take over instead (returns nonzero -> skip heading logic).
    int done;
    if ((this->field_0x17C & 1u) != 0) {
        cf::CfObjectMove* sub =
            static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
        cf::CfObjectModelSub98* p98 = sub->mSubObj98;
        if (p98 != 0 && (p98->field_7A4 & 0x10000u) != 0) {
            if (sub->mTarget[0] != 0) {
                startAnimSlot(reinterpret_cast<CActParamAnim*>(sub->mTarget[0]), 1, 0, -1, 0);
            }
        } else if (sub->mTarget[0] != 0 && ((cf::CfObject*)sub)->checkStateFlags(4) != 0) {
            this->mpDataPtr->field_0x14 =
                0.0f;
            done = 1;
            goto check;
        }
        this->field_0x17C &= ~1u;
        done = 0;
    } else {
        done = 0;
    }
check:
    if (done == 0) {
        // Heading logic: compare the sub's heading with the +0x4C target
        // heading through the cos of their difference.
        f32 cosA = nw4r::math::CosFIdx(
            40.7436637878418f *
                this->mpDataPtr->mPosObj->CfObject_getMoveHeadAngle());
        f32 cosB = nw4r::math::CosFIdx(40.7436637878418f * this->field_0x4C);
        f32 sinA = nw4r::math::SinFIdx(
            40.7436637878418f *
                this->mpDataPtr->mPosObj->CfObject_getMoveHeadAngle());
        f32 sinB = nw4r::math::SinFIdx(40.7436637878418f * this->field_0x4C);
        if (cosB * cosA + sinB * sinA <= 0.707099974155426f) {
            // Facing the target: turn toward +0x4C and engage the +0x98 state
            // unless its +0x8000 bit is set.
            cf::CCtrlMoveData* data = this->mpDataPtr;
            f32 h4c = this->field_0x4C;
            cf::CfObjectMove* sub =
                static_cast<cf::CfObjectMove*>(data->mPosObj);
            ((cf::CfObject*)sub)->CfObject_setMoveHeadAngle(h4c);
            cf::CfObjectModelSub98* p98 = sub->mSubObj98;
            if (sub->mTarget[0] != 0 && p98 != 0 &&
                (p98->field_7A4 & 0x10000u) == 0) {
                CfObjectMove_setAnimModeArgs((u8*)(sub), 3, 0, -1, 1);
                ((cf::CfObject*)sub)->setStateBitFlag(4);
                this->field_0x17C |= 1;
            }
        } else {
            // Not facing: with mode 2/3, raise the +0x10000 flag and issue the
            // matching battle-event / icon-dismiss sequence.
            s16 mode = v->field_0x18E;
            if (mode != 0 && (this->field_0x17C & 0x10000u) == 0 &&
                (static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj))
                        ->mTarget[0] != 0) {
                this->field_0x17C |= 0x10000;
                if (mode == 2) {
                    CfObjectMove_setAnimModeArgs((u8*)(this->mpDataPtr->mPosObj), 1, 0, 0, 1);
                    setSnapFlags(
                        (static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj))
                            ->mTarget[0],
                        0, 1, 0.0f);
                    if ((this->field_0x180 & 0x8u) != 0) {
                        this->mpDataPtr->mPosObj->CfObject_setMoveBusyState(1);
                    }
                } else if (mode == 3) {
                    CfObjectMove_setAnimModeArgs((u8*)(this->mpDataPtr->mPosObj), 1, 0, 1, 1);
                    setSnapFlags(
                        (static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj))
                            ->mTarget[0],
                        0, 1, 0.0f);
                    if ((this->field_0x180 & 0x8u) != 0) {
                        this->mpDataPtr->mPosObj->CfObject_setMoveBusyState(1);
                    }
                }
            }
        }
        // Commit the heading as the movement direction and zero the move data.
        f32 c = nw4r::math::CosFIdx(40.7436637878418f *
                                        this->mpDataPtr->mPosObj->CfObject_getMoveHeadAngle());
        f32 s = nw4r::math::SinFIdx(40.7436637878418f *
                                        this->mpDataPtr->mPosObj->CfObject_getMoveHeadAngle());
        v->mVelocity.x = s;
        v->mVelocity.z = c;
        v->mVelocity.y = 0.0f;
        this->mpDataPtr->field_0x14 =
            0.0f;
    }
}

// Enemy pursuit controller (retail CtrlMoveEne_UpdatePursuit): with the +0x20
// flag clear it waits out the +0x54 timer, re-probes an approach point and
// faces it (or, when the route is blocked, arms the +0x100000 sidestep with a
// 12-frame timer); with +0x100000 it walks the sidestep until the timer runs
// out. Otherwise it pursues the controller position through
// CtrlMoveEne_CheckPursuitStop and the mVec138 waypoint latch, and gives up
// (re-dispatching the +0x50 state record) after 600 escape frames or 60 idle
// frames.
void cf::CtrlMoveEne::UpdatePursuit() {
    cf::CFunc8008FE8CSub* sub = (cf::CFunc8008FE8CSub*)this->mpDataPtr->mPosObj;
    if (sub->field_C4 != 0) {
    if (((cf::CfObject*)sub)->CfObject_checkTargetState() != 0) {
    if ((*(u32*)&this->field_0x4C & 4u) != 0) {
        // Re-dispatch request: run the state record and rescale its timer.
        *(u32*)&this->field_0x4C = (*(u32*)&this->field_0x4C & ~4u) | 8;
        if ((ml::math::mtRand(100) & 3) != 3) {
            (this->*sRateSelectors[this->field_0x50])(
                &this->field_0x54, (f32*)&this->field_0x58);
            if (this->field_0x54 != 0) {
                f32 scale = (f32)ml::math::mtRand(100) / 100.0f;
                this->field_0x54 = (s32)((f32)(s32)this->field_0x54 * scale);
            }
        } else {
            this->field_0x54 = 0;
        }
    }
    if ((this->field_0x17C & 0x20u) == 0) {
        if ((s32)this->field_0x54-- > 0) {
            return;
        }
        this->field_0x54 = 0;
        int retry = 0;
        if ((*(u32*)&this->field_0x4C & 8u) != 0) {
            *(u32*)&this->field_0x4C &= ~8u;
            retry = 1;
        }
        ml::CVec3 dir;
        if (CtrlMoveEne_ProbeApproachPoint(this, &dir, this, *(f32*)&this->field_0x5C, 0.0f,
                                           retry) != 0) {
            if ((this->field_0x180 & 8u) != 0 || moveBaseRoute(this, &this->mPosition, 1) != 0) {
                // Face the approach point: commit the normalized direction.
                dir = this->mPosition - *this->mpDataPtr->mPosObj->CfObject_getPosVector();
                if (dir.x != 0.0f || dir.y != 0.0f || dir.z != 0.0f) {
                    if (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z == 0.0f) {
                        dir = ml::CVec3::zero;
                    } else {
                        PSVECNormalize(dir, dir);
                    }
                }
                f32 ang = nw4r::math::Atan2Rad(dir.x, dir.z);
                cf::CfObjectMove* moveSub = static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
                ((cf::CfObject*)moveSub)->CfObject_setMoveHeadAngle(ang);
                if (moveSub->mTarget[0] != 0 && moveSub->mSubObj98 != 0 &&
                    (moveSub->mSubObj98->field_7A4 & 0x10000u) == 0) {
                    CfObjectMove_setAnimModeArgs((u8*)(moveSub), 3, 0, -1, 1);
                    ((cf::CfObject*)moveSub)->setStateBitFlag(4);
                    this->field_0x17C |= 1;
                }
                this->mVelocity = dir;
            } else {
                // Route blocked: sidestep for 12 frames.
                this->field_0x54 = 12;
                this->field_0x17C |= 0x100000;
            }
        }
        this->mpDataPtr->field_0x14 = 0.0f;
        this->field_0x184 = 0;
        return;
    }
    if ((this->field_0x17C & 0x100000u) != 0) {
        ml::CVec3 dir;
        moveBaseUpdate(this, &dir, &this->mPosition, 0, 0);
        if ((s32)this->field_0x54-- <= 0) {
            f32 ang = nw4r::math::Atan2Rad(dir.x, dir.z);
            cf::CfObjectMove* moveSub = static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
            ((cf::CfObject*)moveSub)->CfObject_setMoveHeadAngle(ang);
            if (moveSub->mTarget[0] != 0 && moveSub->mSubObj98 != 0 &&
                (moveSub->mSubObj98->field_7A4 & 0x10000u) == 0) {
                CfObjectMove_setAnimModeArgs((u8*)(moveSub), 3, 0, -1, 1);
                ((cf::CfObject*)moveSub)->setStateBitFlag(4);
                this->field_0x17C |= 1;
            }
            this->mVelocity = dir;
            this->field_0x17C &= ~0x100000u;
        }
        this->mpDataPtr->field_0x14 = 0.0f;
        return;
    }
    // Clear the +1 state flag when the talk state is over; a live talk state
    // makes the sub's +0xC4 slot take over instead (skip the pursuit logic).
    int done;
    if ((this->field_0x17C & 1u) != 0) {
        cf::CfObjectMove* moveSub = static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
        cf::CfObjectModelSub98* p98 = moveSub->mSubObj98;
        if (p98 != 0 && (p98->field_7A4 & 0x10000u) != 0) {
            if (moveSub->mTarget[0] != 0) {
                startAnimSlot(reinterpret_cast<CActParamAnim*>(moveSub->mTarget[0]), 1, 0, -1, 0);
            }
        } else if (moveSub->mTarget[0] != 0 && ((cf::CfObject*)moveSub)->checkStateFlags(4) != 0) {
            this->mpDataPtr->field_0x14 = 0.0f;
            done = 1;
            goto check;
        }
        this->field_0x17C &= ~1u;
    }
    done = 0;
check:
    if (done != 0) {
        return;
    }
    f32 dx = this->mPosition.x - this->mpDataPtr->mPosObj->CfObject_getPosVector()->x;
    f32 dz = this->mPosition.z - this->mpDataPtr->mPosObj->CfObject_getPosVector()->z;
    if (dx * dx + dz * dz > 1.0f && this->field_0x186++ < 600) {
        ml::CVec3 dir(0.0f, 0.0f, 0.0f);
        if (CtrlMoveEne_CheckPursuitStop(this, &dir, 2.0f * sub->field_63C) != 0) {
            return;
        }
        // Waypoint latch: count the frames spent near mVec138, then give up.
        int stuck;
        ml::CVec3 diff;
        nw4r::math::VEC3Sub(diff, this->mVec138, *this->mpDataPtr->mPosObj->CfObject_getPosVector());
        if (nw4r::math::VEC3LenSq(diff) <= 1.0f) {
            if (++this->field_0x184 > 60) {
                this->field_0x184 = 60;
                stuck = 1;
                goto latched;
            }
        } else {
            this->mVec138 = *this->mpDataPtr->mPosObj->CfObject_getPosVector();
            this->field_0x184 = 0;
        }
        stuck = 0;
    latched:
        if (stuck == 0) {
            setMoveFacing((cf::CCtrlMoveBase*)this, &dir, *(f32*)&this->field_0x58);
            return;
        }
    }
    // Pursuit over: re-dispatch the state record and clear the pursuit flags.
    (this->*sRateSelectors[this->field_0x50])(
        &this->field_0x54, (f32*)&this->field_0x58);
    this->field_0x186 = 0;
    this->field_0x184 = 0;
    this->field_0x17C &= ~0x160020u;
    this->mpDataPtr->field_0x14 = 0.0f;
    } else {
        return;
    }
    }
}

// Returns bit 8 of the +0x270 state word of the +0xC4 target object, or 1
// when the target is absent.
int cf::CfObjectMove::CfObject_checkTargetState() {
    if (mTarget[0] != 0) {
        cf::CfObjectMoveC4Target* target =
            static_cast<cf::CfObjectMoveC4Target*>(mTarget[0]);
        return (target->field_0x270 >> 8) & 1;
    }
    return 1;
}

// Enemy flee/wander controller (retail CtrlMoveEne_UpdateFleeWander): with the +0x20 flag
// clear the enemy wanders (refreshing the +0x58 rate divisor and picking a
// random heading via CtrlMoveEne_ProbeApproachPoint); with it set it flees the +0x4C-marked
// target until the +0x54 timer expires or it stays pinned near mVec138 for
// 60 frames, then clears the flee/wander flag bits.
void cf::CtrlMoveEne::UpdateFleeWander() {
    cf::CtrlMoveEne* v = this;
    cf::CfObjectMove* sub =
        static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
    if (sub->mTarget[0] != 0) {
    if (((cf::CfObject*)sub)->CfObject_checkTargetState() != 0) {
    if ((this->field_0x17C & 0x20u) == 0) {
        // Wander: refresh the movement-rate divisor, then either pick a
        // random direction (when the +0x5C-scaled probe succeeds) or idle.
        if (this->field_0x50 != 0) {
            *(f32*)&v->field_0x58 = 1.0f;
        } else {
            f32 rate = this->getMoveRate();
            *(f32*)&v->field_0x58 = rate;
        }
        ml::CVec3 out;
        if (CtrlMoveEne_ProbeApproachPoint(this, &out, this, *(f32*)&v->field_0x5C,
                          0.0f, 0) != 0) {
            // Random heading change, scaled by the wander radius.
            v->field_0x60 = *(f32*)&v->field_0x5C *
                (0.029999999329447746f * (f32)ml::math::mtRand(10) +
                 0.30000001192092896f);
            // Cosine is evaluated first into a temp (live across the sine
            // call), then the direction vector is filled in x, y, z order.
            f32 cz = nw4r::math::CosFIdx(
                40.7436637878418f * ((cf::CfObject*)sub)->CfObject_getMoveHeadAngle());
            ml::CVec3 dir;
            dir.x = nw4r::math::SinFIdx(
                40.7436637878418f * ((cf::CfObject*)sub)->CfObject_getMoveHeadAngle());
            dir.y = 0.0f;
            dir.z = cz;
            setMoveFacing((cf::CCtrlMoveBase*)this, &dir, *(f32*)&v->field_0x58);
        } else {
            this->mpDataPtr->field_0x14 =
                0.0f;
        }
        this->field_0x184 = 0;
        this->field_0x54 = 0;
        *(u32*)&this->field_0x4C &= ~3u;
        return;
    }

    // Flee path.
    ml::CVec3 dir(0.0f, 0.0f, 0.0f);
    int cont = 1;
    if ((*(u32*)&this->field_0x4C & 1u) != 0) {
        // Run from the marked target: heading opposite the target direction,
        // half-turn offset depending on the +0x4C bit 1 parity.
        f32 dx = this->mpDataPtr->mPosObj->CfObject_getPosVector()->x - v->mPosition.x;
        f32 dz = this->mpDataPtr->mPosObj->CfObject_getPosVector()->z - v->mPosition.z;
        f32 ang = 0.02454369328916073f * nw4r::math::Atan2FIdx(dx, dz);
        if ((*(u32*)&this->field_0x4C & 2u) != 0) {
            ang += ml::quarterpi;
        } else {
            ang -= ml::quarterpi;
        }
        ml::CVec3 tgt;
        tgt.x = v->field_0x60 *
                    nw4r::math::SinFIdx(40.7436637878418f * ang) +
                v->mPosition.x;
        tgt.z = v->field_0x60 *
                    nw4r::math::CosFIdx(40.7436637878418f * ang) +
                v->mPosition.z;
        tgt.y = v->mPosition.y;
        moveBaseChase(this, &dir, &tgt);
        if ((s32)--this->field_0x54 <= 0) cont = 0;
    } else {
        moveBaseChase(this, &dir, &v->mPosition);
        // Already next to the target: latch the flee state and a fresh
        // randomized timer (parity seeds the half-turn offset bit).
        f32 dx = v->mPosition.x -
                 this->mpDataPtr->mPosObj->CfObject_getPosVector()->x;
        f32 dz = v->mPosition.z -
                 this->mpDataPtr->mPosObj->CfObject_getPosVector()->z;
        if (dx * dx + dz * dz <= v->field_0x60 * v->field_0x60) {
            *(u32*)&this->field_0x4C |= 1u;
            this->field_0x54 = ml::math::mtRand(0x12c) + 0x1c2;
            if ((this->field_0x54 & 1u) != 0) {
                *(u32*)&this->field_0x4C |= 2u;
            }
        }
    }
    setMoveFacing((cf::CCtrlMoveBase*)this, &dir, *(f32*)&v->field_0x58);
    if (cont != 0) {
        // Pinned-proximity gate: count consecutive frames spent near mVec138.
        ml::CVec3* pos = this->mpDataPtr->mPosObj->CfObject_getPosVector();
        ml::CVec3 diff;
        nw4r::math::VEC3Sub(diff, this->mVec138, *pos);
        int stop = 0;
        if (diff.x * diff.x + diff.y * diff.y + diff.z * diff.z <=
            1.0f) {
            this->field_0x184 = this->field_0x184 + 1;
            if (this->field_0x184 > 60) {
                this->field_0x184 = 60;
                stop = 1;
            }
        } else {
            // Word copy of the target position into mVec138.
            *(u32*)&this->mVec138.x = *(u32*)&pos->x;
            *(u32*)&this->mVec138.y = *(u32*)&pos->y;
            *(u32*)&this->mVec138.z = *(u32*)&pos->z;
            this->field_0x184 = 0;
        }
        if (stop == 0) return;
    }
    // Flee over: clear the wander/flee flag bits.
    this->field_0x186 = 0;
    this->field_0x184 = 0;
    this->field_0x17C &= 0xFFF9FFDF;
    } else {
        return;
    }
    }
}

// Gimmick-scan takeover: while the +0x8000 flag is up, install the scan
// hook, park the move-list state and restore the saved base position.
// -inline auto folds it into StepMoveList / StepMoveEntry; the out-of-line
// copy is dead-stripped from retail. Evidence: retail .data keeps its
// ScanGimmickTargets ptmf constant between InitBattleMove's constants and
// StepMoveList's.
// name-guess: checkGimmickScan
int cf::CtrlMoveEne::checkGimmickScan() {
    if ((field_0x17C & 0x8000u) != 0) {
        mMoveHook = &cf::CtrlMoveEne::ScanGimmickTargets;
        field_0x72 = 0;
        mStepTimer = 0;
        field_0x70 &= 0xFFFB;
        *(u32*)&mPosition.x = *(u32*)&field_0x4C;
        *(u32*)&mPosition.y = *(u32*)&field_0x50;
        *(u32*)&mPosition.z = *(u32*)&field_0x54;
        if ((field_0x180 & 0x8u) != 0) {
            field_0x160 = mPosition.y;
        }
        field_0x17C &= 0xFBFFFFFF;
        mpDataPtr->field_0x14 = 0.0f;
        return 1;
    }
    return 0;
}

// Enemy move-controller per-frame update (retail CtrlMoveEne_StepMoveList): the +0x8000
// flag path reinstalls the +0x184 hook and resets the move-list state; the
// main path steps the +0x60 timer, latches the current move-list entry into
// the base position, and runs the direction / turn logic (the +0x70 & 0x40
// sub-heading branch, the +0x70 & 0x100 idle branch with the +0x74 timer, the
// +0x100000 pursuit branch), then the talk-state takeover, the +0x74 heading
// gate, the mVec138 pursuit-distance gate and finally the +0x5A row advance
// with the +0x190 / +0x19C / dispatch hooks.
void cf::CtrlMoveEne::StepMoveList() {
    cf::CtrlMoveEne* view = this;
    // Kept live across the branchy region (retail parks it in a callee-saved
    // register); every assignment reads the same movement-data slot.
    cf::CFunc8008FE8CSub* sub;
    if (checkGimmickScan()) return;

    if ((view->field_0x17C & 0x20u) == 0) {
        u32 t = view->mStepTimer;
        view->mStepTimer = t - 1;
        if (t > 0) return;
        view->mStepTimer = 0;
        cf::CfMoveSubEntry* entry =
            &view->mMoveEntries[(s16)view->field_0x5A];
        if ((entry->field_0xC & 0x400u) != 0) {
            view->field_0x70 |= 0x40;
        } else {
            view->field_0x70 &= ~0x40u;
        }
        cf::CfMoveSubEntry* entry2 =
            &view->mMoveEntries[(s16)view->field_0x5A];
        *(u32*)&view->mPosition.x = *(u32*)&entry2->field_0x0;
        *(u32*)&view->mPosition.y = *(u32*)&entry2->field_0x4;
        *(u32*)&view->mPosition.z = *(u32*)&entry2->field_0x8;
        view->field_0x17C |= 0x20;
        if ((this->field_0x180 & 0x8u) != 0) {
            view->field_0x160 = view->mPosition.y;
            view->field_0x74 = 0x3C;
            view->field_0x70 |= 0x80;
        } else {
            ml::CVec3 dir(0.0f, 0.0f,
                          0.0f);
            sub = (cf::CFunc8008FE8CSub*)this->mpDataPtr->mPosObj;
            if ((view->field_0x70 & 0x40u) != 0) {
                // Face the sub: commit the normalized direction.
                ml::CVec3 d = view->mPosition - *reinterpret_cast<cf::CfObject*>(sub)->CfObject_getPosVector();
                if (d.x != 0.0f || d.y != 0.0f ||
                    d.z != 0.0f) {
                    if (d.x * d.x + d.y * d.y + d.z * d.z ==
                        0.0f) {
                        d = ml::CVec3::zero;
                    } else {
                        PSVECNormalize(d, d);
                    }
                }
                *(u32*)&view->mVelocity.x = *(u32*)&d.x;
                *(u32*)&view->mVelocity.y = *(u32*)&d.y;
                *(u32*)&view->mVelocity.z = *(u32*)&d.z;
                f32 ang = nw4r::math::Atan2FIdx(d.x, d.z);
                reinterpret_cast<cf::CfObject*>(sub)->CfObject_setMoveHeadAngle(0.02454369328916073f * ang);
                if (sub->field_C4 != 0 && sub->field_98 != 0 &&
                    (sub->field_98->field_7A4 &
                     0x10000u) == 0) {
                    CfObjectMove_setAnimModeArgs((u8*)(sub), 3, 0, -1, 1);
                    reinterpret_cast<cf::CObjectState*>(sub)->setStateBitFlag(4);
                    view->field_0x17C |= 1;
                }
            } else if ((view->field_0x70 & 0x100u) != 0) {
                view->field_0x70 |= 0x80;
                view->field_0x74 = 0xA;
            } else if (sub->field_63C <= 10.0f) {
                moveBaseUpdate(this, &dir, &view->mPosition, 0, 0);
                view->mStepTimer = 12;
                view->field_0x17C |= 0x100000;
            } else {
                moveBaseUpdate(this, &dir, &view->mPosition, 0, 0);
                ml::CVec3 d = view->mPosition - *reinterpret_cast<cf::CfObject*>(sub)->CfObject_getPosVector();
                if (d.x != 0.0f || d.y != 0.0f ||
                    d.z != 0.0f) {
                    if (d.x * d.x + d.y * d.y + d.z * d.z ==
                        0.0f) {
                        d = ml::CVec3::zero;
                    } else {
                        PSVECNormalize(d, d);
                    }
                }
                *(u32*)&view->mVelocity.x = *(u32*)&d.x;
                *(u32*)&view->mVelocity.y = *(u32*)&d.y;
                *(u32*)&view->mVelocity.z = *(u32*)&d.z;
                f32 ang = nw4r::math::Atan2FIdx(d.x, d.z);
                reinterpret_cast<cf::CfObject*>(sub)->CfObject_setMoveHeadAngle(0.02454369328916073f * ang);
                if (sub->field_C4 != 0 && sub->field_98 != 0 &&
                    (sub->field_98->field_7A4 &
                     0x10000u) == 0) {
                    CfObjectMove_setAnimModeArgs((u8*)(sub), 3, 0, -1, 1);
                    reinterpret_cast<cf::CObjectState*>(sub)->setStateBitFlag(4);
                    view->field_0x17C |= 1;
                }
            }
            if ((view->field_0x70 & 0x80u) != 0) {
                this->mpDataPtr->field_0x14 =
                    0.0f;
                return;
            }
        }
    } else if ((view->field_0x17C & 0x100000u) != 0) {
        // Pursuit: turn toward the controller position, then hand off.
        ml::CVec3 dir;
        moveBaseUpdate(this, &dir, &view->mPosition, 0, 0);
        u32 t = view->mStepTimer;
        view->mStepTimer = t - 1;
        if (t > 0) {
            this->mpDataPtr->field_0x14 =
                0.0f;
            return;
        }
        sub = (cf::CFunc8008FE8CSub*)this->mpDataPtr->mPosObj;
        f32 ang = nw4r::math::Atan2FIdx(dir.x, dir.z);
        reinterpret_cast<cf::CfObject*>(sub)->CfObject_setMoveHeadAngle(0.02454369328916073f * ang);
        if (sub->field_C4 != 0 && sub->field_98 != 0 &&
            (sub->field_98->field_7A4 &
             0x10000u) == 0) {
            CfObjectMove_setAnimModeArgs((u8*)(sub), 3, 0, -1, 1);
            reinterpret_cast<cf::CObjectState*>(sub)->setStateBitFlag(4);
            view->field_0x17C |= 1;
        }
        *(u32*)&view->mVelocity.x = *(u32*)&dir.x;
        *(u32*)&view->mVelocity.y = *(u32*)&dir.y;
        *(u32*)&view->mVelocity.z = *(u32*)&dir.z;
        view->field_0x17C &= ~0x100000u;
        this->mpDataPtr->field_0x14 =
            0.0f;
        return;
    }

    // Talk-state takeover / +0x74 heading gate / pursuit distance.
    int r0 = 0;
    if ((view->field_0x17C & 1u) != 0) {
        sub = (cf::CFunc8008FE8CSub*)this->mpDataPtr->mPosObj;
        cf::CfObjectModelSub98* p98 = sub->field_98;
        if (p98 != 0 &&
            (p98->field_7A4 & 0x10000u) != 0) {
            if (sub->field_C4 != 0) {
                startAnimSlot(reinterpret_cast<CActParamAnim*>(sub->field_C4), 1, 0, -1, 0);
            }
        } else {
            if (sub->field_C4 != 0 &&
                reinterpret_cast<cf::CObjectState*>(sub)->checkStateFlags(4) != 0) {
                this->mpDataPtr->field_0x14 =
                    0.0f;
                r0 = 1;
            }
        }
        if (r0 == 0) {
            view->field_0x17C &= ~1u;
        }
    }
    if (r0 != 0) return;
    view->field_0x17C |= 0x10000000;
    if ((view->field_0x70 & 0x80u) != 0) {
        s16 t74 = (s16)(view->field_0x74 - 1);
        view->field_0x74 = (s16)t74;
        view->mFloatParam2 = 0.05000000074505806f;
        if (t74 <= 0) {
            view->field_0x70 &= ~0x80u;
        }
    }
    sub = (cf::CFunc8008FE8CSub*)this->mpDataPtr->mPosObj;
    ml::CVec3* p = reinterpret_cast<cf::CfObject*>(sub)->CfObject_getPosVector();
    f32 dx = p->x - view->mPosition.x;
    f32 dz = p->z - view->mPosition.z;
    f32 dist2 = dx * dx + dz * dz;
    f32 th = (sub->field_63C <= 10.0f) ? 16.0f
                                                 : 1.0f;
    int beyondReach = (dist2 > th);
    ml::CVec3 dir74(0.0f, 0.0f, 0.0f);
    if ((this->field_0x180 & 0x8u) != 0 ||
        (view->field_0x70 & 0x40u) != 0) {
        ml::CVec3 d = view->mPosition - *reinterpret_cast<cf::CfObject*>(sub)->CfObject_getPosVector();
        if (d.x != 0.0f || d.y != 0.0f ||
            d.z != 0.0f) {
            if (d.x * d.x + d.y * d.y + d.z * d.z == 0.0f) {
                d = ml::CVec3::zero;
            } else {
                PSVECNormalize(d, d);
            }
        }
        dir74 = d;
        moveBaseLerp(this, &dir74);
    } else if (sub->field_63C <= 10.0f) {
        ml::CVec3 vel = view->mVelocity;
        moveBaseUpdate(this, &dir74, &view->mPosition, 0, 0);
        view->mVelocity = vel;
        f32 h = reinterpret_cast<cf::CfObject*>(sub)->CfObject_getMoveHeadAngle();
        f32 cos = nw4r::math::CosFIdx(40.7436637878418f * h);
        f32 sin = nw4r::math::SinFIdx(40.7436637878418f * h);
        f32 dot = dir74.x * sin + dir74.z * cos;
        if (dot <= 0.0f) {
            view->mStepTimer = 6;
            view->field_0x17C |= 0x100000;
            this->mpDataPtr->field_0x14 =
                0.0f;
            return;
        }
        if (dot <= 0.707099974155426f) {
            view->mFloatParam2 = 0.009999999776482582f;
        }
        moveBaseLerp(this, &dir74);
    } else {
        moveBaseUpdate(this, &dir74, &view->mPosition, 1, 0);
    }
    cf::CfMoveSubEntry* entry3 =
        &view->mMoveEntries[(s16)view->field_0x5A];
    if ((entry3->field_0xC & 0x8000u) != 0 && dist2 > 9.0f) {
        if (view->field_0x72 == 0) {
            if ((view->field_0x70 & 0x2u) != 0) {
                view->field_0x70 &= ~0x2u;
                view->field_0x72 = 0xA;
                view->field_0x64 = 0.0f;
            } else {
                view->field_0x70 |= 0x2;
                view->field_0x72 = 0x28;
                view->field_0x64 =
                    (f32)((rand() % 160) - 80) * ml::deg2rad;
            }
        }
        view->field_0x68 = 0.05000000074505806f *
                               (view->field_0x64 - view->field_0x68) +
                           view->field_0x68;
        view->field_0x72 = view->field_0x72 - 1;
        f32 f30 = view->field_0x68 +
                  0.02454369328916073f *
                      nw4r::math::Atan2FIdx(dir74.x, dir74.z);
        dir74.x = nw4r::math::SinFIdx(40.7436637878418f * f30);
        dir74.z = nw4r::math::CosFIdx(40.7436637878418f * f30);
    }
    // mVec138 pursuit-distance gate.
    ml::CVec3* p2 = reinterpret_cast<cf::CfObject*>(sub)->CfObject_getPosVector();
    f32 mdx = *(f32*)&view->mVec138.x - p2->x;
    f32 mdz = *(f32*)&view->mVec138.z - p2->z;
    if (mdx * mdx + mdz * mdz <= 1.0f) {
        view->field_0x184 = view->field_0x184 + 1;
        if (view->field_0x184 > 0x3C) {
            view->field_0x184 = 0x3C;
            r0 = 1;
        } else {
            r0 = 0;
        }
    } else {
        view->mVec138.x = *(u32*)&p2->x;
        view->mVec138.y = *(u32*)&p2->y;
        view->mVec138.z = *(u32*)&p2->z;
        view->field_0x184 = 0;
        r0 = 0;
    }
    if (r0 != 0) {
        setMoveFacing((cf::CCtrlMoveBase*)this, &dir74, 1.0f);
    } else {
        setMoveFacing((cf::CCtrlMoveBase*)this, &dir74, view->field_0x6C);
    }
    if (beyondReach != 0) {
        if ((this->field_0x180 & 0x8u) != 0) {
            // Keep the sub within reach of the controller.
            if (sub->field_C4 == 0 || sub->field_98 == 0) {
                ml::CVec3 stk = *reinterpret_cast<cf::CfObject*>(sub)->CfObject_getPosVector();
                f32 diff = view->field_0x160 - stk.y;
                if (fabsf(diff) > 1.0f) {
                    if (diff > 0.0f) {
                        stk.y += 0.25f;
                    } else {
                        stk.y -= 0.25f;
                    }
                }
                reinterpret_cast<cf::CfObject*>(sub)->CfObject_setMoveTargetVec(&stk);
            }
            return;
        }
        view->field_0x17C &= 0xFFEFFFDF;
        cf::CfMoveSubEntry* entry4 =
            &view->mMoveEntries[(s16)view->field_0x5A];
        if ((entry4->field_0xC & 0x8u) != 0) {
            if (sub->field_C4 != 0) {
                CfObjectMove_setAnimModeArgs((u8*)(sub), 0x66, 0, -1, 1);
                view->field_0x17C |= 0x8;
            }
        } else if ((entry4->field_0xC & 0x10u) != 0) {
            view->field_0x17C |= 0x80;
        }
        cf::CfMoveSubEntry* entry5 =
            &view->mMoveEntries[(s16)view->field_0x5A];
        if ((entry5->field_0xC & 0x80u) != 0) {
            startMoveHeading();
            this->mpDataPtr->field_0x14 =
                0.0f;
            return;
        }
        if ((entry5->field_0xC & 0x20u) != 0) {
            this->mMoveHook = &cf::CtrlMoveEne::StepMoveEntry;
            view->field_0x70 |= 0x4;
            view->field_0x72 = entry5->field_0xF * 30;
            this->mpDataPtr->field_0x14 =
                0.0f;
            return;
        }
        if ((entry5->field_0xC & 0x4u) != 0) {
            view->field_0x70 |= 1;
        }
        (this->*sRateSelectors[view->field_0x5C])(&view->mStepTimer,
                                                 &view->field_0x6C);
        view->mStepTimer = entry5->field_0xE * 30;
        if ((view->field_0x70 & 1u) != 0) {
            s16 t5 = (s16)(view->field_0x5A - 1);
            view->field_0x5A = (s16)t5;
            if (t5 < 0) {
                view->field_0x5A = 1;
                view->field_0x70 &= ~1u;
            }
        } else {
            s16 t5 = (s16)(view->field_0x5A + 1);
            view->field_0x5A = (s16)t5;
            if (t5 >= view->field_0x58) {
                view->field_0x5A = 0;
            }
        }
        if (view->mStepTimer == 0) {
            view->field_0x70 |= 0x100;
        } else {
            this->mpDataPtr->field_0x14 =
                0.0f;
            view->field_0x70 &= ~0x100u;
        }
    }
}


// Enemy move-controller per-frame update (retail CtrlMoveEne_StepMoveEntry): the +0x8000
// flag path reinstalls the +0x1A8 hook, resets the move-list counters and
// copies the heading into the base position; otherwise the move-list entry at
// +0x78 + field_0x5A*0x14 drives the update: when the +0x72 gate is clear it
// installs the +0x1B4 hook, dispatches the +0x5C record, steps the +0x5A
// timer and clears the flags; when set it decrements the +0x72 gate and runs
// the approach/pursuit logic (CtrlMoveEne_ProbeApproachPoint probe, direction commit via the
// +0xC4 heading, the +0x20 / +0x100000 / +1 flag branches, the mVec138
// pursuit-distance gate) before dispatching the state record again.
void cf::CtrlMoveEne::StepMoveEntry() {
    cf::CtrlMoveEne* view = this;
    if (checkGimmickScan()) return;

    // Active row of the +0x78 move list drives the update.
    cf::CfMoveSubEntry* entry =
        &view->mMoveEntries[(s16)view->field_0x5A];
    if (view->field_0x72 == 0) {
        // Gate clear: install the +0x1B4 hook, dispatch the state record and
        // step the +0x5A row timer.
        this->mMoveHook = &cf::CtrlMoveEne::StepMoveList;
        u32 ev = view->field_0x70 & 0xFFFBu;
        view->field_0x70 = (u16)ev;
        if ((entry->field_0xC & 4u) != 0) {
            view->field_0x70 = (u16)(ev | 1);
        }
        (this->*sRateSelectors[view->field_0x5C])(&view->mStepTimer,
                                                 &view->field_0x6C);
        view->mStepTimer = entry->field_0xE * 30;
        if ((view->field_0x70 & 1u) != 0) {
            s16 t = (s16)(view->field_0x5A - 1);
            view->field_0x5A = t;
            if (t < 0) {
                view->field_0x5A = 1;
                view->field_0x70 &= 0xFFFE;
            }
        } else {
            s16 t = (s16)(view->field_0x5A + 1);
            view->field_0x5A = t;
            if (t >= view->field_0x58) {
                view->field_0x5A = 0;
            }
        }
        view->mStepTimer = 0;
        view->field_0x17C &= 0xFFE9FFDF;
        this->mpDataPtr->field_0x14 =
            0.0f;
        view->field_0x184 = 0;
        return;
    }

    // Gate set: step it and run the approach / pursuit logic. Retail keeps
    // the move sub-object in a callee-saved register across the branches.
    view->field_0x72 = view->field_0x72 - 1;
    u32 flags = view->field_0x17C;
    cf::CFunc80090DB4Sub* sub =
        (cf::CFunc80090DB4Sub*)this->mpDataPtr->mPosObj;
    if ((flags & 0x20u) == 0) {
        // Approach a candidate point around the entry (CtrlMoveEne_ProbeApproachPoint).
        u32 t = view->mStepTimer;
        view->mStepTimer = t - 1;
        if ((int)t > 0) return;
        view->mStepTimer = 0;
        ml::CVec3 out;
        if (CtrlMoveEne_ProbeApproachPoint(this, &out, (cf::CtrlMoveEne*)entry,
                          entry->field_0x10, 0.0f, 0) != 0) {
            if ((this->field_0x180 & 0x8u) == 0 &&
                moveBaseRoute(this, &view->mPosition, 1) == 0) {
                // Probe rejected: retry after a short delay.
                view->mStepTimer = 12;
                view->field_0x17C |= 0x100000;
            } else {
                // Commit: turn the sub toward the adopted point and mirror
                // the normalized direction into the velocity.
                cf::CFunc80090DB4Sub* sub2 =
                    (cf::CFunc80090DB4Sub*)this->mpDataPtr->mPosObj;
                ml::CVec3 dir = view->mPosition - *reinterpret_cast<cf::CfObject*>(sub2)->CfObject_getPosVector();
                if (dir.x != 0.0f || dir.y != 0.0f ||
                    dir.z != 0.0f) {
                    if (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z ==
                        0.0f) {
                        dir = ml::CVec3::zero;
                    } else {
                        PSVECNormalize(dir, dir);
                    }
                }
                f32 ang = nw4r::math::Atan2FIdx(dir.x, dir.z);
                reinterpret_cast<cf::CfObject*>(sub2)->CfObject_setMoveHeadAngle(0.02454369328916073f * ang);
                if (sub2->field_C4 != 0 && sub2->field_98 != 0 &&
                    (sub2->field_98->field_7A4 &
                     0x10000u) == 0) {
                    CfObjectMove_setAnimModeArgs((u8*)(sub2), 3, 0, -1, 1);
                    reinterpret_cast<cf::CObjectState*>(sub2)->setStateBitFlag(4);
                    view->field_0x17C |= 1;
                }
                *(u32*)&view->mVelocity.x = *(u32*)&dir.x;
                *(u32*)&view->mVelocity.y = *(u32*)&dir.y;
                *(u32*)&view->mVelocity.z = *(u32*)&dir.z;
            }
        }
        this->mpDataPtr->field_0x14 =
            0.0f;
        view->field_0x184 = 0;
        return;
    }

    if ((flags & 0x100000u) != 0) {
        // Pursuit: head toward the controller position while the +0x60 timer
        // runs, then re-approach.
        ml::CVec3 dir;
        moveBaseUpdate(this, &dir, &view->mPosition, 0, 0);
        u32 t = view->mStepTimer;
        view->mStepTimer = t - 1;
        if (t == 0) {
            view->mStepTimer = 0;
            cf::CFunc80090DB4Sub* sub2 =
                (cf::CFunc80090DB4Sub*)this->mpDataPtr->mPosObj;
            f32 ang = nw4r::math::Atan2FIdx(dir.x, dir.z);
            reinterpret_cast<cf::CfObject*>(sub2)->CfObject_setMoveHeadAngle(0.02454369328916073f * ang);
            if (sub2->field_C4 != 0 && sub2->field_98 != 0 &&
                (sub2->field_98->field_7A4 &
                 0x10000u) == 0) {
                CfObjectMove_setAnimModeArgs((u8*)(sub2), 3, 0, -1, 1);
                reinterpret_cast<cf::CObjectState*>(sub2)->setStateBitFlag(4);
                view->field_0x17C |= 1;
            }
            *(u32*)&view->mVelocity.x = *(u32*)&dir.x;
            *(u32*)&view->mVelocity.y = *(u32*)&dir.y;
            *(u32*)&view->mVelocity.z = *(u32*)&dir.z;
            view->field_0x17C &= ~0x100000u;
        }
        this->mpDataPtr->field_0x14 =
            0.0f;
        return;
    }

    int done = 0;
    if ((flags & 1u) != 0) {
        // Talk-state takeover: dismiss the +0xC4 icon while the busy state
        // holds the +0x10000 bit, hand control to the icon query, else drop
        // the +1 flag.
        cf::CfObjectModelSub98* p98 = sub->field_98;
        if (p98 != 0 &&
            (p98->field_7A4 & 0x10000u) != 0) {
            if (sub->field_C4 != 0) {
                startAnimSlot(reinterpret_cast<CActParamAnim*>(sub->field_C4), 1, 0, -1, 0);
            }
        } else {
            if (sub->field_C4 != 0 &&
                reinterpret_cast<cf::CObjectState*>(sub)->checkStateFlags(4) != 0) {
                this->mpDataPtr->field_0x14 =
                    0.0f;
                done = 1;
            }
        }
        if (done == 0) {
            view->field_0x17C &= ~1u;
        }
    }
    if (done != 0) return;

    // Close pursuit: keep the sub within reach of the controller. Retail
    // re-queries the position between the two axis loads (dx lives across
    // the second virtual call).
    ml::CVec3* pa = reinterpret_cast<cf::CfObject*>(sub)->CfObject_getPosVector();
    f32 dx = view->mPosition.x - pa->x;
    ml::CVec3* pb = reinterpret_cast<cf::CfObject*>(sub)->CfObject_getPosVector();
    f32 dz = view->mPosition.z - pb->z;
    if (dx * dx + dz * dz > 1.0f) {
        // Out of reach: count the escape frames, then pursue via
        // CtrlMoveEne_CheckPursuitStop / the mVec138 waypoint latch.
        u16 esc = view->field_0x186;
        view->field_0x186 = esc + 1;
        if (esc < 0x258) {
            ml::CVec3 z(0.0f, 0.0f,
                        0.0f);
            if (CtrlMoveEne_CheckPursuitStop(this, &z,
                              2.0f * sub->field_63C) != 0) {
                return;
            }
            ml::CVec3* p2 = reinterpret_cast<cf::CfObject*>(sub)->CfObject_getPosVector();
            f32 mdx = *(f32*)&view->mVec138.x - p2->x;
            f32 mdz = *(f32*)&view->mVec138.z - p2->z;
            if (mdx * mdx + mdz * mdz <= 1.0f) {
                // Reached the waypoint: count the idle frames, then give up.
                u16 idle = view->field_0x184 + 1;
                view->field_0x184 = idle;
                if ((u32)idle > 0x3C) {
                    view->field_0x184 = 0x3C;
                    done = 1;
                }
            } else {
                // Waypoint moved: relatch it from a fresh position query.
                ml::CVec3* p3 = reinterpret_cast<cf::CfObject*>(sub)->CfObject_getPosVector();
                view->mVec138.x = *(u32*)&p3->x;
                view->mVec138.y = *(u32*)&p3->y;
                view->mVec138.z = *(u32*)&p3->z;
                view->field_0x184 = 0;
            }
            if (done == 0) {
                setMoveFacing((cf::CCtrlMoveBase*)this, &z, view->field_0x6C);
                return;
            }
        }
    }
    // Dispatch the state record and finalize the move-list fields.
    (this->*sRateSelectors[view->field_0x5C])(&view->mStepTimer,
                                             &view->field_0x6C);
    view->field_0x184 = 0;
    view->mStepTimer = entry->field_0xE * 30;
    view->field_0x186 = 0;
    view->field_0x17C &= 0xFFE9FFDF;
    this->mpDataPtr->field_0x14 =
        0.0f;
}


// Enemy pursuit scan (retail CtrlMoveEne_ScanGimmickTargets): while the +0x8000 flag is set,
// either leap toward the move sub's position (when far) or, once close, run a
// two-tick gate before scanning the gimmick list for nearby targets to mark.
inline void cf::CtrlMoveEne::markGimmickTarget(int actorId, int flag) {
    if (static_cast<cf::CfObjectMove*>(mpDataPtr->mPosObj)->mTarget[0] != 0) {
        field_0x17C |= 0x4010;
        field_0x15C = actorId;
        if (flag != 0) {
            field_0x17C |= 0x800;
        }
    }
}

void cf::CtrlMoveEne::ScanGimmickTargets() {
    if ((this->field_0x17C & 0x8000u) != 0) {
        f32 dx = this->mPosition.x -
                 this->mpDataPtr->mPosObj->CfObject_getPosVector()->x;
        f32 dz = this->mPosition.z -
                 this->mpDataPtr->mPosObj->CfObject_getPosVector()->z;
        if (dx * dx + dz * dz > 1.0f) {
            ml::CVec3 zero(0.0f, 0.0f, 0.0f);
            moveBaseUpdate(this, &zero, &this->mPosition, 1, 0);
            setMoveFacing((cf::CCtrlMoveBase*)this, &zero, 1.0f);
            return;
        }
        // Close: honour the +0x70 event bits, then step the +0x72 gate.
        if (this->field_0x72 == 0) {
            if ((this->field_0x70 & 0x10u) != 0) {
                if ((static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj))
                        ->mTarget[0] != 0) {
                    CfObjectMove_setAnimModeArgs((u8*)(this->mpDataPtr->mPosObj), 0x66, 0, -1, 1);
                    this->field_0x17C |= 0x8;
                }
            } else if ((this->field_0x70 & 0x20u) != 0) {
                this->field_0x17C |= 0x80;
            }
        }
        this->field_0x72 = this->field_0x72 + 1;
        this->field_0x17C |= 0x10000000u;
        if (this->field_0x72 >= 2) {
            // Scan the gimmick list: mark any target whose XZ distance to the
            // move sub is at most the threshold.
            cf::CfObject* sub = this->mpDataPtr->mPosObj;
            reslist<cf::CfObject*>* list = getReslistB48();
            f32 th = 225.0f;
            for (reslist<cf::CfObject*>::iterator it = list->begin();
                 it != list->end(); ++it) {
                cf::CfObject* gimmick = *it;
                ml::CVec3* gp = gimmick->CfObject_getPosVector();
                ml::CVec3 diff;
                nw4r::math::VEC3Sub(diff, *sub->CfObject_getPosVector(), *gp);
                if (nw4r::math::VEC3LenSq(diff) <= th) {
                    u8* t = (u8*)gimmick->CfObject_getCurrentTarget();
                    if (t != 0) {
                        ((cf::CtrlMoveEne*)(t + 0x84))->markGimmickTarget(this->field_0x15C, (this->field_0x180 >> 7) & 1);
                    }
                }
            }
            markGimmickTarget(field_0x15C, 0);
            this->field_0x17C &= ~0x8000u;
        } else {
            this->mpDataPtr->field_0x14 =
                0.0f;
            return;
        }
    }
    // Common tail: install the StepMoveList hook, clear the +0x20 flag and
    // reset the +0x72 gate / +0x60 step timer / move-data float.
    this->mMoveHook = &cf::CtrlMoveEne::StepMoveList;
    this->field_0x72 = 0;
    this->mStepTimer = 0;
    this->field_0x17C &= ~0x20u;
    this->mpDataPtr->field_0x14 =
        0.0f;
}

// Enemy movement state machine (retail CtrlMoveEne_RunMoveStateMachine). Validates the enemy
// battle object, plans a wander / party-info goal, then either waits on the
// +0x20 bit or pursues: arts-speed latch, distance bands, heading commit
// (aimMoveTarget / CtrlMoveEne_TrackMoveTarget / setMoveFacing) or a close-range face.
void cf::CtrlMoveEne::RunMoveStateMachine() {
    cf::CFunc80091864Actor* ene;
    cf::CFunc8008E760B89* b89;
    cf::CFunc80091864Actor* player;
    u16 esc = 1;
    u32 seedOrCount = 0;
    {
        cf::CCtrlMoveData* data = this->mpDataPtr;
        cf::CCtrlMoveData* data14 = data;
        cf::CfObject* moveObj = data->mPosObj;
        ene = (cf::CFunc80091864Actor*)moveObj;
        if (ene != 0) {
            ene = (cf::CFunc80091864Actor*)((u8*)ene - 0x3E9C);
        }
        if (ene->field_3F60 == 0) {
            data14->field_0x14 = 0.0f;
            return;
        }
    }

    b89 = (cf::CFunc8008E760B89*)lookupCA0ById(ene->field_45C0);
    if (b89 == 0) {
        this
             ->mpDataPtr->field_0x14 = 0.0f;
        return;
    }

    player = (cf::CFunc80091864Actor*)CPartsChange_ResolveLinkedObj();
    if (player == 0) {
        if ((this->field_0x180 & 0x8) != 0) {
            this->field_0x160 = this->field_0x00.y;
        }
        this->mpDataPtr->field_0x14 =
            0.0f;
        return;
    }

    if ((this->field_0x58 & 0x200) != 0) {
        CopyVecWords(this->mVec144, this->field_0x00);
    }

    int blocked = 0;
    if ((this->field_0x17C & 1) != 0) {
        cf::CfObjectMove* movesub =
            static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
        cf::CfObjectModelSub98* s98 = movesub->mSubObj98;
        if (s98 != 0 && (s98->field_7A4 & 0x10000) != 0) {
            if (movesub->mTarget[0] != 0) {
                startAnimSlot(reinterpret_cast<CActParamAnim*>(movesub->mTarget[0]), 1, 0, -1, 0);
            }
        } else if (movesub->mTarget[0] != 0 &&
                   ((cf::CfObject*)movesub)->checkStateFlags(4) !=
                       0) {
            this->mpDataPtr->field_0x14 =
                0.0f;
            blocked = 1;
        }
        if (blocked == 0) {
            this->field_0x17C &= ~1u;
        }
    }
    if (blocked != 0) return;

    if (player->field_3F60 == 0) {
        this->mpDataPtr->field_0x14 =
            0.0f;
        return;
    }

    int tgtActive = 0;
    {
        cf::CFunc80091864Target* tgt = (cf::CFunc80091864Target*)(
            reinterpret_cast<cf::CfObject*>(&player->mSub)
                ->CfObject_getCurrentTarget());
        if (tgt != 0) {
            tgtActive = (tgt->field_200 & 0x10000000u) != 0;
        }
    }

    u16 hw58 = this->field_0x58;
    ml::CVec3 goal;
    int adopted = 0;
    int planned = 0;
    seedOrCount = ene->field_45C6;

    if ((hw58 & 1) != 0) {
        u16 gate = (u16)(this->field_0x5A + 1);
        this->field_0x5A = gate;
        if (gate > 0xF) {
            this->field_0x58 = (u16)(hw58 & ~1u);
            this->field_0x5A = 0;
        }
        *(u32*)&goal.x = this->field_0x00.x;
        *(u32*)&goal.y = this->field_0x00.y;
        *(u32*)&goal.z = this->field_0x00.z;
        if ((this->field_0x180 & 0x8) != 0) {
            if ((player->field_3374 & 0x100) != 0) {
                this->field_0x160 =
                    reinterpret_cast<cf::CfObject*>(&player->mSub)
                        ->CfObject_getPosVector()
                        ->y;
            } else {
                this->field_0x160 =
                    1.5f +
                    reinterpret_cast<cf::CfObject*>(&player->mSub)
                        ->CfObject_getPosVector()
                        ->y;
            }
        }
    } else {
        esc = ene->field_45C4;
        if (esc == 0) esc = 1;
        seedOrCount = ene->field_45C6;
        if (esc == 1) {
            seedOrCount = this->field_0x5C;
            if ((hw58 & 2) != 0) {
                s16 t = (s16)(*(s16*)&this->field_0x6C - 1);
                *(s16*)&this->field_0x6C = t;
                if (t < 0) {
                    this->field_0x5C = (u32)(ml::math::mtRand() & 0xFFFF);
                    this->field_0x58 = (u16)(this->field_0x58 & ~2u);
                }
            } else {
                s32 sv = (s32)this->field_0x5C;
                s32 rem360 = sv - sv / 360 * 360;
                s32 rem100 = sv - sv / 100 * 100;
                f32 ang = (f32)rem360 * ml::deg2rad;
                f32 dist =
                    0.009999999776482582f *
                        (f32)rem100 * b89->field_8C +
                    ene->field_44D8 + player->field_44D8;
                f32 head =
                    (*(f32(**)(cf::CFunc80091864Actor*))(*(u32*)player +
                                                         0x5B4))(player) +
                    ang;
                ml::CVec3 pred =
                    *reinterpret_cast<cf::CfObject*>(&player->mSub)
                         ->CfObject_getPosVector();
                pred.x += dist * nw4r::math::SinFIdx(40.7436637878418f * head);
                pred.z += dist * nw4r::math::CosFIdx(40.7436637878418f * head);

                int found = 0;
                for (s32 idx = (s32)ene->field_45C6 - 1; idx >= 0; idx--) {
                    cf::CFunc80091864Actor* cand =
                        (cf::CFunc80091864Actor*)CPartsChange_GetEnemySlotAt(b89, idx);
                    if (cand == 0) continue;
                    cf::CFunc80091864Target* tgt =
                        (cf::CFunc80091864Target*)(
                            reinterpret_cast<cf::CfObject*>(&cand->mSub)
                                ->CfObject_getCurrentTarget());
                    if (tgt == 0) continue;
                    s32 iv = (s32)tgt->field_E0;
                    s32 irem360 = iv - iv / 360 * 360;
                    s32 irem100 = iv - iv / 100 * 100;
                    f32 iang = (f32)irem360 * ml::deg2rad;
                    f32 idist =
                        0.009999999776482582f *
                            (f32)irem100 * b89->field_8C +
                        cand->field_44D8 + player->field_44D8;
                    f32 ihead =
                        (*(f32(**)(cf::CFunc80091864Actor*))(*(u32*)player +
                                                             0x5B4))(player) +
                        iang;
                    ml::CVec3 ip =
                        *reinterpret_cast<cf::CfObject*>(&cand->mSub)
                             ->CfObject_getPosVector();
                    ip.x += idist * nw4r::math::SinFIdx(40.7436637878418f *
                                                            ihead);
                    ip.z += idist * nw4r::math::CosFIdx(40.7436637878418f *
                                                            ihead);
                    f32 dx = pred.x - ip.x;
                    f32 dz = pred.z - ip.z;
                    f32 th = 1.2000000476837158f *
                             (ene->field_44D8 + cand->field_44D8);
                    if (dx * dx + dz * dz <= th * th) {
                        found = 1;
                        break;
                    }
                }
                if (found != 0) {
                    this->field_0x5C = (u32)(ml::math::mtRand() & 0xFFFF);
                } else {
                    *(s16*)&this->field_0x6C = 0x258;
                    this->field_0x58 = (u16)(this->field_0x58 | 2);
                }
            }
        }

        ml::CVec3 pos =
            *reinterpret_cast<cf::CfObject*>(&player->mSub)
                 ->CfObject_getPosVector();
        f32 head2 =
            (*(f32(**)(cf::CFunc80091864Actor*))(*(u32*)player + 0x5B4))(
                player);
        f32 partyR = b89->field_8C;
        if (esc != 1) partyR += ene->field_44D8;
        cf::CFunc8008E760PartyInfo pi;
        InitRecord(&pi, &pos, head2, (int)esc, (int)seedOrCount, partyR,
                      ene->field_44D8 + player->field_44D8);
        if ((this->field_0x180 & 1) != 0) pi.field_2D = 0;
        if ((this->field_0x180 & 0x8) != 0) {
            pi.field_2D = 0;
            if ((player->field_3374 & 0x100) != 0) {
                this->field_0x160 =
                    reinterpret_cast<cf::CfObject*>(&player->mSub)
                        ->CfObject_getPosVector()
                        ->y;
            } else {
                this->field_0x160 =
                    1.5f +
                    reinterpret_cast<cf::CfObject*>(&player->mSub)
                        ->CfObject_getPosVector()
                        ->y;
            }
        }

        planned = 1;
        int ok = CPartsChange_ProcessPartyInfo(&pi, &goal);
        int accept = 1;
        if (ok != 0) {
            if ((this->field_0x17C & 0x80000000u) != 0 && esc == 1) {
                s16 n = (s16)(this->field_0x76 + 1);
                this->field_0x76 = n;
                if (n <= 6) {
                    ml::CVec3 lift(1.0f, 0.0f,
                                   1.0f);
                    ml::CVec3 from =
                        *reinterpret_cast<cf::CfObject*>(&player->mSub)
                             ->CfObject_getPosVector() +
                        lift;
                    ml::CVec3 to = goal + lift;
                    if (ScnRes_SegQueryForward_E348(&from, &to, 0x44A11, 0, 0) != 0) {
                        accept = 0;
                    }
                }
            }
            if (accept != 0) {
                planned = 0;
                adopted = 1;
                u16 st = (u16)(this->field_0x58 | 0x201);
                *(u32*)&this->field_0x00.x = *(u32*)&goal.x;
                *(u32*)&this->field_0x00.y = *(u32*)&goal.y;
                *(u32*)&this->field_0x00.z = *(u32*)&goal.z;
                CopyVecWords(this->mVec144, this->field_0x00);
                this->field_0x58 = st;
                if ((st & 4) != 0 &&
                    (this->field_0x17C & 0x80000000u) != 0) {
                    reinterpret_cast<cf::CfObject*>(&ene->mSub)
                        ->CfObject_setMoveTargetVec(
                            reinterpret_cast<const ml::CVec3*>(&this->field_0x00));
                }
                this->field_0x17C &= 0x7FFFFFFFu;
            }
        }
        if (planned != 0) {
            if ((this->field_0x58 & 0x200) != 0) {
                *(u32*)&goal.x = this->field_0x00.x;
                *(u32*)&goal.y = this->field_0x00.y;
                *(u32*)&goal.z = this->field_0x00.z;
            } else {
                goal = *reinterpret_cast<cf::CfObject*>(&player->mSub)
                            ->CfObject_getPosVector();
            }
        }
        this->field_0x17C &= ~0x200u;
        this->field_0x58 = (u16)(this->field_0x58 & ~4u);
    }

    f32 speed = 0.0f;
    {
        cf::CFunc80091864Target* tgt = (cf::CFunc80091864Target*)(
            reinterpret_cast<cf::CfObject*>(&player->mSub)
                ->CfObject_getCurrentTarget());
        if (tgt != 0) {
            f32* eneScale = (f32*)reinterpret_cast<cf::CfObject*>(&ene->mSub)
                                ->CfObject_getMoveRateScale();
            if (*eneScale != 0.0f) {
                f32* pcScale =
                    (f32*)reinterpret_cast<cf::CfObject*>(&player->mSub)
                        ->CfObject_getMoveRateScale();
                if (*pcScale != 0.0f) {
                    tgt = (cf::CFunc80091864Target*)(
                        reinterpret_cast<cf::CfObject*>(&player->mSub)
                            ->CfObject_getCurrentTarget());
                    if (tgt != 0 && tgt->field_14 != 0.0f) {
                        u32 w = ((cf::CFunc8008B580Word*)player->field_04
                                     ->getStateData())
                                    ->field_0;
                        if (testActorStatus(player, &w, 0x19) == 0) {
                            u32 w2 =
                                ((cf::CFunc8008B580Word*)player->field_04
                                     ->getStateData())
                                    ->field_0;
                            if (testActorStatus(player, &w2, 3) != 0) {
                                tgt = (cf::CFunc80091864Target*)(
                                    reinterpret_cast<cf::CfObject*>(
                                        &player->mSub)
                                        ->CfObject_getCurrentTarget());
                                f32 arts = tgt->field_14;
                                f32 er =
                                    *(f32*)reinterpret_cast<cf::CfObject*>(
                                         &ene->mSub)
                                         ->CfObject_getMoveRateScale();
                                f32 pr =
                                    *(f32*)reinterpret_cast<cf::CfObject*>(
                                         &player->mSub)
                                         ->CfObject_getMoveRateScale();
                                speed = arts * (pr / er);
                                this->field_0x74 = 0x78;
                                this->field_0x58 =
                                    (u16)(this->field_0x58 | 0x100);
                                this->field_0x68 = speed;
                            }
                        }
                    }
                }
            }
        }
        if ((this->field_0x58 & 0x100) != 0 && speed == 0.0f) {
            s16 t74 = (s16)(this->field_0x74 - 1);
            speed = this->field_0x68;
            this->field_0x74 = t74;
            if (t74 <= 0) {
                this->field_0x58 = (u16)(this->field_0x58 & ~0x100u);
            }
        }
    }

    int over = this->field_0x60 > speed;
    if ((this->field_0x58 & 0x20) != 0) {
        const u32* pw = (const u32*)reinterpret_cast<cf::CfObject*>(&ene->mSub)
                            ->CfObject_getPosVector();
        *(u32*)&this->field_0x4C = pw[0];
        this->field_0x50 = pw[1];
        this->field_0x54 = pw[2];
        s16 wait = (s16)(this->field_0x70 - 1);
        this->field_0x70 = wait;
        int give = 0;
        if (over) {
            give = 1;
        } else if ((this->field_0x58 & 0x40) != 0) {
            if (wait < 0) {
                if (speed != 0.0f) give = 1;
                else {
                    this->field_0x70 = 0x3C;
                    this->field_0x58 = (u16)(this->field_0x58 & ~0x40u);
                }
            }
        } else if (speed != 0.0f) {
            give = 1;
        } else if (wait < 0) {
            give = 1;
        }
        if (give == 0) {
            this->mpDataPtr->field_0x14 =
                0.0f;
            return;
        }
        this->field_0x70 = 0;
        this->field_0x58 = (u16)(this->field_0x58 & ~0x460u);
        this->mpDataPtr->field_0x14 =
            0.0f;
        return;
    }

    ml::CVec3* ep = reinterpret_cast<cf::CfObject*>(&ene->mSub)
                        ->CfObject_getPosVector();
    ml::CVec3 delta = *ep - goal;
    ml::CVec3 deltaXZ = delta;
    f32 rad = ene->field_44D8;
    if (rad <= 0.0f) rad = -rad;
    f32 distSq = deltaXZ.x * deltaXZ.x + deltaXZ.z * deltaXZ.z;
    if (distSq <= rad * rad) {
        this->field_0x64 = 0.0f;
        ml::CVec3 epCopy = *ep;
        const u32* pw = (const u32*)&epCopy;
        *(u32*)&this->field_0x4C = pw[0];
        this->field_0x50 = pw[1];
        this->field_0x54 = pw[2];
        this->field_0x70 = 0;
        if ((this->field_0x58 & 8) != 0) {
            this->field_0x58 = (u16)(this->field_0x58 | 0x18);
        }
        f32 eh =
            (*(f32(**)(cf::CFunc80091864Actor*))(*(u32*)ene + 0x5B4))(ene);
        f32 ph =
            (*(f32(**)(cf::CFunc80091864Actor*))(*(u32*)player + 0x5B4))(
                player);
        f32 align = nw4r::math::CosFIdx(40.7436637878418f * eh) *
                        nw4r::math::CosFIdx(40.7436637878418f * ph) +
                    nw4r::math::SinFIdx(40.7436637878418f * eh) *
                        nw4r::math::SinFIdx(40.7436637878418f * ph);
        if (align > 0.923799991607666f) {
            this->mpDataPtr->field_0x14 =
                0.0f;
            return;
        }
        cf::CfObjectMove* sub =
            static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
        if (sub->mTarget[0] != 0 && sub->mSubObj98 != 0 &&
            (sub->mSubObj98->field_7A4 & 0x10000) ==
                0) {
            CfObjectMove_setAnimModeArgs((u8*)(sub), 3, 0, -1, 1);
            ((cf::CfObject*)sub)->setStateBitFlag(4);
            this->field_0x17C |= 1;
        }
        f32 ps = nw4r::math::SinFIdx(40.7436637878418f * ph);
        f32 pc = nw4r::math::CosFIdx(40.7436637878418f * ph);
        this->mVelocity.x = pc;
        this->mVelocity.y = 0.0f;
        this->mVelocity.z = ps;
        this->mpDataPtr->field_0x14 =
            0.0f;
        return;
    }

    this->field_0x17C &= ~0x8000u;
    f32 scaled =
        speed * *(f32*)reinterpret_cast<cf::CfObject*>(&ene->mSub)
                     ->CfObject_getMoveRateScale();
    f32 nearR;
    f32 farR;
    if ((this->field_0x58 & 0x400) != 0) {
        nearR = 2.0f + rad;
        if (scaled >= 22.0f) nearR += 3.0f;
        farR = 9.0f + rad;
    } else {
        nearR = 4.0f + rad;
        if (scaled >= 22.0f) nearR += 3.0f;
        farR = 12.0f + rad;
    }

    if (speed == 0.0f) {
        if (tgtActive != 0) {
            if (nearR * nearR > distSq) {
                f32 len = distSq;
                if (distSq > 0.0f) {
                    if (distSq <= 0.0f) {
                        nw4r::db::Warning(lbl_eu_80526324, 0x273,
                                                     lbl_eu_80526300);
                    }
                    if (distSq > 0.0f) {
                        len = distSq * nw4r::math::FrSqrt(distSq);
                    }
                }
                speed = this->field_0x60;
                speed = speed + 0.10000000149011612f * (len - nearR);
                if (speed < 0.0f) speed = 0.0f;
                this->field_0x58 = (u16)(this->field_0x58 | 0x400);
            } else if (farR * farR > distSq) {
                f32 len = distSq;
                if (distSq > 0.0f) {
                    if (distSq <= 0.0f) {
                        nw4r::db::Warning(lbl_eu_80526324, 0x273,
                                                     lbl_eu_80526300);
                    }
                    if (distSq > 0.0f) {
                        len = distSq * nw4r::math::FrSqrt(distSq);
                    }
                }
                speed = this->field_0x60;
                speed = speed + 0.10000000149011612f * (len - farR);
                if (speed < 0.0f) speed = 0.0f;
                this->field_0x58 = (u16)(this->field_0x58 | 0x400);
            } else {
                this->field_0x58 = (u16)(this->field_0x58 & ~0x400u);
            }
        } else {
            if (nearR * nearR > distSq) {
                speed = this->field_0x60;
                speed = speed * 2.25f;
                this->field_0x58 = (u16)(this->field_0x58 | 0x400);
            } else if (farR * farR > distSq) {
                speed = this->field_0x60;
                speed = speed * 2.25f;
                this->field_0x58 = (u16)(this->field_0x58 | 0x400);
            } else {
                this->field_0x58 = (u16)(this->field_0x58 & ~0x400u);
            }
        }
    }

    if (over) {
        this->field_0x64 = speed;
        this->field_0x58 = (u16)(this->field_0x58 & ~0x18u);
    } else {
        if ((this->field_0x58 & 8) != 0) {
            f32 haltR = 1.0f + rad;
            if (tgtActive != 0 && haltR * haltR >= distSq) {
                this->field_0x64 = speed;
                this->field_0x58 = (u16)(this->field_0x58 & ~0x418u);
            } else if (distSq >= 0.019999999552965164f) {
                if ((this->field_0x58 & 0x10) != 0) {
                    *(s16*)((u8*)&this->field_0x6C + 2) = (s16)(ml::math::mtRand(0x78) + 0x3C);
                    this->field_0x58 = (u16)(this->field_0x58 & ~0x10u);
                    speed = 0.0f;
                } else {
                    s16 ht = (s16)(*(s16*)((u8*)&this->field_0x6C + 2) - 1);
                    *(s16*)((u8*)&this->field_0x6C + 2) = ht;
                    if (ht < 0) {
                        this->field_0x58 = (u16)(this->field_0x58 & ~0x418u);
                    } else {
                        speed = 0.0f;
                    }
                }
            } else {
                speed = 0.0f;
            }
        }
        if (speed == 0.0f) {
            speed = this->field_0x64 +
                    0.05000000074505806f * (speed - this->field_0x64);
        }
        this->field_0x64 = speed;
    }

    if ((this->field_0x58 & 0x80) != 0) {
        s16 tt = (s16)(this->field_0x72 - 1);
        this->mFloatParam2 = 0.0f;
        this->field_0x72 = tt;
        if (tt <= 0) {
            this->field_0x58 = (u16)(this->field_0x58 & ~0x80u);
        }
    }

    if (speed == 0.0f) {
        const u32* pw = (const u32*)reinterpret_cast<cf::CfObject*>(&ene->mSub)
                            ->CfObject_getPosVector();
        *(u32*)&this->field_0x4C = pw[0];
        this->field_0x50 = pw[1];
        this->field_0x54 = pw[2];
        this->field_0x70 = 0;
        this->mpDataPtr->field_0x14 =
            0.0f;
        return;
    }

    ml::CVec3 savedVel = this->mVelocity;
    ml::CVec3 dir;
    ml::CVec3 goal2 = goal;
    if ((this->field_0x180 & 0x8) != 0) {
        aimMoveTarget(this, &dir, &goal2, 0);
    } else {
        ((void (*)(cf::CtrlMoveEne*, ml::CVec3*, const ml::CVec3*, f32))
             CtrlMoveEne_TrackMoveTarget)(this, &dir, &goal2,
                            1.7000000476837158f * ene->field_44D8);
    }
    this->mVelocity = savedVel;

    cf::CFunc80090DB4Sub* sub63 =
        (cf::CFunc80090DB4Sub*)this->mpDataPtr->mPosObj;
    if (sub63->field_63C >= 1.0f) {
        f32 eh =
            (*(f32(**)(cf::CFunc80091864Actor*))(*(u32*)ene + 0x5B4))(ene);
        f32 c = nw4r::math::CosFIdx(40.7436637878418f * eh);
        f32 s = nw4r::math::SinFIdx(
            40.7436637878418f *
            (*(f32(**)(cf::CFunc80091864Actor*))(*(u32*)ene + 0x5B4))(ene));
        f32 dot = dir.x * s + dir.z * c;
        if (dot <= 0.707099974155426f) {
            if (dot <= 0.0f) {
                this->mVelocity = dir;
                cf::CfObjectMove* sub =
                    static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
                f32 ang = nw4r::math::Atan2FIdx(dir.x, dir.z);
                ((cf::CfObject*)sub)
                    ->CfObject_setMoveHeadAngle(0.02454369328916073f * ang);
                if (sub->mTarget[0] != 0 && sub->mSubObj98 != 0 &&
                    (sub->mSubObj98->field_7A4 &
                     0x10000) == 0) {
                    CfObjectMove_setAnimModeArgs((u8*)(sub), 3, 0, -1, 1);
                    ((cf::CfObject*)sub)->setStateBitFlag(4);
                    this->field_0x17C |= 1;
                }
                this->field_0x58 = (u16)(this->field_0x58 & ~0x80u);
            } else if ((this->field_0x58 & 0x80) == 0) {
                this->field_0x58 = (u16)(this->field_0x58 | 0x80);
                this->field_0x72 = 0x1E;
            }
        }
    }

    if (adopted != 0) {
        *(u32*)&this->field_0x00.x = *(u32*)&goal.x;
        *(u32*)&this->field_0x00.y = *(u32*)&goal.y;
        *(u32*)&this->field_0x00.z = *(u32*)&goal.z;
        this->field_0x58 = (u16)(this->field_0x58 | 1);
    }

    if (speed == 0.0f) {
        const u32* pw = (const u32*)reinterpret_cast<cf::CfObject*>(&ene->mSub)
                            ->CfObject_getPosVector();
        *(u32*)&this->field_0x4C = pw[0];
        this->field_0x50 = pw[1];
        this->field_0x54 = pw[2];
        this->field_0x70 = 0;
        this->mpDataPtr->field_0x14 =
            0.0f;
        return;
    }

    ml::CVec3 commitDir = dir;
    moveBaseLerp(this, &commitDir);
    setMoveFacing((cf::CCtrlMoveBase*)this, &commitDir, speed);

    ml::CVec3* ep2 = reinterpret_cast<cf::CfObject*>(&ene->mSub)
                         ->CfObject_getPosVector();
    f32 lx = *(f32*)&this->field_0x4C - ep2->x;
    f32 ly = *(f32*)&this->field_0x50 - ep2->y;
    f32 lz = *(f32*)&this->field_0x54 - ep2->z;
    if (lx * lx + ly * ly + lz * lz <= 0.0f) {
        s16 lost = (s16)(this->field_0x70 + 1);
        this->field_0x70 = lost;
        if (lost >= 0x3C) {
            this->field_0x70 = 0x3C;
            this->field_0x58 = (u16)(this->field_0x58 | 0x60);
        }
        return;
    }
    this->field_0x70 = 0;
    *(u32*)&this->field_0x4C = *(u32*)&ep2->x;
    this->field_0x50 = *(u32*)&ep2->y;
    this->field_0x54 = *(u32*)&ep2->z;
}


void* cf::CfObjectMove::CfObjectMove_getMovementRate() {
    return &this->mField6E8;
}

void cf::CtrlMoveEne::RateZeroFlat(u32* out1, f32* out2) {
    *out1 = 0;
    *out2 = 0.0f;
}

// Stores the movement-rate divisor into *out2: the +0x1D8 slot's value over
// the +0x138 slot's value, falling back to 0.0f when +0x138 reads 0. *out1
// receives 0.
void cf::CtrlMoveEne::RateDivisorSlot0(u32* out1, f32* out2) {
    *out1 = 0;
    f32 result = getMoveRate();
    *out2 = result;
}

void cf::CtrlMoveEne::RateDivisorSlot12C(u32* out1, f32* out2) {
    *out1 = 0x12C;
    f32 result = getMoveRate();
    *out2 = result;
}

void cf::CtrlMoveEne::RateDivisorSlot258(u32* out1, f32* out2) {
    *out1 = 0x258;
    f32 result = getMoveRate();
    *out2 = result;
}

void cf::CtrlMoveEne::RateDivisorSlot384(u32* out1, f32* out2) {
    *out1 = 0x384;
    f32 result = getMoveRate();
    *out2 = result;
}

void cf::CtrlMoveEne::RateUnitFlat(u32* out1, f32* out2) {
    *out1 = 0;
    *out2 = 1.0f;
}

void cf::CtrlMoveEne::RateUnitSlot12C(u32* a, f32* b) {
    *a = 0x12C;
    *b = 1.0f;
}

void cf::CtrlMoveEne::RateUnitSlot258(u32* a, f32* b) {
    *a = 0x258;
    *b = 1.0f;
}

void cf::CtrlMoveEne::RateUnitSlot384(u32* a, f32* b) {
    *a = 0x384;
    *b = 1.0f;
}

// Rand-gated rate query: when mtRand(100) is at/above the threshold, writes
// the 1.0f fallback to *out2; otherwise writes the movement-rate divisor
// (*out2 = +0x1D8 rate over +0x138 divisor, 0.0f when the divisor reads 0).
// *out1 receives 0.
void cf::CtrlMoveEne::RateRandGate50Slot0(u32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x50) {
        *out2 = 1.0f;
    } else {
        f32 result = getMoveRate();
        *out2 = result;
    }
    *out1 = 0;
}

// Same as CtrlMoveEne_RateRandGate50Slot0 with threshold 70 and *out1 = 0x12C.
void cf::CtrlMoveEne::RateRandGate46Slot12C(u32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x46) {
        *out2 = 1.0f;
    } else {
        f32 result = getMoveRate();
        *out2 = result;
    }
    *out1 = 0x12C;
}

// Same as CtrlMoveEne_RateRandGate50Slot0 with threshold 60 and *out1 = 0x258.
void cf::CtrlMoveEne::RateRandGate3CSlot258(u32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x3C) {
        *out2 = 1.0f;
    } else {
        f32 result = getMoveRate();
        *out2 = result;
    }
    *out1 = 0x258;
}

// Same as CtrlMoveEne_RateRandGate50Slot0 with threshold 50 and *out1 = 0x384.
void cf::CtrlMoveEne::RateRandGate32Slot384(u32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x32) {
        *out2 = 1.0f;
    } else {
        f32 result = getMoveRate();
        *out2 = result;
    }
    *out1 = 0x384;
}

// Rand-gated movement-rate setter (retail CtrlMoveEne_RateSelectDuel50): when mtRand(100) is
// at/above 0x50, writes the movement-rate divisor into *out2, *out1 = 0x3C and
// raises the +0x80 flag; otherwise the same rate with *out1 = 0x12C. The rate
// is +0x1D8 over +0x138 (0.0f fallback when the divisor reads 0).
void cf::CtrlMoveEne::RateSelectDuel50(u32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x50) {
        f32 div = *(float*)this->mpDataPtr->mPosObj->CfObject_getMoveRateScale();
        f32 result;
        if (div) {
            cf::CtrlMoveEneSub* sub = (cf::CtrlMoveEneSub*)this->mpDataPtr->mPosObj;
            f32 denom = *(float*)sub->CfObject_getMoveRateScale();
            result = *((cf::CtrlMoveEneSub*)sub)->CfObjectMove_getMovementRate() / denom;
        } else {
            result = 0.0f;
        }
        *out2 = result;
        *out1 = 0x3C;
        this->field_0x17C |= 0x80;
    } else {
        f32 div = *(float*)this->mpDataPtr->mPosObj->CfObject_getMoveRateScale();
        f32 result;
        if (div) {
            cf::CtrlMoveEneSub* sub = (cf::CtrlMoveEneSub*)this->mpDataPtr->mPosObj;
            f32 denom = *(float*)sub->CfObject_getMoveRateScale();
            result = *((cf::CtrlMoveEneSub*)sub)->CfObjectMove_getMovementRate() / denom;
        } else {
            result = 0.0f;
        }
        *out2 = result;
        *out1 = 0x12C;
    }
}

// Three-way rand-gated movement-rate setter (retail CtrlMoveEne_RateSelectTriple5A3C): mtRand(100)
// at/above 0x5A behaves like CtrlMoveEne_RateSelectDuel50's high path (*out1 = 0x3C + flag);
// in [0x3C, 0x5A) writes the 1.0f fallback; below 0x3C writes the rate with
// *out1 = 0x12C.
void cf::CtrlMoveEne::RateSelectTriple5A3C(u32* out1, f32* out2) {
    int r = ml::math::mtRand(100);
    if (r >= 0x5A) {
        f32 div = *(float*)this->mpDataPtr->mPosObj->CfObject_getMoveRateScale();
        f32 result;
        if (div) {
            cf::CtrlMoveEneSub* sub = (cf::CtrlMoveEneSub*)this->mpDataPtr->mPosObj;
            f32 denom = *(float*)sub->CfObject_getMoveRateScale();
            result = *((cf::CtrlMoveEneSub*)sub)->CfObjectMove_getMovementRate() / denom;
        } else {
            result = 0.0f;
        }
        *out2 = result;
        *out1 = 0x3C;
        this->field_0x17C |= 0x80;
    } else {
        if (r >= 0x3C) {
            *out2 = 1.0f;
        } else {
            f32 div = *(float*)this->mpDataPtr->mPosObj->CfObject_getMoveRateScale();
            f32 result;
            if (div) {
                cf::CtrlMoveEneSub* sub = (cf::CtrlMoveEneSub*)this->mpDataPtr->mPosObj;
                f32 denom = *(float*)sub->CfObject_getMoveRateScale();
                result = *((cf::CtrlMoveEneSub*)sub)->CfObjectMove_getMovementRate() / denom;
            } else {
                result = 0.0f;
            }
            *out2 = result;
        }
        *out1 = 0x12C;
    }
}

// Stores a heading value, forwards it to the movement sub-object's vtable
// +0xC4 slot, and raises the battle-state event while the +0x74 slot reports
// active.
void CtrlMoveEne_CommitHeadAngle(cf::CCtrlMoveData* self, f32 f) {
    self->field_0x0C = f;
    cf::CfObject* sub = self->mPosObj;
    if (sub) {
        sub->CfObject_setMoveHeadAngle(f);
        if (self->mPosObj->CfObject_isMoveActiveNow() != 0) {
            CfObjectMove_setAnimModeArgs((u8*)(self->mPosObj), 3, 0, -1, 1);
        }
    }
}
