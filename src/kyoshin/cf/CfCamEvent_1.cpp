// Auto-scaffolded catalog TU for kyoshin/cf/CfCamEvent_1
// Replace stubs with high-level C/C++ during decomp.
#include <nw4r/math/math_triangular.h>
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_800AA008_Tok.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "monolib/scn/CScn.hpp"
#include <nw4r/db/db_assert.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include <monolib/math/Random.hpp>
#include "monolib/util/FixStr.hpp"
#include <math.h>
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfCamEvent_1.hpp"
#include "kyoshin/cf/CfCamEvent.hpp"
#include "kyoshin/code_800A3B24.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/CtrlPlayerObj.hpp"
using nw4r::math::SinFIdx;
using nw4r::math::CosFIdx;
#include "monolib/math/FloatUtils.hpp"
#include "kyoshin/code_802405F4.hpp"
using nw4r::math::Atan2FIdx;
using nw4r::db::Warning;
// Dead-stripped float-pool producers matching the original first-use order.
float Cce1PoolHalf() { return 0.5f; }
double Cce1PoolMagU() { return 4503599627370496.0; }
float Cce1PoolOne() { return 1.0f; }
float Cce1PoolThousandth() { return 0.001f; }
float Cce1PoolDeg() { return 40.743664f; }
double Cce1PoolMagS() { return 4503601774854144.0; }
float Cce1Pool40() { return 40.0f; }
float Cce1PoolQuarter() { return 0.25f; }
float Cce1Pool15() { return 1.5f; }
float Cce1Pool08() { return 0.8f; }
float Cce1Pool03() { return 0.3f; }
float Cce1PoolRad() { return 0.024543693f; }
float Cce1Pool01() { return 0.01f; }
float Cce1Pool4() { return 4.0f; }
float Cce1Pool30() { return 30.0f; }
float Cce1Pool02() { return 0.2f; }
float Cce1PoolNeg1() { return -1.0f; }
float Cce1Pool5() { return 5.0f; }
float Cce1Pool10() { return 10.0f; }
float Cce1Pool002() { return 0.02f; }
float Cce1Pool003() { return 0.03f; }
float Cce1Pool005() { return 0.05f; }
float Cce1Pool01b() { return 0.1f; }
float Cce1Pool008() { return 0.08f; }
float Cce1Pool013() { return 0.13f; }
float Cce1Pool045() { return 0.45f; }
float Cce1Pool06() { return 0.6f; }
float Cce1PoolZero() { return 0.0f; }

// Per-event camera shake parameters (12 x 0x34). The vec3 widths are built
// from ml::CVec3 temporaries, so the compiler's static initializer fills them
// (scalar members are static .data).
FxParams cfCamEventWeightTable[12] = {
    {1.0f, ml::CVec3(0.01f, 0.01f, 0.0f), ml::CVec3(0.01f, 0.01f, 0.0f), 0.0f, 3.0f, 0.5f, 0.5f, 1.0f, 1.0f},
    {1.0f, ml::CVec3(0.02f, 0.02f, 0.0f), ml::CVec3(0.02f, 0.02f, 0.0f), 0.0f, 3.0f, 0.5f, 0.5f, 1.0f, 1.0f},
    {1.0f, ml::CVec3(0.03f, 0.03f, 0.0f), ml::CVec3(0.03f, 0.03f, 0.0f), 0.0f, 3.0f, 0.5f, 0.5f, 1.0f, 1.0f},
    {1.0f, ml::CVec3(0.05f, 0.05f, 0.03f), ml::CVec3(0.05f, 0.05f, 0.03f), 0.0f, 3.0f, 0.5f, 0.5f, 1.0f, 1.0f},
    {1.0f, ml::CVec3(0.1f, 0.1f, 0.08f), ml::CVec3(0.1f, 0.1f, 0.08f), 0.0f, 4.0f, 0.5f, 0.5f, 1.0f, 1.0f},
    {1.0f, ml::CVec3(0.1f, 0.1f, 0.08f), ml::CVec3(0.1f, 0.1f, 0.08f), 0.0f, 4.0f, 0.5f, 0.5f, 1.0f, 1.0f},
    {1.0f, ml::CVec3(0.0f, 0.01f, 0.0f), ml::CVec3(0.03f, 0.01f, 0.0f), 0.0f, 3.0f, 0.5f, 1.0f, 0.25f, 0.5f},
    {1.0f, ml::CVec3(0.01f, 0.02f, 0.01f), ml::CVec3(0.13f, 0.03f, 0.0f), 0.0f, 3.0f, 0.2f, 0.8f, 0.5f, 0.5f},
    {1.0f, ml::CVec3(0.03f, 0.01f, 0.01f), ml::CVec3(0.45f, 0.05f, 0.03f), 0.0f, 3.0f, 1.0f, 4.0f, 0.2f, 0.7f},
    {2.0f, ml::CVec3(0.0f, 0.01f, 0.0f), ml::CVec3(0.03f, 0.02f, 0.0f), 0.0f, 2.0f, 0.0f, 3.0f, 0.3f, 0.3f},
    {2.0f, ml::CVec3(0.03f, 0.02f, 0.01f), ml::CVec3(0.6f, 0.2f, 0.05f), 0.0f, 2.0f, 0.0f, 3.0f, 0.3f, 0.3f},
    {2.0f, ml::CVec3(0.02f, 0.1f, 0.01f), ml::CVec3(1.0f, 0.05f, 0.05f), 0.0f, 1.0f, 0.0f, 4.0f, 1.0f, 0.07f},
};
// Last .data object of this TU (JP map: CfGameManager owns the next 0xF0).
__attribute__((used)) char sCfCamEventCamName1[0xA] = "cam_name1";
__declspec(section ".sdata") __attribute__((aligned(8))) __attribute__((used)) char cfCamEventSdaFloat[8] = "rate1";
extern "C" { CfCamDataTable cfCamEventDataTable; }

// Collision-query ABI: retail passes four GPR args then two FP args
// (f1/f2). Declared per-TU with incompatible C++ signatures elsewhere,
// so call sites go through this cast instead of any header prototype.
typedef int (*CamGroundQueryFn)(void*, u32, u32, u32, f32, f32);
typedef void (*CamGroundRecordFn)(void*, int);

// bdat column byte read: the (u8) truncation of the u32 column value, which
// MWCC lowers through a stack temp (stw + lbz) when inlined via a helper
// (same shape as CfGimmickElv.cpp's getCol8/getCol16 helpers).
static inline u8 getCol8(void* table, const char* col, int row) {
    return (u8)getBdatStringColumnValue(table, col, row);
}

// Outlined helpers defined further down in this TU are declared in
// CfCamEvent_1.hpp; declaring them before any use keeps MWCC from inlining
// Word region of a camera-vector triplet: retail copies the slot accessor
// results as raw GPR words (load pair high+low, store low/high, then the
// single), so the snapshot block goes through this POD region instead of
// ml::CVec3::operator= (which would emit an out-of-line __as__ call).
// CamEventVecWords itself is defined in CfCamEvent_1.hpp.

// Memory-resident triplet locals (POD: ml::CVec3 would emit default ctor
// calls). Used by CamEvtBuildFollowState's column reads and CamEvtCreateSlotObj's out
// vectors.

// Re-seat a cam slot. Categorises `first` into a 0/1/2 slot index via
// CamEvtClassId; when the slot at that index does not already hold the
// current cam state the old slot is deleted and a new one constructed from
// `second` (with the pose returned by CScn::findCamera as its second ctor
// arg). Then every slot is handed off to cfCam_andcUnk04 and the freshly
// seated slot woken via cfCam_setClear04.
// Category 0 forwards the outgoing slot's vectors through cfCam_recomputeEyeTarget;
// category 1 rebuilds a cam table from `sixth` (or falls back to
// CamEvtBuildFollowState) and runs the shared follow-cam setup CamEvtSetupFollowCam.
cf::CfCam* CamEvtCreateSlotObj(u32 first, cf::CfObject* second, int third, int fourth,
                               u32 fifth, CfCamDataTable* sixth, int seventh) {
    CfCamEventManager* mgr = cfCamEventManagerPtr;
    if (mgr == 0) return 0;

    // Retail reads the current state word twice: a throwaway temp picks the
    // outgoing slot, then the state is re-loaded after the categorize call.
    cf::CfCam* cur = mgr->slots[mgr->field_0x3C];
    int idx = mgr->classId(first);
    CfCamEventManager* m = cfCamEventManagerPtr;
    s16 oldState = m->field_0x3C;

    // Snapshot the outgoing slot's four camera vectors into the manager
    // before it gets replaced (retail duplicates this block per branch).
    if (first == 0) {
        if (oldState != 0 && cur != 0) {
            CfCamEventManager* m = cfCamEventManagerPtr;
            m->field_0x54 = *cur->getTargetPos();
            m->field_0x60 = *cur->getFollowPos();
            m->field_0x6C = *cur->getDir();
            m->field_0x78 = cur->getFov();
        }
    } else {
        if (cur != 0) {
            CfCamEventManager* m = cfCamEventManagerPtr;
            m->field_0x54 = *cur->getTargetPos();
            m->field_0x60 = *cur->getFollowPos();
            m->field_0x6C = *cur->getDir();
            m->field_0x78 = cur->getFov();
        }
    }

    // Rebuild the target slot unless the current cam state already sits in
    // it with a live object.
    if (!(cfCamEventManagerPtr->field_0x3C == idx &&
          cfCamEventManagerPtr->slots[idx] != 0)) {
        if (cfCamEventManagerPtr->slots[idx] == 0) {
            CfCamEventManager* g = cfCamEventManagerPtr;
            g->tab0.flag_active = 0;
            g->shake[0].flag_active = 0;
            g->shake[1].flag_active = 0;
            CfCamEventManager* g2 = cfCamEventManagerPtr;
            cf::CfCam* p = g2->slots[idx];
            if (p != 0) {
                if (p != 0) {
                    if (p != 0) {
                        delete p;
                    }
                    g2->slots[idx] = 0;
                }
                g2->slots[idx] = 0;
            }
            g2->field_0x47 = 0;
            CScnItemCamera* pose = CfRes_getScene()->findCamera(0);
            if (idx == 0) {
                g2->slots[idx] = cf::CfCamFollow::create(second, pose);
            } else if (idx == 2) {
                g2->slots[idx] = cf::CfCamEvent::create(second, pose);
            } else if (idx == 1) {
                g2->slots[idx] = cf::CfCamEvent::create(second, pose);
            }
        }
        cfCamEventManagerPtr->field_0x3C = (s16)idx;
    }

    // Hand every slot off to the shared cam-event cleanup, then wake the
    // freshly-seated slot.
    {
        CfCamEventManager* g = cfCamEventManagerPtr;
        for (int i = 0; i < 3; i++) {
            if (g->slots[i] != 0) g->slots[i]->clearFlag(0x8000);
        }
        cfCamEventManagerPtr->slots[idx]->setFlag(0x8000, 1);
    }

    if (cur != 0) {
        cfCamEventManagerPtr->field_0x46 = 0;
        if (idx == 0) {
            cf::CfCam* s0 =
                cfCamEventManagerPtr->slots[idx];
            if (s0 != 0) {
                s0->setTarget(second);
            }
            // Feed the outgoing slot's vectors into the new slot; the
            // trailing three arguments select blend-vs-hold mode.
            cf::CfCam* cs = cur;
            f32 f = cs->getFov();
            ml::CVec3* p34 = cs->getFollowPos();
            ml::CVec3* p10 = cs->getTargetPos();
            if (third != 0) {
                static_cast<cf::CfCamFollow*>(cfCamEventManagerPtr->slots[idx])->recomputeEyeTarget(
                    p10, p34, f, 0, third, seventh);
            } else {
                static_cast<cf::CfCamFollow*>(cfCamEventManagerPtr->slots[idx])->recomputeEyeTarget(
                    p10, p34, f, fourth, 0, 0);
            }
        } else if (idx == 1) {
            int result;
            if (sixth != 0) {
                // Stack temporaries declared low-to-high to mirror retail's
                // stack map (out vectors at 0x08..0x2C, table at 0x38).
                // Plain POD triplets: ml::CVec3 locals would emit default
                // ctor calls that retail does not have.
                ml::CVec3 toutD;
                ml::CVec3 toutC;
                ml::CVec3 toutB;
                ml::CVec3 toutA;
                CfCamDataTable tbl;

                tbl.h00 = sixth->h00;
                tbl.h02 = sixth->h02;
                tbl.h04 = sixth->h04;
                tbl.h06 = sixth->h06;
                tbl.h08 = sixth->h08;
                tbl.h0A = sixth->h0A;
                tbl.h0C = sixth->h0C;
                tbl.h0E = sixth->h0E;
                tbl.h10 = sixth->h10;
                tbl.mStartFov = sixth->mStartFov;
                tbl.mEndFov = sixth->mEndFov;
                tbl.sPos = sixth->sPos;
                tbl.sLook = sixth->sLook;
                tbl.ePos = sixth->ePos;
                tbl.eLook = sixth->eLook;

                // Resolve the follow object: the source's voice sub-object,
                // falling back to player 1.
                cf::CfObject* player = 0;
                if (second != 0) {
                    int id = second->CObjectParam_getSelfObjectId();
                    if (id != 0) player = findObjectById(id);
                    if (player == 0)
                        player = cf::CfGameManager::getPlayer(1);
                }

                u16 c1 = (u16)CamEvtMapActionToCampaign(sixth->h0A, sixth->h0C);
                u16 c2 = (u16)CamEvtMapActionToCampaign(sixth->h0E, sixth->h10);
                CamEvtBlendSlotVecs(&toutA, second, player, c1,
                              sixth->h0A, &sixth->sPos);
                tbl.sPos = toutA;
                CamEvtBlendSlotVecs(&toutB, second, player, c1,
                              sixth->h0C, &sixth->sLook);
                tbl.sLook = toutB;
                CamEvtBlendSlotVecs(&toutC, second, player, c2,
                              sixth->h0E, &sixth->ePos);
                tbl.ePos = toutC;
                CamEvtBlendSlotVecs(&toutD, second, player, c2,
                              sixth->h10, &sixth->eLook);
                tbl.eLook = toutD;
                result = cfCamEventManagerPtr->setupFollowCam(first, second, &tbl);
            } else {
                result = cfCamEventManagerPtr->buildFollowState(first, second, fifth);
            }
            if (result == 0 && oldState != idx) {
                cfCamEventManagerPtr->slots[idx]->clearFlag(0x8000);
                cfCamEventManagerPtr->slots[0]->setFlag(0x8000, 1);
                idx = 0;
                first = 0;
                cfCamEventManagerPtr->field_0x3C = 0;
            }
        }
    }

    cfCamEventManagerPtr->field_0x3E = (s16)first;
    return cfCamEventManagerPtr->slots[idx];
}

// Advance one frame of a shake-table object. Returns whether the table was
// still "active" at entry. Each element has an id (used as a time point) and
// a waveform type (c: 1 = bell, 2 = bump, 4 = sine, 3 = clamp-sine); the
// table carries a running value that is interpolated between element ids.
// The same code serves the manager's three shake tables (0x7C / 0x1F4 /
// 0x36C) through the shared CfCamEventShake region layout.
int CfCamEventShake::advance(int mode) {
    u8 active = flag_active;
    flag_finish = 0;
    int result = (active != 0) ? 1 : 0;

    // Without an active flag we only proceed if forced and there is data.
    if (!active && (mode == 0 || count <= 0))
        goto done;

    {
    int startedFinished = 0;
    if (0.0f == val) {
        flag_finish = 1;
        startedFinished = 1;
    }

    // Advance the running value by a frame step.
    f32 delta;
    if (CfRes_getScene()) {
        CfRes_getScene();
        delta = gmScene->getFrameDelta();
    } else {
        delta = 1.0f;
    }

    if (flag_active)
        val += delta;

    // Hand off to the next element once its id point is reached.
    int nxt = index + 1;
    if (nxt < count && val >= (f32)elems[nxt].id) {
        flag_finish = 1;
        index = (s16)nxt;
    }

    // Snap to the end value and clear the run when it is exceeded.
    if (val >= end - 0.001f) {
        val = end;
        flag_active = 0;
        if (startedFinished == 0)
            flag_finish = 0;
    }

    // Finished: copy the trailing element's origin into the base anchor.
    // (Retail returns the freshly-computed bool of the reloaded flag here,
    // which is 0 - distinct from the entry `result`. The first element word
    // is loaded with the indexed form, then the pointer is materialised for
    // the remaining two; stores go baseY first, then baseX, then baseZ.)
    u8 act = flag_active;
    if (act == 0) {
        int ret = act != 0;
        base = elems[count - 1].pos;
        return ret;
    }

    // Active run: interpolate between the current element and its neighbors,
    // then shape the result with the waveform selected by the element type.
    // The element pointers are cached up front (retail keeps &elems[cur] /
    // &elems[mid] live across the waveform calls in saved registers).
    int cur = index;
    int prev = (cur == 0) ? 0 : (cur - 1);
    int mid = cur + 1;
    int next = (cur < count - 2) ? (cur + 2) : (cur + 1);
    CfCamEventElem* eCur = &elems[cur];
    CfCamEventElem* eMid = &elems[mid];

    f32 t = 0.0f;
    f32 span = (f32)(s32)(eMid->id - eCur->id);
    if (span > 0.0f)
        t = (val - (f32)eCur->id) / span;

    // Shape the interpolation parameter with the selected waveform. Retail
    // recomputes the element address for the `c` read (mulli/add/lhz) and
    // emits the case dispatch with an explicit default branch to the join.
    u16 kind = elems[cur].c;
    switch (kind) {
    case 1:
        t = 1.0f +
            SinFIdx(40.743664f *
                (ml::halfpi * t - ml::halfpi));
        break;
    case 2:
        t = 0.5f *
            (1.0f +
             SinFIdx(40.743664f *
                 (ml::pi * t - ml::halfpi)));
        break;
    case 4:
        t = SinFIdx(40.743664f *
            (ml::halfpi * t));
        break;
    case 3:
        if (t > 0.5f)
            t = 1.0f - 0.5f *
                SinFIdx(40.743664f *
                    (ml::pi * t));
        else
            t = 0.5f *
                SinFIdx(40.743664f *
                    (ml::pi * t));
        break;
    default:
        break;
    }

    // Fill the base anchor using the selected spline method (the table keeps
    // plain SDK Vec storage; the VecMath helpers take ml::CVec3). The shaped
    // interpolation parameter is passed as the trailing float argument
    // (retail keeps it in f1 across the waveform dispatch).
    if (splineMethod == 1) {
        VecMath_CatmullRom((ml::CVec3*)&base, (ml::CVec3&)elems[prev].pos,
                           (ml::CVec3&)eCur->pos, (ml::CVec3&)eMid->pos,
                           (ml::CVec3&)elems[next].pos, t);
    } else if (splineMethod == 0 || splineMethod == 2) {
        VecMath_LerpVec((ml::CVec3*)&base, (ml::CVec3&)eCur->pos, (ml::CVec3&)eMid->pos, t);
    }
    }

done:
    return result;
}
// Vector-normalize helper; the body is provided by this TU (declared in
// CfCamEvent_1.hpp). Callers pass raw triplet/element storage, so the
// call sites region it through the CVec3 parameter type.

void func_800B24B0(){}

// CfCamEventManager constructor. Clears the field/flag words, walks the two
// 0x178-byte shake units clearing their shared tail fields, then installs
// this as the global cam state, zeroes the 3 slot pointers via memset and
// seeds the camera vectors from CVec3::zero. Finally allocates the 0xC40
// byte slot block (8 elements of 0x188) and stores it at 0x38.
CfCamEventManager::CfCamEventManager() {
    mFxList = 0;
    field_0x3C = 0;
    field_0x3E = 0;
    field_0x40 = 0;
    field_0x47 = 0;
    field_0x48 = 0;
    field_0x4C = 0;
    field_0x50 = 0;
    tab0.flag_active = 0;
    tab0.flag_finish = 0;
    tab0.count = 0;
    tab0.index = 0;
    for (CfCamEventShake* u = shake; u < &shake[2]; u++) {
        u->flag_active = 0;
        u->flag_finish = 0;
        u->count = 0;
        u->index = 0;
    }
    cfCamEventManagerPtr = this;
    memset(slots, 0, sizeof(slots));
    // The implicit CVec3 copy emits retail's GPR word copies (lwzu/lwz + stw)
    // from the zero global. No memcpy or u32 pun view is needed.
    field_0x54 = ml::CVec3::zero;
    field_0x60 = ml::CVec3::zero;
    field_0x6C = ml::CVec3::zero;
    field_0x78 = 4e+01f;
    field_0x42 = 0;
    field_0x44 = 0;
    field_0x46 = 0;
    mFxList = new (CfRes_getAllocHandle()) MenuFxList;
}

// CfCamEventManager destructor. Releases the three effect slots (virtual
// deleting-dtor dispatch), frees the 0x38 slot block, clears the global cam
// state pointer; MWCC emits the `if (this)` guard and the delete-flag tail
// (operator delete(this)) around this body.
CfCamEventManager::~CfCamEventManager() {
    int i = 0;
    cf::CfCam** walk = slots;
    do {
        cf::CfCam* p = *walk;
        if (p) {
            if (p) {
                delete p;
                *walk = 0;
            }
            *walk = 0;
        }
        i++;
        walk++;
    } while (i < 3);
    if (mFxList != 0) {
        operator delete(mFxList);
        mFxList = 0;
    }
    cfCamEventManagerPtr = 0;
}

// Release all three effect slots:
// the pointer. The redundant second pointer test mirrors MWCC's `delete`
// expansion (retail emits three beq against one cmpwi).
void CfCamEventManager::releaseAllSlots() {
    for (int i = 0; i < 3; i++) {
        cf::CfCam* p = slots[i];
        if (p) {
            if (p) {
                delete p;
                slots[i] = 0;
            }
            slots[i] = 0;
        }
    }
}

void CfCamEventManager::releaseMappedSlot(u32 idx) {
    u32 n = classId(idx);
    cf::CfCam* p = slots[n];
    if (p) {
        if (p) {
            delete p;
            slots[n] = 0;
        }
        slots[n] = 0;
    }
}

cf::CfCam* CfCamEventManager::getSlot(u32 idx) {
    return slots[idx];
}

// Categorise an environment/prompt id (r4) into a 0/1/2 bucket. The
// manager pointer in r3 is unused by this helper. The declaration in
// CfCamEvent_1.hpp keeps the call reloc name unmangled (retail symbol
// CamEvtClassId).
// Shared `result` served by goto tails keeps li r3,0 live before the first
// cmpli; each tail assigns result and returns through the shared done label
// (tail-duplicated to li r3,N; bclr blocks). The == 11 id must be a switch
// case (an if emits the branchless subfic/nor/srawi/rlwinm idiom), and set2b
// falls through done so MWCC emits no trailing bclr block.
// Retail calls these outlined from CamEvtCreateSlotObj; their bodies stay
// out of line (cf. CfGameManager).
int CfCamEventManager::classId(int idx) {
    int result = 0;
    if ((u32)(idx - 0x10) <= 27) goto set1;
    if ((u32)(idx - 8) <= 2) goto set2;
    if ((u32)idx <= 1) goto set0;
    switch (idx) {
    case 11: goto set2b;
    default: goto done;
    }
set0:
    result = 0; goto done;
set1:
    result = 1; goto done;
set2:
    result = 2; goto done;
set2b:
    result = 2;
done:
    return result;
}

// True when the global cam state exists and is in a "busy" frame range.
int CamEvtBusyChk() {
    CfCamEventManager* g = cfCamEventManagerPtr;
    if (g == nullptr) return 0;
    s16 v = g->field_0x3E;
    int result = 0;
    if ((0x10 <= v) && (v <= 0x2b)) {
        result = 1;
    }
    return result;
}

// True when the global cam state exists and is in the "intro" frame range.
int CamEvtIsIntro() {
    CfCamEventManager* g = cfCamEventManagerPtr;
    if (g == nullptr) return 0;
    s16 v = g->field_0x3E;
    int result = 0;
    if ((0 <= v) && (v <= 1)) {
        result = 1;
    }
    return result;
}

// Copy the scene camera's previous position/rotation, look-at target and FOV
// (0x10C/0x118/0x138/0x1E0) from the source camera into the manager's 0x54..0x78
// range. Temporaries reproduce retail's load-ascending / store-descending
// schedule (load pair, store high first, then the single).
void CfCamEventManager::copyFrom(CScnItemCamera* src) {
    if (src == 0) return;
    // Retail copies the triplets as raw GPR words (lwz/stw pairs), not
    // per-float lfs/stfs - use u32 word regions on both sides.
    // Paired word temps reproduce retail's lwz-pair/stw-pair GPR copy shape.
    // MATCHED (FULL_MATCH us-80076010): declare hi-then-lo for colors
    // (hi->r0, lo->r5) but ASSIGN lo first - MWCC schedules loads by
    // assignment order while colors follow declaration order.
    u32 hi;
    u32 lo;
    lo = ((u32*)&src->mTransform.mPrevPos)[0];
    hi = ((u32*)&src->mTransform.mPrevPos)[1];
    ((CamEventVecWords*)&field_0x54)->w[1] = hi;
    ((CamEventVecWords*)&field_0x54)->w[0] = lo;
    ((CamEventVecWords*)&field_0x54)->w[2] = ((u32*)&src->mTransform.mPrevPos)[2];
    lo = ((u32*)&src->mTarget)[0];
    hi = ((u32*)&src->mTarget)[1];
    ((CamEventVecWords*)&field_0x60)->w[1] = hi;
    ((CamEventVecWords*)&field_0x60)->w[0] = lo;
    ((CamEventVecWords*)&field_0x60)->w[2] = ((u32*)&src->mTarget)[2];
    lo = ((u32*)&src->mTransform.mPrevRot)[0];
    hi = ((u32*)&src->mTransform.mPrevRot)[1];
    ((CamEventVecWords*)&field_0x6C)->w[1] = hi;
    ((CamEventVecWords*)&field_0x6C)->w[0] = lo;
    ((CamEventVecWords*)&field_0x6C)->w[2] = ((u32*)&src->mTransform.mPrevRot)[2];
    field_0x78 = src->mFovY;
}

// Camera aim/position computation. Fills `out` (the camera aim point) from
// the source's body accessor, optionally applying a vertical snap toward the
// anchor accessor, then clamps/follows against the voice's current vector.
// Body/anchor coordinates are staged through locals so MWCC emits the
// retail stfs-to-stack + GPR block-copy schedule; the follow-snap block is
// textually duplicated because retail emits two identical copies.
void CamEvtCalcAimPoint(ml::CVec3* out, cf::CfObject* src) {
    nw4r::math::MTX34* body;
    nw4r::math::MTX34* anchor;

    if (src == nullptr)
        goto zero_init;

    body = src->CfObject_getPosSample(100);
    anchor = src->CfObject_getSubPosWord();

    // Two independent ifs (no shared diamond join): keeps retail's
    // duplicated follow-snap block from being tail-merged.
    if (body != nullptr) {
        // Named float temps pin the register allocation to retail's
        // right-to-left schedule (z -> f0, y -> f1, x -> f2). All vector
        // staging is member-wise on POD regions: ml::CVec3 methods emit
        // out-of-line __ct__/set/__as__ calls that retail inlined.
        ml::CVec3 pos;
        pos.x = body->_03;
        pos.y = body->_13;
        pos.z = body->_23;
        *out = pos;

        if (anchor != nullptr && (src->unk64 & 4) &&
            src->mTarget70 == Tok_Pack20(5, 4, 1)) {
            ml::CVec3 av;
            f32 az = anchor->_23;
            f32 ay = anchor->_13;
            f32 ax = anchor->_03;
            av.x = ax;
            av.y = ay;
            av.z = az;
            f32 d = av.y - src->CfObject_getPosVector()->y;
            if (d > 0.0f)
                out->y += d;
        }

        ml::CVec3* vo = src->CfObject_getPosVector();
        if (out->y > vo->y) {
            if (src->unk64 & 2) {
                out->y -= 0.25f;
            } else {
                f32 rel = out->y - vo->y;
                if (rel >= 1.5f)
                    out->y = 0.8f * rel + vo->y;
                else
                    out->y = out->y - 0.25f;
            }
        } else {
            // Below the follow line: snap to it plus the follow offset.
            *out = *vo;
            out->y += 1.5f;
        }
    } else {
        // No body: snap straight to the voice vector plus follow offset.
        ml::CVec3* vo = src->CfObject_getPosVector();
        *out = *vo;
        out->y += 1.5f;
    }
    return;

zero_init:
    *out = ml::CVec3::zero;
}

// Camera depth/pose solver for the event cam. Computes a blended aim point
// from one or two camera sources:
//  - c1==4 short-circuits to raw vector copies;
//  - otherwise both sources are run through CamEvtCalcAimPoint, summed and scaled
//    by a yaw term derived from Atan2FIdx of the two voices' position delta
//    (or re-queried per-source when the sources differ / match c1/c2 pairs);
//  - the global cam-table flag word (0x4C) then shapes two working copies of
//    the v1/v2 vectors (dead-end stack temps in retail);
//  - finally out1/out2 are produced by cfCam_applyBasis blends selected by
//    c1/c2, with demo-mode y-corrections applied at the tail.
void CamEvtSolveAimPair(ml::CVec3* out1, ml::CVec3* out2, cf::CfObjectActor* a, cf::CfObjectActor* b,
                   ml::CVec3* v1, ml::CVec3* v2, u16 c1, u16 c2, u8 s0, u8 s1) {
    f32 scale = a->CfObject_getMoveHeadAngle();
    if (c1 == 4) {
        *out1 = *v1;
        *out2 = *v2;
        return;
    }

    // Blended aim accumulator; CamEvtCalcAimPoint fills it from source a.
    ml::CVec3 aimA; // retail stack slot 0x1E8
    CamEvtCalcAimPoint(&aimA, a);

    ml::CVec3 anchB; // b's follow limits snapshot (retail 0x1F4)
    if (b != 0) {
        ml::CVec3 aimB; // retail stack slot 0x194
        CamEvtCalcAimPoint(&aimB, b);

        // Sum the two aims, then scale by the constant yaw factor.
        ml::CVec3 sum; // retail stack slot 0x110
        sum.x = aimB.x + aimA.x;
        sum.y = aimB.y + aimA.y;
        sum.z = aimB.z + aimA.z;
        ml::CVec3 sc; // retail stack slot 0x104
        sc.x = sum.x * 0.024543693f;
        sc.y = sum.y * 0.024543693f;
        sc.z = sum.z * 0.024543693f;
        aimA.x = sc.x;
        aimA.y = sc.y;
        aimA.z = sc.z;

        ml::CVec3* va = a->CfObject_getPosVector();
        ml::CVec3* vb = b->CfObject_getPosVector();
        ml::CVec3 diff; // retail stack slot 0xF8
        diff.x = vb->x - va->x;
        diff.y = vb->y - va->y;
        diff.z = vb->z - va->z;
        scale = 0.024543693f * Atan2FIdx(diff.x, diff.z);

        if (a != b) scale = a->CfObject_getMoveHeadAngle();
        if (c1 == 1 && c2 == 1) {
            scale = a->CfObject_getMoveHeadAngle();
        } else if (c1 == 2 && c2 == 2) {
            scale = b->CfObject_getMoveHeadAngle();
        }

        anchB.x = static_cast<cf::CfObjectMove*>(b)->mColi.mExtent.x;
        anchB.y = static_cast<cf::CfObjectMove*>(b)->mColi.mExtent.y;
        anchB.z = static_cast<cf::CfObjectMove*>(b)->mColi.mExtent.z;
    }

    // Working copies of both input vectors; s1 mirrors x of the second.
    ml::CVec3 p1; // retail stack slot 0x1D0
    p1.x = v1->x; p1.y = v1->y; p1.z = v1->z;
    ml::CVec3 p2; // retail stack slot 0x1C4
    p2.x = v2->x; p2.y = v2->y; p2.z = v2->z;
    if (s1 != 0) p1.x = -p1.x;

    // Flag-driven shaping of the working vectors (dead-end temps in retail,
    // kept as explicit locals so the flag reads/writes stay observable).
    if (c1 == 1) {
        CfCamEventManager* g = cfCamEventManagerPtr;
        u32 flags = g->field_0x4C;
        ml::CVec3 w;
        w.x = p1.x; w.y = p1.y; w.z = p1.z;
        if (flags & 3) {
            f32 lim = static_cast<cf::CfObjectMove*>(a)->mColi.mExtent.x;
            if (__fabs(w.x) < lim) {
                if (w.x >= 0.0f) w.x += lim;
                else w.x -= lim;
            }
        }
        flags = g->field_0x4C;
        if (flags & 5) w.y = 0.0f;
        if (flags & 8) w.y -= 0.3f * static_cast<cf::CfObjectMove*>(a)->mColi.mExtent.y;
    } else if (c2 == 1) {
        CfCamEventManager* g = cfCamEventManagerPtr;
        u32 flags = g->field_0x4C;
        ml::CVec3 w;
        w.x = p2.x; w.y = p2.y; w.z = p2.z;
        if (flags & 3) {
            f32 lim = static_cast<cf::CfObjectMove*>(a)->mColi.mExtent.x;
            if (__fabs(w.x) < lim) {
                if (w.x >= 0.0f) w.x += lim;
                else w.x -= lim;
            }
        }
        flags = g->field_0x4C;
        if (flags & 5) w.y = 0.0f;
        if (flags & 8) w.y -= 0.3f * static_cast<cf::CfObjectMove*>(a)->mColi.mExtent.y;
    } else if (c1 == 2) {
        CfCamEventManager* g = cfCamEventManagerPtr;
        u32 flags = g->field_0x4C;
        ml::CVec3 w;
        w.x = p1.x; w.y = p1.y; w.z = p1.z;
        if (flags & 3) {
            f32 lim = anchB.x;
            if (__fabs(w.x) < lim) {
                if (w.x >= 0.0f) w.x += lim;
                else w.x -= lim;
            }
        }
        flags = g->field_0x4C;
        if (flags & 5) w.y = 0.0f;
        if (flags & 8) w.y -= 0.3f * anchB.y;
    } else if (c2 == 2) {
        CfCamEventManager* g = cfCamEventManagerPtr;
        u32 flags = g->field_0x4C;
        ml::CVec3 w;
        w.x = p2.x; w.y = p2.y; w.z = p2.z;
        if (flags & 3) {
            f32 lim = anchB.x;
            if (__fabs(w.x) < lim) {
                if (w.x >= 0.0f) w.x += lim;
                else w.x -= lim;
            }
        }
        flags = g->field_0x4C;
        if (flags & 5) w.y = 0.0f;
        if (flags & 8) w.y -= 0.3f * anchB.y;
    }

    // Build out1 from c1.
    if (c1 == 1 || c1 == 2) {
        cf::CfObjectActor* src = (c1 == 1) ? a : b;
        ml::CVec3 in;  // retail 0xE0 / 0xC8
        ml::CVec3 res; // retail 0xEC / 0xD4
        if (src != 0) {
            CamEvtCalcAimPoint(&in, src);
            cfCam_applyBasis(&res, &in, &p1, scale);
        } else {
            res.x = p1.x; res.y = p1.y; res.z = p1.z;
        }
        *out1 = res;
    } else if (c1 == 3) {
        ml::CVec3 res; // retail 0x140
        cfCam_applyBasis(&res, &aimA, &p1, scale);
        *out1 = res;
    }

    // Build out2 from c2.
    if (c2 == 1 || c2 == 2) {
        cf::CfObjectActor* src = (c2 == 1) ? a : b;
        ml::CVec3 in;  // retail 0xB0 / 0x98
        ml::CVec3 res; // retail 0xBC / 0xA4
        if (src != 0) {
            CamEvtCalcAimPoint(&in, src);
            cfCam_applyBasis(&res, &in, &p2, scale);
        } else {
            res.x = p2.x; res.y = p2.y; res.z = p2.z;
        }
        *out2 = res;
    } else if (c2 == 3) {
        ml::CVec3 res; // retail 0x11C
        cfCam_applyBasis(&res, &aimA, &p2, scale);
        *out2 = res;
    }

    // s0 forces the second output's pitch onto the first.
    if (s0 != 0) out2->y = out1->y;

    // Demo-mode pitch correction between the two voices' current positions.
    if (c1 == 1 && c2 == 1 && Selector_GetInstance() != 0) {
        cf::CfObject* handle = findObjectById((int)Selector_GetInstance()->mPrimary.mResult);
        if (handle != 0) {
            f32 ya = a->CfObject_getPosVector()->y;
            ml::CVec3* vb = handle->CfObject_getPosVector();
            if (vb->y - ya >= 1.0f) {
                if (((CamGroundQueryFn)ScnRes_VertRayForward_E398)(  // DEBT(callcast): C symbol; retail callers use several incompatible arities / GPR-vs-FPR arg views
                        (float*)out2, 0x4044a05, 0, 0,
                        1.5f, 0.0f)) {
                    ml::CVec3 t; // retail 0x1B8
                    ((CamGroundRecordFn)ScnRes_CopyEntryHead)((float*)&t, 0);  // DEBT(callcast): C symbol; retail caller passes a stale second GPR argument
                    out2->y = t.y + 1.0f;
                } else {
                    out2->y = out2->y + 1.0f;
                }
            }
        }
    }
    if (ScnRes_SegQueryForward_E348(out2, out1, 0x44a03, 0, 0)) {
        out1->y = out1->y + 1.0f;
    }
}


// Fill a table-element pair from the two aim vectors. When the demo flag
// (global cam table h00) is set, dst1 receives the raw `o2` words and dst2
// receives the yaw/pitch pair derived from the (o1 - o2) difference, with
// the difference magnitude snapped to 1.0 when all components are below the
// epsilon threshold. Otherwise both targets are plain word copies. Fully
// inlined at every call site (retail emits four copies of this body).
static inline void camEventAnglePair(ml::CVec3* o1, ml::CVec3* o2,
                                     CfCamEventElem* dst1, CfCamEventElem* dst2) {
    if (cfCamEventDataTable.h00 != 0) {
        ml::CVec3 d;
        d.x = o1->x - o2->x;
        d.y = o1->y - o2->y;
        d.z = o1->z - o2->z;
        // Word-copy the aim point into the table element.
        CamEventVecWords* srcW = (CamEventVecWords*)o2;
        CamEventVecWords* dstW = (CamEventVecWords*)dst1;
        u32 wy = srcW->w[1];
        u32 wx = srcW->w[0];
        dstW->w[0] = wx;
        dstW->w[1] = wy;
        dstW->w[2] = srcW->w[2];
        f32 len = (f32)sqrt((f64)(d.x * d.x + d.z * d.z));
        dst2->pos.x = 0.024543693f * Atan2FIdx(d.y, len);
        dst2->pos.y = 0.024543693f * Atan2FIdx(d.z, d.x);
        dst2->pos.z = 0.0f;
        VecMath_WrapAnglesPi((ml::CVec3*)dst2);
        // Second stack copy of the difference: PSVECMag takes its address,
        // so the epsilon checks below read back through memory.
        ml::CVec3 dm;
        dm.x = d.x;
        dm.y = d.y;
        dm.z = d.z;
        f32 mag;
        if ((f32)__fabs((f64)dm.x) <= ml::epsilon &&
            (f32)__fabs((f64)dm.y) <= ml::epsilon &&
            (f32)__fabs((f64)dm.z) <= ml::epsilon)
            mag = 0.0f;
        else
            mag = PSVECMag(dm);
        dst2->pos.z = mag;
    } else {
        dst1->pos.x = o1->x;
        dst1->pos.y = o1->y;
        dst1->pos.z = o1->z;
        dst2->pos.x = o2->x;
        dst2->pos.y = o2->y;
        dst2->pos.z = o2->z;
    }
}

// Per-frame camera-event advance. Snapshot the global cam table's four aim
// vectors, scan tab0 for the first element whose marker word is set, then
// run the shared pose solver over the matching cam pair and reshape the
// table elements into aim angles. Returns 1 when active.
int CfCamEventManager::advanceEvent() {
    if ((field_0x48 & 0x9) == 0) return 1;

    ml::CVec3 v[4];
    v[0].set(cfCamEventDataTable.sPos.x, cfCamEventDataTable.sPos.y, cfCamEventDataTable.sPos.z);
    v[1].set(cfCamEventDataTable.sLook.x, cfCamEventDataTable.sLook.y, cfCamEventDataTable.sLook.z);
    v[2].set(cfCamEventDataTable.ePos.x, cfCamEventDataTable.ePos.y, cfCamEventDataTable.ePos.z);
    v[3].set(cfCamEventDataTable.eLook.x, cfCamEventDataTable.eLook.y, cfCamEventDataTable.eLook.z);
    u16 h0A = cfCamEventDataTable.h0A;
    u16 h0C = cfCamEventDataTable.h0C;
    u16 h0E = cfCamEventDataTable.h0E;
    u16 h10 = cfCamEventDataTable.h10;

    // Scan for the first tab0 element with a nonzero marker word.
    int idx = 0;
    for (int i = 0; i < tab0.count; i++) {
        if (tab0.elems[i].d != 0) break;
        idx++;
    }

    cf::CfObject* hA = findObjectById(mVoiceObjId);
    cf::CfObject* hB = findObjectById(mFollowObjId);
    cf::CfObjectActor* sa = MapFx_ResolveOwner(hA);
    cf::CfObjectActor* sb = MapFx_ResolveOwner(hB);
    if (hA == 0 || hB == 0) return 0;

    ml::CVec3 o1, o2;
    if (idx == tab0.count) {
        // No marked element: rework the last one.
        idx--;
        if (idx < 0) return 1;
        CamEvtSolveAimPair(&o1, &o2, sa, sb, &v[2], &v[3],
                      h0E, h10,
                      (u8)((field_0x48 & 2) != 0),
                      (u8)((field_0x48 & 0x10000) != 0));
        camEventAnglePair(&o1, &o2, &tab0.elems[idx],
                          &shake[0].elems[idx]);
        return 1;
    }

    if (field_0x48 & 0x1) {
        CamEvtSolveAimPair(&o1, &o2, sa, sb, &v[0], &v[1],
                      h0A, h0C,
                      (u8)((field_0x48 & 2) != 0),
                      (u8)((field_0x48 & 0x10000) != 0));
        camEventAnglePair(&o1, &o2, &tab0.elems[idx],
                          &shake[0].elems[idx]);
        idx++;
    }
    CamEvtSolveAimPair(&o1, &o2, sa, sb, &v[2], &v[3],
                  h0E, h10,
                  (u8)((field_0x48 & 2) != 0),
                  (u8)((field_0x48 & 0x10000) != 0));
    camEventAnglePair(&o1, &o2, &tab0.elems[idx],
                      &shake[0].elems[idx]);
    idx++;
    if (field_0x48 & 0x40) {
        cf::CfCam* s0 = slots[0];
        ml::CVec3* va = s0->getFollowPos();
        ml::CVec3* vb = s0->getTargetPos();
        camEventAnglePair(vb, va, &tab0.elems[idx],
                          &shake[0].elems[idx]);
    }

    // Shake the follow elements toward their predecessors when the demo
    // flag is up and the unit's own flag is armed.
    if (cfCamEventDataTable.h00 != 0 && shake[0].flag_demo != 0) {
        s16 count = shake[0].count;
        CfCamEventElem* e = shake[0].elems + 1;
        for (int i = 1; i < count; i++, e++) {
            f32 cur = e->pos.y;
            f32 prev = (e - 1)->pos.y;
            f32 d = cur - prev;
            if ((f32)__fabs((f64)d) >= ml::pi) {
                if (d > 0.0f)
                    e->pos.y = cur - ml::tau;
                else
                    e->pos.y = cur + ml::tau;
            }
        }
    }
    return 1;
}


// Bitmask capability check: returns 1 iff 'flags' grants the given capability.
// extern "C": retail symbol is the bare name.
int CamEvtCheckCapability(int type_, int state, int flags) {
    if (flags == 0) return 1;
    if ((flags & 1) && type_ == 0 && state != 0) return 1;
    if ((flags & 2) && type_ == 0 && state == 0) return 1;
    if ((flags & 4) && (type_ & 1)) return 1;
    if ((flags & 8) && (type_ & 2)) return 1;
    if ((flags & 16) && (type_ & 3)) return 1;
    if ((flags & 32) && (type_ == 4 || (type_ == 6 || type_ == 7))) return 1;
    if ((flags & 64) && type_ == 5) return 1;
    return 0;
}

// Returns 1 when 'flags' bit n pairs with 'type_' == n+1.
// extern "C": retail symbol is the bare name.
int CamEvtMatchTypeFlag(int type_, int flags) {
    if (flags == 0) return 1;
    if ((flags & 1) && type_ == 1) return 1;
    if ((flags & 2) && type_ == 2) return 1;
    if ((flags & 4) && type_ == 3) return 1;
    if ((flags & 8) && type_ == 4) return 1;
    if ((flags & 16) && type_ == 5) return 1;
    if ((flags & 32) && type_ == 6) return 1;
    return 0;
}

// Weighted-random row picker over the current bdat table (type_ 0x2b forces
// an early 0). Reads the cam source's body state (or defaults when the source
// equals `other`), scans table rows whose type column matches type_, checks
// two capability masks, then walks the runtime-named columns 1..4 subtracting
// each column's byte weight from a rand(100) draw until one is hit. Stores the
// winning row and column byte into *outRow / *outCol and returns 1.
// The manager (r3) is unused.
int CfCamEventManager::pickWeightedRow(int type_, cf::CfObjectActor* src, cf::CfObjectActor* other,
                  u32* outRow, u32* outCol) {
    char* buf2;                             // inner-loop column buffer
    char* digitBuf;                         // runtime-built weight-column name
    void* g;
    int state;
    u16 typeB;
    u32 typeA;
    int rowEnd;
    int row;
    u8 c0, c1, c2, w, w2;                   // per-row column bytes

    Bdat_GetTable_AA34();
    g = cf::CfBdat::spBtlCamListFileData;
    *outRow = 0;
    *outCol = 0;
    if (type_ == 0x2b) return 0;

    cf::CAttackParam* arts = src->CActorParam_getBattleStats()->unk50;
    state = 1;
    typeB = 0;
    typeA = 2;
    if (src != other) {
        if (arts == 0) return 0;
        state = arts->unk60 <= 4.0f;
        typeB = arts->unk5E;
        typeA = other->unk15E4;
    }

    row = (int)Bdat_GetRowBase_B41C(g);
    rowEnd = row + (int)Bdat_GetMaxRow_B1EC(g);
    buf2 = (char*)sCfCamEventCamName1;
    digitBuf = cfCamEventSdaFloat;
    for (; row < rowEnd; row++) {
        c0 = BdatValue::toU8(getBdatStringColumnValue(g, "camType", row));
        if (type_ != c0) continue;
        c1 = BdatValue::toU8(getBdatStringColumnValue(g, "enemy_size", row));
        if (CamEvtMatchTypeFlag((int)typeA, c1) == 0) continue;
        c2 = BdatValue::toU8(getBdatStringColumnValue(g, "range", row));
        if (CamEvtCheckCapability((int)typeB, state, c2) == 0) continue;

        u32 rem = (u32)ml::math::mtRand(100);
        for (int i = 1; i <= 4; i++) {
            u8 digit = (u8)(i + 0x30);
            digitBuf[4] = digit;
            buf2[8] = digit;
            w = BdatValue::toU8(getBdatStringColumnValue(g, (const char*)cfCamEventSdaFloat, row));
            if (rem < w) {
                w2 = BdatValue::toU8(getBdatStringColumnValue(g, buf2, row));
                *outCol = w2;
                *outRow = row;
                return 1;
            }
            rem -= w;
        }
    }
    return 0;
}

cf::CActorParam_UnkStruct1* cf::CActorParam::CActorParam_getBattleStats() {
    return &this->unk2A84[this->unk3354];
}

// Set up the follow-cam state for one frame. Resolves the source object's
// voice and follow target, copies the cam table into the global, resets the
// manager's shake groups, and feeds the two aim pairs into the shared pose
// solver (CamEvtSolveAimPair / CamEvtPushCamEntry). The shake-table tail duplicates
// CamEvtStepShk's busy/flag logic. Returns 1 on success.
// Retail calls it outlined from CamEvtCreateSlotObj.
int CfCamEventManager::setupFollowCam(int unk34, cf::CfObject* srcArg, CfCamDataTable* cam) {
    cf::CfObjectActor* src = MapFx_ResolveOwner(srcArg);
    u32 field_0x3F10 = src->field_0x74;
    u32 p31 = src->CActorParam_getBattleStats()->unk4;
    // Pointer selects written init + conditional overwrite so MWCC emits
    // retail's mr/beq/addi shape instead of a branch-around ternary.
    cf::CfObject* followObj = src;
    if (p31 == 0) {
        followObj = func_800BBC0C(findObjectById((int)field_0x3F10));
    }
    cf::CfObject* srcSel = src;
    cf::CfObjectActor* srcVoice = MapFx_ResolveOwner(srcSel);
    cf::CfObjectActor* otherVoice = MapFx_ResolveOwner(followObj);

    // "Band" check: any of the four cam halfwords selects waveform 2/3.
    // Single short-circuit chain so MWCC lays out the beq-to-block /
    // fall-through / final-bgt-past-body shape retail uses.
    if (cam->h0A == 2 || cam->h0A == 3 ||
        cam->h0C == 2 || cam->h0C == 3 ||
        cam->h0E == 2 || cam->h0E == 3 ||
        (u16)(cam->h10 - 2) <= 1) {
        if (p31 == 0) {
        int v = src->CObjectParam_getSelfObjectId();
        followObj = func_800BBC0C(findObjectById(v));
        if (unk34 == 0x2B) {
            cf::CfObjectMove* p0 = cf::CfGameManager::getPlayer(0);
            if (p0 == 0) {
                followObj = 0;
            } else {
                followObj = 0;
                int q = p0->CObjectParam_getSelfObjectId();
                if (q != 0) followObj = func_800BBC0C(findObjectById(q));
                if (followObj == 0) followObj = cf::CfGameManager::getPlayer(1);
            }
            mFollowTarget = followObj;
        }
        if (followObj == 0) return 0;
        otherVoice = MapFx_ResolveOwner(followObj);
        }
    }

    // Copy the cam table into the global (pair loads / store-descend).
    cfCamEventDataTable.h00 = cam->h00;
    cfCamEventDataTable.h02 = cam->h02;
    cfCamEventDataTable.h04 = cam->h04;
    cfCamEventDataTable.h06 = cam->h06;
    cfCamEventDataTable.h08 = cam->h08;
    cfCamEventDataTable.h0A = cam->h0A;
    cfCamEventDataTable.h0C = cam->h0C;
    cfCamEventDataTable.h0E = cam->h0E;
    cfCamEventDataTable.h10 = cam->h10;
    cfCamEventDataTable.mStartFov = cam->mStartFov;
    cfCamEventDataTable.mEndFov = cam->mEndFov;
    cfCamEventDataTable.sPos = cam->sPos;
    cfCamEventDataTable.sLook = cam->sLook;
    cfCamEventDataTable.ePos = cam->ePos;
    cfCamEventDataTable.eLook = cam->eLook;

    cf::CfObject* voice = src;
    if (src != 0) voice = static_cast<cf::CfObjectMove*>(src);

    // Reset the manager's three shake groups (id 1, default speeds).
    {
        u32 flags = field_0x50 & 0xFFFEFFFFu;
        field_0x40 = 0;
        field_0x50 = flags;
        tab0.splineMethod = 1;
        tab0.count = 0;
        tab0.index = 0;
        tab0.field_0x16C = 0.5f;
        tab0.val = 0.0f;
        tab0.end = 0.0f;
        tab0.flag_active = 0;
        tab0.flag_finish = 0;
        shake[0].splineMethod = 1;
        shake[0].count = 0;
        shake[0].index = 0;
        shake[0].field_0x16C = 0.5f;
        shake[0].val = 0.0f;
        shake[0].end = 0.0f;
        shake[0].flag_active = 0;
        shake[0].flag_finish = 0;
        shake[1].splineMethod = 1;
        shake[1].count = 0;
        shake[1].index = 0;
        shake[1].field_0x16C = 0.5f;
        shake[1].val = 0.0f;
        shake[1].end = 0.0f;
        shake[1].flag_active = 0;
        shake[1].flag_finish = 0;
        field_0x3E = (s16)unk34;
    }

    // Seed the aim vectors from the source voice (or clear them).
    if (voice != 0) {
        mVoiceObj = voice;
        mVoiceObjId = voice->field_0x74;
        ml::CVec3 tmp;
        CamEvtCalcAimPoint(&tmp, voice);
        mVoiceAim = tmp;
    } else {
        mVoiceObj = 0;
        mVoiceObjId = 0;
    }
    if (followObj != 0) {
        mFollowObj = followObj;
        mFollowObjId = followObj->field_0x74;
        ml::CVec3 tmp;
        CamEvtCalcAimPoint(&tmp, followObj);
        mFollowAim = tmp;
    } else {
        mFollowObj = 0;
        mFollowObjId = 0;
    }

    // Push the follow state into the manager's follow-cam object.
    cf::CfCam* obj4 = slots[1];
    mFollowTarget = followObj;
    obj4->setType(unk34);
    obj4->setTarget(voice);

    field_0x48 = cam->h02;
    field_0x4C = cam->h04;
    CScnItemCamera* blk = slots[0]->mCamera;
    ml::CVec3* va = followObj->CfObject_getPosVector();
    ml::CVec3* vb = src->CfObject_getPosVector();
    if (VecMath_IsTurnLeftXZ(blk->mTransform.mPrevPos, *vb, *va) != 0 &&
        (field_0x48 & 0x10) == 0) {
        field_0x48 |= 0x10000;
    }

    // Dispatch on the state word bits: 0x4 selects the manager's own aim
    // vectors, 0x20 copies the slot's four vectors into a local block.
    int stateArg = 0;
    if (field_0x48 & 0x4) {
        dispatchState(0, 1, (CamEventVecSrc*)&field_0x54, 0);
        stateArg = 0x1E;
    } else if (field_0x48 & 0x20) {
        CamEventVecSrc tmp;
        if (slots[0] != 0) {
            cf::CfCam* s = slots[0];
            tmp.v0 = *s->getTargetPos();
            tmp.v1 = *s->getFollowPos();
            tmp.v2 = *s->getDir();
            tmp.f_24 = s->getFov();
        }
        dispatchState(0, 1, &tmp, 0);
        stateArg = 0x1E;
    }

    ml::CVec3 o1, o2;
    if ((field_0x48 & 0x4) == 0) {
        CamEvtSolveAimPair(&o1, &o2, srcVoice,
                      otherVoice,
                      &cam->sPos, &cam->sLook,
                      cam->h0A, cam->h0C,
                      (u8)((field_0x48 >> 1) & 1),
                      (u8)((field_0x48 >> 16) & 1));
        pushCamEntry(stateArg, &o1, &o2, cam->h08,
                      0, cam->mStartFov);
        stateArg += cam->h06;
    }
    CamEvtSolveAimPair(&o1, &o2, srcVoice,
                  otherVoice,
                  &cam->ePos, &cam->eLook,
                  cam->h0E, cam->h10,
                  (u8)((field_0x48 >> 1) & 1),
                  (u8)((field_0x48 >> 16) & 1));
    pushCamEntry((u16)stateArg, &o1, &o2, 0, 0,
                  cam->mEndFov);
    pushCamEntry((u16)stateArg, &o1, &o2, 4, 0,
                  cam->mEndFov);
    if (field_0x48 & 0x40) {
        CamEventVecSrc tmp2;
        if (slots[0] != 0) {
            cf::CfCam* s = slots[0];
            tmp2.v0 = *s->getTargetPos();
            tmp2.v1 = *s->getFollowPos();
            tmp2.v2 = *s->getDir();
            tmp2.f_24 = s->getFov();
        }
        dispatchState((u16)(stateArg + 0x1E), 0, &tmp2, 0);
    }

    // Shake tail (same busy/flag logic as CamEvtStepShk).
    tab0.flag_active = 1;
    tab0.flag_demo = 0;

    int busy = 0;
    if (cfCamEventManagerPtr != 0) {
        s16 g = cfCamEventManagerPtr->field_0x3E;
        if (g >= 0x10 && g <= 0x2b) busy = 1;
    }

    if (busy) {
        shake[0].flag_active = 1;
        u16 demo = cfCamEventDataTable.h00;
        u8 on = (demo != 0);
        shake[0].flag_demo = on;
        if (on) {
            int i = 1;
            CfCamEventElem* e = shake[0].elems + 1;
            for (; i < shake[0].count; i++, e++) {
                f32 cur = e->pos.y;
                f32 prev = (e - 1)->pos.y;
                f32 d = cur - prev;
                if ((f32)__fabs((f64)d) >= ml::pi) {
                    if (d > 0.0f)
                        e->pos.y = cur - ml::tau;
                    else
                        e->pos.y = cur + ml::tau;
                }
            }
        }
    } else {
        if (field_0x47) {
            shake[0].flag_active = 1;
            shake[0].flag_demo = 0;
        } else {
            shake[0].flag_active = 1;
            shake[0].flag_demo = 1;
            int i = 1;
            CfCamEventElem* e = shake[0].elems + 1;
            for (; i < shake[0].count; i++, e++) {
                f32 cur = e->pos.y;
                f32 prev = (e - 1)->pos.y;
                f32 d = cur - prev;
                if ((f32)__fabs((f64)d) >= ml::pi) {
                    if (d > 0.0f)
                        e->pos.y = cur - ml::tau;
                    else
                        e->pos.y = cur + ml::tau;
                }
            }
        }
    }

    if (field_0x50 & 0x10000) {
        shake[1].flag_active = 0;
    } else {
        shake[1].flag_active = 1;
        shake[1].flag_demo = 0;
    }
    return 1;
}

// Union temp reproducing MWCC's 0x4330-magic int->double conversion slots.
// Hand-built (like CItemBoxGrid's converters) so the conversion magics stay in
// the TU's own sdata2 pool instead of anonymous @-labels; retail alternates
// two of these slots per conversion site.
union CamConvTmp {
    u32 w[2];
    f64 d;
};

// Bit-cast for word-copied vector components: lets base-anchor stores go
// through the same GPR words the element fill loaded (retail never does
// float round-trips here).
union CamWordBits {
    u32 w;
    f32 f;
};

// Build the cam-event follow state from a bdat row: resolve the source's
// follow target, pick a table row (or take the caller override), fill a
// local CfCamDataTable from the row's byte/angle columns, run the shared
// pose setup (CamEvtSetupFollowCam), then patch the cam-table entry selected by
// the row's speed columns. Returns 1 on success.
// Retail calls it outlined from CamEvtCreateSlotObj.
int CfCamEventManager::buildFollowState(int unk34, cf::CfObject* srcArg, u32 rowOverride) {
    // Declared low-to-high in retail's stack map: MWCC gives the first
    //-declared local the lowest address.
    u32 colTmp;       // 0x44 - picker's 5th arg, unused afterwards
    u32 row;          // 0x40 - filled via the picker's 6th arg / override
    CfCamDataTable tbl;
    CamConvTmp convA;
    CamConvTmp convB;
    void* bdat;


    cf::CfObjectActor* src = MapFx_ResolveOwner(srcArg);
    u32 field3F10 = src->field_0x74;
    u32 follow = src->CActorParam_getBattleStats()->unk4;
    if (follow == 0)
        follow = field3F10;
    cf::CfObjectMove* other = func_800BBC0C(findObjectById((int)follow));
    if (other == 0)
        return 0;

    cf::CfObject* voice = src;
    cf::CfObjectActor* voiceSrc = MapFx_ResolveOwner(voice);
    cf::CfObjectActor* otherArg = MapFx_ResolveOwner(other);

    // NOTE: retail reads the winning row back from the SIXTH argument slot,
    // so the row target goes last here (the fifth is never read again).
    int hit = pickWeightedRow(unk34, voiceSrc, otherArg, &colTmp, &row);
    if (rowOverride != 0) {
        row = rowOverride;
    } else if (hit == 0 || row == 0) {
        return 0;
    }

    // Fill the local cam table from the bdat row. Byte columns go into the
    // halfword flags; angle columns are converted to floats (unsigned for
    // f14/f18, signed for the four aim triplets).
    // Retail materialises the bdat pointer and column-name base only here,
    // after the row has been picked.
    bdat = cf::CfBdat::spBtlCamDataListFileData;
    tbl.h00 = BdatValue::toU8(getBdatStringColumnValue(bdat, "cammove", row));
    tbl.h02 = BdatValue::toU8(getBdatStringColumnValue(bdat, "camATR", row));
    tbl.h04 = BdatValue::toU8(getBdatStringColumnValue(bdat, "coltype", row));
    tbl.h06 = BdatValue::toU16(getBdatStringColumnValue(bdat, "time", row));
    tbl.h08 = BdatValue::toU8(getBdatStringColumnValue(bdat, "path", row));
    tbl.h0A = BdatValue::toU8(getBdatStringColumnValue(bdat, "s_ofspostype", row));
    tbl.h0C = BdatValue::toU8(getBdatStringColumnValue(bdat, "s_ofslooktype", row));
    tbl.h0E = BdatValue::toU8(getBdatStringColumnValue(bdat, "e_ofspostype", row));
    tbl.h10 = BdatValue::toU8(getBdatStringColumnValue(bdat, "e_ofslooktype", row));
    tbl.mStartFov = BdatValue::toU8(getBdatStringColumnValue(bdat, "s_fov", row));
    tbl.mEndFov = BdatValue::toU8(getBdatStringColumnValue(bdat, "e_fov", row));

    {
        ml::CVec3 v;
        v.z = 0.01f * (f32)(s32)getBdatStringColumnValue(bdat, "s_posz", row);
        v.y = 0.01f * (f32)(s32)getBdatStringColumnValue(bdat, "s_posy", row);
        v.x = 0.01f * (f32)(s32)getBdatStringColumnValue(bdat, "s_posx", row);
        tbl.sPos = v;
    }

    {
        ml::CVec3 v;
        v.z = 0.01f * (f32)(s32)getBdatStringColumnValue(bdat, "s_lookz", row);
        v.y = 0.01f * (f32)(s32)getBdatStringColumnValue(bdat, "s_looky", row);
        v.x = 0.01f * (f32)(s32)getBdatStringColumnValue(bdat, "s_lookx", row);
        tbl.sLook = v;
    }

    {
        ml::CVec3 v;
        v.z = 0.01f * (f32)(s32)getBdatStringColumnValue(bdat, "e_posz", row);
        v.y = 0.01f * (f32)(s32)getBdatStringColumnValue(bdat, "e_posy", row);
        v.x = 0.01f * (f32)(s32)getBdatStringColumnValue(bdat, "e_posx", row);
        tbl.ePos = v;
    }

    {
        ml::CVec3 v;
        v.z = 0.01f * (f32)(s32)getBdatStringColumnValue(bdat, "e_lookz", row);
        v.y = 0.01f * (f32)(s32)getBdatStringColumnValue(bdat, "e_looky", row);
        v.x = 0.01f * (f32)(s32)getBdatStringColumnValue(bdat, "e_lookx", row);
        tbl.eLook = v;
    }

    if (setupFollowCam(unk34, srcArg, &tbl) == 0)
        return 0;

    // Patch the cam-table entry picked by this row's speed columns.
    u8 flag = BdatValue::toU8(getBdatStringColumnValue(bdat, "shakePOW", row));
    u16 hDF = BdatValue::toU16(getBdatStringColumnValue(bdat, "shakeStart", row));
    u16 hEA = BdatValue::toU16(getBdatStringColumnValue(bdat, "shakeTIME", row));
    if (flag != 0 && hEA != 0) {
        FxParams* e = &cfCamEventWeightTable[(u16)(flag - 1)];
        e->holdInTime = hDF / 30.0f;
        f32 t = hEA / 30.0f;
        e->durationAfterHoldIn = t;
        e->leadInFadeTime = 0.2f * t;
        e->tailFadeTime = 0.2f * t;
        CfCamEventManager* g = cfCamEventManagerPtr;
        if (g != 0 && g->mFxList != 0) {
            g->mFxList->alloc(e, 0);
        }
    }
    return 1;
}

// Y-rotation frame (angle in radians, converted to the FIdx domain).
static inline void CamEvtSetYRotFrame(nw4r::math::MTX34* m, f32 angle) {
    f32 s = SinFIdx(40.743664f * angle);
    f32 c = CosFIdx(40.743664f * angle);
    m->_00 = c;
    m->_01 = 0.0f;
    m->_02 = s;
    m->_03 = 0.0f;
    m->_10 = 0.0f;
    m->_11 = 1.0f;
    m->_12 = 0.0f;
    m->_13 = 0.0f;
    m->_20 = -s;
    m->_21 = 0.0f;
    m->_22 = c;
    m->_23 = 0.0f;
}

static inline void CamEvtSetFrameTrans(nw4r::math::MTX34* m, const ml::CVec3& t) {
    m->_03 = t.x;
    m->_13 = t.y;
    m->_23 = t.z;
}

// Express `in` in a frame anchored on the event sources: mode 1 = src's aim
// point and heading, mode 2 = other's attach matrix (or its aim point and
// heading), otherwise the midpoint of both aim points (or one of them, by
// `sel`) facing from src to other. No source or mode 4 copies `in` through.
void CamEvtBlendSlotVecs(ml::CVec3* out, cf::CfObject* src, cf::CfObject* other, u16 mode,
                         u16 sel, const ml::CVec3* in) {
    if (src == nullptr) {
        out->set(*in);
        return;
    }
    if (mode == 4) {
        out->set(*in);
        return;
    }
    nw4r::math::MTX34 frame;
    if (mode == 1) {
        ml::CVec3 pos;
        CamEvtCalcAimPoint(&pos, src);
        CamEvtSetYRotFrame(&frame, src->CfObject_getMoveHeadAngle());
        CamEvtSetFrameTrans(&frame, pos);
    } else if (mode == 2) {
        if (other->CfObject_getSubPosWord() != nullptr) {
            frame = *other->CfObject_getSubPosWord();
        } else {
            ml::CVec3 pos;
            CamEvtCalcAimPoint(&pos, other);
            CamEvtSetYRotFrame(&frame, other->CfObject_getMoveHeadAngle());
            CamEvtSetFrameTrans(&frame, pos);
        }
    } else {
        ml::CVec3 srcAim;
        CamEvtCalcAimPoint(&srcAim, src);
        ml::CVec3 otherAim;
        CamEvtCalcAimPoint(&otherAim, other);
        ml::CVec3 mid = (srcAim + otherAim) * 0.5f;
        ml::CVec3 diff = *other->CfObject_getPosVector() - *src->CfObject_getPosVector();
        CamEvtSetYRotFrame(&frame, 0.024543693f * Atan2FIdx(diff.x, diff.z));
        if (sel == 1) {
            mid = srcAim;
        } else if (sel == 2) {
            mid = otherAim;
        }
        CamEvtSetFrameTrans(&frame, mid);
    }
    // Invert the rigid frame: transpose the rotation, translation R^T * -t.
    {
        nw4r::math::VEC3 t(-frame._03, -frame._13, -frame._23);
        f32 tmp;
        tmp = frame._01; frame._01 = frame._10; frame._10 = tmp;
        tmp = frame._02; frame._02 = frame._20; frame._20 = tmp;
        tmp = frame._12; frame._12 = frame._21; frame._21 = tmp;
        frame._03 = frame._00 * t.x + frame._01 * t.y + frame._02 * t.z;
        frame._13 = frame._10 * t.x + frame._11 * t.y + frame._12 * t.z;
        frame._23 = frame._20 * t.x + frame._21 * t.y + frame._22 * t.z;
    }
    ml::CVec3 result;
    PSMTXMultVec(frame, *in, result);
    out->set(result);
}

// Maps an (action, parameter) pair to a campaign-state id; default 5.
int CamEvtMapActionToCampaign(int action, int param) {
    int result = 5;
    if (action == 1 && param == 1) { result = 1; goto done; }
    if (action == 2 && param == 2) { result = 2; goto done; }
    if (action == 3 && param == 3) { result = 3; goto done; }
    if (action == 1 && param == 2) { result = 5; goto done; }
    if (action == 2 && param == 1) { result = 6; goto done; }
    if (action == 3) { result = 3; goto done; }
    if (action == 4) { result = 4; }
done:
    return result;
}

cf::CfCam* CfCamEventManager::releaseThenFire(u32 idx, cf::CfObject* target) {
    u32 n = (u32)classId(idx);
    cf::CfCam* p = slots[n];
    if (p) {
        if (p) {
            delete p;
            slots[n] = 0;
        }
        slots[n] = 0;
    }
    return CamEvtCreateSlotObj(idx, target, 0, 0, 0, 0, 0);
}

// Reset the cam-event manager: clear the low halfword of the flags word,
// re-seed the three shake-table groups (manager 0x1DC group + the two shake
// units) with the given id/float constants, then forward the parameters to
// the cam-data setup helper when the game manager is alive.
u32 CfCamEventManager::start(u32 first, u32 second, u32 third, u32 fourth, cf::CfObject* target) {
    cf::CfGameManager::getCamManagerData(first);
    f32 zero = 0.0f;
    f32 half = 0.5f;
    field_0x40 = 0;
    field_0x50 &= 0xFFFEFFFFu;
    tab0.splineMethod = (u16)second;
    tab0.count = 0;
    tab0.index = 0;
    tab0.field_0x16C = half;
    tab0.val = zero;
    tab0.end = zero;
    tab0.flag_active = 0;
    tab0.flag_finish = 0;
    shake[0].splineMethod = (u16)second;
    shake[0].count = 0;
    shake[0].index = 0;
    shake[0].field_0x16C = half;
    shake[0].val = zero;
    shake[0].end = zero;
    shake[0].flag_active = 0;
    shake[0].flag_finish = 0;
    shake[1].splineMethod = (u16)second;
    shake[1].count = 0;
    shake[1].index = 0;
    shake[1].field_0x16C = half;
    shake[1].val = zero;
    shake[1].end = zero;
    shake[1].flag_active = 0;
    shake[1].flag_finish = 0;
    field_0x3E = (s16)first;
    mFollowTarget = target;
    cf::CfCam* gm = cf::CfGameManager::getCameraDataBlock();
    if (third != 0 && gm != 0) {
        dispatchState(0, fourth, (CamEventVecSrc*)&field_0x54, 0);
        field_0x40 = (u16)third;
    }
}

// Camera-event state machine
// State 9 scales the +0x18 triplet into a temp and appends it; states 8 / 0xA
// subtract the +0x34 source's aim vector (PS vector sub) or run cfCam_xformAimPairInv
// on the two +0x00/+0x0C aim vectors; the default state appends the raw pair
// when the global cam state is in its busy frame range [0x10, 0x2b].
void CfCamEventManager::dispatchState(u32 a, u32 b, CamEventVecSrc* c, u32 d) {
    // Keep the state id in an int after the lha so the busy-range compare
    // below stays as two signed cmpi (an s16 local would let MWCC fold the
    // [0x10,0x2b] test into a subi/rlwinm/cmpli trio).
    int st = field_0x3E;
    if (st == 9) {
        // Scale the +0x18 triplet into a temp, append it (p5 stays the raw
        // source pointer).
        ml::CVec3 tmp;
        // Compound-scale per component: keeps MWCC's lfs/fmuls/stfs
        // per-component schedule closest to retail.
        tmp.x = c->v2.x;
        tmp.y = c->v2.y;
        tmp.z = c->v2.z;
        tmp.x *= ml::rad2deg;
        tmp.y *= ml::rad2deg;
        tmp.z *= ml::rad2deg;
        pushCamEntry(a, (ml::CVec3*)c, &tmp, b, 0, c->f_24);
    } else if (st == 8) {
        // Copy both aim vectors, then (when the follow cam exists) subtract
        // its aim vector from each.
        ml::CVec3 v1;
        ml::CVec3 v2;
        v1.x = c->v0.x;
        v1.y = c->v0.y;
        v1.z = c->v0.z;
        v2.x = c->v1.x;
        v2.y = c->v1.y;
        v2.z = c->v1.z;
        if (mFollowTarget != 0) {
            cf::CfObject* src34 = mFollowTarget;
            nw4r::math::VEC3* pv1 = (nw4r::math::VEC3*)&v1;
            nw4r::math::VEC3* pv2 = (nw4r::math::VEC3*)&v2;
            const nw4r::math::VEC3* pd =
                (const nw4r::math::VEC3*)src34->CfObject_getPosVector();
            nw4r::math::VEC3Sub(pv1, pv1, pd);
            nw4r::math::VEC3Sub(pv2, pv2, pd);
        }
        pushCamEntry(a, &v1, &v2, b, 0, c->f_24);
    } else if (st == 0xA) {
        ml::CVec3 v1;
        ml::CVec3 v2;
        v1.x = c->v0.x;
        v1.y = c->v0.y;
        v1.z = c->v0.z;
        v2.x = c->v1.x;
        v2.y = c->v1.y;
        v2.z = c->v1.z;
        if (mFollowTarget != 0) {
            mFollowTarget->xformAimPairInv(&v1, &v2);
        }
        pushCamEntry(a, &v1, &v2, b, 0, c->f_24);
    } else {
        // Default: only append while the global cam state is in its busy
        // frame range.
        int on = 0;
        if (cfCamEventManagerPtr != 0) {
            int g = cfCamEventManagerPtr->field_0x3E;
            if (g >= 0x10 && g <= 0x2b) on = 1;
        }
        if (on != 0) {
            pushCamEntry(a, (ml::CVec3*)c, &c->v1, b, d, c->f_24);
        }
    }
}

// Insert a scaled aim vector into the manager's three shake tables (0x7C,
// 0x1F4, 0x36C), each capped at 16 entries. The cam-state word (0x3E)
// selects the fill pattern:
//   state 9      - r6 scaled by ml::deg2rad and normalized, stored into
//                  all three tables (table2 receives the (p1,1,1) constant
//                  triplet instead);
//   state 8 + 47 - raw pair: table0 <- r6, table1 <- p5, d word cleared;
//   state 8/-0xA - angle pair: table0 <- r6, table1 <- the yaw/pitch angles
//                  of the (p5 - r6) difference, d word cleared;
//   anything else- only while the global cam state is in the busy range
//                  [0x10, 0x2b]: demo mode (global table h00) swaps the
//                  angle vector into table1, otherwise table0 <- p5 and
//                  table1 <- r6.
// Every appended element shares the id halfword (add + field_0x40) and the
// p7/p8 word fields. The angle-pair body is duplicated below exactly as
// retail duplicates it (a helper would add a call).
void CfCamEventManager::pushCamEntry(int add, ml::CVec3* p5, ml::CVec3* aimVec,
                   int p7, int p8, f32 p1) {
    // Retail zero-extends the truncated sum into a u32 (clrlwi r31); the
    // element stores narrow it back to a halfword.
    u32 id = (u16)(add + field_0x40);
    // Two hand-built 0x4330-magic int->double conversion slots (retail stack
    // 0xc8/0xd0), both pre-stored at entry; each append tail alternates
    // between them.
    CamConvTmp convB;
    CamConvTmp convA;
    if (p1 <= ml::epsilon)
        field_0x50 |= 0x10000;

    s16 state = field_0x3E;
    if (state == 9) {
        // Scale the r6 aim vector and normalize it; all three tables get it.
        ml::CVec3 sv;
        f32 k = ml::deg2rad;
        f32 sx = aimVec->x * k;
        f32 sy = aimVec->y * k;
        f32 sz = aimVec->z * k;
        sv.x = sx;
        sv.y = sy;
        sv.z = sz;
        VecMath_WrapAnglesPi(&sv);

        // table0 (0x7C) - elements start at the table base; count at 0x1E2.
        // Retail stores the raw p5 words here; the scaled vector goes to
        // table1 (that is why p5 lives in a saved register across the
        // normalize call).
        s16 cnt0 = tab0.count;
        if (cnt0 < 0x10) {
            CfCamEventElem* e = &tab0.elems[cnt0];
            e->pos.x = p5->x;
            e->pos.y = p5->y;
            e->pos.z = p5->z;
            e->id = id;
            e->c = (u16)p7;
            e->d = (u16)p8;
            if (cnt0 == 0) {
                tab0.base.x = p5->x;
                tab0.base.y = p5->y;
                tab0.base.z = p5->z;
            }
            tab0.count = cnt0 + 1;
            tab0.end = (f32)id;
        }

        // table1 (0x1F4) - shake unit 0 element array
        s16 cnt1 = shake[0].count;
        if (cnt1 < 0x10) {
            CfCamEventElem* e = &shake[0].elems[cnt1];
            e->pos.x = sv.x;
            e->pos.y = sv.y;
            e->pos.z = sv.z;
            e->id = id;
            e->c = (u16)p7;
            e->d = (u16)p8;
            if (cnt1 == 0) {
                // Retail stores baseY first, then baseX, then baseZ here.
                f32 bx = sv.x;
                f32 by = sv.y;
                shake[0].base.y = by;
                shake[0].base.x = bx;
                shake[0].base.z = sv.z;
            }
            shake[0].count = cnt1 + 1;
            shake[0].end = (f32)id;
        }

        // table2 (0x36C): stores the (p1, 1, 1) constant triplet. Retail
        // materializes the triple in a stack temp, then GPR-copies it.
        s16 cnt2 = shake[1].count;
        f32 c2[3] = { p1, 0.0f, 0.0f };
        if (cnt2 < 0x10) {
            CfCamEventElem* e = &shake[1].elems[cnt2];
            e->pos.x = c2[0];
            e->pos.y = c2[1];
            e->pos.z = c2[2];
            e->id = id;
            e->c = (u16)p7;
            e->d = 0;
            if (cnt2 == 0) {
                shake[1].base.x = c2[0];
                shake[1].base.y = c2[1];
                shake[1].base.z = c2[2];
            }
            shake[1].count = cnt2 + 1;
            shake[1].end = (f32)id;
        }
    } else if (state == 8) {
        if (field_0x47 != 0) {
            // One-shot path: raw pair, d word cleared. NOTE: this branch's
            // three tails use the conversion slots in reverse order (B/A/B).
            s16 cnt0 = tab0.count;
            if (cnt0 < 0x10) {
                CfCamEventElem* e = &tab0.elems[cnt0];
                e->pos.x = aimVec->x;
                e->pos.y = aimVec->y;
                e->pos.z = aimVec->z;
                e->id = id;
                e->c = (u16)p7;
                e->d = 0;
                if (cnt0 == 0) {
                    tab0.base.x = aimVec->x;
                    tab0.base.y = aimVec->y;
                    tab0.base.z = aimVec->z;
                }
                tab0.count = cnt0 + 1;
                tab0.end = (f32)id;
            }
            s16 cnt1 = shake[0].count;
            if (cnt1 < 0x10) {
                CfCamEventElem* e = &shake[0].elems[cnt1];
                e->pos.x = p5->x;
                e->pos.y = p5->y;
                e->pos.z = p5->z;
                e->id = id;
                e->c = (u16)p7;
                e->d = 0;
                if (cnt1 == 0) {
                    shake[0].base.x = p5->x;
                    shake[0].base.y = p5->y;
                    shake[0].base.z = p5->z;
                }
                shake[0].count = cnt1 + 1;
                shake[0].end = (f32)id;
            }
            s16 cnt2 = shake[1].count;
            f32 c2[3] = { p1, 0.0f, 0.0f };
            if (cnt2 < 0x10) {
                CfCamEventElem* e = &shake[1].elems[cnt2];
                e->pos.x = c2[0];
                e->pos.y = c2[1];
                e->pos.z = c2[2];
                e->id = id;
                e->c = (u16)p7;
                e->d = 0;
                if (cnt2 == 0) {
                    shake[1].base.x = c2[0];
                    shake[1].base.y = c2[1];
                    shake[1].base.z = c2[2];
                }
                shake[1].count = cnt2 + 1;
                shake[1].end = (f32)id;
            }
        } else {
            // One-shot clear path: table0 gets the raw r6 vector, table1 the
            // yaw/pitch angles of the (p5 - r6) difference.
            ml::CVec3 d;
            d.x = p5->x - aimVec->x;
            d.y = p5->y - aimVec->y;
            d.z = p5->z - aimVec->z;
            f32 len = (f32)sqrt((f64)(d.z * d.z + d.x * d.x));
            ml::CVec3 out;
            out.x = 0.024543693f * Atan2FIdx(d.y, len);
            out.y = 0.024543693f * Atan2FIdx(d.x, d.z);
            out.z = 0.0f;
            VecMath_WrapAnglesPi(&out);
            if ((f32)__fabs((f64)d.x) <= ml::epsilon &&
                (f32)__fabs((f64)d.y) <= ml::epsilon &&
                (f32)__fabs((f64)d.z) <= ml::epsilon)
                out.z = 0.0f;
            else
                out.z = PSVECMag((const Vec*)&d);

            s16 cnt0 = tab0.count;
            if (cnt0 < 0x10) {
                CfCamEventElem* e = &tab0.elems[cnt0];
                e->pos.x = aimVec->x;
                e->pos.y = aimVec->y;
                e->pos.z = aimVec->z;
                e->id = id;
                e->c = (u16)p7;
                e->d = 0;
                if (cnt0 == 0) {
                    tab0.base.x = aimVec->x;
                    tab0.base.y = aimVec->y;
                    tab0.base.z = aimVec->z;
                }
                tab0.count = cnt0 + 1;
                tab0.end = (f32)id;
            }
            s16 cnt1 = shake[0].count;
            if (cnt1 < 0x10) {
                CfCamEventElem* e = &shake[0].elems[cnt1];
                e->pos.x = out.x;
                e->pos.y = out.y;
                e->pos.z = out.z;
                e->id = id;
                e->c = (u16)p7;
                e->d = 0;
                if (cnt1 == 0) {
                    // Retail stores baseY first, then baseX, then baseZ here.
                    f32 bx = out.x;
                    f32 by = out.y;
                    shake[0].base.y = by;
                    shake[0].base.x = bx;
                    shake[0].base.z = out.z;
                }
                shake[0].count = cnt1 + 1;
                shake[0].end = (f32)id;
            }
            s16 cnt2 = shake[1].count;
            f32 c2[3] = { p1, 0.0f, 0.0f };
            if (cnt2 < 0x10) {
                CfCamEventElem* e = &shake[1].elems[cnt2];
                e->pos.x = c2[0];
                e->pos.y = c2[1];
                e->pos.z = c2[2];
                e->id = id;
                e->c = (u16)p7;
                e->d = 0;
                if (cnt2 == 0) {
                    shake[1].base.x = c2[0];
                    shake[1].base.y = c2[1];
                    shake[1].base.z = c2[2];
                }
                shake[1].count = cnt2 + 1;
                shake[1].end = (f32)id;
            }
        }
    } else if (state == 0xA) {
        // Same angle pair as state 8's clear path.
        ml::CVec3 d;
        d.x = p5->x - aimVec->x;
        d.y = p5->y - aimVec->y;
        d.z = p5->z - aimVec->z;
        f32 len = (f32)sqrt((f64)(d.z * d.z + d.x * d.x));
        ml::CVec3 out;
        out.x = 0.024543693f * Atan2FIdx(d.y, len);
        out.y = 0.024543693f * Atan2FIdx(d.x, d.z);
        out.z = 0.0f;
        VecMath_WrapAnglesPi(&out);
        if ((f32)__fabs((f64)d.x) <= ml::epsilon &&
            (f32)__fabs((f64)d.y) <= ml::epsilon &&
            (f32)__fabs((f64)d.z) <= ml::epsilon)
            out.z = 0.0f;
        else
            out.z = PSVECMag((const Vec*)&d);

        s16 cnt0 = tab0.count;
        if (cnt0 < 0x10) {
            CfCamEventElem* e = &tab0.elems[cnt0];
            e->pos.x = aimVec->x;
            e->pos.y = aimVec->y;
            e->pos.z = aimVec->z;
            e->id = id;
            e->c = (u16)p7;
            e->d = 0;
            if (cnt0 == 0) {
                tab0.base.x = aimVec->x;
                tab0.base.y = aimVec->y;
                tab0.base.z = aimVec->z;
            }
            tab0.count = cnt0 + 1;
            tab0.end = (f32)id;
        }
        s16 cnt1 = shake[0].count;
        if (cnt1 < 0x10) {
            CfCamEventElem* e = &shake[0].elems[cnt1];
            e->pos.x = out.x;
            e->pos.y = out.y;
            e->pos.z = out.z;
            e->id = id;
            e->c = (u16)p7;
            e->d = 0;
            if (cnt1 == 0) {
                // Retail stores baseY first, then baseX, then baseZ here.
                f32 bx = out.x;
                f32 by = out.y;
                shake[0].base.y = by;
                shake[0].base.x = bx;
                shake[0].base.z = out.z;
            }
            shake[0].count = cnt1 + 1;
            shake[0].end = (f32)id;
        }
        s16 cnt2 = shake[1].count;
        f32 c2[3] = { p1, 0.0f, 0.0f };
        if (cnt2 < 0x10) {
            CfCamEventElem* e = &shake[1].elems[cnt2];
            e->pos.x = c2[0];
            e->pos.y = c2[1];
            e->pos.z = c2[2];
            e->id = id;
            e->c = (u16)p7;
            e->d = 0;
            if (cnt2 == 0) {
                shake[1].base.x = c2[0];
                shake[1].base.y = c2[1];
                shake[1].base.z = c2[2];
            }
            shake[1].count = cnt2 + 1;
            shake[1].end = (f32)id;
        }
    } else {
        // Default states: only append while the global cam state is inside
        // its busy frame range; demo mode swaps the angle vector into table1.
        int busy = 0;
        if (cfCamEventManagerPtr != 0) {
            s16 g = cfCamEventManagerPtr->field_0x3E;
            if (g >= 0x10 && g <= 0x2b) busy = 1;
        }
        if (busy) {
            ml::CVec3 t0, t1;
            if (cfCamEventDataTable.h00 != 0) {
                ml::CVec3 d;
                d.x = p5->x - aimVec->x;
                d.y = p5->y - aimVec->y;
                d.z = p5->z - aimVec->z;
                t0.x = aimVec->x;
                t0.y = aimVec->y;
                t0.z = aimVec->z;
                f32 len = (f32)sqrt((f64)(d.z * d.z + d.x * d.x));
                t1.x = 0.024543693f * Atan2FIdx(d.y, len);
                t1.y = 0.024543693f * Atan2FIdx(d.x, d.z);
                t1.z = 0.0f;
                VecMath_WrapAnglesPi(&t1);
                if ((f32)__fabs((f64)d.x) <= ml::epsilon &&
                    (f32)__fabs((f64)d.y) <= ml::epsilon &&
                    (f32)__fabs((f64)d.z) <= ml::epsilon)
                    t1.z = 0.0f;
                else
                    t1.z = PSVECMag((const Vec*)&d);
            } else {
                t0.x = p5->x;
                t0.y = p5->y;
                t0.z = p5->z;
                t1.x = aimVec->x;
                t1.y = aimVec->y;
                t1.z = aimVec->z;
            }
            s16 cnt0 = tab0.count;
            if (cnt0 < 0x10) {
                CfCamEventElem* e = &tab0.elems[cnt0];
                e->pos.x = t0.x;
                e->pos.y = t0.y;
                e->pos.z = t0.z;
                e->id = id;
                e->c = (u16)p7;
                e->d = (u16)p8;
                if (cnt0 == 0) {
                    tab0.base.x = t0.x;
                    tab0.base.y = t0.y;
                    tab0.base.z = t0.z;
                }
                tab0.count = cnt0 + 1;
                tab0.end = (f32)id;
            }
            s16 cnt1 = shake[0].count;
            if (cnt1 < 0x10) {
                CfCamEventElem* e = &shake[0].elems[cnt1];
                e->pos.x = t1.x;
                e->pos.y = t1.y;
                e->pos.z = t1.z;
                e->id = id;
                e->c = (u16)p7;
                e->d = (u16)p8;
                if (cnt1 == 0) {
                    // Retail stores baseY first, then baseX, then baseZ here.
                    f32 bx = t1.x;
                    f32 by = t1.y;
                    shake[0].base.y = by;
                    shake[0].base.x = bx;
                    shake[0].base.z = t1.z;
                }
                shake[0].count = cnt1 + 1;
                shake[0].end = (f32)id;
            }
            s16 cnt2 = shake[1].count;
            f32 c2[3] = { p1, 0.0f, 0.0f };
            if (cnt2 < 0x10) {
                CfCamEventElem* e = &shake[1].elems[cnt2];
                e->pos.x = c2[0];
                e->pos.y = c2[1];
                e->pos.z = c2[2];
                e->id = id;
                e->c = (u16)p7;
                e->d = (u16)p8;
                if (cnt2 == 0) {
                    shake[1].base.x = c2[0];
                    shake[1].base.y = c2[1];
                    shake[1].base.z = c2[2];
                }
                shake[1].count = cnt2 + 1;
                shake[1].end = (f32)id;
            }
        }
    }
}


// Advance each element of the shake table toward its predecessor by 2*PI once
// the gap reaches PI. Written inline in each path below (retail keeps several
// copies of the loop).
void CfCamEventManager::stepShake() {
    tab0.flag_active = 1;
    tab0.flag_demo = 0;

    // Degenerate advance over tab0 kept from the original source (the same
    // broken pointer-vs-count comparison as CamEvtDeadStp): the table pointer
    // is compared against its own s16 count word, so the loop never iterates
    // at runtime - retail still emits the body.
    {
        CfCamEventElem* e = (CfCamEventElem*)this;
        f32 step = ml::tau;
        while ((s32)e < (s32)tab0.count) {
            f32 cur = e->pos.y;
            f32 d = cur - (e - 1)->pos.y;
            f32 ad = (f32)__fabs((f64)d);
            if (ad >= step) {
                if (ad > step)
                    e->pos.y = cur - step;
                else
                    e->pos.y = cur + step;
            }
        }
    }

    // Whether the global cam manager is inside its busy frame range.
    // Keep the state id in an int so the [0x10,0x2b] test stays as two cmpi.
    int busy = 0;
    if (cfCamEventManagerPtr != nullptr) {
        int g = cfCamEventManagerPtr->field_0x3E;
        if (g >= 0x10 && g <= 0x2b) busy = 1;
    }

    if (busy) {
        // Demo-mode flag drives the shake update.
        shake[0].flag_active = 1;
        u8 on = (cfCamEventDataTable.h00 != 0);
        shake[0].flag_demo = on;
        if (on) {
            int i = 1;
            CfCamEventElem* e = shake[0].elems + 1;
            for (; i < shake[0].count; i++, e++) {
                f32 cur = e->pos.y;
                f32 d = cur - (e - 1)->pos.y;
                if ((f32)__fabs((f64)d) >= ml::pi) {
                    if (d > 0.0f)
                        e->pos.y = cur - ml::tau;
                    else
                        e->pos.y = cur + ml::tau;
                }
            }
        }
    } else {
        // When not busy, field_0x47 decides whether to shake; the advance
        // loop is shared between the two arms (retail duplicates its body).
        if (field_0x47) {
            shake[0].flag_active = 1;
            shake[0].flag_demo = 0;
        } else {
            shake[0].flag_active = 1;
            shake[0].flag_demo = 1;
        }
        int iNB = 1;
        CfCamEventElem* eNB = shake[0].elems + 1;
        for (; iNB < shake[0].count; iNB++, eNB) {
            f32 cur = eNB->pos.y;
            f32 d = cur - (eNB - 1)->pos.y;
            if ((f32)__fabs((f64)d) >= ml::pi) {
                if (d > 0.0f)
                    eNB->pos.y = cur - ml::tau;
                else
                    eNB->pos.y = cur + ml::tau;
            }
        }
    }

    if (field_0x50 & 0x10000) {
        shake[1].flag_active = 0;
    } else {
        shake[1].flag_active = 1;
        shake[1].flag_demo = 0;
    }
}

// Advance one shake-table element toward its predecessor by `step`. The
// retail body is a degenerate while-loop: the element pointer is used both
// as the element base (previous element one stride back at -0x10) and as
// the base for the table count at +0x4D2, and it never advances.
// NOTE: retail consumes `step` from f0, not the ABI param register f1: the
// function has ZERO callers anywhere in retail (IPA-verified), so MWCC's
// parameter coloring placed the incoming float in f0 arbitrarily. Every C
// shape keeps it in f1 (ABI-fixed), and the equivalence witness refuses
// f0<->f1 renames at the ABI boundary (cycle us-8007a708: "abi-boundary |
// rho perm maps fpr f0 -> f1"). This is therefore a permanent 60% near-miss
// unless a caller-convention trick is ever found; body is otherwise identical.
void CamEvtDeadStp(f32 step, CfCamEventShakeElem* e) {
    while ((s32)e < (s32)e->count) {
        f32 d = (f32)__fabs((f64)(e->x4 - ((CfCamEventElem*)e - 1)->pos.y));
        if (d >= step) {
            if (d > step)
                e->x4 -= step;
            else
                e->x4 += step;
        }
    }
}

// Retail keeps the three checks branchy with separate return blocks and
// materializes base+0x1F4 via `addi r3,r3,500` before the 2nd/3rd byte tests.
bool CfCamEventManager::isShakeActive() {
    // The manager's three shake states are contiguous 0x178-byte blocks from
    // tab0. A walking-pointer 3-state loop unrolls to the branchy checks and
    // materializes tab0+1 (0x1F4) after the first folded flag read.
    CfCamEventShake* p = &tab0;
    for (int i = 0; i < 3; i++) {
        if (p->flag_active != 0) return true;
        p++;
    }
    return false;
}

// One composition step of the fixed 3x3 recurrence used by the CamEvtUpdateFrame
// rotation body. Folds a fresh sin/cos pair into the running block; written
// inline twice per branch exactly as retail duplicates it.

// Per-frame cam-event update (state machine). Resolves the game manager via
// dynamic_cast and checks its busy flag and the frame-speed value before
// dispatching on the cam-state word (0x3E). States 8/0xA compose a pair of
// fixed 3x3 recurrences from sin/cos of the table-base axis and push the
// resulting offset vectors into the dynamic object's setters; state 9 just
// renormalizes the unit-0 base anchor. Returns whether either shake table
// finished (or the delegate's result when busy).
int CfCamEventManager::updateFrame() {
    cf::CfCam* gm = cf::CfGameManager::getCameraDataBlock();
    cf::CfCamEvent* dyn = dynamic_cast<cf::CfCamEvent*>(gm);
    if (dyn == 0) return 0;
    if (dyn->field_0x04 & 0x04000000) return 0;

    CfRes_getScene();
    f32 val = gmScene->getFrameDelta();
    // cror eq,lt,eq / bne: proceed only when val <= k.
    if (!(val <= 0.0f)) return 0;

    if (tab0.flag_active == 0) {
        // Flag 0x1DE clear: busy range still hands off to CamEvtAdvanceBusy;
        // otherwise the one-shot flag 0x46 is released via the game manager.
        if (cfCamEventManagerPtr != 0) {
            s16 g = cfCamEventManagerPtr->field_0x3E;
            if (g >= 0x10 && g <= 0x2b) {
                if (field_0x48 & 1) {
                    advanceBusy();
                }
                return 0;
            }
        }
        if (field_0x46 != 0) {
            cf::CfGameManager::lookupEffectForResource(0, 0, field_0x44);
            field_0x46 = 0;
        }
        return 0;
    }

    // Unit-1 active flag (0x4CE); survives to the tail scalar push.
    int flag = (shake[1].flag_active != 0);

    // Busy early-out: hand the whole advance to CamEvtAdvanceBusy.
    if (cfCamEventManagerPtr != 0) {
        s16 g = cfCamEventManagerPtr->field_0x3E;
        if (g >= 0x10 && g <= 0x2b) return advanceBusy();
    }

    // Advance the three shake tables.
    CfCamEventShake* u0 = &shake[0];
    tab0.advance(0);
    u0->advance(0);
    shake[1].advance(0);

    // Busy word: either unit 0's finish flag or the table-0 finish flag.
    int result = (u0->flag_finish != 0) || (tab0.flag_finish != 0);

    cf::CfCam* adv = dyn;
    s16 state = field_0x3E;
    if (state == 9) {
        // Normalize the unit-0 base anchor, then push it (and the table-0
        // base anchor) into the dynamic object's vector setters.
        ml::CVec3 v;
        v.x = u0->base.x;
        v.y = u0->base.y;
        v.z = u0->base.z;
        VecMath_WrapAnglesPi(&v);
        adv->setPos(reinterpret_cast<ml::CVec3*>(&tab0.base));
        adv->setDir(&v);
    } else if (state == 8) {
        if (field_0x47 != 0) {
                // One-shot: table-0 base into slot 2, unit-0 base into slot 1.
                ml::CVec3 a, b;
                a.x = tab0.base.x;
                a.y = tab0.base.y;
                a.z = tab0.base.z;
                b.x = u0->base.x;
                b.y = u0->base.y;
                b.z = u0->base.z;
                adv->setPos(&b);
                adv->setLookat(&a);
        } else {
            // Rotate the table-0 base anchor by the fixed two-step float
            // recurrence built from sin/cos of (k*1, unit-0 baseX, unit-0
            // baseY); the offset magnitude is |unit-0 baseZ|. Each step folds
            // a fresh sin/cos pair into the running 9-float block; the base
            // pair (s1,c1) stays live across both steps.
            f32 Vx = tab0.base.x;
            f32 Vy = tab0.base.y;
            f32 Vz = tab0.base.z;
            f32 k1 = 0.0f;
            f32 half = 1.0f;
            f32 ax = u0->base.x;
            f32 ay = u0->base.y;
            f32 mag = (f32)__fabs((f64)u0->base.z);
            f32 s1 = SinFIdx(40.743664f * k1);
            f32 c1 = CosFIdx(40.743664f * k1);
            CamEventMtx m;
            m.m[0] = c1; m.m[1] = -s1; m.m[2] = k1;
            m.m[3] = s1; m.m[4] = c1; m.m[5] = k1;
            m.m[6] = k1; m.m[7] = k1; m.m[8] = half;
            f32 sn = SinFIdx(40.743664f * ax);
            f32 cs = CosFIdx(40.743664f * ax);
            CamEventMtx n1;
            n1.m[8] = k1 * m.m[2] + sn * k1 + cs * m.m[8];
            n1.m[7] = k1 * m.m[1] + sn * c1 + cs * m.m[7];
            n1.m[6] = k1 * m.m[0] + sn * s1 + cs * m.m[6];
            n1.m[2] = k1 * m.m[8] + (half * m.m[2] + k1 * m.m[5]);
            n1.m[1] = half * m.m[1] + k1 * m.m[4];
            n1.m[0] = k1 * m.m[6] + (half * m.m[0] + sn * s1);
            n1.m[4] = cs * m.m[4] + k1 * m.m[1] - sn * m.m[7];
            n1.m[3] = k1 * m.m[0] + cs * s1 - sn * m.m[6];
            n1.m[5] = cs * m.m[5] - sn * m.m[8];
            f32 s3 = SinFIdx(40.743664f * ay);
            f32 c3 = CosFIdx(40.743664f * ay);
            CamEventMtx n2;
            n2.m[8] = k1 * n1.m[2] + s3 * k1 + c3 * n1.m[8];
            n2.m[7] = k1 * n1.m[1] + s3 * c1 + c3 * n1.m[7];
            n2.m[6] = k1 * n1.m[0] + s3 * s1 + c3 * n1.m[6];
            n2.m[2] = k1 * n1.m[8] + (half * n1.m[2] + k1 * n1.m[5]);
            n2.m[1] = half * n1.m[1] + k1 * n1.m[4];
            n2.m[0] = k1 * n1.m[6] + (half * n1.m[0] + s3 * s1);
            n2.m[4] = c3 * n1.m[4] + k1 * n1.m[1] - s3 * n1.m[7];
            n2.m[3] = k1 * n1.m[0] + c3 * s1 - s3 * n1.m[6];
            n2.m[5] = c3 * n1.m[5] - s3 * n1.m[8];
            f32 nmag = -mag;
            f32 mx = nmag * n2.m[2] + (half * n2.m[1] + half * n2.m[0]);
            f32 my = nmag * n2.m[5] + (half * n2.m[4] + half * n2.m[3]);
            f32 mz = nmag * n2.m[8] + (half * n2.m[7] + half * n2.m[6]);
            f32 o1x = Vx - mx;
            f32 o1y = Vy + my;
            f32 o1z = Vz - mz;
            ml::CVec3 out1;
            out1.x = o1x;
            out1.y = o1y;
            out1.z = o1z;
            ml::CVec3 out2;
            out2.x = Vx;
            out2.y = Vy;
            out2.z = Vz;
            if (mFollowTarget != 0) {
                cf::CfObject* src = mFollowTarget;
                ml::CVec3* rv = src->CfObject_getPosVector();
                out1.x += rv->x;
                out1.y += rv->y;
                out1.z += rv->z;
                out2.x += rv->x;
                out2.y += rv->y;
                out2.z += rv->z;
            }
            adv->setPos(&out1);
            adv->setLookat(&out2);
        }
    } else if (state == 0xA) {
        // Same recurrence as state 8's clear path (retail duplicates it).
        f32 Vx = tab0.base.x;
        f32 Vy = tab0.base.y;
        f32 Vz = tab0.base.z;
        f32 k1 = 0.0f;
        f32 half = 1.0f;
        f32 ax = u0->base.x;
        f32 ay = u0->base.y;
        f32 mag = (f32)__fabs((f64)u0->base.z);
        f32 s1 = SinFIdx(40.743664f * k1);
        f32 c1 = CosFIdx(40.743664f * k1);
        CamEventMtx m;
        m.m[0] = c1; m.m[1] = -s1; m.m[2] = k1;
        m.m[3] = s1; m.m[4] = c1; m.m[5] = k1;
        m.m[6] = k1; m.m[7] = k1; m.m[8] = half;
        f32 sn = SinFIdx(40.743664f * ax);
        f32 cs = CosFIdx(40.743664f * ax);
        CamEventMtx n1;
        n1.m[8] = k1 * m.m[2] + sn * k1 + cs * m.m[8];
        n1.m[7] = k1 * m.m[1] + sn * c1 + cs * m.m[7];
        n1.m[6] = k1 * m.m[0] + sn * s1 + cs * m.m[6];
        n1.m[2] = k1 * m.m[8] + (half * m.m[2] + k1 * m.m[5]);
        n1.m[1] = half * m.m[1] + k1 * m.m[4];
        n1.m[0] = k1 * m.m[6] + (half * m.m[0] + sn * s1);
        n1.m[4] = cs * m.m[4] + k1 * m.m[1] - sn * m.m[7];
        n1.m[3] = k1 * m.m[0] + cs * s1 - sn * m.m[6];
        n1.m[5] = cs * m.m[5] - sn * m.m[8];
        f32 s3 = SinFIdx(40.743664f * ay);
        f32 c3 = CosFIdx(40.743664f * ay);
        CamEventMtx n2;
        n2.m[8] = k1 * n1.m[2] + s3 * k1 + c3 * n1.m[8];
        n2.m[7] = k1 * n1.m[1] + s3 * c1 + c3 * n1.m[7];
        n2.m[6] = k1 * n1.m[0] + s3 * s1 + c3 * n1.m[6];
        n2.m[2] = k1 * n1.m[8] + (half * n1.m[2] + k1 * n1.m[5]);
        n2.m[1] = half * n1.m[1] + k1 * n1.m[4];
        n2.m[0] = k1 * n1.m[6] + (half * n1.m[0] + s3 * s1);
        n2.m[4] = c3 * n1.m[4] + k1 * n1.m[1] - s3 * n1.m[7];
        n2.m[3] = k1 * n1.m[0] + c3 * s1 - s3 * n1.m[6];
        n2.m[5] = c3 * n1.m[5] - s3 * n1.m[8];
        f32 nmag = -mag;
        f32 mx = nmag * n2.m[2] + (half * n2.m[1] + half * n2.m[0]);
        f32 my = nmag * n2.m[5] + (half * n2.m[4] + half * n2.m[3]);
        f32 mz = nmag * n2.m[8] + (half * n2.m[7] + half * n2.m[6]);
        f32 o1x = Vx - mx;
        f32 o1y = Vy + my;
        f32 o1z = Vz - mz;
        ml::CVec3 out1;
        out1.x = o1x;
        out1.y = o1y;
        out1.z = o1z;
        ml::CVec3 out2;
        out2.x = Vx;
        out2.y = Vy;
        out2.z = Vz;
        // With a source object present the pair goes through the
        // pointer-taking setters instead.
        if (mFollowTarget != 0) {
            adv->setPosOfs(mFollowTarget, &out1, 0);
            adv->setLookatOfs(mFollowTarget, &out2, 0);
        } else {
            adv->setPos(&out1);
            adv->setLookat(&out2);
        }
    }

    // One-shot active flag: push the unit-1 base value into the dynamic
    // object's scalar setter.
    if (flag) {
        adv->setFov(shake[1].base.x);
    }
    return result;
}


// Busy-range cam-event advance (called from CamEvtUpdateFrame). Advances the
// three shake tables, then pushes the current aim pair into the dynamic
// object obtained from the game manager: in demo mode (global cam table
// h00 set) the pair is composed from the same fixed 3x3 recurrence used by
// CamEvtUpdateFrame - base matrix from sin/cos of (k*1), stepped by the unit-0
// base axis (baseX, then baseY), with the unit-0 baseZ magnitude folded in -
// otherwise the raw table/unit base anchors are forwarded. Returns whether
// either shake table finished.
int CfCamEventManager::advanceBusy() {
    int flag = field_0x48 & 1;
    int ret = advanceEvent();
    if (flag != 0 && ret == 0) return 0;

    tab0.advance(flag);
    shake[0].advance(flag);
    shake[1].advance(flag);

    f32 wx = tab0.base.x;
    f32 wy = tab0.base.y;
    f32 wz = tab0.base.z;

    // vecB defaults to the table-0 base anchor (staged first, like retail).
    ml::CVec3 vB;
    vB.set(wx, wy, wz);
    ml::CVec3 vA;

    if (cfCamEventDataTable.h00 != 0) {
        // Demo mode: fold the unit-0 baseZ magnitude, force z to 1, and run
        // the two-step rotation over the unit-0 base axis.
        f32 mag = (f32)__fabs((f64)shake[0].base.z);
        shake[0].base.z = 0.0f;
        f32 bx = shake[0].base.x;
        f32 by = shake[0].base.y;

        f32 s1 = SinFIdx(40.743664f * 0.0f);
        f32 c1 = CosFIdx(40.743664f * 0.0f);
        f32 s2 = SinFIdx(40.743664f * bx);
        f32 c2 = CosFIdx(40.743664f * bx);
        CamEventMtx a;
        a.m[0] = c1; a.m[1] = -s1; a.m[2] = 0.0f;
        a.m[3] = s1; a.m[4] = c1; a.m[5] = 0.0f;
        a.m[6] = 0.0f; a.m[7] = 0.0f; a.m[8] = 1.0f;
        // Step the matrix in place through scalar temporaries (the macro's
        // two-matrix form costs stack slots retail does not spend).
        {
            f32 t6 = a.m[0] + s2 * a.m[1] + c2 * a.m[2];
            f32 t7 = a.m[3] + s2 * a.m[4] + c2 * a.m[5];
            f32 t8 = a.m[2] + s2 * a.m[5] + c2 * a.m[8];
            f32 t3 = a.m[0] + c2 * a.m[1] - s2 * a.m[6];
            f32 t4 = a.m[1] + c2 * a.m[4] - s2 * a.m[7];
            f32 t5 = a.m[2] + c2 * a.m[5] - s2 * a.m[8];
            f32 t0 = a.m[6] + a.m[0] + a.m[1];
            f32 t1 = a.m[7] + a.m[1] + a.m[4];
            f32 t2 = a.m[8] + a.m[2] + a.m[5];
            a.m[8] = t8; a.m[7] = t7; a.m[6] = t6;
            a.m[2] = t2; a.m[1] = t1; a.m[0] = t0;
            a.m[5] = t5; a.m[4] = t4; a.m[3] = t3;
        }
        f32 s3 = SinFIdx(40.743664f * by);
        f32 c3 = CosFIdx(40.743664f * by);
        // Reuse the same matrix storage for the second step (the stepped
        // values from step one are no longer needed).
        a.m[0] = c3; a.m[1] = -s3; a.m[2] = 0.0f;
        a.m[3] = s3; a.m[4] = c3; a.m[5] = 0.0f;
        a.m[6] = 0.0f; a.m[7] = 0.0f; a.m[8] = 1.0f;
        {
            f32 t6 = a.m[0] + s3 * a.m[1] + c3 * a.m[2];
            f32 t7 = a.m[3] + s3 * a.m[4] + c3 * a.m[5];
            f32 t8 = a.m[2] + s3 * a.m[5] + c3 * a.m[8];
            f32 t3 = a.m[0] + c3 * a.m[1] - s3 * a.m[6];
            f32 t4 = a.m[1] + c3 * a.m[4] - s3 * a.m[7];
            f32 t5 = a.m[2] + c3 * a.m[5] - s3 * a.m[8];
            f32 t0 = a.m[6] + a.m[0] + a.m[1];
            f32 t1 = a.m[7] + a.m[1] + a.m[4];
            f32 t2 = a.m[8] + a.m[2] + a.m[5];
            a.m[8] = t8; a.m[7] = t7; a.m[6] = t6;
            a.m[2] = t2; a.m[1] = t1; a.m[0] = t0;
            a.m[5] = t5; a.m[4] = t4; a.m[3] = t3;
        }
        f32 mx = 0.0f * a.m[1] + 0.0f * a.m[0]
            - mag * a.m[2];
        f32 my = 0.0f * a.m[4] + 0.0f * a.m[3]
            - mag * a.m[5];
        f32 mz = 0.0f * a.m[7] + 0.0f * a.m[6]
            - mag * a.m[8];
        vA.set(wx - mx, wy + my, wz - mz);
    } else {
        // Plain mode: forward both base anchors unchanged.
        vA = vB;
        vB.set(shake[0].base.x, shake[0].base.y,
               shake[0].base.z);
    }

    cf::CfCam* gm = cf::CfGameManager::getCameraDataBlock();
    cf::CfCamEvent* adv = dynamic_cast<cf::CfCamEvent*>(gm);
    adv->setPos(&vA);
    adv->setLookat(&vB);
    adv->setFov(shake[1].base.x);

    // Finished when either shake table raised its finish flag.
    return (tab0.flag_finish != 0) || (shake[0].flag_finish != 0);
}

// Stop all three shake tables (clear their active flags).
void CfCamEventManager::stopShake() {
    tab0.flag_active = 0;
    shake[0].flag_active = 0;
    shake[1].flag_active = 0;
}

// Forward shake state to the shared handler if the global cam state is alive.
int CamEvtForwardShakeFlag(FxParams* params, bool flag) {
    CfCamEventManager* g = cfCamEventManagerPtr;
    if (g != 0 && g->mFxList != 0) goto docall;
    return 0;
docall:
    return g->mFxList->alloc(params, flag);
}

void CamEvtLookupStateVal(int val) {
    CfCamEventManager* g = cfCamEventManagerPtr;
    if (g == nullptr || g->mFxList == 0) {
        return;
    }
    g->mFxList->clearClampFlags(val);
}

void CamEvtSearchStateVal(int val) {
    CfCamEventManager* g = cfCamEventManagerPtr;
    if (g == nullptr || g->mFxList == 0) {
        return;
    }
    g->mFxList->reset(val);
}

// bdat column reads as function-like macros: MWCC ignores inline hints for
// these helpers under the TU flags, and retail emits the truncated read
// (call + stw/lbz or stw/lhz stack temp) directly at each site.
#define getColH(table, col, row) ((u16)getBdatStringColumnValue(table, col, row))
#define getColB(table, col, row) ((u8)getBdatStringColumnValue(table, col, row))

// Snapshot a cam slot's four camera vectors into the raw 0x28-byte block
// layout retail builds on the stack before calling CamEvtDispatchState.
// Accessor order (0x10 / 0x34 / 0x1C / 0x58) matches retail.
#define slotSnapRaw(dst, slot) \
    do { \
        cf::CfCam* s = (cf::CfCam*)(slot); \
        (dst).v0 = *s->getTargetPos(); \
        (dst).v1 = *s->getFollowPos(); \
        (dst).v2 = *s->getDir(); \
        (dst).f_24 = s->getFov(); \
    } while (0)

// Initialize camera-event state from the Bdat table row `idx`.
//
// Two paths:
// 1. When the whole probe chain (columns 0xf4..0x114) is empty, a cam-table
//    entry at cfCamEventWeightTable[(u16)(col_11b + 5)] is seeded from columns
//    0x126/0x132 (angle / duration, divided by the cam-table speed divisor
//    and scaled by the sdata2 factor) and the shared handler is notified.
// 2. Otherwise the event-cam mode is programmed (getCamManagerData/80082008),
//    an optional slot snapshot is fed to CamEvtDispatchState, and up to six
//    per-frame rows are walked: runtime-built column names (ml::FixStr<16>
//    + format) feed two aim triplets through isEffectReady, and each row's
//    follow column seeds another cam-table entry.
void CamEvtProgramEventCam(int idx) {
    if (cfCamEventManagerPtr == 0) return;
    void* mgr = ::cf::CfBdat::spCurFldGimCamListFileData;
    if (idx < 1) return;
    if (idx > Bdat_GetMaxRow_B1EC(mgr)) return;


    // Probe chain: each deeper column is only read while all shallower ones
    // came back empty; `b` set means every probe column was empty.
    int b = 0, c = 0, d = 0, e = 0, f = 0;
    if (getBdatStringColumnValue(mgr, "pos1X", idx) == 0 &&
        getBdatStringColumnValue(mgr, "pos1Y", idx) == 0)
        f = 1;
    if (f && getBdatStringColumnValue(mgr, "pos1Z", idx) == 0) e = 1;
    if (e && getBdatStringColumnValue(mgr, "look1X", idx) == 0) d = 1;
    if (d && getBdatStringColumnValue(mgr, "look1Y", idx) == 0) c = 1;
    if (c && getBdatStringColumnValue(mgr, "look1Z", idx) == 0) b = 1;

    if (b) {
        // Seed a single cam-table entry from the deep columns.
        u8 v = getColB(mgr, "shake1Type", idx);
        u16 h3c = getColH(mgr, "shake1Stime", idx);
        u16 h38 = getColH(mgr, "shake1Etime", idx);
        // Retail quirk: v == 0 and v == 0xfffa both bail out.
        if (v == 0 || (u16)(v + 6) == 0 || h38 == 0) return;

        FxParams* entry = &cfCamEventWeightTable[(u16)(v + 5)];
        entry->holdInTime = (f32)h3c / 3e+01f;
        entry->durationAfterHoldIn = (f32)h38 / 3e+01f;
        f32 t = entry->durationAfterHoldIn;
        entry->leadInFadeTime = 0.2f * t;
        entry->tailFadeTime = 0.2f * t;

        CfCamEventManager* g = cfCamEventManagerPtr;
        if (g == 0) return;
        if (g->mFxList == 0) return;
        g->mFxList->alloc(entry, 0);
        return;
    }

    // Program the event-cam mode from column 0x19 (mode 2 forces the flag).
    cf::CfGameManager::getCamManagerData(8);
    u8 mode = getColB(mgr, "cammove", idx);
    cfCamEventManagerPtr->field_0x47 = 0;
    if (mode == 2) cfCamEventManagerPtr->field_0x47 = 1;
    cf::CfGameManager::notifyBattleSystem(8, mode, 0, 0, 0);

    // Mirror the dynamic-cast target's "busy" flag byte.
    u8 dynFlag = (getColB(mgr, "collision", idx) != 0);
    cf::CfCam* gm = cf::CfGameManager::getCameraDataBlock();
    cf::CfCamEvent* casted = dynamic_cast<cf::CfCamEvent*>(gm);
    if (casted != 0)
        casted->field_0x294 = dynFlag;

    u32 angle = 0;
    if (getColB(mgr, "startCutChange", idx) == 1) {
        CfCamEventManager* m = cfCamEventManagerPtr;
        cf::CfCam* slot0 = m->slots[0];
        if (slot0 != 0) {
            // Snapshot the current slot vectors and seed the pose solver
            // with them at table index 1.
            CamEventVecSrc snap;
            slotSnapRaw(snap, slot0);
            m->dispatchState(0, 1, &snap, 0);
        }
        angle = getColH(mgr, "startFrame", idx);
    }

    // Runtime-built column-name buffers. A single POD struct of 11 raw
    // FixStr-shaped slots so every access folds to a fixed sp offset
    // (retail never materialises pointers to them) and no implicit ctor is
    // generated; cleared field-by-field like retail.
    struct ColNameRaw { char s[16]; int len; };
    struct {
        ColNameRaw a, b, c, d, e, f2, g, h, i2, j, k;
    } nm;
    // Cast helper: region a raw slot as the real FixStr<16> for format().
    #define COLN(m) (*(ml::FixStr<16>*)&nm.m)
    nm.a.s[0] = 0; nm.a.len = 0;
    nm.b.s[0] = 0; nm.b.len = 0;
    nm.c.s[0] = 0; nm.c.len = 0;
    nm.d.s[0] = 0; nm.d.len = 0;
    nm.e.s[0] = 0; nm.e.len = 0;
    nm.f2.s[0] = 0; nm.f2.len = 0;
    nm.g.s[0] = 0; nm.g.len = 0;
    nm.h.s[0] = 0; nm.h.len = 0;
    nm.i2.s[0] = 0; nm.i2.len = 0;
    nm.j.s[0] = 0; nm.j.len = 0;
    nm.k.s[0] = 0; nm.k.len = 0;

    // The two aim triplets live across iterations in stack memory (retail
    // keeps them at sp+0x50 / sp+0x44); their addresses go to isEffectReady so
    // MWCC cannot cache them in FP registers across the blend calls.
    ml::CVec3 tripA;
    ml::CVec3 tripB;
    f32 lift = 0;

    // Walk the six per-frame rows. Loop exits early once row i (>1) has a
    // zero first-column value.
    for (int i = 1; i <= 6; i++) {
        COLN(a).format("pos%dX", i);
        COLN(b).format("pos%dY", i);
        COLN(c).format("pos%dZ", i);
        COLN(d).format("look%dX", i);
        COLN(e).format("look%dY", i);
        COLN(f2).format("look%dZ", i);
        COLN(g).format("fov%d", i);
        COLN(h).format("cam%dTime", i);
        COLN(i2).format("shake%dType", i);
        COLN(j).format("shake%dStime", i);
        COLN(k).format("shake%dEtime", i);

        u16 colA = getColH(mgr, COLN(h).mString, idx);
        int haveNext = 1;
        if (i < 6) {
            // Peek at row i+1's follow column to pick the blend mode.
            COLN(h).format("cam%dTime", i + 1);
            u16 colNext = getColH(mgr, COLN(h).mString, idx);
            haveNext = (colNext == 0);
        }
        if (i > 1 && colA == 0) break;

        // Two scaled aim triplets (sdata2 factor x signed halfword column).
        tripA.x = 0.01f * (f32)(s16)getColH(mgr, COLN(a).mString, idx);
        tripA.y = 0.01f * (f32)(s16)getColH(mgr, COLN(b).mString, idx);
        tripA.z = 0.01f * (f32)(s16)getColH(mgr, COLN(c).mString, idx);
        tripB.x = 0.01f * (f32)(s16)getColH(mgr, COLN(d).mString, idx);
        tripB.y = 0.01f * (f32)(s16)getColH(mgr, COLN(e).mString, idx);
        tripB.z = 0.01f * (f32)(s16)getColH(mgr, COLN(f2).mString, idx);
        u8 colAc = getColB(mgr, COLN(g).mString, idx);
        lift = (f32)colAc;
        int nextMode = (haveNext != 0) ? 4 : 0;

        // First frame of mode-1 runs an extra blend at mode 0.
        if (mode == 1 && i == 1) {
            cf::CfGameManager::isEffectReady((u32)(u16)angle,
                                                  &tripA, &tripB, 0, lift);
            angle += 1;
        }
        cf::CfGameManager::isEffectReady((u32)(u16)angle,
                                              &tripA, &tripB, nextMode, lift);

        // Optional per-row cam-table entry (follow column w70 -> index,
        // w5c -> duration).
        u8 w84 = getColB(mgr, COLN(i2).mString, idx);
        u16 w70 = getColH(mgr, COLN(j).mString, idx);
        u16 w5c = getColH(mgr, COLN(k).mString, idx);
        u16 nextIdx = angle + w70;
        if (w84 != 0 && (u16)(w84 + 6) != 0 && w5c != 0) {
            FxParams* e2 = &cfCamEventWeightTable[(u16)(w84 + 5)];
            e2->holdInTime = (f32)nextIdx / 3e+01f;
            e2->durationAfterHoldIn = (f32)w5c / 3e+01f;
            f32 t2 = e2->durationAfterHoldIn;
            e2->leadInFadeTime = 0.2f * t2;
            e2->tailFadeTime = 0.2f * t2;
            CfCamEventManager* g = cfCamEventManagerPtr;
            if (g != 0 && g->mFxList != 0)
                g->mFxList->alloc(e2, 0);
        }
        angle += colA;
    }

    // Tail: program the final blend from the last row's values.
    u8 col1c5 = getColB(mgr, "endCutChange", idx);
    CfCamEventManager* g = cfCamEventManagerPtr;
    g->field_0x42 = (col1c5 != 0);
    g->field_0x44 = getColH(mgr, "resetFrame", idx);
    g->field_0x46 = 1;
    if (g->field_0x42 != 0 && g->field_0x44 != 0) {
        cf::CfGameManager::isEffectReady((u32)(u16)angle,
                                              &tripA, &tripB, 4, lift);
        CfCamEventManager* m = cfCamEventManagerPtr;
        cf::CfCam* slot0 = m->slots[0];
        angle += m->field_0x44;
        if (slot0 != 0) {
            // Feed the freshly blended vectors into the pose solver.
            CamEventVecSrc snap;
            slotSnapRaw(snap, slot0);
            m->dispatchState((u16)angle, 4, &snap, 0);
        }
    } else {
        cf::CfGameManager::isEffectReady((u32)(u16)angle,
                                              &tripA, &tripB, 0, lift);
    }
    cf::CfGameManager::notifyCameraManager();
}


bool CamEvtGetFl46() {
    bool result = false;
    if (cfCamEventManagerPtr) {
        result = cfCamEventManagerPtr->field_0x46;
    }
    return result;
}

// Per-frame cam-event advance (state machine). Dispatches the slot's
// table+0x20 update, then - when the cam update returned true, the state is
// 2 and the global flag is clear - validates two camera vector squared-
// lengths: each is clamped to [-1.0f, 1.0], range-checked (with an
// nw4r warning on violation), acos'd and compared against a threshold; when
// both angles are within the threshold r30 is cleared. Retail computes the
// squared lengths with paired-single dot products over a 12-word block copy.
void CfCamEventManager::checkAimAngles() {
    if (field_0x3C == 1) {
        cf::CfCam* s0 = slots[0];
        if (s0 != 0) {
            s0->frameDriver();
        }
    }

    cf::CfCam* slot = slots[field_0x3C];
    if (slot == 0) return;

    u8 flag = 0;
    if (cfCamEventManagerPtr != 0) flag = cfCamEventManagerPtr->field_0x46;

    int updateResult = updateFrame();
    if (updateResult != 0) {
        if (field_0x3C == 2 && flag == 0) {
            // Snapshot the slot's camera-vector block before the update call;
            // the squared lengths below are recomputed from the snapshot.
            CamEventData data = *(CamEventData*)slot->mCamera;
            slot->frameDriver();

            ml::CVec3 a = data.v0;
            ml::CVec3 b = data.v1;

            // Squared lengths of the two camera triplets.
            f32 lenSqA = a.x * a.x + a.y * a.y + a.z * a.z;
            f32 lenSqB = b.x * b.x + b.y * b.y + b.z * b.z;

            // Clamp lenSqA to [-1.0f, 1.0f], then validate
            // the range (nw4r warning on violation).
            if (lenSqA < -1.0f) {
                lenSqA = -1.0f;
            } else if (lenSqA > 1.0f) {
                lenSqA = 1.0f;
            }
            // Retail only re-validates the second triplet when the first
            // angle EXCEEDS the threshold; r30 clears only when both angles
            // are above it.
            f32 a1 = nw4r::math::AcosRad(lenSqA);
            if (a1 > 5.0f * ml::deg2rad) {
                if (lenSqB < -1.0f) {
                    lenSqB = -1.0f;
                } else if (lenSqB > 1.0f) {
                    lenSqB = 1.0f;
                }
                f32 a2 = nw4r::math::AcosRad(lenSqB);
                if (a2 <= 5.0f * ml::deg2rad) {
                    updateResult = 0;
                }
            }
        } else {
            slot->frameDriver();
        }
    }

    if (updateResult != 0) {
        cf::CfGameManager::cleanupMapEffects();
        cf::CfMapEffectManager::pushFlash(1e+01f, 1.0f);
    }

    if (mFxList != 0) {
        mFxList->update();
        // Retail reloads the slot pointer and its vector block here.
        cf::CfCam* tail =
            slots[field_0x3C];
        mFxList->apply(tail->mCamera);
    }
}


