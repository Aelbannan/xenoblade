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
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // real C++ CfGameManager declarations
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
// CfT_PlayRateGet is declared in CfGameManager.hpp as extern "C" float.


// 0x80093D74: build the CtrlBase part, then the +0x30 NPC move controller,
// then reset the target/talk state.
cf::CtrlNpc::CtrlNpc(void* owner) : CtrlBase(owner), mMove(this) {
    mSavedPos.x = 0.0f;
    mSavedPos.y = 0.0f;
    mSavedPos.z = 0.0f;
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
    mSavedHeadAngle = 0.0f;
}

// 0x80094154: set the action id. When switching away from a movement action
// (4/5), report the current target/position offset to the character object
// and (on success) bump the page counter / set the done flags.
void cf::CtrlNpc::setAction(u32 param) {
    this->mField28->CObjectParam_getParamPtr();
    u16 c0 = this->field_C0;
    this->mArrivedFlag = 0;
    if (param != c0) {
        if (c0 == 4 || c0 == 5) {
            const ml::CVec3* posf =
                this->mField28->CfObject_getPosVector();
            const ml::CVec3* tgt =
                &this->mSavedPos;
            // Kernel output vector declared first; snapshot copy second.
            // VEC3Sub emits the paired-single subtraction kernel;
            // VEC3LenSq's register-bound param keeps &diff materialized in a
            // callee-saved register across the offset 0x160 slot call, like retail.
            ml::CVec3 v;
            nw4r::math::VEC3Sub(
                v,
                *tgt,
                *posf);
            ml::CVec3 diff = v;
            const nw4r::math::VEC3* pd =
                diff;
            if (this->mField28->CfObject_checkSubReady() != 0 &&
                (gmPauseFlags & 0x04000000) == 0) {
                f32 len2 = nw4r::math::VEC3LenSq(pd);
                if (len2 < 4.0f) {
                    this->mArrivedFlag += 1;
                    if (this->field_C0 == 4) {
                        this->mField28->CfObjectMove_setTargetC4Arg(0);
                        this->mField2C |= 0x10;
                    } else if (this->field_C0 == 5) {
                        this->mField2C |= 0x8;
                    }
                }
            }
        }
    }
    if (param <= 3) {
        this->mField28->setAnimModeArgs(1, 1, -1, 1);
    }
    this->mSavedAnimPage = 0;
    this->mHeadingTrackFlag = 0;
    this->field_C0 = (u16)param;
    this->mField14 = 0.0f;
    this->mBusyState = 0;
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

// 0x8009398C: per-frame NPC action-state dispatcher. Gates on the
// presentation flag probe and the character's busy/lock virtuals, then runs
// the per-action handler table (mBusyState-indexed member-pointer tables) and
// the shared search-helper progress check (inlined per action, as in retail);
// finally, if the character reports a heading update is due, re-feeds
// field_0C into it.
// Search-helper settle check (inlined after every busy-state dispatch): while
// either progress float of the character's model sits strictly inside (0, 1),
// restart its dynamics.
inline void cf::CtrlNpc::settleSearchModel() {
    if (this->mField28->mSubObj98 != 0 &&
        ((0.0f < this->mField28->CfObject_getProgressHigh() &&
          this->mField28->CfObject_getProgressHigh() < 1.0f) ||
         (0.0f < this->mField28->CfObject_getProgressLow() &&
          this->mField28->CfObject_getProgressLow() < 1.0f)))
        scnImN4DynStart(this->mField28->mSubObj98);
}

void cf::CtrlNpc::updateAction() {
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x1000000) ||
        this->mField28->checkStateFlags8(1) != 0 ||
        this->mField28->checkStateFlags8(0x4000) != 0) {
        this->mField14 = 0.0f;
        return;
    }
    if ((this->mField28->mFlags68 & 0x00100000) == 0 &&
        this->mField28->checkStateFlags(1) != 0) {
        this->mField28->setStateBitFlag(1);
        this->mField28->CfObjectModel_bindModelTo(nullptr, "JUhead");
    }

    if ((this->mField2C & 0x08) != 0) {
        this->mField14 = 0.0f;
        CScnItemModel* search = this->mField28->mSubObj98;
        if (search == 0 || simGetLeafAnimDist(search) < 1.0f ||
            this->mField28->mTarget[0] == 0) {
            this->mField2C &= ~0x08;
            if (search != 0 && this->mAnimAlt2 >= 1) {
                this->mField28->setAnimModeArgs(this->mAnimAlt2, 1, -1, 1);
                this->mField2C |= 0x10;
            }
        }
    } else if ((this->mField2C & 0x10) != 0) {
        // retail keeps this as an int tested with cmpi, not a bool.
        int ready = this->mField28->CfObject_checkTargetState();
        if (ready == 0) {
            CScnItemModel* s = this->mField28->mSubObj98;
            if (s != 0 && (s->flags7A4 & 0x00010000) != 0)
                ready = 1;
        }
        if (ready != 0) {
            this->mField2C &= ~0x10;
            this->mField28->mField6C4 = 1;
        }
    } else {
        u16 act = this->field_C0;
        if ((u16)(act + 0xFFFF) <= 1) {
            // actions 1..2: movement/walk handlers.
            if (this->mField28 != 0 &&
                (this->mField28->CfObject_checkSubReady() != 0 ||
                 (this->mField28->mFlags68 & 0x2000) != 0)) {
                int be = this->mBusyState;
                if (be >= 0) {
                    if (be < sizeof(gNpcActionState1Handlers) / sizeof(gNpcActionState1Handlers[0]))
                        (this->*gNpcActionState1Handlers[be])();
                }
            } else {
                this->mField14 = 0.0f;
            }
        } else if (act == 3 && this->mTargetCount != 0) {
            int be = this->mBusyState;
            if (be >= 0) {
                if (be < sizeof(gNpcActionState2Handlers) / sizeof(gNpcActionState2Handlers[0]))
                    (this->*gNpcActionState2Handlers[be])();
            }
            this->settleSearchModel();
        } else if (act == 6) {
            this->advanceBehavior();
        } else if (act == 4) {
            int be = this->mBusyState;
            if (be >= 0) {
                if (be < sizeof(gNpcAnimMode16Handlers) / sizeof(gNpcAnimMode16Handlers[0]))
                    (this->*gNpcAnimMode16Handlers[be])();
            }
            this->settleSearchModel();
        } else if (act == 5) {
            int be = this->mBusyState;
            if (be >= 0) {
                if (be < sizeof(gNpcAnimModeHandlers) / sizeof(gNpcAnimModeHandlers[0]))
                    (this->*gNpcAnimModeHandlers[be])();
            }
            this->settleSearchModel();
        } else {
            this->mBusyState = 0;
            this->mField14 = 0.0f;
        }
    }

    if (this->mField28->checkStateFlags(4) != 0 && this->mField28->mTarget[0] != 0) {
        this->mField14 = 0.0f;
        this->mField28->CfObject_setMoveHeadAngle(this->mFieldC);
        this->mField28->setAnimModeArgs(3, 0, -1, 1);
        this->mField28->setStateBitFlag(4);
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

    if (gmScene->getFrameDelta() > 0.0f) {
        msg.text[0] = 0;
        msg.len = 0;

        if (this->mField28->checkStateFlags(8) != 0) {
            this->mField28->applyStateFlags(0x2000);
        } else {
            this->mField28->clearStateFlags8(0x2000);
        }

        if (this->mField28->checkStateFlags8(1) != 0) {
            this->mField28->setStateBitFlag(1);
        } else if (this->mHeadingTrackFlag != 0) {
            f32 d = this->mSavedHeadAngle - this->mField28->CfObject_getMoveHeadAngle();
            if (ml::math::abs(d) <= 0.1f)
                this->mHeadingTrackFlag = 0;
        }

        if (this->mField28->checkStateFlags(1) != 0 &&
            this->mField28->checkStateFlags8(0x1000) == 0) {
            cf::CfObject* target =
                findObjectById(this->mField28->CObjectParam_getSelfObjectId());
            if (target != 0 && this->mField28->mTarget[0] != 0) {
                int page = (int)this->mField28->mTarget[0]->getAnimModelId();
                int flag = 1;
                u32 st = this->mField28->unk8C_3;
                if ((st == 1 || st == 8 || st == 0x13) && page >= 0x21 &&
                    page <= 0x26)
                    flag = 0;
                if (flag != 0) {
                    CScnItemModel* search = this->mField28->mSubObj98;
                    if (search != 0) {
                        // retail compares against 0xFFFFFFFF (unsigned ->
                        // addis+cmplwi form).
                        u32 found =
                            (u32)search->vfunc44("JUhead");
                        if (found != 0xFFFFFFFF) {
                            this->mField28->CfObjectModel_bindModelTo(
                                static_cast<cf::CfObjectActor*>(target), "JUhead");
                        }
                    }
                }
                if (page < 0x21 || page > 0x26) {
                    if (this->mSavedAnimPage == 0)
                        this->mSavedAnimPage = (u16)page;
                    if (this->mHeadingTrackFlag == 0)
                        this->mSavedHeadAngle = this->mField28->CfObject_getMoveHeadAngle();
                    const ml::CVec3* selfPos = this->mField28->CfObject_getPosVector();
                    const ml::CVec3* tgtPos = target->CfObject_getPosVector();
                    // Paired-single kernel: diff = tgt - this, snapshot copy,
                    // then heading from the x/z components.
                    nw4r::math::VEC3Sub(
                        diff,
                        *tgtPos,
                        *selfPos);
                    diffCopy = diff;
                    // atan args come from the snapshot copy (retail reuses
                    // the copy's f1/f2 loads for the call arguments).
                    f32 h = 0.024543693f *
                            nw4r::math::Atan2FIdx(diffCopy.x, diffCopy.z);
                    this->mField28->CfObject_setMoveHeadAngle(h);
                    this->mField28->setAnimModeArgs(3, 0, -1, 1);
                } else {
                    this->mSavedAnimPage = 0;
                }
            }
            if (this->mField28->checkStateFlags8(0x1000) == 0) {
                this->mField28->setStateBitFlag(1);
                this->mField28->applyStateFlags(1);
                if (target != 0)
                    this->mHeadingTrackFlag = 1;
            }
        }

        // Not in the talk state: run the page cleanup/advance logic.
        if (this->mField28->checkStateFlags(1) == 0) {
            if (this->mField28->setStateBitMask0(1, 0) != 0 && this->mSavedAnimPage != 0) {
                this->mField28->CfObject_setMoveHeadAngle(this->mSavedHeadAngle);
                this->mField28->setAnimModeArgs(3, 0, -1, 1);
                if (this->mField28->checkStateFlags8(0x1000) == 0) {
                    this->mField28->setAnimModeArgs(this->mSavedAnimPage, 0, -1, 1);
                    this->mSavedAnimPage = 0;
                }
            }
            if (this->mSavedAnimPage != 0 && this->mField28->checkStateFlags8(0x1000) == 0 &&
                this->mField28->checkStateFlags8(1) == 0) {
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

        if (this->mField28->setStateBitMask0(0x2000, 1) != 0) {
            this->mBdatRowIndex = 0;
            // Scan the 6 NPC-kind rows; each column gate must pass before the
            // message column is copied into strbuf and handed to the text
            // object.
            // Scan the 6 NPC-kind rows; each column gate must pass before the
            // message column is copied into strbuf and handed to the text
            // object.
            for (u32 i = 0; i < 6; i++) {
                v48.w = getBdatStringColumnValue(
                    fp1, gNpcAutotalkColumnNames[i], this->mField28->unk8C_3);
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
                UIWin_CreateTalkWin(this->mField28->field_0x74, msg.text, 0);
                this->mBdatRowIndex = count;
                break;
            }
        } else if (this->mField28->checkStateFlags8(0x2000) != 0 &&
                   this->mBdatRowIndex != 0) {
            const char* col3 =
                gNpcTimeColumnNamesAlt[(u16)cf::CfGameManager::getControllerWordA33C() /
                                3];
            v08.w = getBdatStringColumnValue(fp2, col3, this->mBdatRowIndex);
            if (v08.b == 0) {
                this->mField28->clearStateFlags8(0x2000);
                this->mField28->setStateBitFlag(8);
            }
        }

        if (this->mField28->setStateBitMask0(0x2000, 1) != 0)
            UIWin_ShowTalkWindow(this->mField28->field_0x74);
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
        ml::CVec3& dstElem = npc->mTargets[i];
        dstElem = src[i];
    }
}

// 0x80095474: record the movement target words (current position from the
// character object + the new target vec), then compute the heading toward the
// a distance check picks a turn amount (jittered/continued), the
// heading is stored to field_0C, and the character is kicked if it is idle.
void cf::CtrlNpc::setupMoveAction(const ml::CVec3* vec, f32 scale, f32 paramB) {
    ml::CVec3* pos = this->mField28->CfObject_getPosVector();
    this->mTargets[0] = *pos;
    this->mTargets[1] = *vec;
    this->mEndHeading = paramB;
    this->mWindowBegin = cf::CfGameManager::getFieldD90Value();
    this->mWaypointIdx = 1;
    this->mTargetCount = 2;
    ml::CVec3 v;
    ml::CVec3 v2;
    ml::CVec3 diff;
    ml::CVec3 diff2;
    nw4r::math::VEC3Sub(diff, *vec, *pos);
    v.set(diff);
    f32 len2 = v.x * v.x + v.z * v.z;
    f32 len = nw4r::math::FSqrt(len2);
    f32 rate = (3.6f * len) / scale;
    rate = rate / *this->mField28->CfObject_getMoveRateScale();
    f32 clampedRate = rate < 0.1f ? 0.1f
             : (rate > 1.0f ? 1.0f : rate);
    this->mField14 = 0.0f;
    this->mMoveFactor = clampedRate;
    nw4r::math::VEC3Sub(diff2, *vec, *pos);
    v2.set(diff2);
    f32 heading = nw4r::math::Atan2FIdx(v2.x, v2.z) * 0.024543693f;
    this->mFieldC = heading;
    if (this->mField28 != 0) {
        this->mField28->CfObject_setMoveHeadAngle(heading);
        if (this->mField28->CfObject_isMoveActiveNow() != 0)
            this->mField28->setAnimModeArgs(3, 0, -1, 1);
    }
}

// 0x800956C0: store the action-setup fields, then dispatch: a zero action id
// arms the movement sub-object (CtrlMoveNpc at +0x30), anything else runs
// the generic action setup.
void cf::CtrlNpc::setupAction(const ml::CVec3* vec, int val, f32 scale, f32 paramB) {
    this->field_C0 = 6;
    this->mActC6.mAction = val;
    this->mEndHeading = paramB;
    this->mBusyState = 1;
    if (val != 0)
        this->setupMoveAction(vec, scale, paramB);
    else
        beginNpcMove(&this->mMove, vec, scale, paramB);
}

// 0x800956F4: action-advance query - whether the NPC may advance from its
// current busy state (mBusyState) given the action kind (field_C0).
int cf::CtrlNpc::canAdvanceAction() const {
    int result = 0;
    u32 c0 = this->field_C0;
    if (c0 == 3) {
        if ((gmPauseFlags & 0x04000000) != 0) {
            if (this->mBusyState == 2)
                result = 1;
        } else {
            if (this->mBusyState == 2) {
                if (this->mField28->checkStateFlags8(1) != 0 || this->mField28->checkStateFlags(1) != 0)
                    result = 0;
                else
                    result = 1;
            }
        }
    } else if (c0 == 6) {
        if (this->mBusyState == 4)
            result = 1;
    } else {
        result = 1;
    }
    return result;
}

// 0x800957CC: store the target position words and flags, then activate the
// character object if it is in one of the "in action" states (0x21..0x2A).
void cf::CtrlNpc::storeTargetActivate(const ml::CVec3* vec) {
    this->mField14 = 0.0f;
    this->mTargetPos = *vec;
    this->mBusyState = 1;
    this->mSavedAnimPage = 0;
    cf::CfObjectMove* obj = this->mField28;
    if (obj->mField6C4 < 0x21)
        return;
    if (obj->mField6C4 > 0x2a)
        return;
    obj->mField6C4 = 1;
}

// 0x8009581C: reset the movement target to the character's current position
// and arm the action fields (kind 4) with the given id.
void cf::CtrlNpc::armMoveTarget4(u32 val) {
    this->mField14 = 0.0f;
    this->mBusyState = 0;
    this->field_C0 = 4;
    this->mAnimMain = val;
    this->mAnimAlt1 = val;
    this->mAnimAlt2 = val;
    this->mSavedPos = *this->mField28->CfObject_getPosVector();
    this->mSavedAnimPage = 0;
    this->mField28->mField6C4 = val;
}

// 0x800958B4: reset the movement target to the character's current position
// and arm the action fields (kind 5); the 0x16E/0x170 ids are clamped into
// [0, 0x68) (out-of-range ids become 0).
void cf::CtrlNpc::armMoveTarget5(int animMain, int animAlt1, int animAlt2) {
    this->mField14 = 0.0f;
    this->mBusyState = 0;
    this->field_C0 = 5;
    this->mAnimMain = animMain;
    int ok5 = (animAlt1 >= 0) && !(animAlt1 >= 0x68);
    this->mAnimAlt1 = ok5 ? animAlt1 : 0;
    int ok6 = (animAlt2 >= 0) && !(animAlt2 >= 0x68);
    this->mAnimAlt2 = ok6 ? animAlt2 : 0;
    this->mSavedPos = *this->mField28->CfObject_getPosVector();
    this->mSavedAnimPage = 0;
    s16 state = this->mAnimMain != 0 ? this->mAnimMain : this->mAnimAlt1;
    this->mField28->mField6C4 = state;
}

// 0x800959A0: record the flag byte, then activate the character object if it
// is in one of the "in action" states (0x21..0x2A).
void cf::CtrlNpc::setFlagActivate(u8 val) {
    this->mCarryArmFlag = val;
    cf::CfObjectMove* obj = this->mField28;
    if (obj->mField6C4 < 0x21)
        return;
    if (obj->mField6C4 > 0x2a)
        return;
    obj->mField6C4 = 1;
}

float cf::CfObjectModel::CfObject_getProgressHigh() { return this->mMoveRates.x; }

float cf::CfObjectModel::CfObject_getProgressLow() { return static_cast<cf::CfObjectModel*>(this)->field_A0; }

// 0x800959D8: when the character object's primary anim target (mTarget0) is set, feed the
// halfword mAnimMain into the battle-status helper and bump the busy counter.
void cf::CtrlNpc::fireAnimMode16C() {
    cf::CfObjectMove* obj = this->mField28;
    if (obj->mTarget[0] != 0) {
        obj->setAnimModeArgs(this->mAnimMain, 0, -1, 1);
        this->mBusyState += 1;
    }
}

// 0x80095A34: when mTarget0 is set, dispatch the battle-status helper with
// mAnimMain (or mAnimAlt1 when it is zero); the zero branch bumps the busy
// counter one extra time.
void cf::CtrlNpc::fireAnimMode16CorE() {
    cf::CfObjectMove* obj = this->mField28;
    if (obj->mTarget[0] != 0) {
        if (this->mAnimMain != 0) {
            obj->setAnimModeArgs(this->mAnimMain, 1, -1, 1);
        } else {
            obj->setAnimModeArgs(this->mAnimAlt1, 1, -1, 1);
            this->mBusyState += 1;
        }
        this->mBusyState += 1;
    }
}

// 0x80095AC0: advance the NPC action - when the character object's mTarget0
// pointer is set and it is idle (or the page helper says so), feed mAnimAlt1
// into the battle-status helper and bump the busy counter.
void cf::CtrlNpc::fireAnimModeIdleE() {
    cf::CfObjectMove* obj = this->mField28;
    CActParamAnim* flag = obj->mTarget[0];
    if (flag != 0 && (obj->CfObject_queryTargetState() != 0 || flag->getAnimModelId() == 1)) {
        if (this->mAnimAlt1 != 0) {
            int zero = (this->mField28->CfObject_getNpcTargetAction() == 0);
            this->mField28->setAnimModeArgs(this->mAnimAlt1, zero, -1, 1);
        }
        this->mBusyState += 1;
    }
}

void cf::CtrlNpc::noop() {}

// 0x80095B78: pull the movement target from the character object's position
// getter (vtable +0xac), record it, and either bump the busy counter or reset
// the movement flag.
void cf::CtrlNpc::syncTargetFromPos() {
    this->mTargetPos = *this->mField28->CfObject_getPosVector();
    this->mWanderTimer = 0;
    if (this->mField28->mTarget[0] != 0)
        this->mBusyState += 1;
    else
        this->mField14 = 0.0f;
}

// 0x80095BFC: turn the NPC toward its current movement target (or wander when
// close enough). The heading is stored into field_0C; when far away it aims at
// the target with a random jitter, otherwise it picks a random turn (continuing
// the previous turn while the wander timer mWanderTimer is still running).
void cf::CtrlNpc::turnToTarget() {
    cf::CfObjectMove* obj = this->mField28;
    if (obj->mTarget[0] != 0 && obj->checkStateFlags8(0x1000) != 0)
        return;
    const ml::CVec3* posf =
        this->mField28->CfObject_getPosVector();
    const ml::CVec3* tgt = &this->mTargetPos;
    // Inline VEC3Sub into a stack temp, then a component copy, like retail.
    ml::CVec3* posm = const_cast<ml::CVec3*>(posf);
    ml::CVec3 v = *tgt - *posm;
    f32 heading;
    // Far: aim at the target; close: wander.
    f32 radSq = 0.8f * (this->field_D4 * this->field_D4);
    if (v.x * v.x + v.z * v.z >= radSq) {
        // Jittered aim; the angle stays in a callee-saved float across the
        // rand call, and the rand int promotes straight to double like
        // retail's __cvt_s2d sequence.
        f32 ang = 0.024543693f * nw4r::math::Atan2FIdx(v.x, v.z);
        f32 jitA = ml::pi * ml::math::mtRand(-30, 30);
        this->mTurnTimer = 0x10;
        f32 jitB = 0.01f * jitA;
        heading = ang + jitB;
    } else {
        // Continue the current turn while the timer runs.
        if (this->mWanderTimer != 0) {
            // Retail evaluates the rand int-to-float conversion before the
            // _vD8() virtual call (the value lives in f31 across the call).
            f32 rnd = ml::math::mtRand(60);
            f32 base = 180.0f + this->mField28->CfObject_getScaledAngle();
            heading = base + rnd;
            heading *= ml::deg2rad;
        } else {
            heading = ml::math::mtRand(360);
            heading *= ml::deg2rad;
        }
        this->mTurnTimer = 0;
    }
    this->mFieldC = heading;
    if (this->mField28 != 0) {
        this->mField28->CfObject_setMoveHeadAngle(heading);
        if (this->mField28->CfObject_isMoveActiveNow() != 0)
            this->mField28->setAnimModeArgs(3, 0, -1, 1);
    }
    this->mBusyState = 2;
    this->mWaitTimer = (s16)(ml::math::mtRand(128) + 64);
}

// 0x80095E28: per-frame movement/action update - check the distance to the
// target, tick the action timers, and advance the busy state.
void cf::CtrlNpc::updateMovement() {
    // CVec3::sub lowers to the VEC3Sub paired-single kernel into an inner
    // temp plus component copy; retail keeps both stack regions alive.
    const ml::CVec3* posf =
        this->mField28->CfObject_getPosVector();
    ml::CVec3 diff =
        this->mTargetPos - *posf;
    f32 rangeSq = this->field_D4 * this->field_D4;
    if (diff.x * diff.x + diff.z * diff.z > rangeSq) {
        if (this->mTurnTimer < 0)
            this->mWaitTimer = 0;
    }
    if (this->mField28->mTarget[0] != 0 &&
        this->mField28->checkStateFlags8(0x1000) != 0) {
        this->mField14 = 0.0f;
        return;
    }
    if (this->mWanderTimer > 0)
        this->mWanderTimer -= 1;
    cf::CfObjectMove* obj = this->mField28;
    if (obj->mTarget[0] != 0) {
        if ((obj->mTarget[0]->field4EC & 0x02000000) != 0) {
            if (this->mWanderTimer <= 0) {
                this->mWaitTimer = 0;
                this->mTurnTimer = 0;
                this->mWanderTimer = 15;
            } else {
                this->mWaitTimer -= 1;
                this->mTurnTimer -= 1;
            }
        } else {
            this->mWaitTimer -= 1;
            this->mTurnTimer -= 1;
        }
    } else {
        this->mWaitTimer -= 1;
        this->mTurnTimer -= 1;
    }
    this->mField14 = this->mField28->CfObject_getMoveFactor();
    if (this->mWaitTimer <= 0) {
        // Retail loads field_DE once and reuses it for both the store and
        // the zero test.
        s16 de = this->field_DE;
        this->mTurnTimer = de;
        this->mWaitTimer = 0;
        this->mBusyState += 1;
        this->mField14 = 0.0f;
        if (this->field_C0 == 1 || de == 0) {
            this->mTurnTimer = 0;
            this->mBusyState = 1;
        }
    }
}

void cf::CtrlNpc::tickTimer() {
    s16 v = this->mTurnTimer - 1;
    this->mTurnTimer = v;
    if (v <= 0) {
        this->mBusyState = 1;
    }
}


// 0x8009565C: movement-timer restart. Validates the current event window
// ([mWindowBegin, mWindowEnd)), rebuilds waypoint segment lengths, converts the
// game-clock delta into normalized travel progress, then either snaps to the
// final waypoint or interpolates along the containing segment, steering /
// teleporting the character accordingly.
void cf::CtrlNpc::restartMoveTimer() {
    if (this->mTargetCount == 0 || this->mWindowFrames == 0)
        return;

    this->mField14 = 0.0f;
    u16 first;
    u16 second;
    cf::CfGameManager::getClockTime(&first, &second);
    cf::CfGameManager::clearControllerState();
    u32 tick = cf::CfGameManager::getFieldD90Value();

    if (second < this->mWindowBegin || second >= this->mWindowEnd)
        return;

    // Implicit int->bool conversion; MWCC expands it branchlessly
    // (neg/or/srwi), matching retail.
    bool flag20 = gmPauseFlags & 0x20;
    cf::CfObjectMove* ch = this->mField28;
    if (!flag20 &&
        ((tick & 3) != (ch->field_0x74 & 3)))
        return;

    ch->CObjectParam_getParamPtr();

    // Accumulate XZ lengths between consecutive waypoints.
    f32 total = 0.0f;
    f32 lens[8];
    for (int i = 0; i < this->mTargetCount - 1; i++) {
        const ml::CVec3* ta =
            &this->mTargets[i];
        const ml::CVec3* tb =
            &this->mTargets[i + 1];
        ml::CVec3 d = *tb - *ta;
        lens[i] = VecMath_LengthXZ(d);
        total += lens[i];
    }

    u16 carry = 0;
    if (this->mArrivedFlag != 0) {
        this->mArrivedFlag = 0;
        carry = first;
    } else if (this->mCarryFlag != 0) {
        this->mCarryFlag = 0;
        carry = first;
    }
    if (this->mCarryArmFlag != 0) {
        this->mCarryArmFlag = 0;
        this->mCarryFlag = 1;
    } else {
        this->mCarryFlag = 0;
    }

    s16 elapsed;
    if (flag20) {
        elapsed = (second - this->mWindowBegin) * 60;
        this->mCarryFlag = 0;
    } else {
        elapsed = (this->mWindowBegin - second) * 60 + (first - carry);
    }
    this->mElapsedFrames = elapsed;

    this->mWanderTimer = 0;
    this->mActC6.mPending = 0;

    // Travel progress through the event window, clamped to [0, 1].
    f32 ratio = (f32)(u32)this->mElapsedFrames / (f32)(int)this->mWindowFrames;
    if (ratio > 1.0f)
        ratio = 1.0f;
    else if (ratio < 0.0f)
        ratio = 0.0f;

    // Minimum progress implied by the character's movement rate.
    f32 scale = *ch->CfObject_getMoveRateScale();
    f32 prog = ch->CfObject_getMoveFactor();
    f32 adj = 1000.0f *
              (f32)((f64)(int)this->mElapsedFrames * (prog * scale)) /
              3600.0f;
    if (adj > ml::epsilon)
        adj = adj / total;
    else
        adj = 0.0f;
    if (ratio < adj)
        ratio = adj;

    this->mBusyState += 1;
    this->field_D4 = 0.0f;
    ml::CVec3 pt;
    pt.x = this->mTargets[0].x;
    pt.y = this->mTargets[0].y;
    pt.z = this->mTargets[0].z;

    f32 heading = ch->CfObject_getMoveHeadAngle();
    flag20 = gmPauseFlags & 0x20;

    if (ratio >= 1.0f) {
        // Progress complete: snap to the final waypoint and finish the move.
        int nn = this->mTargetCount;
        ml::CVec3 last =
            this->mTargets[nn - 1];
        const ml::CVec3* prev =
            &this->mTargets[nn - 2];
        ml::CVec3 hd = last - *prev;
        nw4r::math::Atan2FIdx(hd.x, hd.z);
        ch->CfObject_applyMoveOffset(&last, 50.0f);
        ch->mColi.SetPos(ch->CfObject_getPosVector());

        f32 f158 = this->mEndHeading;
        if ((int)f158 != 0x168) {
            this->mFieldC = f158 * ml::deg2rad;
            ch->CfObject_setMoveYaw(this->mFieldC);
        }
        this->mBusyState += 1;
        this->advanceWaypoint();
        if (flag20)
            this->field_D4 = 0.0f;
        this->mBusyState = 2;
        this->mField14 = 0.0f;
        return;
    }

    // Interpolate along the segments to find the current position.
    s16 nextWp = 1;
    for (int j = 0; j < this->mTargetCount - 1; j++) {
        f32 frac = lens[j] / total;
        if (ratio <= frac) {
            f32 f;
            if (frac > ml::epsilon)
                f = ratio / frac;
            else
                f = 1.0f;
            const ml::CVec3* ta =
                &this->mTargets[j];
            const ml::CVec3* tb = &this->mTargets[j + 1];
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
        ch->CfObject_getPosVector();
    ml::CVec3 d = pt - *pos;
    f32 lenSq = d.x * d.x + d.z * d.z;
    bool far = lenSq > 9.0f ||
               (f32)__fabs((f64)d.y) >= 5.9f;
    if (far) {
        // Teleport / reposition near the interpolated point.
        u32 mgrA = cf::CfGameManager::getControllerWordA33C();
        cf::CfGameManager::getControllerWordA37C();
        u16 evt = gmGlobalFlag42;
        if (evt == 1 && ch->unk8C_3 == 0x91 && (u16)mgrA == 4) {
            if (flag20) {
                pt.y = -0.21f;
                ch->CfObject_syncMoveTarget(&pt);
            } else {
                pt.y = pt.y + 2.0f;
                ch->CfObject_applyMoveOffset(&pt, 1000.0f);
            }
        } else if (evt == 0xa && ch->unk8C_3 == 0x2fa) {
            pt.y = pt.y + 2.0f;
            ml::CVec3 out = pt;
            VecMath_GroundProbeDual(&pt, &out, 0x4004A09, 100.0f,
                          0.0f);
            ch->CfObject_syncMoveTarget(&out);
        } else {
            ch->CfObject_applyMoveOffset(&pt, 1000.0f);
        }
        this->mWaypointIdx = nextWp;
        if (flag20) {
            ch->CfObject_setMoveYaw(heading);
        } else {
            this->mFieldC = heading;
            if (ch != 0) {
                ch->CfObject_setMoveHeadAngle(this->mFieldC);
                if (ch->CfObject_isMoveActiveNow() != 0)
                    ch->setAnimModeArgs(3, 0, -1, 1);
            }
        }
    } else {
        // Close enough: only apply the heading.
        if (flag20) {
            ch->CfObject_setMoveYaw(heading);
        } else {
            this->mFieldC = heading;
            if (ch != 0) {
                ch->CfObject_setMoveHeadAngle(this->mFieldC);
                if (ch->CfObject_isMoveActiveNow() != 0)
                    ch->setAnimModeArgs(3, 0, -1, 1);
            }
        }
        this->mWaypointIdx = nextWp;
    }

    f32 p = ch->CfObject_getMoveFactor();
    this->mMoveFactor = p;
    if (p < 0.1f)
        this->mMoveFactor = 0.1f;
}

// 0x80095F44: per-frame movement update. Steers the NPC toward its current
// waypoint (mTargets[mWaypointIdx]); on arrival bumps the waypoint counter, and
// when the last waypoint is reached kicks the character's end-of-move virtuals
// and advances the busy state. The elapsed-frame count from the game manager
// scales the arrival radius; close-range slowdown blends the character's
// movement progress into the turn speed.
void cf::CtrlNpc::advanceWaypoint() {
    u32 idx = this->mWaypointIdx;
    ml::CVec3* curTgt =
        &this->mTargets[idx];
    const ml::CVec3* posf =
        this->mField28->CfObject_getPosVector();
    // Kernel diff + component copy (same shape as CtrlNpc::updateTalk).
    ml::CVec3 diff = *curTgt - *posf;
    f32 distSq = diff.x * diff.x + diff.z * diff.z;

    cf::CfObjectMove* obj = this->mField28;
    if (obj->mTarget[0] != 0 && obj->checkStateFlags8(0x1000) != 0) {
        this->mField14 = 0.0f;
        this->mActC6.mPending = 1;
        return;
    }

    if (this->mActC6.mPending != 0) {
        this->mField14 = this->mMoveFactor;
        this->mActC6.mPending = 0;
    }

    u32 frames = cf::CfGameManager::clearControllerState();
    f32 cap = (f32)(f64)frames;
    if (!(cap > 8.0f)) {
        cap = (f32)(f64)frames;
    }

    // Base speed: shorter stride on the final leg.
    f32 speed = (this->mTargetCount - 1 != idx) ? 0.0625f
                                             : 0.0121f;
    if (this->mMoveFactor >= 1.0f)
        speed *= 2.0f;

    // While a forced-wait flag is set on the primary anim target and few
    // waypoints remain, creep forward until within the small threshold.
    cf::CActParamAnimGame* flag = static_cast<cf::CActParamAnimGame*>(this->mField28->mTarget[0]);
    if (flag != 0) {
        if ((flag->field4EC & 0x02000000) != 0 && this->mTargetCount <= 2) {
            f32 mag = PSVECMag(*this->mField28->getSubObj54());
            s16 bc = this->mWanderTimer;
            if (bc >= 0x1e || mag >= 0.1f) {
                distSq = 0.0f;
            } else {
                this->mWanderTimer = bc + 1;
            }
        } else {
            this->mWanderTimer = 0;
        }
    }

    f32 threshold = cap * (speed * (f32)(f64)frames);
    if (distSq <= threshold ||
        (f32)__fabs((f64)(threshold - distSq)) < 0.3f) {
        // Arrived at this waypoint.
        u16 next = this->mWaypointIdx + 1;
        this->mWaypointIdx = next;
        if (next >= this->mTargetCount) {
            this->mField14 = 0.0f;
            cf::CfObjectMove* obj2 = this->mField28;
            obj2->CfObject_snapMoveTarget(curTgt, 50.0f);
            obj2->CfObject_getScaledAngle();
            f32 f158 = this->mEndHeading;
            if ((int)f158 != 0x168) {
                this->mFieldC = f158 * ml::deg2rad;
                if (obj2 != 0) {
                    obj2->CfObject_setMoveHeadAngle(this->mFieldC);
                    if (obj2->CfObject_isMoveActiveNow() != 0)
                        obj2->setAnimModeArgs(3, 0, -1, 1);
                }
            }
            if ((gmPauseFlags & 0x20) != 0)
                this->field_D4 = 0.0f;
            else
                this->field_D4 = 5.0f;
            this->mBusyState += 1;
            return;
        }
        // More waypoints: recompute the diff against the next one for the
        // heading in the tail below. Copy-assignment (not re-init) makes
        // MWCC emit kernel + return-temp copy + assign-copy, matching the
        // three retail stack regions.
        const ml::CVec3* pos2 = this->mField28->CfObject_getPosVector();
        ml::CVec3* tgt2 = &this->mTargets[this->mWaypointIdx];
        diff = *tgt2 - *pos2;
    } else {
        // Not arrived yet.
        f32 prog = this->mField28->CfObject_getMoveFactor();
        this->mMoveFactor = prog;
        if (this->mTargetCount - 1 != idx) {
            f32 stepFactor = 0.3f * this->mField28->CfObject_getMoveFactor();
            if (!(stepFactor >= 0.1f))
                stepFactor = 0.1f;
            if (this->mField28->CfObject_getMoveFactor() >= 1.0f) {
                stepFactor = 0.09f * this->mField28->CfObject_getMoveFactor();
                if (!(stepFactor >= 0.1f))
                    stepFactor = 0.1f;
                speed = 2.0f;
            }
            if (distSq < speed * speed) {
                f32 ratio =
                    (speed - (f32)VecMath_SafeSqrtF(distSq)) / speed;
                f32 newProg = 1.0f - ratio;
                f32 prog2 = this->mField28->CfObject_getMoveFactor();
                this->mMoveFactor = (prog2 - stepFactor) * newProg + stepFactor;
            }
        }
    }

    // Common tail: face along the current diff, advance by speed*dt, and
    // snapshot the character position into the raw target words.
    f32 ang = nw4r::math::Atan2FIdx(diff.x, diff.z);
    this->mFieldC = 0.024543693f * ang;
    this->mField14 = this->mMoveFactor *
                     (f32)(f64)frames;
    this->mSavedPos = *this->mField28->CfObject_getPosVector();
}

// 0x80096E60: query the game manager's current id halfword; when it falls
// outside [mWindowBegin, mWindowEnd), clear the busy flag and restart the
// movement timer.
void cf::CtrlNpc::restartTimerGated() {
    u16 id;
    u16 dummy;
    cf::CfGameManager::getClockTime(&id, &dummy);
    cf::CfGameManager::clearControllerState();
    if (id < this->mWindowBegin || id >= this->mWindowEnd) {
        this->mBusyState = 0;
        this->restartMoveTimer();
    }
}

// 0x80096EC4: movement-approach update. When the horizontal distance to the
// movement target is large enough, steer the heading toward it and drive the
// move helper; otherwise decay the remaining-duration timer and advance the
// action state.
int cf::CtrlNpc::approachTarget() {
    ml::CVec3* posf = this->mField28->CfObject_getPosVector();
    ml::CVec3* tgt = &this->mTargets[1];
    // operator- emits the paired-single diff kernel matching retail.
    ml::CVec3 diff = *tgt - *posf;
    f32 len2 = diff.x * diff.x + diff.z * diff.z;
    if (len2 > 0.040000003f) {
        f32 target = this->mMoveFactor;
        if (len2 < 4.0f) {
            // nw4r FSqrt: warn on negative input, else sqrt via FrSqrt.
            f32 len = nw4r::math::FSqrt(len2);
            // Ease from the current movement speed toward the target,
            // halving the remaining distance correction.
            target = (this->mMoveFactor - 0.1f) * ((len - 0.2f) / 2.0f) + 0.1f;
        }
        // Retail computes the angle first so 'target' stays live in a
        // callee-saved float across the Atan2FIdx call.
        // Leading scoped temp forces right-to-left arg evaluation (z first),
        // matching retail's load order.
        f32 vz = diff.z;
        f32 idx = nw4r::math::Atan2FIdx(diff.x, vz);
        this->mField14 = target;
        this->mFieldC = 0.024543693f * idx;
        if (VecMath_CircleOverlapXZ(posf, tgt,
                          this->mMoveFactor, 0.2f) == 0)
            return 1;
    }
    this->mField14 = 0.0f;
    this->field_D4 = 0.0f;
    if (this->mEndHeading < 360.0f) {
        this->mFieldC = this->mEndHeading * ml::deg2rad;
        if (this->mField28 != 0) {
            this->mField28->CfObject_setMoveHeadAngle(this->mFieldC);
            if (this->mField28->CfObject_isMoveActiveNow() != 0)
                this->mField28->setAnimModeArgs(3, 0, -1, 1);
        }
    }
    return 0;
}

// 0x800970C0: per-frame NPC action update. Dispatches on the busy counter
// (mBusyState): state 1 arms the movement/character action (depending on the
// packed action byte in mActC6), state 2 waits for the character to become
// idle, state 3 counts the movement timer down to 0.
void cf::CtrlNpc::advanceBehavior() {
    if (this->mBusyState == 1) {
        int armed;
        if (this->mActC6.mAction != 0)
            armed = this->approachTarget();
        else
            armed = NpcMove_DispatchState(&this->mMove);
        if (armed != 0) {
            this->mBusyState = 1;
        } else if (this->mEndHeading < 360.0f) {
            this->mBusyState = 2;
        } else {
            this->field_D4 = 5.0f;
            this->mBusyState = 3;
        }
    } else if (this->mBusyState == 2) {
        if (this->mField28->mTarget[0] == 0 ||
            this->mField28->checkStateFlags8(0x1000) == 0) {
            this->field_D4 = 5.0f;
            this->mBusyState = 3;
        }
    } else if (this->mBusyState == 3) {
        // CfT_PlayRateGet's float return is declared in CfTFile.hpp.
        f32 v = this->field_D4 - CfT_PlayRateGet();
        this->field_D4 = v;
        if (v <= 0.0f) {
            this->field_D4 = 0.0f;
            this->mBusyState = 4;
        }
    }
}

// 0x800971D0: returns whether the NPC is active - either the "busy" flag is
// set, or the character object's state query (vtable +0x24) reports active.
int cf::CtrlNpc::isActive() {
    if (this->mSavedAnimPage != 0 ||
        this->mField28->checkStateFlags8(0x1000) != 0)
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
// Per-busy-state handler tables (pointer-to-member arrays, called through __ptmf_scall).
cf::CtrlNpc::Handler gNpcAnimMode16Handlers[] = {
    &cf::CtrlNpc::fireAnimMode16C,
    &cf::CtrlNpc::noop,
};
cf::CtrlNpc::Handler gNpcAnimModeHandlers[] = {
    &cf::CtrlNpc::fireAnimMode16CorE,
    &cf::CtrlNpc::fireAnimModeIdleE,
    &cf::CtrlNpc::noop,
};
cf::CtrlNpc::Handler gNpcActionState1Handlers[] = {
    &cf::CtrlNpc::syncTargetFromPos,
    &cf::CtrlNpc::turnToTarget,
    &cf::CtrlNpc::updateMovement,
    &cf::CtrlNpc::tickTimer,
};
cf::CtrlNpc::Handler gNpcActionState2Handlers[] = {
    &cf::CtrlNpc::restartMoveTimer,
    &cf::CtrlNpc::advanceWaypoint,
    &cf::CtrlNpc::restartTimerGated,
};

