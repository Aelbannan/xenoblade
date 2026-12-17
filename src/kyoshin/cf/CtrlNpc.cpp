#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
// Auto-scaffolded catalog TU for kyoshin/cf/CtrlNpc
#include "kyoshin/code_800A3B24.hpp"
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/harness_catalog.hpp"
#include "monolib/scn/CScn.hpp"

#include <cstdio>
#include <cmath>

#include <monolib/math/CVec3.hpp>
#include <revolution/mtx/vec.h>  // PSVECMag
#include <monolib/math/Random.hpp>
#include <nw4r/math/math_arithmetic.h>
#include <nw4r/math/math_triangular.h>

#include "kyoshin/cf/CtrlNpc.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // real C++ CfGameManager declarations
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
// CfT_PlayRateGet is declared in CfGameManager.hpp as extern "C" float.

// typed retail data (replaces old byte blobs): strings sized to retail gaps,
// sdata2 as one struct to freeze MWCC order and keep the leading 0.0 live.
__attribute__((used)) const char lbl_eu_804FBB00[0x0C] = "cf::CtrlNpc";
struct Sdata2_CtrlNpc {
    float f0,f1,f2,f3,f4,f5,f6,f7,f8,f9;
    double d0;
    float f10,f11,f12,f13,f14,f15,f16,f17;
    double d1;
    float f18,f19,f20,f21,f22,f23,f24,f25,f26,f27;
};
__declspec(section ".sdata2") __attribute__((used, aligned(8)))
const Sdata2_CtrlNpc sdata2_CtrlNpc = {
    0.0f, 10.0f, 4.0f, 1.0f, 0.1f, 0.024543693f, 3.6f, 0.8f, 0.01f, 180.0f,
    4503601774854144.0,
    1000.0f, 3600.0f, 50.0f, 9.0f, 5.9f, -0.21f, 2.0f, 100.0f,
    4503599627370496.0,
    8.0f, 0.0625f, 0.0121f, 0.3f, 5.0f, 0.09f, 0.040000003f, 0.2f, 0.5f, 360.0f
};
#define lbl_eu_80666698 sdata2_CtrlNpc.f0
#define lbl_eu_806666A4 sdata2_CtrlNpc.f3
#define lbl_eu_806666A8 sdata2_CtrlNpc.f4
#define lbl_eu_806666AC sdata2_CtrlNpc.f5
#define lbl_eu_806666B0 sdata2_CtrlNpc.f6
#define lbl_eu_80666700 sdata2_CtrlNpc.f22
#define lbl_eu_80666714 sdata2_CtrlNpc.f27

// 0x80093D74: build the CtrlBase part, then the +0x30 NPC move controller,
// then reset the target/talk state.
cf::CtrlNpc::CtrlNpc(void* owner) : CtrlBase(owner), mMove(this) {
    mSavedPosX.f = lbl_eu_80666698;
    mSavedPosY.f = lbl_eu_80666698;
    mSavedPosZ.f = lbl_eu_80666698;
    mWaitTimer = 0;
    mWanderTimer = 0;
    mBusyState = 0;
    field_C0 = 0;
    mCarryArmFlag = 0;
    mCarryFlag = 0;
    mWaypointIdx = 0;
    field_D4 = 10.0f;
    mArrivedFlag = 0;
    field_DE = 0x1e;
    mHeadingTrackFlag = 0;
    mSavedAnimPage = 0;
    mSavedHeadAngle = lbl_eu_80666698;
}

// 0x80094154: set the action id. When switching away from a movement action
// (4/5), report the current target/position offset to the character object
// and (on success) bump the page counter / set the done flags.
void CtrlNpcSetAction(cf::CtrlNpc* npc, u32 param) {
    reinterpret_cast<cf::CObjectParam*>(npc->mField28)->CObjectParam_getParamPtr();
    u16 c0 = npc->field_C0;
    npc->mArrivedFlag = 0;
    if (param != c0) {
        if (c0 == 4 || c0 == 5) {
            const ml::CVec3* posf =
                reinterpret_cast<const ml::CVec3*>(reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_getPosVector());
            const ml::CVec3* tgt =
                reinterpret_cast<const ml::CVec3*>(&npc->mSavedPosX);
            // Kernel output vector declared first; snapshot copy second.
            // VEC3Sub emits the paired-single subtraction kernel;
            // VEC3LenSq's register-bound param keeps &diff materialized in a
            // callee-saved register across the offset 0x160 slot call, like retail.
            ml::CVec3 v;
            nw4r::math::VEC3Sub(
                reinterpret_cast<nw4r::math::VEC3*>(&v),
                reinterpret_cast<const nw4r::math::VEC3*>(tgt),
                reinterpret_cast<const nw4r::math::VEC3*>(posf));
            ml::CVec3 diff = v;
            const nw4r::math::VEC3* pd =
                reinterpret_cast<const nw4r::math::VEC3*>(&diff);
            if (reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_checkSubReady() != 0 &&
                (gmPauseFlags & 0x04000000) == 0) {
                f32 len2 = nw4r::math::VEC3LenSq(pd);
                if (len2 < 4.0f) {
                    npc->mArrivedFlag += 1;
                    if (npc->field_C0 == 4) {
reinterpret_cast<cf::CfObjectMove*>(npc->mField28)->CfObjectMove_setTargetC4Arg(0);
                        npc->mField2C |= 0x10;
                    } else if (npc->field_C0 == 5) {
                        npc->mField2C |= 0x8;
                    }
                }
            }
        }
    }
    if (param <= 3) {
        npc->mField28->setAnimModeArgs(1, 1, -1, 1);
    }
    npc->mSavedAnimPage = 0;
    npc->mHeadingTrackFlag = 0;
    npc->field_C0 = (u16)param;
    npc->mField14 = lbl_eu_80666698;
    npc->mBusyState = 0;
}

// TU-local view of the CfObjectMove +0xC4 target word written by
// CfObjectMove_UnkVirtualFunc6 (exact layout; the target class is unnamed).
struct CtrlNpcC4Target {
    u8 _pad[0x37C];            // 0x00-0x37B
    unsigned long field_37C;  // 0x37C-0x37F
};
void cf::CfObjectMove::CfObjectMove_setTargetC4Arg(u32 val) {
    CtrlNpcC4Target* ptr = reinterpret_cast<CtrlNpcC4Target*>(this->mTarget[0]);
    if (ptr != 0)
        ptr->field_37C = val;
}

// 0x80094310: clear the input flags, then run the action and talk updates.
void cf::CtrlNpc::updateInput() {
    mField4 = 0;
    updateAction();
    updateTalk();
}

extern "C" void CtrlNpcAdvanceBehavior(cf::CtrlNpc* npc);

// 0x8009398C: per-frame NPC action-state dispatcher. Gates on the
// presentation flag probe and the character's busy/lock virtuals, then runs
// the per-action handler table (mBusyState-indexed member-pointer tables) and
// the shared search-helper progress check (inlined per action, as in retail);
// finally, if the character reports a heading update is due, re-feeds
// field_0C into it.
void cf::CtrlNpc::updateAction() {
    u16 act;
    // Singleton fetched but unused at this site (retail discards the result).
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x1000000))
        goto gateFail;
    if (reinterpret_cast<cf::CObjectState*>(this->mField28)->checkStateFlags8(1) != 0)
        goto gateFail;
    if (reinterpret_cast<cf::CObjectState*>(this->mField28)->checkStateFlags8(0x4000) == 0)
        goto bodyStart;
gateFail:
    this->mField14 = lbl_eu_80666698;
    return;
bodyStart:
    {
            if ((NpcCharView(this->mField28)->mFlags68 & 0x00100000) == 0 &&
                reinterpret_cast<cf::CObjectState*>(this->mField28)->checkStateFlags(1) != 0) {
            reinterpret_cast<cf::CObjectState*>(this->mField28)->setStateBitFlag(1);
            reinterpret_cast<cf::CfObjectModel*>(this->mField28)->CfObjectModel_bindModelTo(nullptr, "JUhead");
        }

        if ((this->mField2C & 0x08) != 0) {
            this->mField14 = lbl_eu_80666698;
            // Search helper kept live across the calls (retail r30).
            CScnItemModel* search = NpcCharView(this->mField28)->mSubObj98;
            if (search == 0)
                goto mask08;
            if (simGetLeafAnimDist(search) < lbl_eu_806666A4)
                goto mask08;
            if (NpcCharView(this->mField28)->mTarget0 != 0)
                goto tail;
        mask08:;
            this->mField2C &= ~0x08;
            if (search == 0)
                goto tail;
            if (this->mAnimAlt2 < 1)
                goto tail;
            this->mField28->setAnimModeArgs(this->mAnimAlt2, 1, -1, 1);
            this->mField2C |= 0x10;
            goto tail;
        }

        if ((this->mField2C & 0x10) != 0) {
            // retail keeps this as an int tested with cmpi, not a bool.
            int ready = this->mField28->CfObject_checkTargetState();
            if (ready == 0) {
                CScnItemModel* s = NpcCharView(this->mField28)->mSubObj98;
                if (s != 0 && (s->flags7A4 & 0x00010000) != 0)
                    ready = 1;
            }
            if (ready == 0)
                goto tail;
            this->mField2C &= ~0x10;
            NpcCharView(this->mField28)->mAnimState = 1;
            goto tail;
        }

        act = this->field_C0;
        if ((u16)(act + 0xFFFF) <= 1) { // actions 1..2: movement/walk handlers
            if (this->mField28 == 0)
                goto noMove;
            // Offset query takes the action kind (retail reuses r4 holding
            // the halfword unchanged).
            if (reinterpret_cast<cf::CfObject*>(this->mField28)->CfObject_checkSubReady() != 0 ||
                (NpcCharView(this->mField28)->mFlags68 & 0x2000) != 0) {
                int be = this->mBusyState;
                if (be >= 0) {
                    if (be < 4)
                        ((void (*)(cf::CtrlNpc*))gNpcActionState1Handlers[be*3+2])(this);
                }
                goto tail;
            } else {
            noMove:
                this->mField14 = lbl_eu_80666698;
            }
            goto tail;
        }

        // Shared post-dispatch check (inlined per action in retail): when the
        // search helper's progress floats cross their thresholds, run its
        // settle helper.
        if (act == 3) {
            if (this->mTargetCount != 0) {
                int be = this->mBusyState;
                if (be >= 0) {
                    if (be < 3)
                        ((void (*)(cf::CtrlNpc*))gNpcActionState2Handlers[be*3+2])(this);
                }
            }
            if (NpcCharView(this->mField28)->mSubObj98 != 0) {
                cf::CfObjectMove* o = this->mField28;
                if (lbl_eu_80666698 >= o->CfObject_getProgressHigh())
                    goto chk3;
                if (o->CfObject_getProgressHigh() < lbl_eu_806666A4)
                    goto settle3;
            chk3:
                if (lbl_eu_80666698 >= o->CfObject_getProgressLow())
                    goto tail;
                if (o->CfObject_getProgressLow() >= lbl_eu_806666A4)
                    goto tail;
            settle3:
                scnImN4DynStart(static_cast<CScnItemModelNw4r*>(NpcCharView(o)->mSubObj98));
            }
            goto tail;
        }
        if (act == 6) {
            CtrlNpcAdvanceBehavior(this);
            goto tail;
        }
        if (act == 4) {
            int be = this->mBusyState;
            if (be >= 0) {
                if (be < 2)
                    ((void (*)(cf::CtrlNpc*))gNpcAnimMode16Handlers[be*3+2])(this);
            }
            if (NpcCharView(this->mField28)->mSubObj98 != 0) {
                cf::CfObjectMove* o = this->mField28;
                if (lbl_eu_80666698 >= o->CfObject_getProgressHigh())
                    goto chk4;
                if (o->CfObject_getProgressHigh() < lbl_eu_806666A4)
                    goto settle4;
            chk4:
                if (lbl_eu_80666698 >= o->CfObject_getProgressLow())
                    goto tail;
                if (o->CfObject_getProgressLow() >= lbl_eu_806666A4)
                    goto tail;
            settle4:
                scnImN4DynStart(static_cast<CScnItemModelNw4r*>(NpcCharView(o)->mSubObj98));
            }
            goto tail;
        }
        if (act == 5) {
            int be = this->mBusyState;
            if (be >= 0) {
                if (be < 3)
                    ((void (*)(cf::CtrlNpc*))gNpcAnimModeHandlers[be*3+2])(this);
            }
            if (NpcCharView(this->mField28)->mSubObj98 != 0) {
                cf::CfObjectMove* o = this->mField28;
                if (lbl_eu_80666698 >= o->CfObject_getProgressHigh())
                    goto chk5;
                if (o->CfObject_getProgressHigh() < lbl_eu_806666A4)
                    goto settle5;
            chk5:
                if (lbl_eu_80666698 >= o->CfObject_getProgressLow())
                    goto tail;
                if (o->CfObject_getProgressLow() >= lbl_eu_806666A4)
                    goto tail;
            settle5:
                scnImN4DynStart(static_cast<CScnItemModelNw4r*>(NpcCharView(o)->mSubObj98));
            }
            goto tail;
        }
        this->mBusyState = 0;
        this->mField14 = lbl_eu_80666698;
        goto tail;

    tail:
        if (reinterpret_cast<cf::CObjectState*>(this->mField28)->checkStateFlags(4) == 0)
            return;
        if (NpcCharView(this->mField28)->mTarget0 == 0)
            return;
        this->mField14 = lbl_eu_80666698;
        reinterpret_cast<cf::CfObject*>(this->mField28)->CfObject_setMoveHeadAngle(this->mFieldC);
        this->mField28->setAnimModeArgs(3, 0, -1, 1);
        reinterpret_cast<cf::CObjectState*>(this->mField28)->setStateBitFlag(4);
            return;
    }
}

// 0x80094900: per-frame NPC talk/page controller update. Runs while the scene
// clock is running: adjusts the character's action flags, tracks the current
// event page against the saved heading, then (when the character is not busy)
// looks up the NPC's talk row in the bdat tables and drives the heading toward
// the talk target.
// Message buffer: text at 0x88..0x187 and length word at 0x188 (the struct's
// address escapes through strcpy / UIWin_CreateTalkWin, which keeps the length
// stores alive exactly like retail).
struct NpcMsgBuf {
    char text[0x100];   // 0x00
    u32 len;            // 0x100
};

void cf::CtrlNpc::updateTalk() {
    // Frame homes mirror retail (top-down by first use): message buffer,
    // name buffer, heading-diff vectors, then the column slots (first-used
    // highest). Column unions stay memory-resident like retail.
    NpcMsgBuf msg;
    ml::CVec3 diff;
    ml::CVec3 diffCopy;
    NpcColNarrow v48, v44, v40, v3C, v38, v34, v30, v2C, v28, v24, v20, v1C,
        v18, v14, v10, v0C, v08;

    if (gmScene->getFrameDelta() > lbl_eu_80666698) {
        msg.text[0] = 0;
        msg.len = 0;

        if (reinterpret_cast<cf::CObjectState*>(this->mField28)->checkStateFlags(8) != 0) {
            reinterpret_cast<cf::CObjectState*>(this->mField28)->applyStateFlags(0x2000);
        } else {
            reinterpret_cast<cf::CObjectState*>(this->mField28)->clearStateFlags8(0x2000);
        }

        if (reinterpret_cast<cf::CObjectState*>(this->mField28)->checkStateFlags8(1) != 0) {
            reinterpret_cast<cf::CObjectState*>(this->mField28)->setStateBitFlag(1);
        } else if (this->mHeadingTrackFlag != 0) {
            f32 d = this->mSavedHeadAngle - reinterpret_cast<cf::CfObject*>(this->mField28)->CfObject_getMoveHeadAngle();
            if (ml::math::abs(d) <= 0.1f)
                this->mHeadingTrackFlag = 0;
        }

        if (reinterpret_cast<cf::CObjectState*>(this->mField28)->checkStateFlags(1) != 0 &&
            reinterpret_cast<cf::CObjectState*>(this->mField28)->checkStateFlags8(0x1000) == 0) {
            cf::CfObject* target =
                (cf::CfObject*)findObjectById(reinterpret_cast<cf::CObjectParam*>(this->mField28)->CObjectParam_getSelfObjectId());
            if (target != 0 && NpcCharView(this->mField28)->mTarget0 != 0) {
                int page = (int)this->mField28->mTarget[0]->getAnimModelId();
                int flag = 1;
                u32 st = NpcCharView(this->mField28)->mNpcKind;
                if ((st == 1 || st == 8 || st == 0x13) && page >= 0x21 &&
                    page <= 0x26)
                    flag = 0;
                if (flag != 0) {
                    CScnItemModel* search = NpcCharView(this->mField28)->mSubObj98;
                    if (search != 0) {
                        // retail compares against 0xFFFFFFFF (unsigned ->
                        // addis+cmplwi form).
                        u32 found =
                            (u32)search->vfunc44("JUhead");
                        if (found != 0xFFFFFFFF) {
                            char* t = (char*)target;
                            if (t != 0) t -= 0x3E9C;
                            if (t != 0) t += 0x3E9C;
                            reinterpret_cast<cf::CfObjectModel*>(this->mField28)->CfObjectModel_bindModelTo(reinterpret_cast<cf::CfObject*>(t), "JUhead");
                        }
                    }
                }
                if (page < 0x21 || page > 0x26) {
                    if (this->mSavedAnimPage == 0)
                        this->mSavedAnimPage = (u16)page;
                    if (this->mHeadingTrackFlag == 0)
                        this->mSavedHeadAngle = reinterpret_cast<cf::CfObject*>(this->mField28)->CfObject_getMoveHeadAngle();
                    const ml::CVec3* selfPos = reinterpret_cast<
                        const ml::CVec3*>(reinterpret_cast<cf::CfObject*>(this->mField28)->CfObject_getPosVector());
                    const ml::CVec3* tgtPos = reinterpret_cast<
                        const ml::CVec3*>(target->CfObject_getPosVector());
                    // Paired-single kernel: diff = tgt - this, snapshot copy,
                    // then heading from the x/z components.
                    nw4r::math::VEC3Sub(
                        reinterpret_cast<nw4r::math::VEC3*>(&diff),
                        reinterpret_cast<const nw4r::math::VEC3*>(tgtPos),
                        reinterpret_cast<const nw4r::math::VEC3*>(selfPos));
                    diffCopy = diff;
                    // atan args come from the snapshot copy (retail reuses
                    // the copy's f1/f2 loads for the call arguments).
                    f32 h = 0.024543693f *
                            nw4r::math::Atan2FIdx(diffCopy.x, diffCopy.z);
                    reinterpret_cast<cf::CfObject*>(this->mField28)->CfObject_setMoveHeadAngle(h);
                    this->mField28->setAnimModeArgs(3, 0, -1, 1);
                } else {
                    this->mSavedAnimPage = 0;
                }
            }
            if (reinterpret_cast<cf::CObjectState*>(this->mField28)->checkStateFlags8(0x1000) == 0) {
                reinterpret_cast<cf::CObjectState*>(this->mField28)->setStateBitFlag(1);
                reinterpret_cast<cf::CObjectState*>(this->mField28)->applyStateFlags(1);
                if (target != 0)
                    this->mHeadingTrackFlag = 1;
            }
        }

        // Not in the talk state: run the page cleanup/advance logic.
        if (reinterpret_cast<cf::CObjectState*>(this->mField28)->checkStateFlags(1) == 0) {
            if (reinterpret_cast<cf::CObjectState*>(this->mField28)->setStateBitMask0(1, 0) != 0 && this->mSavedAnimPage != 0) {
                reinterpret_cast<cf::CfObject*>(this->mField28)->CfObject_setMoveHeadAngle(this->mSavedHeadAngle);
                this->mField28->setAnimModeArgs(3, 0, -1, 1);
                if (reinterpret_cast<cf::CObjectState*>(this->mField28)->checkStateFlags8(0x1000) == 0) {
                    this->mField28->setAnimModeArgs(this->mSavedAnimPage, 0, -1, 1);
                    this->mSavedAnimPage = 0;
                }
            }
            if (this->mSavedAnimPage != 0 && reinterpret_cast<cf::CObjectState*>(this->mField28)->checkStateFlags8(0x1000) == 0 &&
                reinterpret_cast<cf::CObjectState*>(this->mField28)->checkStateFlags8(1) == 0) {
                this->mField28->setAnimModeArgs(this->mSavedAnimPage, 0, -1, 1);
                this->mSavedAnimPage = 0;
            }
        }

        Bdat_GetTable_AA34();
        Bdat_GetTable_AA34();
        BdatHeader* fp1 = static_cast<BdatHeader*>(getFP("FLD_npclist"));
        // Zeroed here (not at function top) so the 8-word inline clear lands
        // between the getFP call and sprintf, like retail.
        char sbuf[0x20] = {0};
        sprintf(sbuf, "autotalklist%02d%02d", gmGlobalFlag42,
                gmGlobalFlag44);
        Bdat_GetTable_AA34();
        BdatHeader* fp2 = static_cast<BdatHeader*>(getFP(sbuf));

        if (reinterpret_cast<cf::CObjectState*>(this->mField28)->setStateBitMask0(0x2000, 1) != 0) {
            this->mBdatRowIndex = 0;
            // Scan the 6 NPC-kind rows; each column gate must pass before the
            // message column is copied into strbuf and handed to the text
            // object.
            // Scan the 6 NPC-kind rows; each column gate must pass before the
            // message column is copied into strbuf and handed to the text
            // object.
            for (u32 i = 0; i < 6; i++) {
                v48.w = getBdatStringColumnValue(
                    fp1, gNpcAutotalkColumnNames[i], NpcCharView(this->mField28)->mNpcKind);
                u8 count = v48.b;
                if (count == 0)
                    continue;

                v44.w = getBdatStringColumnValue(
                    fp2, "scenario_s", count);
                v40.w = getBdatStringColumnValue(
                    fp2, "scenario_e", count);
                u32 cur = CtrlRemote_TouchBitByArg(UIWin_PackHiLo(0x200001, 0));
                if ((int)cur < (int)v44.h)
                    continue;
                if ((int)v40.h < (int)cur)
                    continue;

                const char* col2 =
                    gNpcTimeColumnNames[(u16)cf::CfGameManager::getControllerWordA33C() /
                                    3];
                v3C.w = getBdatStringColumnValue(fp2, col2, count);
                if (v3C.b == 0)
                    continue;

                v38.w = getBdatStringColumnValue(
                    fp2, "quest_no", count);
                if (v38.h != 0) {
                    u32 f = CtrlRemote_TouchBitByArg(UIWin_PackHiLo(0x2203E8, v38.h));
                    if (f != 0xFE && f != 0xFF)
                        continue;
                }

                v34.w = getBdatStringColumnValue(
                    fp2, "relate_no", count);
                if (v34.h != 0) {
                    u32 f =
                        CtrlRemote_TouchBitByArg(UIWin_PackHiLo(0x608190, v34.h));
                    v30.w = getBdatStringColumnValue(
                        fp2, "relate", count);
                    if (f != v30.b)
                        continue;
                }

                v2C.w = getBdatStringColumnValue(
                    fp2, "select_no", count);
                if (v2C.b != 0) {
                    u32 f = CtrlRemote_TouchBitByArg(UIWin_PackHiLo(0x798064, v2C.b));
                    v28.w = getBdatStringColumnValue(
                        fp2, "select", count);
                    if (f != v28.b)
                        continue;
                }

                v24.w = getBdatStringColumnValue(
                    fp2, "popular_no", count);
                if (v24.b != 0) {
                    u32 f = CtrlRemote_TouchBitByArg(UIWin_PackHiLo(0x210007, v24.b));
                    v20.w = getBdatStringColumnValue(
fp2, "popular", count);
                    if (f < v20.h)
                        continue;
                }

                v1C.w = getBdatStringColumnValue(
fp2, "npcmeet_no", count);
                if (v1C.h != 0) {
                    u32 f =
                        CtrlRemote_TouchBitByArg(UIWin_PackHiLo(0xA2012C, v1C.h));
                    if (f == 0)
                        continue;
                }

                v18.w = getBdatStringColumnValue(
                    fp2, "col6_h_no", count);
                if (v18.b != 0) {
                    u32 f = CtrlRemote_TouchBitByArg(UIWin_PackHiLo(0x7FC008, v18.b));
                    v14.w = getBdatStringColumnValue(
                        fp2, "col6_h", count);
                    if (f < v14.h)
                        continue;
                }

                v10.w = getBdatStringColumnValue(
                    fp2, "col6_k_no", count);
                if (v10.b != 0) {
                    u32 f = CtrlRemote_TouchBitByArg(UIWin_PackHiLo(0x25781E, v10.b));
                    v0C.w = getBdatStringColumnValue(
                        fp2, "col6_k", count);
                    if (f != v0C.b)
                        continue;
                }

                const char* text = (const char*)getBdatStringColumnValue(
                    fp2, "auto_mes", count);
                msg.len = strlen(text);
                strcpy(msg.text, text);
                UIWin_CreateTalkWin(NpcCharView(this->mField28)->mTalkWindow, msg.text, 0);
                this->mBdatRowIndex = count;
                break;
            }
        } else if (reinterpret_cast<cf::CObjectState*>(this->mField28)->checkStateFlags8(0x2000) != 0 &&
                   this->mBdatRowIndex != 0) {
            const char* col3 =
                gNpcTimeColumnNamesAlt[(u16)cf::CfGameManager::getControllerWordA33C() /
                                3];
            v08.w = getBdatStringColumnValue(fp2, col3, this->mBdatRowIndex);
            if (v08.b == 0) {
                reinterpret_cast<cf::CObjectState*>(this->mField28)->clearStateFlags8(0x2000);
                reinterpret_cast<cf::CObjectState*>(this->mField28)->setStateBitFlag(8);
            }
        }

        if (reinterpret_cast<cf::CObjectState*>(this->mField28)->setStateBitMask0(0x2000, 1) != 0)
            UIWin_ShowTalkWindow(NpcCharView(this->mField28)->mTalkWindow);
    }
}

// 0x80095274: CObjectState slot 0x18.
void cf::CObjectState::applyStateFlags(int arg) {
    if ((u32)arg < 0x3f)
        clearStateFlags8(0x3f);
    unk8 |= (u32)arg;
}

// 0x800952D0: record the movement range (mWindowBegin/164) and duration, then
// copy `count` 12-byte elements from src into the +0xE0 target array. Bulk
// copies run in 8-element groups (retail unrolls each group into 24 word
// loads/stores).
void CtrlNpcInitMoveWindow(cf::CtrlNpc* npc, u32 a, u32 b, int count,
                   const ml::CVec3* src, f32 f) {
    // Retail evaluates the frame-count expression before any stores.
    npc->mWindowFrames = (s16)((b - a) * 60);
    npc->mWindowBegin = a;
    npc->mWindowEnd = b;
    npc->mBusyState = 0;
    npc->field_C0 = 3;
    npc->mWaypointIdx = 1;
    npc->mEndHeading = f;
    npc->mTargetCount = (s16)count;
    // Retail's 8-way unroll + overflow guard comes from MWCC itself here.
    for (int i = 0; i < count; i++) {
        ml::CVec3& dstElem = *reinterpret_cast<ml::CVec3*>(&npc->mTargets[i]);
        dstElem = src[i];
    }
}

// 0x80095474: record the movement target words (current position from the
// character object + the new target vec), then compute the heading toward the
// a distance check picks a turn amount (jittered/continued), the
// heading is stored to field_0C, and the character is kicked if it is idle.
#undef lbl_eu_80666698
#undef lbl_eu_806666A4
#undef lbl_eu_806666A8
#undef lbl_eu_806666AC
#undef lbl_eu_806666B0
void CtrlNpcSetupMoveAction(cf::CtrlNpc* npc,
                                        const ml::CVec3* vec, f32 scale,
                                        f32 paramB) {
    cf::CtrlNpcVec3W* pos = reinterpret_cast<cf::CtrlNpcVec3W*>(reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_getPosVector());
    const u32* vw = reinterpret_cast<const u32*>(vec);
    u32 py = pos->y;
    u32 px = pos->x;
    npc->mTargetsW[1] = py;
    npc->mTargetsW[0] = px;
    npc->mTargetsW[2] = pos->z;
    npc->mTargetsW[3] = vw[0];
    npc->mTargetsW[4] = vw[1];
    npc->mTargetsW[5] = vw[2];
    npc->mEndHeading = paramB;
    npc->mWindowBegin = cf::CfGameManager::getFieldD90Value();
    npc->mWaypointIdx = 1;
    npc->mTargetCount = 2;
    const ml::CVec3* posf = reinterpret_cast<const ml::CVec3*>(pos);
    ml::CVec3 v;
    ml::CVec3 v2;
    nw4r::math::VEC3 diff;
    nw4r::math::VEC3 diff2;
    nw4r::math::VEC3Sub(&diff, reinterpret_cast<const nw4r::math::VEC3*>(vec),
                        reinterpret_cast<const nw4r::math::VEC3*>(posf));
    v.set(*(const ml::CVec3*)&diff);
    f32 len2 = v.x * v.x + v.z * v.z;
    f32 len = nw4r::math::FSqrt(len2);
    f32 f0 = (lbl_eu_806666B0 * len) / scale;
    f0 = f0 / *reinterpret_cast<const float*>(reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_getMoveRateScale());
    f32 f1 = f0 < lbl_eu_806666A8 ? lbl_eu_806666A8
             : (f0 > lbl_eu_806666A4 ? lbl_eu_806666A4 : f0);
    npc->mField14 = lbl_eu_80666698;
    npc->mMoveFactor = f1;
    nw4r::math::VEC3Sub(&diff2, reinterpret_cast<const nw4r::math::VEC3*>(vec),
                        reinterpret_cast<const nw4r::math::VEC3*>(posf));
    v2.set(*(const ml::CVec3*)&diff2);
    f32 heading = nw4r::math::Atan2FIdx(v2.x, v2.z) * lbl_eu_806666AC;
    npc->mFieldC = heading;
    if (npc->mField28 != 0) {
        reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_setMoveHeadAngle(heading);
        if (reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_isMoveActiveNow() != 0)
            npc->mField28->setAnimModeArgs(3, 0, -1, 1);
    }
}
#define lbl_eu_80666698 sdata2_CtrlNpc.f0
#define lbl_eu_806666A4 sdata2_CtrlNpc.f3
#define lbl_eu_806666A8 sdata2_CtrlNpc.f4
#define lbl_eu_806666AC sdata2_CtrlNpc.f5
#define lbl_eu_806666B0 sdata2_CtrlNpc.f6

// 0x800956C0: store the action-setup fields, then dispatch: a zero action id
// arms the movement sub-object (CtrlMoveNpc at +0x30), anything else runs
// the generic action setup.
void CtrlNpcSetupAction(cf::CtrlNpc* npc, const ml::CVec3* vec, int val, f32 scale, f32 paramB) {
    npc->field_C0 = 6;
    npc->mActC6.mAction = val;
    npc->mEndHeading = paramB;
    npc->mBusyState = 1;
    if (val != 0)
        CtrlNpcSetupMoveAction(npc, vec, scale, paramB);
    else
        beginNpcMove(&npc->mMove, vec, scale, paramB);
}

// 0x800956F4: action-advance query - whether the NPC may advance from its
// current busy state (mBusyState) given the action kind (field_C0).
int CtrlNpcCanAdvanceAction(const cf::CtrlNpc* npc) {
    int result = 0;
    u32 c0 = npc->field_C0;
    if (c0 == 3) {
        if ((gmPauseFlags & 0x04000000) != 0) {
            if (npc->mBusyState == 2)
                result = 1;
        } else {
            if (npc->mBusyState == 2) {
                if (reinterpret_cast<cf::CObjectState*>(npc->mField28)->checkStateFlags8(1) != 0 || reinterpret_cast<cf::CObjectState*>(npc->mField28)->checkStateFlags(1) != 0)
                    result = 0;
                else
                    result = 1;
            }
        }
    } else if (c0 == 6) {
        if (npc->mBusyState == 4)
            result = 1;
    } else {
        result = 1;
    }
    return result;
}

// 0x800957CC: store the target position words and flags, then activate the
// character object if it is in one of the "in action" states (0x21..0x2A).
void CtrlNpcStoreTargetActivate(cf::CtrlNpc* npc, const cf::CtrlNpcVec3W* vec) {
    npc->mField14 = lbl_eu_80666698;
    npc->mTargetPosX = vec->x;
    npc->mTargetPosY = vec->y;
    npc->mTargetPosZ = vec->z;
    npc->mBusyState = 1;
    npc->mSavedAnimPage = 0;
    cf::CfObjectMove* obj = npc->mField28;
    if (NpcCharView(obj)->mAnimState < 0x21)
        return;
    if (NpcCharView(obj)->mAnimState > 0x2a)
        return;
    NpcCharView(obj)->mAnimState = 1;
}

// 0x8009581C: reset the movement target to the character's current position
// and arm the action fields (kind 4) with the given id.
#undef lbl_eu_80666698
void func_80094E44(cf::CtrlNpc* npc, u32 val) {
    npc->mField14 = lbl_eu_80666698;
#define lbl_eu_80666698 sdata2_CtrlNpc.f0
    npc->mBusyState = 0;
    npc->field_C0 = 4;
    npc->mAnimMain = val;
    npc->mAnimAlt1 = val;
    npc->mAnimAlt2 = val;
    cf::CtrlNpcVec3W* pos = reinterpret_cast<cf::CtrlNpcVec3W*>(reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_getPosVector());
    u32 x = pos->x;
    u32 y = pos->y;
    npc->mSavedPosY.u = y;
    npc->mSavedPosX.u = x;
    npc->mSavedPosZ.u = pos->z;
    npc->mSavedAnimPage = 0;
    NpcCharView(npc->mField28)->mAnimState = val;
}

// 0x800958B4: reset the movement target to the character's current position
// and arm the action fields (kind 5); the 0x16E/0x170 ids are clamped into
// [0, 0x68) (out-of-range ids become 0).
#undef lbl_eu_80666698
void CtrlNpcArmMoveTarget5(cf::CtrlNpc* npc, int animMain, int animAlt1, int animAlt2) {
    npc->mField14 = lbl_eu_80666698;
#define lbl_eu_80666698 sdata2_CtrlNpc.f0
    npc->mBusyState = 0;
    npc->field_C0 = 5;
    npc->mAnimMain = animMain;
    int ok5 = (animAlt1 >= 0) && !(animAlt1 >= 0x68);
    npc->mAnimAlt1 = ok5 ? animAlt1 : 0;
    int ok6 = (animAlt2 >= 0) && !(animAlt2 >= 0x68);
    npc->mAnimAlt2 = ok6 ? animAlt2 : 0;
    cf::CtrlNpcVec3W* pos = reinterpret_cast<cf::CtrlNpcVec3W*>(reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_getPosVector());
    u32 y = pos->y;
    u32 x = pos->x;
    npc->mSavedPosY.u = y;
    npc->mSavedPosX.u = x;
    npc->mSavedPosZ.u = pos->z;
    npc->mSavedAnimPage = 0;
    s16 state = npc->mAnimMain != 0 ? npc->mAnimMain : npc->mAnimAlt1;
    NpcCharView(npc->mField28)->mAnimState = state;
}

// 0x800959A0: record the flag byte, then activate the character object if it
// is in one of the "in action" states (0x21..0x2A).
void CtrlNpcSetFlagActivate(cf::CtrlNpc* npc, u8 val) {
    npc->mCarryArmFlag = val;
    cf::CfObjectMove* obj = npc->mField28;
    if (NpcCharView(obj)->mAnimState < 0x21)
        return;
    if (NpcCharView(obj)->mAnimState > 0x2a)
        return;
    NpcCharView(obj)->mAnimState = 1;
}

float cf::CfObjectModel::CfObject_getProgressHigh() { return this->mMoveRates.x; }

float cf::CfObjectModel::CfObject_getProgressLow() { return static_cast<cf::CfObjectModel*>(this)->field_A0; }

// 0x800959D8: when the character object's primary anim target (mTarget0) is set, feed the
// halfword mAnimMain into the battle-status helper and bump the busy counter.
void CtrlNpcFireAnimMode16C(cf::CtrlNpc* npc) {
    cf::CfObjectMove* obj = npc->mField28;
    if (NpcCharView(obj)->mTarget0 != 0) {
        obj->setAnimModeArgs(npc->mAnimMain, 0, -1, 1);
        npc->mBusyState += 1;
    }
}

// 0x80095A34: when mTarget0 is set, dispatch the battle-status helper with
// mAnimMain (or mAnimAlt1 when it is zero); the zero branch bumps the busy
// counter one extra time.
void CtrlNpcFireAnimMode16CorE(cf::CtrlNpc* npc) {
    cf::CfObjectMove* obj = npc->mField28;
    if (NpcCharView(obj)->mTarget0 != 0) {
        if (npc->mAnimMain != 0) {
            obj->setAnimModeArgs(npc->mAnimMain, 1, -1, 1);
        } else {
            obj->setAnimModeArgs(npc->mAnimAlt1, 1, -1, 1);
            npc->mBusyState += 1;
        }
        npc->mBusyState += 1;
    }
}

// 0x80095AC0: advance the NPC action - when the character object's mTarget0
// pointer is set and it is idle (or the page helper says so), feed mAnimAlt1
// into the battle-status helper and bump the busy counter.
void CtrlNpcFireAnimModeIdleE(cf::CtrlNpc* npc) {
    cf::CfObjectMove* obj = npc->mField28;
    CActParamAnim* flag = obj->mTarget[0];
    if (flag != 0 && (obj->CfObject_queryTargetState() != 0 || flag->getAnimModelId() == 1)) {
        if (npc->mAnimAlt1 != 0) {
            int zero = (npc->mField28->CfObject_getNpcTargetAction() == 0);
            npc->mField28->setAnimModeArgs(npc->mAnimAlt1, zero, -1, 1);
        }
        npc->mBusyState += 1;
    }
}

void CtrlNpcNoop() {}

// 0x80095B78: pull the movement target from the character object's position
// getter (vtable +0xac), record it, and either bump the busy counter or reset
// the movement flag.
void CtrlNpcSyncTargetFromPos(cf::CtrlNpc* npc) {
    cf::CtrlNpcVec3W* pos = reinterpret_cast<cf::CtrlNpcVec3W*>(reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_getPosVector());
    u32 x = pos->x;
    npc->mTargetPosY = pos->y;
    npc->mTargetPosX = x;
    npc->mTargetPosZ = pos->z;
    npc->mWanderTimer = 0;
    if (NpcCharView(npc->mField28)->mTarget0 != 0)
        npc->mBusyState += 1;
    else
        npc->mField14 = lbl_eu_80666698;
}

// 0x80095BFC: turn the NPC toward its current movement target (or wander when
// close enough). The heading is stored into field_0C; when far away it aims at
// the target with a random jitter, otherwise it picks a random turn (continuing
// the previous turn while the wander timer mWanderTimer is still running).
void CtrlNpcTurnToTarget(cf::CtrlNpc* npc) {
    cf::CfObjectMove* obj = npc->mField28;
    if (NpcCharView(obj)->mTarget0 != 0 && reinterpret_cast<cf::CObjectState*>(obj)->checkStateFlags8(0x1000) != 0)
        return;
    const ml::CVec3* posf =
        reinterpret_cast<const ml::CVec3*>(reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_getPosVector());
    const ml::CVec3* tgt = reinterpret_cast<const ml::CVec3*>(&npc->mTargetPosX);
    // Inline VEC3Sub into a stack temp, then a component copy, like retail.
    ml::CVec3* posm = const_cast<ml::CVec3*>(posf);
    ml::CVec3 v = *tgt - *posm;
    f32 f1;
    // Far: aim at the target; close: wander.
    f32 radSq = 0.8f * (npc->field_D4 * npc->field_D4);
    if (v.x * v.x + v.z * v.z >= radSq) {
        // Jittered aim; the angle stays in a callee-saved float across the
        // rand call, and the rand int promotes straight to double like
        // retail's __cvt_s2d sequence.
        f32 ang = 0.024543693f * nw4r::math::Atan2FIdx(v.x, v.z);
        f32 jitA = ml::pi * ml::math::mtRand(-30, 30);
        npc->mTurnTimer = 0x10;
        f32 jitB = 0.01f * jitA;
        f1 = ang + jitB;
    } else {
        // Continue the current turn while the timer runs.
        if (npc->mWanderTimer != 0) {
            // Retail evaluates the rand int-to-float conversion before the
            // _vD8() virtual call (the value lives in f31 across the call).
            f32 rnd = ml::math::mtRand(60);
            f32 base = 180.0f + reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_getScaledAngle();
            f1 = base + rnd;
            f1 *= ml::deg2rad;
        } else {
            f1 = ml::math::mtRand(360);
            f1 *= ml::deg2rad;
        }
        npc->mTurnTimer = 0;
    }
    npc->mFieldC = f1;
    if (npc->mField28 != 0) {
        reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_setMoveHeadAngle(f1);
        if (reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_isMoveActiveNow() != 0)
            npc->mField28->setAnimModeArgs(3, 0, -1, 1);
    }
    npc->mBusyState = 2;
    npc->mWaitTimer = (s16)(ml::math::mtRand(128) + 64);
}

// 0x80095E28: per-frame movement/action update - check the distance to the
// target, tick the action timers, and advance the busy state.
void CtrlNpcUpdateMovement(cf::CtrlNpc* npc) {
    // CVec3::sub lowers to the VEC3Sub paired-single kernel into an inner
    // temp plus component copy; retail keeps both stack regions alive.
    const ml::CVec3* posf =
        reinterpret_cast<const ml::CVec3*>(reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_getPosVector());
    ml::CVec3 diff =
        *reinterpret_cast<const ml::CVec3*>(&npc->mTargetPosX) - *posf;
    f32 rangeSq = npc->field_D4 * npc->field_D4;
    if (diff.x * diff.x + diff.z * diff.z > rangeSq) {
        if (npc->mTurnTimer < 0)
            npc->mWaitTimer = 0;
    }
    if (NpcCharView(npc->mField28)->mTarget0 != 0 &&
        reinterpret_cast<cf::CObjectState*>(npc->mField28)->checkStateFlags8(0x1000) != 0) {
        npc->mField14 = lbl_eu_80666698;
        return;
    }
    if (npc->mWanderTimer > 0)
        npc->mWanderTimer -= 1;
    cf::CfObjectMove* obj = npc->mField28;
    if (NpcCharView(obj)->mTarget0 != 0) {
        if ((NpcCharView(obj)->mTarget0->field4EC & 0x02000000) != 0) {
            if (npc->mWanderTimer <= 0) {
                npc->mWaitTimer = 0;
                npc->mTurnTimer = 0;
                npc->mWanderTimer = 15;
            } else {
                npc->mWaitTimer -= 1;
                npc->mTurnTimer -= 1;
            }
        } else {
            npc->mWaitTimer -= 1;
            npc->mTurnTimer -= 1;
        }
    } else {
        npc->mWaitTimer -= 1;
        npc->mTurnTimer -= 1;
    }
    npc->mField14 = npc->mField28->CfObject_getMoveFactor();
    if (npc->mWaitTimer <= 0) {
        // Retail loads field_DE once and reuses it for both the store and
        // the zero test.
        s16 de = npc->field_DE;
        npc->mTurnTimer = de;
        npc->mWaitTimer = 0;
        npc->mBusyState += 1;
        npc->mField14 = lbl_eu_80666698;
        if (npc->field_C0 == 1 || de == 0) {
            npc->mTurnTimer = 0;
            npc->mBusyState = 1;
        }
    }
}

struct CtrlNpcData {
    u8 _pad00[0xBA];
    short mTurnTimer;
    u8 _padBC[2];
    short mBusyState;
};

void CtrlNpcTickTimer(char* npcBytes) {
    CtrlNpcData* data = reinterpret_cast<CtrlNpcData*>(npcBytes);
    short v = data->mTurnTimer - 1;
    data->mTurnTimer = v;
    if (v <= 0) {
        data->mBusyState = 1;
    }
}

// 0x80096034: movement-timer body (not yet recovered); the stub keeps the
// retail arg shape and C linkage (from the header declaration) so
// CtrlNpcRestartTimerGated's call reloc matches retail. noinline so the call stays a bl.
// Same-TU forward decl (defined below).
void CtrlNpcAdvanceWaypoint(cf::CtrlNpc* npc);

// 0x8009565C: movement-timer restart. Validates the current event window
// ([mWindowBegin, mWindowEnd)), rebuilds waypoint segment lengths, converts the
// game-clock delta into normalized travel progress, then either snaps to the
// final waypoint or interpolates along the containing segment, steering /
// teleporting the character accordingly.
void CtrlNpcRestartMoveTimer(cf::CtrlNpc* npc) {
    if (npc->mTargetCount == 0 || npc->mWindowFrames == 0)
        return;

    npc->mField14 = lbl_eu_80666698;
    u16 first;
    u16 second;
    cf::CfGameManager::getClockTime(&first, &second);
    clearControllerState__Q22cf13CfGameManagerFv();
    u32 tick = cf::CfGameManager::getFieldD90Value();

    if (second < npc->mWindowBegin || second >= npc->mWindowEnd)
        return;

    // Implicit int->bool conversion; MWCC expands it branchlessly
    // (neg/or/srwi), matching retail.
    bool flag20 = gmPauseFlags & 0x20;
    cf::CfObjectMove* ch = npc->mField28;
    if (!flag20 &&
        (((u32)tick & 3) != ((u32)reinterpret_cast<u32>(NpcCharView(ch)->mTalkWindow) & 3)))
        return;

    reinterpret_cast<cf::CObjectParam*>(ch)->CObjectParam_getParamPtr();

    // Accumulate XZ lengths between consecutive waypoints.
    f32 total = lbl_eu_80666698;
    f32 lens[8];
    for (int i = 0; i < npc->mTargetCount - 1; i++) {
        const ml::CVec3* ta =
            reinterpret_cast<const ml::CVec3*>(&npc->mTargets[i]);
        const ml::CVec3* tb =
            reinterpret_cast<const ml::CVec3*>(&npc->mTargets[i + 1]);
        ml::CVec3 d = *tb - *ta;
        lens[i] = VecMath_LengthXZ(d);
        total += lens[i];
    }

    u16 carry = 0;
    if (npc->mArrivedFlag != 0) {
        npc->mArrivedFlag = 0;
        carry = first;
    } else if (npc->mCarryFlag != 0) {
        npc->mCarryFlag = 0;
        carry = first;
    }
    if (npc->mCarryArmFlag != 0) {
        npc->mCarryArmFlag = 0;
        npc->mCarryFlag = 1;
    } else {
        npc->mCarryFlag = 0;
    }

    s16 elapsed;
    if (flag20) {
        elapsed = (second - npc->mWindowBegin) * 60;
        npc->mCarryFlag = 0;
    } else {
        elapsed = (npc->mWindowBegin - second) * 60 + (first - carry);
    }
    npc->mElapsedFrames = elapsed;

    npc->mWanderTimer = 0;
    npc->mActC6.mPending = 0;

    // Travel progress through the event window, clamped to [0, 1].
    f32 ratio = (f32)((f64)(int)npc->mElapsedFrames / (f64)(int)npc->mWindowFrames);
    if (ratio > lbl_eu_806666A4)
        ratio = lbl_eu_806666A4;
    else if (ratio < lbl_eu_80666698)
        ratio = lbl_eu_80666698;

    // Minimum progress implied by the character's movement rate.
    f32 scale = *reinterpret_cast<const float*>(reinterpret_cast<cf::CfObject*>(ch)->CfObject_getMoveRateScale());
    f32 prog = ch->CfObject_getMoveFactor();
    f32 adj = 1000.0f *
              (f32)((f64)(int)npc->mElapsedFrames * (prog * scale)) /
              3600.0f;
    if (adj > ml::epsilon)
        adj = adj / total;
    else
        adj = lbl_eu_80666698;
    if (ratio < adj)
        ratio = adj;

    npc->mBusyState += 1;
    npc->field_D4 = lbl_eu_80666698;
    ml::CVec3 pt;
    pt.x = *reinterpret_cast<const f32*>(&npc->mTargets[0].x);
    pt.y = *reinterpret_cast<const f32*>(&npc->mTargets[0].y);
    pt.z = *reinterpret_cast<const f32*>(&npc->mTargets[0].z);

    f32 heading = reinterpret_cast<cf::CfObject*>(ch)->CfObject_getMoveHeadAngle();
    flag20 = gmPauseFlags & 0x20;

    if (!(ratio >= lbl_eu_806666A4)) {
        // Interpolate along the segments to find the current position.
        s16 nextWp = 1;
        for (int j = 0; j < npc->mTargetCount - 1; j++) {
            f32 frac = lens[j] / total;
            if (ratio <= frac) {
                f32 f;
                if (frac > ml::epsilon)
                    f = ratio / frac;
                else
                    f = lbl_eu_806666A4;
                const ml::CVec3* ta =
                    reinterpret_cast<const ml::CVec3*>(&npc->mTargets[j]);
                const ml::CVec3* tb = reinterpret_cast<const ml::CVec3*>(
                    &npc->mTargets[j + 1]);
                ml::CVec3 seg = *tb - *ta;
                ml::CVec3 off = seg * f;
                pt = *ta + off;
                heading =
                    0.024543693f * nw4r::math::Atan2FIdx(seg.x, seg.z);
                nextWp = j + 1;
                break;
            }
            ratio -= frac;
        }

        const ml::CVec3* pos =
            reinterpret_cast<const ml::CVec3*>(reinterpret_cast<cf::CfObject*>(ch)->CfObject_getPosVector());
        ml::CVec3 d = pt - *pos;
        f32 lenSq = d.x * d.x + d.z * d.z;
        bool far = lenSq > 9.0f ||
                   (f32)__fabs((f64)d.y) >= 5.9f;
        if (far) {
            // Teleport / reposition near the interpolated point.
            u32 mgrA = cf::CfGameManager::getControllerWordA33C();
            cf::CfGameManager::getControllerWordA37C();
            u16 evt = gmGlobalFlag42;
            if (evt == 1 && NpcCharView(ch)->mNpcKind == 0x91 && (u16)mgrA == 4) {
                if (flag20) {
                    pt.y = -0.21f;
                    reinterpret_cast<cf::CfObject*>(ch)->CfObject_syncMoveTarget(&pt);
                } else {
                    pt.y = pt.y + 2.0f;
                    reinterpret_cast<cf::CfObject*>(ch)->CfObject_applyMoveOffset(&pt, 1000.0f);
                }
            } else if (evt == 0xa && NpcCharView(ch)->mNpcKind == 0x2fa) {
                pt.y = pt.y + 2.0f;
                ml::CVec3 out = pt;
                VecMath_GroundProbeDual(&pt, &out, 0x4004A09, 100.0f,
                              lbl_eu_80666698);
                reinterpret_cast<cf::CfObject*>(ch)->CfObject_syncMoveTarget(&out);
            } else {
                reinterpret_cast<cf::CfObject*>(ch)->CfObject_applyMoveOffset(&pt, 1000.0f);
            }
            npc->mWaypointIdx = nextWp;
            if (flag20) {
                reinterpret_cast<cf::CfObject*>(ch)->CfObject_setMoveYaw(heading);
            } else {
                npc->mFieldC = heading;
                if (ch != 0) {
                    reinterpret_cast<cf::CfObject*>(ch)->CfObject_setMoveHeadAngle(npc->mFieldC);
                    if (reinterpret_cast<cf::CfObject*>(ch)->CfObject_isMoveActiveNow() != 0)
                        ch->setAnimModeArgs(3, 0, -1, 1);
                }
            }
        } else {
            // Close enough: only apply the heading.
            if (flag20) {
                reinterpret_cast<cf::CfObject*>(ch)->CfObject_setMoveYaw(heading);
            } else {
                npc->mFieldC = heading;
                if (ch != 0) {
                    reinterpret_cast<cf::CfObject*>(ch)->CfObject_setMoveHeadAngle(npc->mFieldC);
                    if (reinterpret_cast<cf::CfObject*>(ch)->CfObject_isMoveActiveNow() != 0)
                        ch->setAnimModeArgs(3, 0, -1, 1);
                }
            }
            npc->mWaypointIdx = nextWp;
        }
    } else {
        // Progress complete: snap to the final waypoint and finish the move.
        int nn = npc->mTargetCount;
        ml::CVec3 last =
            *reinterpret_cast<ml::CVec3*>(&npc->mTargets[nn - 1]);
        const ml::CVec3* prev =
            reinterpret_cast<const ml::CVec3*>(&npc->mTargets[nn - 2]);
        ml::CVec3 hd = last - *prev;
        nw4r::math::Atan2FIdx(hd.x, hd.z);
        reinterpret_cast<cf::CfObject*>(ch)->CfObject_applyMoveOffset(&last, 50.0f);
        ColiSetAxisBlockInverse(&ch->mColi,
                      reinterpret_cast<const float*>(reinterpret_cast<cf::CfObject*>(ch)->CfObject_getPosVector()));

        f32 f158 = npc->mEndHeading;
        if ((int)f158 != 0x168) {
            npc->mFieldC = f158 * ml::deg2rad;
            reinterpret_cast<cf::CfObject*>(ch)->CfObject_setMoveYaw(npc->mFieldC);
        }
        npc->mBusyState += 1;
        CtrlNpcAdvanceWaypoint(npc);
        if (flag20)
            npc->field_D4 = lbl_eu_80666698;
        npc->mBusyState = 2;
        npc->mField14 = lbl_eu_80666698;
        return;
    }

    f32 p = ch->CfObject_getMoveFactor();
    npc->mMoveFactor = p;
    if (p < 0.1f)
        npc->mMoveFactor = 0.1f;
}

// 0x80095F44: per-frame movement update. Steers the NPC toward its current
// waypoint (mTargets[mWaypointIdx]); on arrival bumps the waypoint counter, and
// when the last waypoint is reached kicks the character's end-of-move virtuals
// and advances the busy state. The elapsed-frame count from the game manager
// scales the arrival radius; close-range slowdown blends the character's
// movement progress into the turn speed.
void CtrlNpcAdvanceWaypoint(cf::CtrlNpc* npc) {
    u32 idx = npc->mWaypointIdx;
    ml::CVec3* curTgt =
        reinterpret_cast<ml::CVec3*>(&npc->mTargets[idx]);
    const ml::CVec3* posf =
        reinterpret_cast<const ml::CVec3*>(reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_getPosVector());
    // Kernel diff + component copy (same shape as CtrlNpc::updateTalk).
    ml::CVec3 diff = *curTgt - *posf;
    f32 distSq = diff.x * diff.x + diff.z * diff.z;

    cf::CfObjectMove* obj = npc->mField28;
    if (NpcCharView(obj)->mTarget0 != 0 && reinterpret_cast<cf::CObjectState*>(obj)->checkStateFlags8(0x1000) != 0) {
        npc->mField14 = lbl_eu_80666698;
        npc->mActC6.mPending = 1;
        return;
    }

    if (npc->mActC6.mPending != 0) {
        npc->mField14 = npc->mMoveFactor;
        npc->mActC6.mPending = 0;
    }

    u32 frames = clearControllerState__Q22cf13CfGameManagerFv();
    f32 cap = (f32)(f64)frames;
    if (!(cap > 8.0f)) {
        cap = (f32)(f64)frames;
    }

    // Base speed: shorter stride on the final leg.
    f32 speed = (npc->mTargetCount - 1 == idx) ? 0.0121f
                                             : 0.0625f;
    if (npc->mMoveFactor >= lbl_eu_806666A4)
        speed *= 2.0f;

    // While a forced-wait flag is set on the primary anim target and few
    // waypoints remain, creep forward until within the small threshold.
    cf::CActParamAnimGame* flag = static_cast<cf::CActParamAnimGame*>(npc->mField28->mTarget[0]);
    if (flag != 0) {
        if ((flag->field4EC & 0x02000000) != 0 && npc->mTargetCount <= 2) {
            f32 mag = PSVECMag(
                reinterpret_cast<const Vec*>(npc->mField28->getSubObj54()));
            s16 bc = npc->mWanderTimer;
            if (bc >= 0x1e || mag >= 0.1f) {
                distSq = lbl_eu_80666698;
            } else {
                npc->mWanderTimer = bc + 1;
            }
        } else {
            npc->mWanderTimer = 0;
        }
    }

    f32 threshold = cap * (speed * (f32)(f64)frames);
    if (!(distSq <= threshold) &&
        !((f32)__fabs((f64)(threshold - distSq)) < 0.3f)) {
        // Not arrived yet.
        f32 prog = npc->mField28->CfObject_getMoveFactor();
        npc->mMoveFactor = prog;
        if (npc->mTargetCount - 1 != idx) {
            f32 f30 = 0.3f * npc->mField28->CfObject_getMoveFactor();
            if (!(f30 >= 0.1f))
                f30 = 0.1f;
            if (npc->mField28->CfObject_getMoveFactor() >= lbl_eu_806666A4) {
                f30 = 0.09f * npc->mField28->CfObject_getMoveFactor();
                if (!(f30 >= 0.1f))
                    f30 = 0.1f;
                speed = 2.0f;
            }
            if (distSq < speed * speed) {
                f32 ratio =
                    (speed - (f32)VecMath_SafeSqrtF(distSq)) / speed;
                f32 newProg = lbl_eu_806666A4 - ratio;
                f32 prog2 = npc->mField28->CfObject_getMoveFactor();
                npc->mMoveFactor = (prog2 - f30) * newProg + f30;
            }
        }
    } else {
        // Arrived at this waypoint.
        u16 next = npc->mWaypointIdx + 1;
        npc->mWaypointIdx = next;
        if (next >= npc->mTargetCount) {
            npc->mField14 = lbl_eu_80666698;
            cf::CfObjectMove* obj2 = npc->mField28;
            reinterpret_cast<cf::CfObject*>(obj2)->CfObject_snapMoveTarget(curTgt, 50.0f);
            reinterpret_cast<cf::CfObject*>(obj2)->CfObject_getScaledAngle();
            f32 f158 = npc->mEndHeading;
            if ((int)f158 != 0x168) {
                npc->mFieldC = f158 * ml::deg2rad;
                if (obj2 != 0) {
                    reinterpret_cast<cf::CfObject*>(obj2)->CfObject_setMoveHeadAngle(npc->mFieldC);
                    if (reinterpret_cast<cf::CfObject*>(obj2)->CfObject_isMoveActiveNow() != 0)
                        obj2->setAnimModeArgs(3, 0, -1, 1);
                }
            }
            if ((gmPauseFlags & 0x20) != 0)
                npc->field_D4 = lbl_eu_80666698;
            else
                npc->field_D4 = 5.0f;
            npc->mBusyState += 1;
            return;
        }
        // More waypoints: recompute the diff against the next one for the
        // heading in the tail below. Copy-assignment (not re-init) makes
        // MWCC emit kernel + return-temp copy + assign-copy, matching the
        // three retail stack regions.
        const ml::CVec3* pos2 = reinterpret_cast<const ml::CVec3*>(
            reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_getPosVector());
        ml::CVec3* tgt2 = reinterpret_cast<ml::CVec3*>(
            &npc->mTargets[npc->mWaypointIdx]);
        diff = *tgt2 - *pos2;
    }

    // Common tail: face along the current diff, advance by speed*dt, and
    // snapshot the character position into the raw target words.
    f32 ang = nw4r::math::Atan2FIdx(diff.x, diff.z);
    npc->mFieldC = 0.024543693f * ang;
    npc->mField14 = npc->mMoveFactor *
                     (f32)(f64)frames;
    cf::CtrlNpcVec3W* posw = reinterpret_cast<cf::CtrlNpcVec3W*>(reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_getPosVector());
    u32 px = posw->x;
    u32 py = posw->y;
    npc->mSavedPosY.u = py;
    npc->mSavedPosX.u = px;
    npc->mSavedPosZ.u = posw->z;
}

// 0x80096E60: query the game manager's current id halfword; when it falls
// outside [mWindowBegin, mWindowEnd), clear the busy flag and restart the
// movement timer.
void CtrlNpcRestartTimerGated(cf::CtrlNpc* npc) {
    u16 id;
    u16 dummy;
    cf::CfGameManager::getClockTime(&id, &dummy);
    clearControllerState__Q22cf13CfGameManagerFv();
    if (id < npc->mWindowBegin || id >= npc->mWindowEnd) {
        npc->mBusyState = 0;
        CtrlNpcRestartMoveTimer(npc);
    }
}

// 0x80096EC4: movement-approach update. When the horizontal distance to the
// movement target is large enough, steer the heading toward it and drive the
// move helper; otherwise decay the remaining-duration timer and advance the
// action state.
int CtrlNpcApproachTarget(cf::CtrlNpc* npc) {
    ml::CVec3* posf = reinterpret_cast<ml::CVec3*>(reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_getPosVector());
    ml::CVec3* tgt = reinterpret_cast<ml::CVec3*>(&npc->mTargets[1]);
    // operator- emits the paired-single diff kernel matching retail.
    ml::CVec3 diff = *tgt - *posf;
    f32 len2 = diff.x * diff.x + diff.z * diff.z;
    if (len2 > 0.040000003f) {
        f32 target = npc->mMoveFactor;
        if (len2 < 4.0f) {
            // nw4r FSqrt: warn on negative input, else sqrt via FrSqrt.
            f32 len = nw4r::math::FSqrt(len2);
            // Ease from the current movement speed toward the target,
            // halving the remaining distance correction.
            target = (npc->mMoveFactor - 0.1f) * ((len - 0.2f) / 2.0f) + 0.1f;
        }
        // Retail computes the angle first so 'target' stays live in a
        // callee-saved float across the Atan2FIdx call.
        // Leading scoped temp forces right-to-left arg evaluation (z first),
        // matching retail's load order.
        f32 vz = diff.z;
        f32 idx = nw4r::math::Atan2FIdx(diff.x, vz);
        npc->mField14 = target;
        npc->mFieldC = 0.024543693f * idx;
        if (VecMath_CircleOverlapXZ(posf, tgt,
                          npc->mMoveFactor, 0.2f) == 0)
            return 1;
    }
    npc->mField14 = lbl_eu_80666698;
    npc->field_D4 = lbl_eu_80666698;
    if (npc->mEndHeading < 360.0f) {
        npc->mFieldC = npc->mEndHeading * ml::deg2rad;
        if (npc->mField28 != 0) {
            reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_setMoveHeadAngle(npc->mFieldC);
            if (reinterpret_cast<cf::CfObject*>(npc->mField28)->CfObject_isMoveActiveNow() != 0)
                npc->mField28->setAnimModeArgs(3, 0, -1, 1);
        }
    }
    return 0;
}

// 0x800970C0: per-frame NPC action update. Dispatches on the busy counter
// (mBusyState): state 1 arms the movement/character action (depending on the
// packed action byte in mActC6), state 2 waits for the character to become
// idle, state 3 counts the movement timer down to 0.
#undef lbl_eu_80666698
#undef lbl_eu_80666700
#undef lbl_eu_80666714
void CtrlNpcAdvanceBehavior(cf::CtrlNpc* npc) {
    if (npc->mBusyState == 1) {
        int armed;
        if (npc->mActC6.mAction != 0)
            armed = CtrlNpcApproachTarget(npc);
        else
            armed = NpcMove_DispatchState(&npc->mMove);
        if (armed != 0) {
            npc->mBusyState = 1;
        } else if (npc->mEndHeading < lbl_eu_80666714) {
            npc->mBusyState = 2;
        } else {
            npc->field_D4 = lbl_eu_80666700;
            npc->mBusyState = 3;
        }
    } else if (npc->mBusyState == 2) {
        if (NpcCharView(npc->mField28)->mTarget0 == 0 ||
            reinterpret_cast<cf::CObjectState*>(npc->mField28)->checkStateFlags8(0x1000) == 0) {
            npc->field_D4 = lbl_eu_80666700;
            npc->mBusyState = 3;
        }
    } else if (npc->mBusyState == 3) {
        // CfT_PlayRateGet's float return is declared in CfTFile.hpp.
        f32 v = npc->field_D4 - CfT_PlayRateGet();
        npc->field_D4 = v;
        if (v <= lbl_eu_80666698) {
            npc->field_D4 = lbl_eu_80666698;
            npc->mBusyState = 4;
        }
    }
}
#define lbl_eu_80666698 sdata2_CtrlNpc.f0
#define lbl_eu_80666700 sdata2_CtrlNpc.f22
#define lbl_eu_80666714 sdata2_CtrlNpc.f27

// 0x800971D0: returns whether the NPC is active - either the "busy" flag is
// set, or the character object's state query (vtable +0x24) reports active.
extern "C" int CtrlNpcIsActive(cf::CtrlNpc* npc) {
    if (npc->mSavedAnimPage != 0 ||
        reinterpret_cast<cf::CObjectState*>(npc->mField28)->checkStateFlags8(0x1000) != 0)
        return 1;
    return 0;
}

int cf::CtrlNpc::vfunc10() { return 1; }

int cf::CtrlBase::vfunc10() { return 0; }

cf::CtrlNpc::~CtrlNpc() {}

// absorb: split1 retail data sections - generated (pointer tables via relocs)
const char* gNpcAutotalkColumnNames[6] = {
    "autotalk1", "autotalk2", "autotalk3",
    "autotalk4", "autotalk5", "autotalk6"
};
const char* gNpcTimeColumnNames[8] = {
    "OCLOCK_0", "OCLOCK_3", "OCLOCK_6", "OCLOCK_9",
    "OCLOCK_12", "OCLOCK_15", "OCLOCK_18", "OCLOCK_21"
};
const char* gNpcTimeColumnNamesAlt[8] = {
    "OCLOCK_0", "OCLOCK_3", "OCLOCK_6", "OCLOCK_9",
    "OCLOCK_12", "OCLOCK_15", "OCLOCK_18", "OCLOCK_21"
};
// handler tables: member function pointers (0, -1, func)
const void* gNpcAnimMode16Handlers[] = {
    (void*)0, (void*)-1, (void*)CtrlNpcFireAnimMode16C,
    (void*)0, (void*)-1, (void*)CtrlNpcNoop
};
const void* gNpcAnimModeHandlers[] = {
    (void*)0, (void*)-1, (void*)CtrlNpcFireAnimMode16CorE,
    (void*)0, (void*)-1, (void*)CtrlNpcFireAnimModeIdleE,
    (void*)0, (void*)-1, (void*)CtrlNpcNoop,
    (void*)0
};
const void* gNpcActionState1Handlers[] = {
    (void*)0, (void*)-1, (void*)CtrlNpcSyncTargetFromPos,
    (void*)0, (void*)-1, (void*)CtrlNpcTurnToTarget,
    (void*)0, (void*)-1, (void*)CtrlNpcUpdateMovement,
    (void*)0, (void*)-1, (void*)CtrlNpcTickTimer
};
const void* gNpcActionState2Handlers[] = {
    (void*)0, (void*)-1, (void*)CtrlNpcRestartMoveTimer,
    (void*)0, (void*)-1, (void*)CtrlNpcAdvanceWaypoint,
    (void*)0, (void*)-1, (void*)CtrlNpcRestartTimerGated,
    (void*)0
};
// (typed .rodata/.sdata2 live at the top of this file)

