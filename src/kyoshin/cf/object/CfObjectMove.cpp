// Auto-scaffolded catalog TU for kyoshin/cf/object/CfObjectMove
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

#include "kyoshin/harness_catalog.hpp"
#include "monolib/coli/code_804B2FF0.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectMoveHelpers.hpp"
#include "kyoshin/cf/CfCamEventApi.hpp"
#include "kyoshin/cf/CCharEffectHelpers.hpp"
#include "kyoshin/cf/CfTFile.hpp"

#include "kyoshin/cf/CfResObjImpl.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
// no shield needed (CfResObjImpl.hpp decl spelling aligned).
// Owning-class virtuals for the +0xC4 target (CActParamAnim family: this TU's
// mTargetC4 is the +0xD0 CActParamAnimGame). The former three declaration
// shields have been removed: CActParamAnim.hpp now declares startAnimSlot with
// the canonical (void*, int, int, int, int) shape used by this TU and its other
// callers, and the ScnRes_VertRayForward_E398 / simGetLeafActData forms visible
// here already agree. Scn_FindCamItem is unified on `void*(void*, int)`;
// no declaration is renamed around this include any more.
// Canonical declarations live with their owning headers only.
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CtrlEnemy.hpp"
#include "kyoshin/cf/CtrlNpc.hpp"
#include "kyoshin/cf/CtrlPc.hpp"

#include "monolib/math.hpp"
#include "monolib/util/MemManager.hpp"
#include <nw4r/math.h>
#include <math.h>
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"

// Novtable dispatch view of cf::CfCam through slot +0x60 (cfCam_loadUnk164).
// Full CfCam.hpp cannot be included in this TU: its extern "C" imports clash
// with CActParamAnim.hpp (copyVec3Words / ScnRes_CopyEntryMid return types). Slot
// names and arity match the owning class; never constructed here.
namespace cf {
class __declspec(novtable) CfCam {
public:
    virtual ~CfCam();                               // 0x08
    virtual void resetCamEntry(int arg);            // 0x0C
    virtual void* cfCam_getPlus1C();                  // 0x10
    virtual void cfCam_copyToPlus28(void* src);          // 0x14
    virtual void cfCam_updFollowPos(void* arg, float f); // 0x18
    virtual void* cfCam_nestedPlus118();                  // 0x1C
    virtual void frameDriver(float f);            // 0x20
    virtual void cfCam_nopVirt24();                   // 0x24
    virtual void resetCamConsts();                   // 0x28
    virtual void* cfCam_copyToPlus10(void* src);         // 0x2C
    virtual void* cfCam_getPlus10();                  // 0x30
    virtual void* cfCam_getPlus40();                  // 0x34
    virtual void cfCam_initFollowS(void* src);          // 0x38
    virtual void cfCam_setFollowD(float f);            // 0x3C
    virtual void cfCam_storeUnk08(int arg);            // 0x40
    virtual void* cfCam_returnZero();                  // 0x44
    virtual void cfCam_copyCamState(CfObject* src);      // 0x48
    virtual void camPluginNoopV4C();                   // 0x4C
    virtual void camPluginNoopV50();                   // 0x50
    virtual void camPluginNoopV54();                   // 0x54
    virtual float cfCam_get1E0Again();                  // 0x58
    virtual void cfCam_setFollowTg(void* target);       // 0x5C
    virtual void* cfCam_loadUnk164();                  // 0x60
};
} // namespace cf

// Shared Ctrl* movement-target prefix (CtrlEnemy/Npc/Pc/Pad/Remote):
// dtor at +0x08, reset at +0x0C (CtrlEnemy_UnkFunc_8008772C family). Two
// real virtuals only - no dummy pad slots. Used for mTarget6C0 +0x0C.
namespace cf {
class __declspec(novtable) CtrlMoveTarget {
public:
    virtual ~CtrlMoveTarget();
    virtual void resetMoveTarget();  // +0x0C
};
} // namespace cf



// typed data sections - source shape for retail bytes (replaces absorb blobs)
__attribute__((used)) const char lbl_eu_804FC550[0x20] = "mapATR\0def_mount\0bat_mount";


// Forward declarations of functions defined below in retail order.
void CfObjectMove_tickSpeed(cf::CfObjectMove* moveObj);
void CfObjectMove_refreshPosition(cf::CfObjectMove* moveObj);
void CfObjectMove_relaySubB0Slot38(cf::CfObjectMove* moveObj);
void CfObjectMove_relaySubB0Slot3C(cf::CfObjectMove* moveObj, u32 id, u32 flag);

namespace cf {


CfObjectMove::CfObjectMove() {
    // Base CfObjectModel ctor runs first, then MWCC stores the CfObjectMove
    // vtable. Then the +0xD0 CActParamAnimGame sub-object and the +0x60C region are
    // constructed, the flags/fields are initialized (mFlags6C9 becomes
    // 0x14: top3 cleared, bits 4-1 = 0b1010, bit 0 cleared), the
    // 0x70C/0x710/0x6F8 arrays are zeroed, and the base vtable slot +0x18
    // (applyStateFlags) is invoked with flag 3.
    mTarget[0] = 0;
    __ct__Q22cf17CActParamAnimGameFv((cf::CActParamAnimGame*)_D0);
    ColiNodeInit(_60C_region);
    mTarget6C0 = 0;
    mField6C4 = 1;
    mField6C8 = -1;
    mMode6C9.top3 = 0;
    mMode6C9.mid4 = 5;
    mMode6C9.b0 = 0;
    _6CA = -1;
    field_6CC = 1;
    field_6CE = -1;
    field_6CF = -1;
    _6D0 = 0;
    mField6D4 = 0;
    mField6D8 = 0;
    mField6DC = 0;
    float f = 0.0f;
    mField6E4 = f;
    mField6E8 = f;
    mField6EC = f;
    mMoveSpeed = f;
    _6F4 = 0;
    mField700 = 0;
    mField704 = 0;
    mField708 = 0;
    _714 = 0;
    mField718 = f;
    mTarget[2] = 0;
    mTarget[1] = 0;
    memset(field_70C, 0, sizeof(field_70C));
    memset(field_710, 0, sizeof(field_710));
    memset(mField6F8, 0, sizeof(mField6F8));
    applyStateFlags(3);
}
} // namespace cf

namespace cf {

cf::CfObjectMove::~CfObjectMove() {
    // MWCC restores the CfObjectMove vtable, then the virtual teardown
    // (slot +0x68), region detach, then the hand-rolled member destructor
    // chain (region at +0x60C, CActParamAnimGame at +0xD0) with the retail
    // flag literals; MWCC appends the base dtor and delete-flag wrapper.
    CfObject_releaseMoveTargets();
    if (sEneColiProbe != 0) {
        Coli_ListRemoveNode(sEneColiProbe, (void*)this->_60C_region);
    }
    __dt__804B095C((void*)this->_60C_region, -1);
    __dt__Q22cf17CActParamAnimGameFv((void*)_D0, -1);
}
} // namespace cf

namespace cf {

// Slot 0x60: per-frame move update.
void cf::CfObjectMove::CfObject_UnkVirtualFunc4() {
    // Per-frame movement update: run the base position/state pair, then (when
    // no menu/battle state is active) refresh the movement (CfObjectMove_refreshPosition) and
    // release the two +0xC8/+0xCC targets. With a model sub-object present the
    // +0x1AC slot forwards the +0xB4/+0xB8 words, and the +0x38 sub-object
    // receives the mode-dependent advance notification before the movement
    // value is fed to the CCharEffect slot helper.
    this->CfObject_refreshSubB0();
    this->CfObject_updateMoveRate();
    if (cf::CfGameManager::isSceneLoading() == 0) {
        CfObjectMove_refreshPosition(this);
        // Pointer-induction release walk (retail steps the slot pointer by 4
        // with a separate counter).
        void** slot;
        int i = 0;
        slot = &this->mTarget[1];
        while (i < 2) {
            if (*slot != 0) {
                tickAnimFrame(*slot);
            }
            i++;
            slot++;
        }
    }
    if (CfModel_GetFlag7A8(this) != 0) {
        u32 b4 = (u32)this->field_B4;
        if (b4 != 0) {
            this->CfObjectModel_bindModelTo((cf::CfObject*)b4, this->field_B8);
        }
    }
    int pointEnable = 0;
    int cond = 0;
    int effReady = 0;
    int scaleHi = 0;
    if (this->mSubObj38 != 0) {
        // Global-mode gate: the two flag reads are kept separate (volatile
        // casts; the extern itthis is non-volatile to match CSystemWindow.hpp
        // and the CUICfManager.cpp definition) so MWCC emits the retail double
        // lwz of gmGameFlags (r0 for the mode test, r5 for the +0x40000
        // advance gate).
        u32 g0 = *(volatile u32*)&gmGameFlags;
        u32 g1 = *(volatile u32*)&gmGameFlags;
        cond = (g0 & 0x02040000) != 0;
        if ((g0 & 0x10000000) != 0) {
            cond = 0;
        }
        if (cond == 0) {
            this->mSubObj38->updateState();
        } else if (((this->unk64 & 0x8) != 0 || (this->unk64 & 0x4) != 0) && (g1 & 0x40000) != 0) {
            this->mSubObj38->updateState();
        }
        if ((this->unk64 & 0x2) != 0 || (this->unk64 & 0x4) != 0) {
            if (this->mSubObj98 != 0) {
                effReady = (this->mSubObj98->field_7A4 & 0x04000000) == 0;
            }
            if (((cf::CfSubObj38Slots*)this->mSubObj38)->getCharEffect() != 0) {
                if (this->mSubObj98 != 0) {
                    if (((CScnItemModel*)this->mSubObj98)->vfunc4C() > 0.9f) {
                        scaleHi = 1;
                    }
                }
if (cond == 0 && this->CfObject_checkSubReady() != 0 && effReady != 0 && scaleHi == 0) {
                    pointEnable = 1;
                }
                int q = ((cf::CfSubObj38Slots*)this->mSubObj38)->getCharEffect();
                CharEffSetPointEnabled((::CCharEffect*)q, pointEnable);
            }
        }
    }
}
} // namespace cf

namespace cf {


// Slot 0x6C override.
void cf::CfObjectMove::CfObject_UnkVirtualFunc7() {
    // Forward to the sub-object's vtable slot +0xA8 (tail virtual call).
    // No-arg CScnItemModel::getEffectActOwner matches retail's leave-r4-live
    // bctr (CfObject::syncMoveTarget would load r4).
    cf::CfObject* sub = (cf::CfObject*)this->mSubObj38;
    if (sub != 0) {
        reinterpret_cast<CScnItemModel*>(sub)->getEffectActOwner();
    }
}
} // namespace cf

namespace cf {

// Slot 0x68: release the movement targets.
void cf::CfObjectMove::CfObject_releaseMoveTargets() {
    // Teardown pair (vtable +0x17C then +0x178), then release the C4 target
    // (vtable +0xE0) and the NPC movement target (vtable +0x8, flag 1),
    // clearing both pointers.
    this->CfObjectModel_releaseModelList();  // vtable +0x17C
    this->CfObjectModel_releaseModelSub();  // vtable +0x178
    if (this->mTarget[0] != 0) {
        // C4 target is the +0xD0 CActParamAnimGame: +0xE0 is CActParamAnim::
        // initAnimState (retail table lbl_eu_80526458, method 54).
        reinterpret_cast< ::CActParamAnim*>(this->mTarget[0])->initAnimState();
        this->mTarget[0] = 0;
    }
    if (this->mTarget6C0 != 0) {
        // Redundant nested check mirrors retail's two beq targets.
        if (this->mTarget6C0 != 0) {
            reinterpret_cast<cf::CObjectState*>(this->mTarget6C0)->setStateBitMask(1);
        }
        this->mTarget6C0 = 0;
    }
}
} // namespace cf

namespace cf {

// Slot 0x178: release the model sub-object (base impl is CfObjectModel's
// out-of-line UnkVirtualFunc1 body).
void cf::CfObjectMove::CfObjectModel_releaseModelSub() {
    this->CfObjectMove_releaseSlotById(0);
    this->CfObjectMove_releaseSlotById(1);
    for (int i = 0; i < 2; i++) {
        void* t = this->mTarget[i + 1];
        // Redundant nested checks mirror retail's three beq targets (MWCC
        // keeps them; the final clear only runs when the first two pass).
        if (t != 0) {
            if (t != 0) {
                if (t != 0) {
                    reinterpret_cast<cf::CObjectState*>(t)->setStateBitMask(1);
                }
                this->mTarget[i + 1] = 0;
            }
        }
    }
    cf::CfObject* sub = (cf::CfObject*)this->mSubObj38;
    if (sub != 0 && this->mFieldC0 != 0) {
        if (((cf::CfSubObj38Slots*)sub)->getCharEffect() != 0) {
            int r = ((cf::CfSubObj38Slots*)this->mSubObj38)->getCharEffect();
            CharEffDetachBySubId((::CCharEffect*)r, (CScnItemModel*)this->mSubObj98);
        }
    }
    this->CfObjectModel::CfObjectModel_releaseModelSub();
    this->mFlags68 &= ~0x4;
    ColiNodeReleaseBuffer(this->_60C_region);
    if (this->mTarget[0] != 0) {
        // Same owning-class slot as above (CActParamAnim +0xE0).
        reinterpret_cast< ::CActParamAnim*>(this->mTarget[0])->initAnimState();
        this->mTarget[0] = 0;
    }
}
} // namespace cf

namespace cf {


// Slot 0x17C: release the model lists.
void cf::CfObjectMove::CfObjectModel_releaseModelList() {
    // Refresh the two animation slots (+0x1CC before the release work,
    // +0x1C8 after), releasing both model lists (+0x9C from the base class
    // and +0x6D4) through the C4 target, then hop the +0xB0 sub-object's
    // vtable slot +0x24.
    this->CfObjectMove_detachModelList();
    // The base class declares +0x9C as a packed u32 resource word; the model
    // list handle is stored in that word.
    u32& list9C = this->field_0x9C;
    if (list9C != 0) {
        if (this->mTarget[0] != 0) {
            releaseAnimObj(this->mTarget[0], reinterpret_cast<void*>(list9C));
        }
        Scn_IsAnimActiveOrNull((CScnItemModel*)list9C);
        list9C = 0;
    }
    if (this->mField6D4 != 0) {
        if (this->mTarget[0] != 0) {
            releaseAnimObj(this->mTarget[0], this->mField6D4);
        }
        Scn_IsAnimActiveOrNull((CScnItemModel*)this->mField6D4);
        this->mField6D4 = 0;
    }
    // Base +0x17C (Model's empty releaseModelList), called non-virtually.
    this->CfObjectModel::CfObjectModel_releaseModelList();
    this->CfObjectMove_dropMoveRequest();
    reinterpret_cast<cf::CfResImpl*>(this->mSubObjB0)->CfResObj_noop24();
}
} // namespace cf


namespace cf {


void cf::CfObjectMove::CfObjectMove_detachModelList() {
    // When the model list (0x6D8) is present, notify each of the two
    // +0xC8/+0xCC targets, release the list, and clear the list fields.
    if (mField6D8 != 0) {
        for (int i = 0; i < 2; i++) {
            ::CActParamAnim* t = (::CActParamAnim*)mTarget[i + 1];
            if (t != 0) {
                releaseAnimObj(t, mField6D8);
            }
        }
        Scn_IsAnimActiveOrNull((CScnItemModel*)mField6D8);
        mField6D8 = 0;
        mField704 = 0;
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::CfObjectMove_dropMoveRequest() {
    // Forward to the +0xB0 sub-object's vtable slot +0x44, then clear the
    // two resource-request fields (retail stores 0 to +0x6DC / +0x6E0).
    reinterpret_cast<cf::CfResImpl*>(mSubObjB0)->CfResObj_noop44();
    mField6DC = 0;
    mField6E0 = 0;
}
} // namespace cf



extern "C" void CfObjectMove_setMoveSpeedGated(cf::CfObjectMove* moveObj, float value) {
    // Busy flag (bit 28 of mFlags68) gates the speed set; otherwise clear
    // bit 0x800 and set bits 0x100000+0x400.
    if ((moveObj->mFlags68 & 0x10000000) != 0) {
        return;
    }
    moveObj->mMoveSpeed = value;
    moveObj->mFlags68 = (*(volatile u32*)&moveObj->mFlags68 & ~0x800u) | 0x100400u;
}


extern "C" void CfObjectMove_setMoveSpeed(cf::CfObjectMove* moveObj, float value) {
    // Unconditional speed set (sibling of CfObjectMove_setMoveSpeedGated without the busy
    // gate): store f1 to mMoveSpeed (+0x6F0), clear bit 0x400 of mFlags68
    // (rlwinm r0,r0,0,22,20) and set bit 0x800 (ori).
    moveObj->mMoveSpeed = value;
    moveObj->mFlags68 = (moveObj->mFlags68 & ~0x400u) | 0x800u;
}

extern "C" void CfObjectMove_attachMoveRegion(cf::CfObjectMove* moveObj) {
    // Set bits 20+13 of mFlags68 (clearing bit 14 first), then notify
    // the +0x98 sub-object and attach the position region.
    u32 flags = moveObj->mFlags68;
    moveObj->mFlags68 = (flags & ~0x4000u) | 0x00102000u;
    if (moveObj->mSubObj98 != 0) {
        simSetFlag2OnTree((CScnItemModel*)moveObj->mSubObj98, 1);
    }
    if (sEneColiProbe != 0) {
        ColiListAppend(sEneColiProbe, moveObj->_60C_region);
    }
}

void CfObjectMove_detachMoveRegion(cf::CfObjectMove* moveObj) {
    // Set bit 14 of mFlags68 (clearing bit 13 first; retail keeps both ops).
    // When the global flag bit 26 is set, also clear bit 14 and copy the
    // shared speed constant to +0xA4. Finally detach the position region.
    u32 flags = moveObj->mFlags68;
    flags = (flags & ~0x2000u) | 0x4000u;
    moveObj->mFlags68 = flags;
    if (gmPauseFlags & 0x04000000u) {
        // const-declared SDA global: MWCC hoists the lfs above the flag
        // store and keeps the stw/stfs order, matching retail exactly.
        float v = 0.0f;
        moveObj->mFlags68 = flags & ~0x4000u;
        moveObj->mMoveRates.x = v;
    }
    if (sEneColiProbe != 0) {
        Coli_ListRemoveNode(sEneColiProbe, moveObj->_60C_region);
    }
}

namespace cf {



// Retail CfObjectMove_resetMoveSpeed: clear bits 0xC00 of mFlags68 (rlwinm r0,r0,0,22,19)
// and reset the movement speed to the shared constant. (The old
// setMoveSpeed/resetMoveSpeed method bodies duplicated the already-FULL
// CfObjectMove_setMoveSpeed twin and this retail body; retail keeps one unmangled copy.)
extern "C" void CfObjectMove_resetMoveSpeed(cf::CfObjectMove* moveObj) {
    u32 flags = moveObj->mFlags68;
    f32 value = 0.0f;
    moveObj->mMoveSpeed = value;
    moveObj->mFlags68 = flags & ~0xC00;
}
} // namespace cf

namespace cf {
extern "C" void CfObjectMove_setSubB0ScaledRate(cf::CfObjectMove* moveObj, float v) {
    cf::CfResImpl* o = (cf::CfResImpl*)(moveObj->mSubObjB0);
    o->field_04 = 30.0f * v;
}
} // namespace cf

int CfObjectMove_testMoveProximity(cf::CfObjectMove* moveObj) {
    // Distance/state check for the movement update (called by CfObjectMove_tickSpeed):
    // resolves the scene object, then depending on the mFlags68 bits either
    // attaches the position region to the scene's target vector (bit 2), or
    // compares the squared distance between the position-query result and the
    // scene target against a threshold (bit 8), or attaches with a fallback
    // distance that grows when the camera/player differs from the object. The flag
    // tests are normalized through the double-cntlzw booleanize idiom (the
    // retail booleanizes each bit test twice) - written with the __cntlzw
    // builtin exactly as CfObjectImplWalker.cpp does.
    cf::CfResScene10C* res;
    int result = 0;
    res = (cf::CfResScene10C*)Scn_FindCamItem((void*)CfRes_getD80Flag(), -1);
    if (res != 0) {
        cf::CfResScene10C* scene = res;
        u32 flags = moveObj->unk64;
        if (((u32)__cntlzw((u32)__cntlzw(flags & 0x4) >> 5) >> 5) != 0) {
            u32 w = moveObj->mField6B4;
            moveObj->mField6B4 = w | 0x1000;
            result = ColiCheckMoveRadius(moveObj->_60C_region, &scene->x, 0, 0, 1.0f);
            moveObj->mField6B4 &= ~0x1000;
        } else {
            if (((u32)__cntlzw((u32)__cntlzw(flags & 0x100) >> 5) >> 5) != 0) {
                const nw4r::math::VEC3* pos =
                    (const nw4r::math::VEC3*)moveObj->CfObject_getPosVector();
                nw4r::math::VEC3 scratch;
                nw4r::math::VEC3 delta;
                nw4r::math::VEC3* pDelta = &delta;
                nw4r::math::VEC3* pScratch = &scratch;
                nw4r::math::VEC3Sub(pDelta, (const nw4r::math::VEC3*)&scene->x, pos);
                // Retail materializes the diff to a second stack slot before
                // the length-sq (MWCC emits the lfs/stfs round-trip for the
                // inline-asm output hand-off; component-wise so the copy
                // stays in the float domain).
                scratch.x = delta.x;
                scratch.y = delta.y;
                scratch.z = delta.z;
                f32 distSq = nw4r::math::VEC3LenSq(pScratch);
                result = distSq < 3.2399998f;
            } else {
                f32 dist = 0.4f;
                if (CamEvtBusyChk() != 0) {
                    // Retail calls getCameraDataBlock (0x80082B7C; camera
                    // block at CfGameManager+0xB0). The old func_800821F8
                    // placeholder name was a misattribution: 0x800821F8 is
                    // retail CfGameManager::setObjectFlags64 (a void setter).
                    UnkClass_800821F8* mgr = cf::CfGameManager::getCameraDataBlock();
                    if (mgr == 0 || (void*)moveObj != reinterpret_cast<cf::CfCam*>(mgr)->cfCam_loadUnk164()) {
                        dist += 1.4f;
                    }
                } else if ((void*)moveObj != cf::CfGameManager::getPlayer(0)) {
                    dist += 1.4f;
                }
                result = ColiCheckMoveRadius(moveObj->_60C_region, &scene->x, 1, 0, dist);
            }
        }
    }
    return result;
}


// Movement-speed update on the +0xA8 float. With a non-zero arg the speed is
// decreased by 0.1f and clamped below at 0.0f. With a
// zero arg, flag bit 23 of mFlags68 selects either an approach toward
// 0.7f (epsilon-snap via ml::epsilon, then step down by
// 0.03f or up by 0.06f, clamped at the target) or a
// plain increase clamped at 1.0f.
void CfObjectMove_updateSpeedA8(cf::CfObjectMove* moveObj, u32 arg) {
    if (arg != 0) {
        moveObj->mMoveRates.y -= 0.1f;
        if (moveObj->mMoveRates.y < 0.0f) {
            moveObj->mMoveRates.y = 0.0f;
        }
        return;
    }
    if ((moveObj->mFlags68 & 0x00800000) != 0) {
        if (ml::math::abs(moveObj->mMoveRates.y - 0.7f) <= ml::epsilon) {
            moveObj->mMoveRates.y = 0.7f;
        }
        if (moveObj->mMoveRates.y > 0.7f) {
            moveObj->mMoveRates.y -= 0.03f;
            if (moveObj->mMoveRates.y < 0.7f) {
                moveObj->mMoveRates.y = 0.7f;
            }
        } else {
            moveObj->mMoveRates.y += 0.06f;
            if (moveObj->mMoveRates.y > 0.7f) {
                moveObj->mMoveRates.y = 0.7f;
            }
        }
    } else {
        moveObj->mMoveRates.y += 0.06f;
        if (moveObj->mMoveRates.y > 1.0f) {
            moveObj->mMoveRates.y = 1.0f;
        }
    }
}

namespace cf {




// Slot 0x64: movement-rate update.
void cf::CfObjectMove::CfObject_updateMoveRate() {
    float v = Scn_GetFrameDelta(gmScene);

    // while the clamp-path clears re-read the member - retail reloads
    // mFlags68 (lwz r0,0x68) at each clear, so keep the test value separate.
    // :: on the constants avoids the namespace-cf copy (mangled
    // 0.0f__2cf) so the SDA relocs keep the retail names.
    u32 flags = this->mFlags68;
    if ((flags & 0x4000) != 0) {
        // Decreasing state: step the +0xA4 rate down toward the low clamp.
        // mFlags68 is reloaded at each clamp path, matching retail.
        float f = this->mMoveRates.x - 0.05f * v;
        this->mMoveRates.x = f;
        if (f <= 0.0f) {
            this->mMoveRates.x = 0.0f;
            this->mFlags68 &= ~0x4000;
            if (sEneColiProbe != 0) {
                Coli_ListRemoveNode(sEneColiProbe, this->_60C_region);
            }
        }
    } else if ((flags & 0x2000) != 0) {
        // Increasing state: step the +0xA4 rate up toward the high clamp.
        float f = this->mMoveRates.x + 0.05f * v;
        this->mMoveRates.x = f;
        if (f >= 1.0f) {
            this->mMoveRates.x = 1.0f;
            this->mFlags68 &= ~0x2000;
            if (sEneColiProbe != 0) {
                ColiListAppend(sEneColiProbe, this->_60C_region);
            }
        }
    }
    if (this->mSubObj98 != 0) {
        float spd = this->mMoveSpeed;
        if (spd == 0.0f) {
            spd = 1.0f;
        }
        float factor = 1.0f / spd;
        u32 flags2 = this->mFlags68;
        if ((flags2 & 0x800) != 0) {
            // Move the +0xA0 position toward the high clamp.
            float f = factor * v + this->field_A0;
            this->field_A0 = f;
            if (f >= 1.0f) {
                this->field_A0 = 1.0f;
                this->mFlags68 &= ~0x800;
            }
        } else if ((flags2 & 0x400) != 0) {
            // Move the +0xA0 position toward the low clamp.
            float f = this->field_A0 - factor * v;
            this->field_A0 = f;
            if (f <= 0.0f) {
                this->field_A0 = 0.0f;
                this->mFlags68 &= ~0x400;
            }
        }
        CfObjectMove_tickSpeed(this);
    }
}
} // namespace cf

void CfObjectMove_tickSpeed(cf::CfObjectMove* moveObj) {
    if (moveObj->mSubObj98 == 0) {
        return;
    }
    if ((*(volatile u32*)&gmGameFlags & 0x02040000) == 0) {
        u32 flags = moveObj->unk64;
        if ((flags & 0x2) != 0 || (flags & 0x4) != 0 || (flags & 0x8) != 0 ||
            (flags & 0x80000000u) != 0 || (flags & 0x100) != 0) {
            int r = 0;
            if (moveObj->_6F4 != 0 || CfObjectMove_testMoveProximity(moveObj) != 0) {
                r = 1;
            }
            CfObjectMove_updateSpeedA8(moveObj, r);
        }
    }
    float v = 1.0f - moveObj->mMoveRates.z * (moveObj->mMoveRates.y *
              ((1.0f - moveObj->field_A0) * moveObj->mMoveRates.x));
    if (v > 0.0f) {
        if ((moveObj->mFlags68 & 0x100000) != 0) {
            CfModel_SyncVisFlag(moveObj, 1);
        }
    }
    moveObj->mField718 = v;
    reinterpret_cast<CScnItemModel*>(moveObj->mSubObj98)->vfunc48(v);
    cf::CfObject* sub = (cf::CfObject*)moveObj->mSubObj38;
    if (sub != 0) {
        if (((cf::CfSubObj38Slots*)sub)->getCharEffect() != 0) {
            int r = ((cf::CfSubObj38Slots*)moveObj->mSubObj38)->getCharEffect();
            CharEffSetSlotFloat((void*)r, 1.0f - v);
        }
    }
}


void CfObjectMove_resetMoveTarget(cf::CfObjectMove* moveObj) {
    if (moveObj->mTarget6C0 == 0) {
        return;
    }
    // Snapshot the position query result and the movement target's state.
    const ml::CVec3* pos = (const ml::CVec3*)moveObj->CfObject_getPosVector();
    ml::CVec3 origPos;
    origPos.x = pos->x;
    origPos.y = pos->y;
    origPos.z = pos->z;
    cf::CtrlNpc* tgt = (cf::CtrlNpc*)moveObj->mTarget6C0;
    tgt->mField14 = 0.0f;
    ((cf::CtrlMoveTarget*)tgt)->resetMoveTarget();
    // Declared angle-first so MWCC colours rate into f30 (retail order).
    f32 angle = tgt->mFieldC;
    f32 rate = tgt->mField14;
    if (cf::CfGameManager::getPlayer(0) == (void*)moveObj && moveObj->CfObject_isMoveActiveNow() == 0) {
        rate = 0.0f;
        ColiSetAxisBlockInverse(moveObj->_60C_region, &moveObj->mPos.x);
    }
    int force = 0;
    void* enemy = getEffOwner((void*)moveObj);
    if (enemy != 0) {
        if (((cf::CfObjectMoveAD86View*)enemy)->field_45CA & 1) {
            force = 1;
        }
    }
    if (force == 0 && ((u32)__cntlzw((u32)__cntlzw(moveObj->unk64 & 0x8) >> 5) >> 5) != 0 && moveObj->field_6CE == 3) {
        force = 1;
    }
    if (ml::math::abs(rate) > ml::epsilon || force != 0) {
        // Circular sweep: scale the position X by the rate, sweep the angle
        // through Sin/Cos, then step the +0x60C region toward the swept point.
        float sx = rate * *(const float*)moveObj->CfObject_getMoveRateScale();
        rate = 0.009259259f * sx;
        f32 ang = 40.743664f * angle;
        ml::CVec3 step;
        step.x = rate * nw4r::math::SinFIdx(ang);
        step.y = 0.0f;
        step.z = rate * nw4r::math::CosFIdx(ang);
        const ml::CVec3* base = (const ml::CVec3*)moveObj->CfObject_getPosVector();
        ml::CVec3 tmp;
        ColiResolveNodeMove(moveObj->_60C_region, &tmp, base, &step);
        step.x += tmp.x;
        step.y += tmp.y;
        step.z += tmp.z;
        if (((u32)__cntlzw((u32)__cntlzw(moveObj->unk64 & 0x08000000) >> 5) >> 5) == 0) {
            step.y -= 0.1f;
        }
        u32 id = 0x44A09;
        if (((u32)__cntlzw((u32)__cntlzw(moveObj->unk64 & 0x2) >> 5) >> 5) != 0) {
            id = 0x44A05;
        } else if (((u32)__cntlzw((u32)__cntlzw(moveObj->unk64 & 0x4) >> 5) >> 5) != 0) {
            id = 0x44A11;
        }
        float f3 = ((u32)__cntlzw((u32)__cntlzw(moveObj->unk64 & 0x08000000) >> 5) >> 5) != 0 ? 0.0f : -0.1f;
        ScnRes_ResolveGroundHeight(&moveObj->mPos, &step, id, 0, 0, 0,
                      0.7f, 1.4f, f3, lbl_eu_8066AF20, 0.3f);
    }
    // Store the position difference against the snapshot into the +0x54 area.
    ml::CVec3 diff;
    diff.x = moveObj->mPos.x - origPos.x;
    diff.y = moveObj->mPos.y - origPos.y;
    diff.z = moveObj->mPos.z - origPos.z;
    moveObj->mSubObj54.mPos.x = diff.x;
    moveObj->mSubObj54.mPos.y = diff.y;
    moveObj->mSubObj54.mPos.z = diff.z;
}

void CfObjectMove_refreshPosition(cf::CfObjectMove* moveObj) {
    // Position/state refresh. With a model sub-object, a +0x9C word and the
    // busy bit (bit 2) present, snapshot the C4 target's position; then either
    // reset the movement state (bit 3 path: CfObjectMove_resetMoveTarget + region attach) or
    // re-sync the position region against the model sub-object's movement
    // query. Without the model sub-object the +0x6C0 movement target drives
    // the position difference instead.
    if (moveObj->mSubObj98 != 0 && moveObj->field_0x9C != 0 && (moveObj->mFlags68 & 0x4) != 0) {
        // Snapshot the C4 position once (kept on the stack; retail reloads
        // self->mTargetC4 at every later use instead of caching the pointer).
        ::CActParamAnim* c4 = (::CActParamAnim*)moveObj->mTarget[0];
        ml::CVec3 targetPos;
        targetPos.x = c4->field3A8;
        targetPos.y = c4->field3AC;
        targetPos.z = c4->field3B0;
        // The bit-3 test is normalized through the double-cntlzw idiom (the
        // retail booleanizes it; the top-level tests stay direct).
        if (((u32)__cntlzw((u32)__cntlzw(moveObj->unk64 & 0x8) >> 5) >> 5) != 0) {
            if ((moveObj->mSubObj98->field_7A4 & 0x10000) != 0 && (*(volatile u32*)&gmGameFlags & 0x01040000) == 0) {
                if (moveObj->checkStateFlags8(0x1000) == 0) {
                    CfObjectMove_resetMoveTarget(moveObj);
                    ((bool (*)(void*, void*))setAnimLastPos)(moveObj->mTarget[0], &moveObj->mPos);
                    goto done_flags;
                }
            }
        }
if (moveObj->CfObject_checkSubReady() != 0) {
            tickAnimFrame(moveObj->mTarget[0]);
            // Copy the C4 position into the move position (integer copy) and
            // store the difference against the snapshot into the +0x54 area
            // (PS sub via the nw4r inline helper, then the float->int bridge).
            c4 = (::CActParamAnim*)moveObj->mTarget[0];
            moveObj->mPos =
                *reinterpret_cast<const ml::CVec3*>(&c4->field3A8);
            // Struct-returning operator- keeps MWCC's return-slot + copy
            // sequence (retail routes the delta through a second stack copy).
            ml::CVec3 delta = moveObj->mPos - targetPos;
            moveObj->mSubObj54.mPos.x = delta.x;
            moveObj->mSubObj54.mPos.y = delta.y;
            moveObj->mSubObj54.mPos.z = delta.z;
            moveObj->mRot.y = ((::CActParamAnim*)moveObj->mTarget[0])->field444;
        } else {
            CfObjectMove_resetMoveTarget(moveObj);
            ((bool (*)(void*, void*))setAnimLastPos)(moveObj->mTarget[0], &moveObj->mPos);
        }
done_flags:
        // Toggle the C4 target's busy bit 6 from the mFlags68 bit 0 / bit 24
        // states (retail keeps both ops and clears bit 0 on the first path).
        u32 f = moveObj->mFlags68;
        if ((f & 0x1) != 0) {
            ((::CActParamAnim*)moveObj->mTarget[0])->field0C |= 0x40;
            moveObj->mFlags68 = f & ~0x1;
        } else if ((f & 0x01000000) != 0) {
            ((::CActParamAnim*)moveObj->mTarget[0])->field0C |= 0x40;
        } else {
            ((::CActParamAnim*)moveObj->mTarget[0])->field0C &= ~0x20;
        }
    } else {
        // No model sub-object: the +0x6C0 target drives the position delta.
        if (moveObj->mTarget6C0 != 0) {
            ml::CVec3 saved;
            saved.x = moveObj->mPos.x;
            saved.y = moveObj->mPos.y;
            saved.z = moveObj->mPos.z;
            CfObjectMove_resetMoveTarget(moveObj);
            ml::CVec3 delta = moveObj->mPos - saved;
            moveObj->mSubObj54.mPos.x = delta.x;
            moveObj->mSubObj54.mPos.y = delta.y;
            moveObj->mSubObj54.mPos.z = delta.z;
            moveObj->mRot.y = ((cf::CtrlNpc*)moveObj->mTarget6C0)->mFieldC;
        } else {
            // Zero the +0x54 area and reattach the position region.
            moveObj->mSubObj54.mPos.x = 0.0f;
            moveObj->mSubObj54.mPos.y = 0.0f;
            moveObj->mSubObj54.mPos.z = 0.0f;
            ColiSetAxisBlockInverse(moveObj->_60C_region, &moveObj->mPos.x);
        }
    }
}


void CfObjectMove_initAnimTarget(cf::CfObjectMove* moveObj) {
    if (moveObj->mSubObj98 == 0) {
        return;
    }
    int wasC4Null = moveObj->mTarget[0] == 0;
    ColiNodeSetWord8Rebuild(moveObj->_60C_region);
    if (moveObj->field_0x9C != 0 && moveObj->mTarget[0] == 0) {
        // Construct the +0xD0 CActParamAnimGame sub-object as the C4 target.
        moveObj->mTarget[0] = moveObj->_D0;
        // Fresh C4 target is the +0xD0 CActParamAnimGame (see above).
        ((::CActParamAnim*)moveObj->mTarget[0])->initAnimState();
        ((cf::CActParamAnimGame*)moveObj->mTarget[0])->field4E8 = (cf::CActParamAnimGameLink*)moveObj;
        u32 flags = moveObj->unk64;
        if ((flags & 0x2) != 0) {
            void* c4 = moveObj->mTarget[0];
            if (cf::CfGameManager::getPlayer(0) == (void*)moveObj) {
                startAnimModeA(c4);
                ((cf::CActParamAnimGame*)moveObj->mTarget[0])->field530 |= 0x400;
            } else {
                startAnimModeA2(c4);
            }
            ((cf::CActParamAnimGame*)moveObj->mTarget[0])->field4EC |= 0x4000;
            cf::CActParamAnimGame* c4b = (cf::CActParamAnimGame*)moveObj->mTarget[0];
            c4b->field4EC = (c4b->field4EC & 0xFFF5FFFF) | 0x00040000;
        } else if ((flags & 0x4) != 0) {
            startAnimModeC(moveObj->mTarget[0]);
        } else if ((flags & 0x8) != 0 || (flags & 0x1) != 0) {
            startAnimModeB(moveObj->mTarget[0]);
        } else if ((flags & 0x100) != 0) {
            startAnimModeA(moveObj->mTarget[0]);
        }
    }
    if (moveObj->mTarget[0] != 0) {
        u32 w6C = moveObj->field_0x6C;
        moveObj->mFlags68 |= 0x4;
        if ((w6C & 0x10000) != 0 && (moveObj->unk64 & 0x2) != 0) {
            // Both model pointers are loaded before the virtual dispatch and
            // stay live across it (retail colours them into r28/r29).
            void* field6D4 = moveObj->mField6D4;
            void* sub98 = moveObj->mSubObj98;
            void* anim = ((cf::CfObjectModel*)moveObj)->CfObjectModel_getAnimState();
            attachAnimObj(moveObj->mTarget[0], sub98, field6D4, (u32)anim);
            pushAnimNode(moveObj->mTarget[0], (void*)moveObj->field_0x9C, (void*)moveObj->field_0x94);
        } else {
            attachAnimObj(moveObj->mTarget[0], moveObj->mSubObj98, (void*)moveObj->field_0x9C, (u32)moveObj->field_0x94);
        }
    }
    u32 f68 = moveObj->mFlags68;
    if ((f68 & 0x10) != 0) {
        moveObj->mFlags68 &= ~0x110;
        static_cast<cf::CfObject*>(moveObj)->CfObject_syncMoveTarget(&moveObj->mPos);
    } else if ((f68 & 0x00800000) != 0) {
        u32 flags2 = moveObj->unk64;
        moveObj->mFlags68 &= ~0x00800000u;
        f32 rate2 = (flags2 & 0x2) != 0 ? 10.0f : 10000.0f;
        moveObj->CfObject_applyMoveOffset(&moveObj->mPos, rate2);
    } else {
        static_cast<cf::CfObject*>(moveObj)->CfObject_syncMoveTarget(&moveObj->mPos);
    }
    moveObj->CfObject_setMoveYaw(moveObj->mRot.y);
    moveObj->CfObject_setRotVec(&moveObj->mRot);
    if (moveObj->mTarget[0] != 0) {
        if (wasC4Null) {
            if (moveObj->mTarget6C0 != 0) {
                setAnimOwner(moveObj->mTarget[0], moveObj->mTarget6C0);
            }
            float x = *(float*)moveObj->CfObject_getMoveRateScale();
            ::CActParamAnim* c4 = (::CActParamAnim*)moveObj->mTarget[0];
            c4->field430 = x;
            c4->field43C = c4->field438 * x;
            float y = *(float*)moveObj->CfObject_getMoveRateScale();
            ((::CActParamAnim*)moveObj->mTarget[0])->field434 = 0.5f * y;
            void* c4b = moveObj->mTarget[0];
            ((cf::CActParamAnimGame*)c4b)->field04 = (u32)moveObj->mSubObj38;
            ((cf::CActParamAnimGame*)c4b)->mData.mField24 = (u32)moveObj->mSubObj38;
            if ((moveObj->unk64 & 0x100) != 0) {
                ((cf::CActParamAnimGame*)moveObj->mTarget[0])->field504 = 0.1f;
                ((cf::CActParamAnimGame*)moveObj->mTarget[0])->field50C = 0.4f;
            }
        }
        // Push the mode bytes to the CActParamAnim helper, then reset them
        // unless the busy bit is set.
        int top3 = moveObj->mMode6C9.top3;
        startAnimSlot(reinterpret_cast<CActParamAnim*>(moveObj->mTarget[0]), moveObj->mField6C4,
                      top3 != 0, (s8)moveObj->mField6C8, 0);
        if ((moveObj->unk64 & 0x8) == 0) {
            moveObj->mField6C4 = 1;
            moveObj->mField6C8 = -1;
            moveObj->mMode6C9.top3 = 0;
        }
    }
    if ((moveObj->mFlags68 & 0x1000000) != 0) {
        moveObj->CfObject_setMoveBusyState(1);
    }
    if ((moveObj->mFlags68 & 0x2000000) != 0) {
        ((cf::CfObject*)moveObj)->CfObject_setMoveReadyFlag(1);
    }
    simSetLeafDist7B0((CScnItemModel*)moveObj->mSubObj98, 1.0f);
    // Real spelling for slot 0x168 (inline alias in CfObject.hpp;
    // identical virtual dispatch to CfObject_syncModelRate).
    moveObj->CfObject_syncModelRate(moveObj->field_A0);
    ((cf::CfObjectModel*)moveObj)->CfObjectModel_setModelRate(1.0f);
    u32 f = moveObj->mFlags68;
    if ((f & 0x800) != 0) {
        int bit14 = (f >> 14) & 1;
        if (bit14 != 0) {
            moveObj->mFlags68 |= 0x20000;
        } else {
            moveObj->mFlags68 &= ~0x20000;
        }
        if (moveObj->mSubObj98 != 0) {
            if (bit14 != 0) {
                ((CScnItemModel*)moveObj->mSubObj98)->vfunc50(1);
                cf::CfObjectModelSub98* sub = moveObj->mSubObj98;
                if (sub != 0) {
                    void* p = sub->field_7EC;
                    if (p != 0) {
                        ((CActParam7ECTarget*)p)->field2A = (u8)moveObj->field_6CC;
                    }
                }
            } else {
                ((CScnItemModel*)moveObj->mSubObj98)->vfunc50(0);
            }
        }
    }
    if ((moveObj->mFlags68 & 0x20000) == 0) {
        if (moveObj->mSubObj98 != 0) {
            if (((CScnItemModel*)moveObj->mSubObj98)->vfunc54() != 0) {
                moveObj->mFlags68 |= 0x20000;
                if (moveObj->mSubObj98 != 0) {
                    ((CScnItemModel*)moveObj->mSubObj98)->vfunc50(1);
                    cf::CfObjectModelSub98* sub = moveObj->mSubObj98;
                    if (sub != 0) {
                        void* p = sub->field_7EC;
                        if (p != 0) {
                            ((CActParam7ECTarget*)p)->field2A = (u8)moveObj->field_6CC;
                        }
                    }
                }
            }
        }
    }
    if ((moveObj->unk64 & 0x4) != 0) {
        cf::CfObjectModelSub98* sub = moveObj->mSubObj98;
        void* p = sub->field_7EC;
        if (p != 0) {
            ((CActParam7ECTarget*)p)->func08(1, lbl_eu_8066AF20);
        }
    }
    u32 moveMode = moveObj->mMode6C9.mid4;
    if (moveMode != 5) {
        reinterpret_cast<CScnItemModel*>(moveObj->mSubObj98)->vfunc64(moveMode);
    }
    moveObj->setPointEnabled((moveObj->mFlags68 >> 11) & 1);
    if (CfObj_KindBit1(moveObj) != 0 || CfObj_KindBit3(moveObj) != 0) {
        ((CScnItemModel*)moveObj->mSubObj98)->vfunc9C(0, 0);
    } else if (CfObj_KindBit2(moveObj) != 0) {
        ((CScnItemModel*)moveObj->mSubObj98)->vfunc9C(1, 0);
    } else if (CfObj_KindBit7(moveObj) != 0) {
        ((CScnItemModel*)moveObj->mSubObj98)->vfunc9C(2, 0);
        const u8* s = (const u8*)getBdatStringColumnValue(::cf::CfBdat::spFldMapListFileData, lbl_eu_804FC550, gCurFldMapRow);
        u8 b = *s;
        if ((b & 0x2) != 0) {
            moveObj->mSubObj98->field_7A0 &= ~0x10000000;
        }
        if ((b & 0x8) != 0) {
            ScnEnvLgt_EnableFlag100((CScnEnvLgtData*)&moveObj->mSubObj98->field_31C, 1);
        }
    }
    if (moveObj->mSubObj38 != 0) {
        ((cf::CfObject*)moveObj->mSubObj38)->CfObject_isMoveActiveNow();
    }
}

// CScnItemModelNw4r::vfunc54 (vtable slot 0x54): the maru shadow's flag bit 3
// (u16 at +0x1678 = mMaruShadow + 0x28). Retail keeps this member's copy here
// (link order), like CScnItemModel's 0x78/0xC4/0xC8 in kyoshin TUs.
int CScnItemModelNw4r::vfunc54() {
    return (*(const u16*)((const char*)this + 0x1678) >> 3) & 1;
}

// Walk the two +0x6F8 animation slots; when the matching +0xC8/+0xCC
// target is missing, allocate and construct it (field_378 = slot index,
// +0x4/+0x34 = the +0x38 sub-object, +0x4F4 = self), then advance the
// animation model (AnimGame_SetStateFlags), attach the model list via the vtable
// +0x188 query and attachAnimObj, and reset the C4 target's pages via
// getAnimModelId + the 5-arg startAnimSlot form. Retail re-reads the
// member target for the object field writes (no register reuse), so the
// writes go through the member re-derivation.
extern "C" void CfObjectMove_ensureAnimTargets(cf::CfObjectMove* moveObj) {
    // Walk the two +0x6F8 animation slots; both per-slot reads (the slot
    // array and the +0xC8/+0xCC target pair) index the same i so MWCC
    // strength-reduces them onto one stepped cursor.
    for (int i = 0; i < 2; i++) {
        void* slot = moveObj->mField6F8[i];
        if (slot != 0 && moveObj->mField6D8 != 0) {
            if (moveObj->mTarget[i + 1] == 0) {
                // obj declared/zeroed before the allocation sequence (same
                // scheme as CfObject_createMoveTarget) so MWCC colours the
                // alloc result deterministically.
                cf::CActParamAnimGame* obj = 0;
                obj = new (CfRes_getHeapHandle())
                    cf::CActParamAnimGame(reinterpret_cast<cf::CActParamAnimGameLink*>(moveObj));
                // Retail stores the (possibly null) result to the slot
                // BEFORE the field writes, and writes field_378 straight
                // from the alloc result; the remaining fields re-read the
                // member (no register reuse).
                moveObj->mTarget[i + 1] = obj;
                obj->field378 = i;
                void* ta = moveObj->mTarget[i + 1];
                ((cf::CActParamAnimGame*)ta)->field04 = (u32)moveObj->mSubObj38;
                ta = moveObj->mTarget[i + 1];
                ((cf::CActParamAnimGame*)ta)->mData.mField24 = (u32)moveObj->mSubObj38;
                ta = moveObj->mTarget[i + 1];
                ((cf::CActParamAnimGame*)ta)->field4F4 = (cf::CActParamAnimGameLink*)moveObj;
            }
            if (moveObj->mTarget[i + 1] != 0) {
                AnimGame_SetStateFlags((cf::CActParamAnimGame*)moveObj->mTarget[i + 1]);
                u32 anim = (u32)reinterpret_cast<cf::CfObjectModel*>(moveObj)->CfObjectModel_getAnimFlags();
                attachAnimObj(moveObj->mTarget[i + 1], slot, moveObj->mField6D8, anim);
                if (moveObj->mTarget[0] != 0) {
                    // Retail: bl getAnimModelId; mr r4,r3; lwz r3,<target>;
                    // li r5/r6/r7; bl startAnimSlot.
                    startAnimSlot(reinterpret_cast<CActParamAnim*>(moveObj->mTarget[i + 1]),
                                  getAnimModelId(moveObj->mTarget[0]), 0, -1, 0);
                }
            }
        }
    }
    if (moveObj->mSubObj98 != 0) {
        simSetFlag1Tree((CScnItemModel*)moveObj->mSubObj98, 1);
    }
}

namespace cf {







// Slot 0x108. When a 6C0 target exists and differs from the
// incoming target, release the old target (vtable +0x8, flag 1) and clear
// the slot; the redundant nested checks mirror retail's two beq targets.
// Then, when a C4 target exists, set the 6C0 slot to the incoming target,
// run the position query (vtable +0x138) and write its x component into the
// C4 target's scale fields (0x430/0x43C, then 0x434 scaled by
// 0.5f).
void cf::CfObjectMove::CfObject_setMoveTargetPtr(void* arg) {
    cf::CfObjectMove* moveObj = this;
    if (moveObj->mTarget6C0 != 0) {
        if (arg != moveObj->mTarget6C0) {
            if (moveObj->mTarget6C0 != 0) {
                if (moveObj->mTarget6C0 != 0) {
                    reinterpret_cast<cf::CObjectState*>(moveObj->mTarget6C0)->setStateBitMask(1);
                }
                moveObj->mTarget6C0 = 0;
            }
            moveObj->mTarget6C0 = 0;
        }
    }
    if (moveObj->mTarget[0] != 0) {
        setAnimOwner(moveObj->mTarget[0], arg);
        moveObj->mTarget6C0 = arg;
        float x = *(float*)moveObj->CfObject_getMoveRateScale();
        ::CActParamAnim* c4 = (::CActParamAnim*)moveObj->mTarget[0];
        c4->field430 = x;
        c4->field43C = c4->field438 * x;
        float y = *(float*)moveObj->CfObject_getMoveRateScale();
        ::CActParamAnim* c4b = (::CActParamAnim*)moveObj->mTarget[0];
        c4b->field434 = 0.5f * y;
    } else {
        moveObj->mTarget6C0 = arg;
    }
}
} // namespace cf

namespace cf {

// Slot 0x10C. Allocates and constructs the movement-target object for
// the id, then dispatches it through the vtable +0x108 slot.
void cf::CfObjectMove::CfObject_createMoveTarget(int arg) {
    // Two separate guards (retail emits two beq targets to the epilogue; a
    // single ||-condition adds an extra branch).
    if (this->_6CA == arg) {
        return;
    }
    if (arg == -1) {
        return;
    }
    this->_6CA = (s16)arg;
    // obj declared (and zeroed) before the heap query so MWCC colours it
    // into r31 and the heap handle into r30, as in retail.
    cf::CtrlBase* obj = 0;
    u32 heap = CfRes_getHeapHandle();
    if (arg == 8) {
        // Single target variable: retail assigns the allocation result
        // straight into the tracked slot (no intermediate temporary).
        obj = new (CfRes_getAllocHandle()) cf::CtrlEnemy(this);
    } else if (arg == 9) {
        obj = new (CfRes_getAllocHandle()) cf::CtrlNpc(this);
    } else if (arg == 10) {
        obj = new (CfRes_getHeapHandle()) cf::CtrlPc(this, 0);
    } else {
        float f = this->CfObject_getMoveHeadAngle();
        if (0 <= arg && arg <= 3) {
            obj = new (heap) cf::CtrlRemote(this, arg);
        } else if (4 <= arg && arg <= 7) {
            obj = new (heap) cf::CtrlPad(this, arg);
        }
        if (this->mTarget6C0 != 0) {
            *(float*)((char*)this->mTarget6C0 + 0xC) = f;
        }
    }
    this->CfObject_setMoveTargetPtr(obj);
}
} // namespace cf

namespace cf {

// Slot 0x114: forward an action id to the NPC movement target. When a 6C0
// target exists, record the target's +0xC0 action id
// and the incoming id in the +0x6CF/+0x6CE bytes, then dispatch the id to
// CtrlNpcSetAction (ids 1,2,3,5,4 map to themselves; anything else maps to 0).
void cf::CfObjectMove::CfObject_forwardNpcAction(int arg) {
    cf::CtrlNpc* target = (cf::CtrlNpc*)this->mTarget6C0;
    if (target != 0) {
        this->field_6CF = (u8)target->field_C0;
        this->field_6CE = (u8)arg;
        if (arg == 1) {
            CtrlNpcSetAction(target, 1);
        } else if (arg == 2) {
            CtrlNpcSetAction(target, 2);
        } else if (arg == 3) {
            CtrlNpcSetAction(target, 3);
        } else if (arg == 5) {
            CtrlNpcSetAction(target, 5);
        } else if (arg == 4) {
            CtrlNpcSetAction(target, 4);
        } else {
            CtrlNpcSetAction(target, 0);
        }
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::CfObject_setMoveBusyState(int flag) {
    if (flag != 0) {
        mFlags68 |= 0x01000000;
    } else {
        mFlags68 &= ~0x01000000u;
    }
    ::CActParamAnim* view = (::CActParamAnim*)mTarget[0];
    if (view != 0) {
        if (flag != 0) {
            view->field0C |= 0x40;
        } else {
            view->field0C &= ~0x40u;
        }
    }
}
} // namespace cf

namespace cf {

// Slot 0x154.
void cf::CfObjectMove::CfObject_setMoveReadyFlag(int flag) {
    if (flag != 0) {
        this->mFlags68 |= 0x02000000;
    } else {
        this->mFlags68 &= ~0x02000000;
    }
    ::CActParamAnim* view = (::CActParamAnim*)this->mTarget[0];
    if (view != 0) {
        if (flag != 0) {
            view->field0C |= 0x100;
        } else {
            view->field0C &= ~0x100;
        }
    }
}
} // namespace cf

namespace cf {

// Retail CfObjectMove_syncRegionToPos: when unk64 bit 3 (0x8) is set, reattach the position
// region (+0x60C) to the move position (+0x3C). (Old updatePos method body
// moved verbatim onto the retail unmangled name.)
extern "C" void CfObjectMove_syncRegionToPos(cf::CfObjectMove* moveObj) {
    if ((moveObj->unk64 & 8) != 0) {
        ColiSetAxisBlockInverse(moveObj->_60C_region, &moveObj->mPos.x);
    }
}
} // namespace cf

namespace cf {

// Slot 0x9C: forwards to the CfObjectModel implementation.
void cf::CfObjectMove::CfObject_setMoveTargetVec(const ml::CVec3* vec) {
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    if (target != 0) {
        // One-arg call: retail leaves r4 (the vec) untouched for the base
        // call below, so the source passes only the C4 target.
        ((void (*)(void*))setAnimSubPos)(target);
    }
    CfObjectModel::CfObject_setMoveTargetVec(vec);
}
} // namespace cf

namespace cf {

// Slot 0xA8. The C4 target and +0x98 sub-object are
// processed when present before the base call.
void cf::CfObjectMove::CfObject_syncMoveTarget(const ml::CVec3* vec) {
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    if (target != 0) {
        ((bool (*)(void*))setAnimLastPos)(target);
        if (this->mSubObj98 != 0) {
            scnImN4DynStart(this->mSubObj98);
        }
    }
    CfObjectModel::CfObject_syncMoveTarget(vec);
}
} // namespace cf

namespace cf {

// Slot 0xB4. Each unk64 bit test is normalized through
// the double-cntlzw booleanize idiom (retail booleanizes twice).
void cf::CfObjectMove::CfObject_snapMoveTarget(const ml::CVec3* vec, float amount) {
    u32 flags = this->unk64;
    if ((((u32)__cntlzw((u32)__cntlzw(flags & 0x08000000) >> 5)) >> 5) == 0) {
        // Positive &&-chain: each guard emits its own compare-and-branch
        // (the negated ||-chain made MWCC add a cror to the fcmpo).
        if (((((u32)__cntlzw((u32)__cntlzw(flags & 0x10000000) >> 5)) >> 5) != 0) &&
            ((((u32)__cntlzw((u32)__cntlzw(flags & 0x8) >> 5)) >> 5) != 0) &&
            amount > 4.0f && gmGlobalFlag42 == 4u &&
            gmGlobalFlag44 == 1u) {
            // Sum the incoming vector with the shared offset through
            // CVec3::operator+ (nw4r VEC3Add -> paired-single adds); the
            // copy-ctor init reproduces retail's second stack copy.
            ml::CVec3 off(0.0f, 2.4f,
                          0.0f);
            ml::CVec3 arg;
            arg = *vec + off;
            CfObject::CfObject_snapMoveTarget(&arg, amount);
        } else {
            CfObject::CfObject_snapMoveTarget(vec, amount);
        }
        // Both dispatch paths raise busy bit 8.
        this->mFlags68 |= 0x100;
    }
    if (this->mTarget[0] != 0) {
        // Two-arg call form: retail sets r4 = this+0x3C explicitly.
        ((bool (*)(void*, void*))setAnimSubPos)(this->mTarget[0], &this->mPos);
        if (this->mSubObj98 != 0) {
            scnImN4DynStart(this->mSubObj98);
        }
    }
}
} // namespace cf

namespace cf {

// Slot 0xB8.
void cf::CfObjectMove::CfObject_applyMoveOffset(const ml::CVec3* vec, float amount) {
    // Each unk64 bit test is normalized through the double-cntlzw booleanize
    // idiom (retail booleanizes each test twice).
    u32 flags = this->unk64;
    if ((((u32)__cntlzw((u32)__cntlzw(flags & 0x08000000) >> 5)) >> 5) == 0) {
        // Same positive &&-chain shape as Func25.
        if (((((u32)__cntlzw((u32)__cntlzw(flags & 0x10000000) >> 5)) >> 5) != 0) &&
            ((((u32)__cntlzw((u32)__cntlzw(flags & 0x8) >> 5)) >> 5) != 0) &&
            amount > 4.0f && gmGlobalFlag42 == 4u &&
            gmGlobalFlag44 == 1u) {
            ml::CVec3 off(0.0f, 2.4f,
                          0.0f);
            ml::CVec3 arg;
            arg = *vec + off;
            CfObject::CfObject_snapMoveTarget(&arg, amount);
        } else {
            CfObject::CfObject_snapMoveTarget(vec, amount);
        }
        // Both dispatch paths raise busy bit 8 (retail converges here from
        // the base-call branch target before falling into the tail).
        this->mFlags68 |= 0x100;
    }
    if (this->mTarget[0] != 0) {
        // Two-arg call form: retail sets r4 = this+0x3C (position) explicitly
        // before the call, so pass the position through the function-pointer
        // cast (the header declares the one-arg form used by Func22).
        ((bool (*)(void*, void*))setAnimLastPos)(this->mTarget[0], &this->mPos);
        if (this->mSubObj98 != 0) {
            scnImN4DynStart(this->mSubObj98);
        }
    }
}
} // namespace cf

namespace cf {

ml::CVec3* cf::CfObjectMove::CfObject_getPosVector() {
    // Both sub-objects present + busy flag bit 2 (mFlags68 & 4) -> return a
    // pointer into the C4 target; otherwise defer to the base implementation.
    if (mSubObj98 != 0 && field_0x9C != 0 && (mFlags68 & 0x4) != 0) {
        ::CActParamAnim* target = (::CActParamAnim*)mTarget[0];
        return (ml::CVec3*)&target->field3A8;
    }
    return CfObjectModel::CfObject_getPosVector();
}
} // namespace cf

namespace cf {


// Override of CfObject_setRotVec (+0xBC).
void cf::CfObjectMove::CfObject_setRotVec(const ml::CVec3* vec) {
    // Z-only movement (X within epsilon but Z outside it) marks the target
    // with the 0x20 flag so its next update re-aims instead of sliding.
    if ((this->unk64 & 0x80) != 0) {
        if (ml::math::abs(vec->x) > ml::epsilon ||
            ml::math::abs(vec->z) > ml::epsilon) {
            ::CActParamAnim* c4 = (::CActParamAnim*)this->mTarget[0];
            if (c4 != 0) {
                c4->field0C |= 0x20;
            }
        }
    }
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    if (target != 0 && (this->mFlags68 & 0x4) != 0) {
        setTurnAngle(target, vec->y);
    }
    this->CfObjectModel::CfObject_setRotVec(vec);
}
} // namespace cf

namespace cf {

// Slot 0xC4: base call, C4-gated setTurnAngle, 6C0 +0xC store.
void cf::CfObjectMove::CfObject_setMoveHeadAngle(float value) {
    cf::CfObjectMove* moveObj = this;
    CfObjectModel::CfObject_setMoveHeadAngle(value);
    ::CActParamAnim* target = (::CActParamAnim*)moveObj->mTarget[0];
    if (target != 0 && ((moveObj->mFlags68 & 0x4) != 0)) {
        setTurnAngle(target, value);
    }
    cf::CtrlNpc* moveTarget = (cf::CtrlNpc*)moveObj->mTarget6C0;
    if (moveTarget != 0) {
        moveTarget->mFieldC = value;
    }
}
} // namespace cf

namespace cf {

// Slot 0xC8. Base call, then the C4 target's busy flag
// (bit 2) gates a setTurnScale call plus a +0x400 flag set (mTargetC4 is
// re-read after the call), and the 6C0 target's +0xC word receives the value.
void cf::CfObjectMove::CfObject_setMoveYaw(float value) {
    cf::CfObjectMove* moveObj = this;
    CfObjectModel::CfObject_setMoveHeadAngle(value);
    ::CActParamAnim* target = (::CActParamAnim*)moveObj->mTarget[0];
    if (target != 0 && ((moveObj->mFlags68 & 0x4) != 0)) {
        setTurnScale(target, value);
        ((::CActParamAnim*)moveObj->mTarget[0])->field0C |= 0x400;
    }
    cf::CtrlNpc* moveTarget = (cf::CtrlNpc*)moveObj->mTarget6C0;
    if (moveTarget != 0) {
        moveTarget->mFieldC = value;
    }
}
} // namespace cf


// Slot 0xD0: tail-calls slot 0xC4 with a scaled float argument.
void cf::CfObjectMove::CfObject_syncMoveHead(float f) {
    this->CfObject_setMoveHeadAngle(f * ml::deg2rad);
}


// Slot 0xD4: tail-calls slot 0xC8 with a scaled float argument.
void cf::CfObjectMove::CfObject_applyMoveYaw(float f) {
    this->CfObject_setMoveYaw(f * ml::deg2rad);
}

namespace cf {

// Empty Ff stub removed
// applyMoveYaw body below; the prior member def emitted a dead Ff symbol.

// Slot 0x84: returns 1 on the null path and tail-calls the C4 target's
// vtable +0x80 with a 0 arg. The C4 target
// is the +0xD0 CActParamAnimGame, so +0x80 is CActParamAnim::
// calcAnimBlendWeight (retail table lbl_eu_80526458, method 30) - called on
// the owning type instead of the old CfC4Target single-slot proxy (which
// emitted +0x08: retail reads 128(r12)).
int cf::CfObjectMove::CfObject_queryTargetState() {
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    if (target != 0) {
        return target->calcAnimBlendWeight(0);
    }
    return 1;
}
} // namespace cf

namespace cf {

extern "C" void* CfObjectMove_getSubObj54(CfObjectMove* moveObj) { return &moveObj->mSubObj54; }
} // namespace cf

namespace cf {

// Slot 0x134: store to self+0x6E4 and to the C4 target.
void cf::CfObjectMove::CfObject_setMoveValue(float value) {
    ::CActParamAnim* target = (::CActParamAnim*)mTarget[0];
    mField6E4 = value;
    if (target != 0) {
        target->field430 = value;
        target->field43C = target->field438 * value;
    }
}
} // namespace cf

namespace cf {

// Slot 0x1D4: store to self and to the C4 target.
void cf::CfObjectMove::CfObjectMove_recordMoveValue(float value) {
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    this->mField6E8 = value;
    if (target != 0) {
        target->field434 = value;
    }
}
} // namespace cf

namespace cf {

// Override of CObjectParam slot +0x40: forwards to the CfObjectModel body.
void* cf::CfObjectMove::CObjectParam_getParamPtr() {
    return this->CfObjectModel::CObjectParam_getParamPtr();
}
} // namespace cf


extern "C" void CfObjectMove_setMoveModeField(cf::CfObjectMove* moveObj, u32 value) {
    // Insert (value << 1) into bits 27-30 of mFlags6C9, then forward the
    // inserted nibble to the +0x98 sub-object's vtable +0x64 (tail call).
    cf::CfObjectModelSub98* target = moveObj->mSubObj98;
    moveObj->mMode6C9.mid4 = value;
    if (target != 0) {
        reinterpret_cast<CScnItemModel*>(target)->vfunc64(moveObj->mMode6C9.mid4);
    }
}

void CfObjectMove_setAnimModeArgs(u8* obj, int a, int b, int c, int d) {
    // Store the two 6C4/6C8 fields and merge `b` into the top bits of
    // mFlags6C9 (rlwimi), then when a C4 target exists forward the incoming
    // args to the CActParamAnim reset helper and, unless the +0x64 flag bit
    // 3 is set, reset 6C4/6C8 to 1/-1 and clear the merged bits.
    cf::CfObjectMove* moveObj = (cf::CfObjectMove*)obj;
    ::CActParamAnim* target = (::CActParamAnim*)moveObj->mTarget[0];
    moveObj->mField6C4 = a;
    moveObj->mField6C8 = c;
    moveObj->mMode6C9.top3 = b;
    if (target != 0) {
        startAnimSlot(target, a, b, c, d);
        if ((moveObj->unk64 & 0x8) == 0) {
            moveObj->mField6C4 = 1;
            moveObj->mField6C8 = -1;
            // Bitfield clear: MWCC emits the retail rlwinm r0,r0,0,27,23
            // directly (a plain `& ~0xE0` on the byte field folds the mask
            // to 27,31 via byte-range analysis).
            moveObj->mMode6C9.top3 = 0;
        }
    }
}

extern "C" void CfObjectMove_resetAnimModeArgs(cf::CfObjectMove* moveObj) {
    // Store 1 at +0x6C4, -1 at +0x6C8, and clear bits 24-26 of mFlags6C9.
    // Bitfield clear: MWCC emits the retail rlwinm r0,r0,0,27,23 directly
    // (a plain AND on the byte field folds the mask to 27,31).
    moveObj->mField6C4 = 1;
    moveObj->mField6C8 = -1;
    moveObj->mMode6C9.top3 = 0;
}

namespace cf {




void cf::CfObjectMove::CfObject_pushRefreshValue(float value) {
    for (int i = 0; i < 3; i++) {
        ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[i];
        if (target != 0) {
            target->field388 = value;
        }
    }
}
} // namespace cf

namespace cf {

// Slots 0x8C/0x94: load from the C4 target, else the shared time source.
float cf::CfObjectMove::CfObject_getMoveSpeedRate() {
    // Getter for the value CfObject_pushRefreshValue's target writes at
    // +0x388; falls back to the shared time source when no target. The
    // CfT_PlayRateGet is declared with its real float return in CfTFile.hpp.
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    if (target != 0) {
        return target->field388;
    }
    return CfT_PlayRateGet();
}
} // namespace cf

namespace cf {



void cf::CfObjectMove::CfObject_pushRefreshExtra(float value) {
    for (int i = 0; i < 3; i++) {
        ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[i];
        if (target != 0) {
            target->field38C = value;
        }
    }
}
} // namespace cf

namespace cf {

float cf::CfObjectMove::CfObject_readRefreshValue() {
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    if (target != 0) {
        return target->field38C;
    }
    return CfT_PlayRateGet();
}
} // namespace cf

namespace cf {

// Slot 0x1E0: ocUnit setNpcPath passes r4-r7/f1 (ignored here; the tail
// call takes r3 only).
void cf::CfObjectMove::CfObjectMove_refreshNpcState(int modeA, int modeB, int count, const ml::CVec3* start, double angle) {
    (void)modeA; (void)modeB; (void)count; (void)start; (void)angle;
    // Dispatch to the NPC movement-target handler (tail call, r3 only).
    cf::CtrlNpc* target = (cf::CtrlNpc*)this->mTarget6C0;
    if (target != 0) {
        typedef void (*CtrlNpcInitMoveWindowTail)(cf::CtrlNpc*);  // DEBT(callcast): retail tail-calls 6-arg CtrlNpcInitMoveWindow with r4-r7/f1 inherited (size 0x14; LOSTFIX proof)
        ((CtrlNpcInitMoveWindowTail)CtrlNpcInitMoveWindow)(target);
    }
}
} // namespace cf

namespace cf {

// Forward the move-to request to the NPC movement target.
void cf::CfObjectMove::CfObjectMove_updateNpcTarget(const ml::CVec3* vec, float step, int flag, float angle) {
    cf::CtrlNpc* target = (cf::CtrlNpc*)this->mTarget6C0;
    if (target != 0) {
        CtrlNpcSetupAction(target, vec, flag, step, angle);
    }
}
} // namespace cf

void CfObjectMove_forwardNpcSignal(cf::CfObjectMove* moveObj, u8 enable) {
    cf::CtrlNpc* target = (cf::CtrlNpc*)moveObj->mTarget6C0;
    if (target != 0) {
        CtrlNpcSetFlagActivate(target, enable);
    }
}

namespace cf {

// Slot 0x1E8: 1, or the CtrlNpc action-advance query result.
int CfObjectMove::CfObjectMove_queryNpcAdvance() const {
    cf::CtrlNpc* target = (cf::CtrlNpc*)mTarget6C0;
    int result = 1;
    if (target != 0) {
        result = CtrlNpcCanAdvanceAction(target);
    }
    return result;
}
} // namespace cf

namespace cf {

// Retail CfObjectMove_setNpcMoveRange (0x800BEC44, slot 0x1EC): store the
// incoming float to the +0x6C0 movement target's +0xD4 arrival range
// (ocUnit walkR feeds it the walk range).
void cf::CfObjectMove::CfObjectMove_setNpcMoveRange(float value) {
    cf::CtrlNpc* o = (cf::CtrlNpc*)this->mTarget6C0;
    if (o != 0) {
        o->field_D4 = value;
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::CfObjectMove_writeTargetField(int v) {
    cf::CtrlNpc* o = (cf::CtrlNpc*)this->mTarget6C0;
    if (o) o->field_DE = v;
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::CfObjectMove_advanceNpcTarget(const ml::CVec3* vec) {
    cf::CtrlNpc* target = (cf::CtrlNpc*)this->mTarget6C0;
    if (target != 0) {
        CtrlNpcStoreTargetActivate(target, reinterpret_cast<const cf::CtrlNpcVec3W*>(vec));
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::CfObjectMove_commandNpcTarget(int arg) {
    (void)arg;
    cf::CtrlNpc* target = (cf::CtrlNpc*)this->mTarget6C0;
    if (target != 0) {
        func_80094E44(target, (u32)arg);
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::CfObjectMove_restartNpcTarget(int a, int b, int c) {
    (void)a; (void)b; (void)c;
    // Tail-call the NPC movement-target handler (r3 only); see Func7/8/12/13.
    cf::CtrlNpc* target = (cf::CtrlNpc*)this->mTarget6C0;
    if (target != 0) {
        CtrlNpcArmMoveTarget5(target, a, b, c);
    }
}
} // namespace cf

// Toggles bit 17 of mFlags68 from the incoming flag, then when a +0x98
// sub-object exists forwards the flag to its vtable slot +0x50. On the
// set path, the sub-object is re-read (retail reloads +0x98 after the call)
// and its +0x7EC pointer's +0x2A byte receives the low byte of the +0x6CC
// u16 field.
void CfObjectMove_setModelDisplayFlag(cf::CfObjectMove* moveObj, int flag) {
    if (flag != 0) {
        moveObj->mFlags68 |= 0x00020000;
    } else {
        moveObj->mFlags68 &= ~0x00020000;
    }
    if (moveObj->mSubObj98 != 0) {
        if (flag != 0) {
            reinterpret_cast<CScnItemModel*>(moveObj->mSubObj98)->vfunc50(1);
            cf::CfObjectModelSub98* sub = moveObj->mSubObj98;
            if (sub != 0) {
                CActParam7ECTarget* p = (CActParam7ECTarget*)sub->field_7EC;
                if (p != 0) {
                    p->field2A = (u8)moveObj->field_6CC;
                }
            }
        } else {
            reinterpret_cast<CScnItemModel*>(moveObj->mSubObj98)->vfunc50(0);
        }
    }
}

// With a flag set the
// +0x6C bit 16 is raised and the +0xB0 sub-object's vtable +0x38 is invoked;
// with it clear the model list (0x6D4) is released through the C4 target and
// the list destructor, then bit 16 is lowered.
void CfObjectMove_setModelListLock(cf::CfObjectMove* moveObj, int flag) {
    if (flag != 0) {
        moveObj->field_0x6C |= 0x10000;
        CfObjectMove_relaySubB0Slot38(moveObj);
    } else {
        if (moveObj->mField6D4 != 0) {
            if (moveObj->mTarget[0] != 0) {
                releaseAnimObj(moveObj->mTarget[0], moveObj->mField6D4);
            }
            Scn_IsAnimActiveOrNull((CScnItemModel*)moveObj->mField6D4);
            moveObj->mField6D4 = 0;
        }
        moveObj->field_0x6C &= ~0x10000;
    }
}

namespace cf {

// The +0x38 sub-object's vtable +0xE4 is queried twice; on success the
// query result plus the five args go to CharEffRegisterSlot (int c narrows
// to the s16 slot value with the retail extsh).
void cf::CfObjectMove::CfObjectMove_attachEffectSlot(int a, u32 b, int c, u16 d, u8 e) {
    cf::CfObject* sub = (cf::CfObject*)mSubObj38;
    if (sub != 0) {
        if (((cf::CfSubObj38Slots*)sub)->getCharEffect() != 0) {
            int r = ((cf::CfSubObj38Slots*)mSubObj38)->getCharEffect();
            CharEffRegisterSlot((::CCharEffect*)r, a, (CCharEffectSlot*)b, c, d, e);
        }
    }
}
} // namespace cf

namespace cf {

// Slots 0x208/0x20C/0x214: forward an index to the CCharEffect slot
// helpers. Query the +0x38 sub-object's vtable
// slot +0xE4; on a non-zero result re-run the query (retail reloads the
// sub pointer) and forward the query result plus the incoming index.
void cf::CfObjectMove::CfObjectMove_setEffectSlotBit(u32 arg) {
    cf::CfObject* sub = (cf::CfObject*)mSubObj38;
    if (sub != 0) {
        if (((cf::CfSubObj38Slots*)sub)->getCharEffect() != 0) {
            int r = ((cf::CfSubObj38Slots*)mSubObj38)->getCharEffect();
            CharEffSetSlotBit((::CCharEffect*)r, arg);
        }
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::CfObjectMove_transferSlotBits(u32 arg) {
    cf::CfObject* sub = (cf::CfObject*)mSubObj38;
    if (sub != 0) {
        if (((cf::CfSubObj38Slots*)sub)->getCharEffect() != 0) {
            int r = ((cf::CfSubObj38Slots*)mSubObj38)->getCharEffect();
            CharEffMoveBit((::CCharEffect*)r, arg);
        }
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::CfObjectMove_flushEffectSlots() {
    // Query the +0x38 sub-object's vtable slot +0xE4; on a non-zero result
    // re-run the query (retail reloads the sub pointer) and flush the
    // character effect slots.
    cf::CfObject* sub = (cf::CfObject*)mSubObj38;
    if (sub != 0) {
        if (((cf::CfSubObj38Slots*)sub)->getCharEffect() != 0) {
            CharEffReleaseSlots0A10((::CCharEffect*)((cf::CfSubObj38Slots*)mSubObj38)->getCharEffect());
        }
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::CfObjectMove_setAllEffectBits() {
    // Loop the counter 0..0x2B through the vtable slot +0x208 (the int-taking
    // form of CfObjectMove_setEffectSlotBit, declared with retail arity on
    // CfObjectMove, so the call dispatches directly).
    for (int i = 0; i < 0x2C; i++) {
        this->CfObjectMove_setEffectSlotBit(i);
    }
}
} // namespace cf

namespace cf {

// Same sub-object +0xE4 double-query scheme as CfObjectModel_UnkVirtualFunc18,
// returning the CCharEffect slot query result (0 on the null path).
int cf::CfObjectMove::CfObjectMove_isEffectSlotUsed(u32 arg) {
    cf::CfObject* sub = (cf::CfObject*)mSubObj38;
    if (sub != 0) {
        if (((cf::CfSubObj38Slots*)sub)->getCharEffect() != 0) {
            int r = ((cf::CfSubObj38Slots*)mSubObj38)->getCharEffect();
            return CharEffIsSlotOccupied((cf::CCharEffect*)r, arg);
        }
    }
    return 0;
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::CfObjectMove_signalEffectSlot(u32 arg) {
    cf::CfObject* sub = (cf::CfObject*)mSubObj38;
    if (sub != 0) {
        if (((cf::CfSubObj38Slots*)sub)->getCharEffect() != 0) {
            int r = ((cf::CfSubObj38Slots*)mSubObj38)->getCharEffect();
            CharEffSetPointEnabled((::CCharEffect*)r, arg);
        }
    }
}
} // namespace cf

namespace cf {

// Slot 0x1BC. Query the +0x38 sub-object's vtable
// slot +0xE4; on a non-zero result re-run the query (retail reloads the
// sub pointer) and forward the query result plus the incoming arg to
// CharEffRemoveByPtr.
void cf::CfObjectMove::CfObjectModel_detachEffectSlot(void* arg) {
    cf::CfObject* sub = (cf::CfObject*)this->mSubObj38;
    if (sub != 0) {
        if (((cf::CfSubObj38Slots*)sub)->getCharEffect() != 0) {
            int r = ((cf::CfSubObj38Slots*)this->mSubObj38)->getCharEffect();
            CharEffRemoveByPtr((::CCharEffect*)r, (void*)arg);
        }
    }
}
} // namespace cf

// Forward a position region (self+0x60C) to the region-library manager
// (sEneColiProbe); flag selects the attach (ColiListAppend) vs detach
// (Coli_ListRemoveNode) helper.
void CfObjectMove_setRegionAttached(void* obj, int flag) {
    cf::CfObjectMove* moveObj = (cf::CfObjectMove*)obj;
    if (sEneColiProbe != 0) {
        if (flag != 0) {
            ColiListAppend(sEneColiProbe, moveObj->_60C_region);
        } else {
            Coli_ListRemoveNode(sEneColiProbe, moveObj->_60C_region);
        }
    }
}

namespace cf {


// Slot 0x220: the CfGameManager loader result, or 0.
void* cf::CfObjectMove::CfObjectMove_loadResourceById(u32 param) {
    bool cond = (this->mField6DC != 0 && this->mField6E0 != 0);
    if (cond) {
        return createEffectForPlayer__Q22cf13CfGameManagerFv(param, (u32)this->mField6DC, (u32)this->mField6E0);
    }
    return 0;
}
} // namespace cf

namespace cf {

// Retail requestVoice__Q22cf8CfObjectFiUlff (0x800BF204): forwards the +0x38
// sub-object (+0x28) to the voice dispatcher, or returns false when absent.
// (Old func_800BE898 forced-name label renamed onto the true retail method
// name; CfObject.hpp decl return fixed void -> bool.)
bool cf::CfObject::requestVoice(int a, u32 b, float c, float d) {
    struct VoiceSub28View { u8 _00[0x28]; u8 sub28; };
    CfObjectImpl* sub = mSubObj38;
    if (sub != 0) {
        return playGated(&((VoiceSub28View*)sub)->sub28);
    }
    return false;
}
} // namespace cf

int CfObjectMove_checkSubCounter(cf::CfObjectMove* moveObj, int value) {
    // Sub-object state query: returns whether the sub's +0x2C counter equals
    // `value`, or (for negative values) whether the counter is non-negative.
    struct SubObj { int dummy0[11]; int field_2c; };
    SubObj* sub = (SubObj*)moveObj->mSubObj38;
    if (sub != 0) {
        if (value >= 0) {
            return (sub->field_2c - value) == 0;
        }
        return ((u32)sub->field_2c >> 31) ^ 1;
    }
    return 0;
}

namespace cf {


// Retail func_800BE8F4: sub-object state query - null sub-object or negative
// +0x2C counter yields -1, else the +0x30 word. (Old getSubState method body
// moved verbatim onto the retail unmangled name.)
extern "C" int func_800BE8F4(cf::CfObjectMove* moveObj) {
    struct SubObj { int dummy0[11]; int field_2c; int field_30; };
    SubObj* sub = (SubObj*)moveObj->mSubObj38;
    if (sub != 0) {
        if (sub->field_2c >= 0) {
            return sub->field_30;
        }
        return -1;
    }
    return -1;
}

} // namespace cf

namespace cf {

// Retail CfObjectMove_releaseVoiceHandle: release the +0x38 sub-object's voice handle.
// (Old freeSub method body moved verbatim onto the retail unmangled name.)
extern "C" void CfObjectMove_releaseVoiceHandle(cf::CfObjectMove* moveObj)
{
    extern void stopVoiceB(void*);
    char* sub = (char*)moveObj->mSubObj38;
    if (sub != 0) {
        stopVoiceB(sub + 0x28);
    }
}
} // namespace cf


// retail: lwz r3,0xB0(r3); lhz r3,0xC(r3); blr
u16 CfObjectMove_getSubB0FieldC(void* moveObj) { return ((cf::CfResImpl*)((cf::CfObjectMove*)moveObj)->mSubObjB0)->field_0C; }

namespace cf {


// Retail CfObjectMove_setSubB0FieldC: store to the +0xB0 sub-object's +0xC halfword.
// (Old setSubFieldC method body moved verbatim onto the retail name.)
extern "C" void CfObjectMove_setSubB0FieldC(cf::CfObjectMove* moveObj, unsigned short val) {
    cf::CfResImpl* ptr = (cf::CfResImpl*)moveObj->mSubObjB0;
    ptr->field_0C = val;
}
} // namespace cf

namespace cf {

// Retail CfObjectMove_getSubB0FieldA: sign-extended load of the +0xB0 sub-object's +0xA
// halfword. (Old getSubFieldA method body moved onto the retail name.)
extern "C" int CfObjectMove_getSubB0FieldA(cf::CfObjectMove* moveObj) { return ((cf::CfResImpl*)moveObj->mSubObjB0)->field_0A; }
} // namespace cf

namespace cf {

// Retail CfObjectMove_setSubB0FieldA: store to the +0xB0 sub-object's +0xA halfword.
// (Old setSubFieldA method body moved onto the retail name.)
extern "C" void CfObjectMove_setSubB0FieldA(cf::CfObjectMove* moveObj, unsigned short val) {
    cf::CfResImpl* ptr = (cf::CfResImpl*)moveObj->mSubObjB0;
    ptr->field_0A = val;
}
} // namespace cf

namespace cf {

// Retail CfObjectMove_getSubB0FieldE: sign-extended load of the +0xB0 sub-object's +0xE
// halfword. (Old getSubFieldE method body moved onto the retail name.)
extern "C" int CfObjectMove_getSubB0FieldE(cf::CfObjectMove* moveObj) { return ((cf::CfResImpl*)moveObj->mSubObjB0)->field_0E; }
} // namespace cf

namespace cf {

// Retail CfObjectMove_setSubB0FieldE: store to the +0xB0 sub-object's +0xE halfword.
// (Old setSubFieldE method body moved onto the retail name.)
extern "C" void CfObjectMove_setSubB0FieldE(cf::CfObjectMove* moveObj, unsigned short val) {
    cf::CfResImpl* ptr = (cf::CfResImpl*)moveObj->mSubObjB0;
    ptr->field_0E = val;
}
} // namespace cf

namespace cf {

extern "C" void CfObject_isMoveActiveNow__Q22cf12CfObjectMoveFv(cf::CfObjectMove* moveObj) {
    reinterpret_cast<cf::CfResImpl*>(moveObj->mSubObjB0)->ResObj_IsInUse_C860();
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::CfObject_forwardSubObject() {
    reinterpret_cast<cf::CfResImpl*>(this->mSubObjB0)->CfObjectMove_relaySubB0Slot14();
}
} // namespace cf


 // namespace cf

namespace cf {

// Slot 0x144: forwards to CfResObjImpl::ResObj_SetWork_CD68 (slot +0x30).
void cf::CfObjectMove::CfObject_setAnimSlotEntry(u32 idx, u32 value) {
    reinterpret_cast<cf::CfResImpl*>(this->mSubObjB0)->ResObj_SetWork_CD68(idx, value);
}
} // namespace cf

namespace cf {

// Slot 0x148: forwards to CfResObjImpl::ResObj_GetWork_CCBC (slot +0x34).
u32 cf::CfObjectMove::CfObject_getSlotBits(u32 idx) {
    reinterpret_cast<cf::CfResImpl*>(this->mSubObjB0)->ResObj_GetWork_CCBC(idx);
}
} // namespace cf

namespace cf {

// Slot 0x80.
void cf::CfObjectMove::CfObject_refreshSubB0() {
    // Double-hop through the +0xB0 sub-object's vtable slots +0x0C and
    // +0x10 (Shift-padded view: the vptr sits at object+0x10). Retail
    // reloads mSubObjB0 for each call, so keep the two calls as separate
    // member accesses rather than a cached pointer.
    reinterpret_cast<cf::CfResImpl*>(this->mSubObjB0)->ResObj_DispatchState_CCE0();
    reinterpret_cast<cf::CfResImpl*>(this->mSubObjB0)->CfResObj_noop10();
}
} // namespace cf

// Slot +0x38 relay, inlined into CfObjectMove_setModelListLock; the
// out-of-line copy was dead-stripped in retail, but it places the weak
// CfResImpl::CfResObj_false38 right after CfResObj_noop10.
void CfObjectMove_relaySubB0Slot38(cf::CfObjectMove* moveObj) {
    reinterpret_cast<cf::CfResImpl*>(moveObj->mSubObjB0)->CfResObj_false38();
}

namespace cf {


// Slot 0x1D0. Releases the indexed +0x6F8 slot: stop its animation model through the
// +0x98 sub-object (vtable +0xC8), detach its character-effect slots via
// the +0x38 sub-object's +0xE4 query, release the model list, and clear the
// slot. Then clears the matching +0x6C flag bit (18 for slot 1, 17 for
// slot 0).
void cf::CfObjectMove::CfObjectMove_releaseSlotById(int index) {
    cf::CfObjectMove* moveObj = this;
    if (index < 2) {
        if (moveObj->mField6F8[index] != 0) {
            if (moveObj->mSubObj98 != 0) {
                reinterpret_cast<CScnItemModel*>(moveObj->mSubObj98)->vfuncC8((CScnItemModel*)moveObj->mField6F8[index]);
            }
            cf::CfObject* sub38 = (cf::CfObject*)moveObj->mSubObj38;
            if (sub38 != 0) {
                if (((cf::CfSubObj38Slots*)sub38)->getCharEffect() != 0) {
                    int q = ((cf::CfSubObj38Slots*)moveObj->mSubObj38)->getCharEffect();
                    CharEffDetachBySubId((::CCharEffect*)q, (CScnItemModel*)moveObj->mField6F8[index]);
                }
            }
            Scn_IsAnimActiveOrNull((CScnItemModel*)moveObj->mField6F8[index]);
            moveObj->mField6F8[index] = 0;
        }
        if (index == 1) {
            moveObj->field_0x6C &= ~0x00002000;
        } else {
            moveObj->field_0x6C &= ~0x00001000;
        }
    }
}
} // namespace cf

namespace cf {

// Slot 0x158: forwards to the CfObjectModel implementation.
void cf::CfObjectMove::setPointEnabled(int flag) {
    CfObjectModel::setPointEnabled(flag);
    if ((this->unk64 & 8) != 0 && flag == 0 && sEneColiProbe != 0) {
        // flag is provably 0 here, so the attach path never runs; it is
        // retained because retail emits both sides of the inner flag test
        // (one cmpwi in cr1 serves both tests, with attach as the
        // fall-through).
        if (flag != 0) {
            ColiListAppend(sEneColiProbe, this->_60C_region);
        } else {
            Coli_ListRemoveNode(sEneColiProbe, this->_60C_region);
        }
    }
}
} // namespace cf

namespace cf {

// Slot 0x1C0. Raises bit 21 of mFlags68 (or
// clears bit 21 when the flag is 0), then walks the two +0x6F8 slots,
// forwarding the flag to each whose +0x7A4 bit 1 differs.
void cf::CfObjectMove::CfObjectModel_setModelVisible(int flag) {
    if (flag != 0) {
        this->mFlags68 |= 0x00200000;
    } else {
        this->mFlags68 &= ~0x00200000;
    }
    for (int i = 0; i < 2; i++) {
        cf::CfObjectModelSub98* s = (cf::CfObjectModelSub98*)this->mField6F8[i];
        if (s != 0 && (((s->field_7A4 >> 1) & 1) != flag)) {
            simSetFlag2OnTree((CScnItemModel*)s, flag);
        }
    }
}
} // namespace cf

namespace cf {

void* cf::CfObjectMove::CfObjectModel_checkTargetNode(void* arg) {
    return (void*)reinterpret_cast<cf::CfResImpl*>(this->mSubObjB0)->CfResObj_unk48((u32)arg);
}
} // namespace cf

namespace cf {


// Slot 0xE4. Teardown/init sequence: base model funcs 2 and 1 (vtable
// +0x17C/+0x178), then the +0x1D0 slot (CfObjectMove_releaseSlotById) with
// flags 0 and 1, the +0x90/+0x94 word pair is cleared, and the argument goes
// to the +0x18C slot (CfObjectModel_checkTargetNode), whose result is returned.
int cf::CfObjectMove::CfObject_resetAnimSlots(u32 arg) {
    CfObjectModel_releaseModelList();  // vtable +0x17C
    CfObjectModel_releaseModelSub();  // vtable +0x178
    CfObjectMove_releaseSlotById(0);
    CfObjectMove_releaseSlotById(1);
    field_0x90 = 0;
    field_0x94 = 0;
    return (int)CfObjectModel_checkTargetNode((void*)arg);  // vtable +0x18C
}
} // namespace cf

namespace cf {

// Slot 0xE8: releases the model list (vtable +0x17C), clears the +0x94 word
// and forwards the argument to the +0xB0 sub-object's vtable slot +0x4C.
int cf::CfObjectMove::CfObject_clearAnimEntry(u32 arg) {
    CfObjectModel_releaseModelList();
    field_0x94 = 0;
    return reinterpret_cast<cf::CfResImpl*>(mSubObjB0)->CfResObj_unk4C(arg);
}
} // namespace cf

// Slot +0x3C relay, inlined into the CfObject_armAnimSlot* family; the
// out-of-line copy was dead-stripped in retail, but it places the weak
// CfResImpl::CfResObj_unk3C right after CfResObj_unk4C.
void CfObjectMove_relaySubB0Slot3C(cf::CfObjectMove* moveObj, u32 id, u32 flag) {
    reinterpret_cast<cf::CfResImpl*>(moveObj->mSubObjB0)->CfResObj_unk3C(id, flag);
}

// Look up a bdat column (offset 0x7 into the column-name table) for the
// given id/flag; tail-calls the shared bdat reader.
u32 CfObjectMove_lookupBdatCol7(u32 id, u32 flag) {
    return bdatBitFromCol(id, &lbl_eu_804FC550[0x7], flag);
}

// Column-name lookup through the bdat reader: index self->field_710[flag],
// resolve column offset 0x7 of the name table, then map the u16 result to a
// name string via CfBdat::getBdatStringEntry.
const char* CfObjectMove_getBdatNameCol7(cf::CfObjectMove* moveObj, u32 flag) {
    u32 result = bdatBitFromCol(moveObj->field_710[flag], &lbl_eu_804FC550[0x7], flag);
    return cf::CfBdat::getBdatStringEntry((u16)result);
}


// Same as CfObjectMove_getBdatNameCol7 but column offset 0x11.
const char* CfObjectMove_getBdatNameCol11(cf::CfObjectMove* moveObj, u32 flag) {
    u32 result = bdatBitFromCol(moveObj->field_710[flag], &lbl_eu_804FC550[0x11], flag);
    return cf::CfBdat::getBdatStringEntry((u16)result);
}

// Same as CfObjectMove_lookupBdatCol7 but column offset 0x11.
u32 CfObjectMove_lookupBdatCol11(u32 id, u32 flag) {
    return bdatBitFromCol(id, &lbl_eu_804FC550[0x11], flag);
}

namespace cf {

extern "C" void CfObjectMove_relaySubB0Slot40(cf::CfObjectMove* moveObj, int arg) {
    reinterpret_cast<cf::CfResImpl*>(moveObj->mSubObjB0)->CfResObj_noop40(arg);
}
} // namespace cf

namespace cf {









// Slots 0xEC/0xF8 (bdat id, slot index). Both look up the id via resolveWpnTok, record
// the id and the column-0x7 result in the +0x710/+0x70C u16 arrays, then
// either clear the slot (vtable +0x1D0 with a 0/1 flag) or arm it (vtable
// +0x144 with the bdat result) plus the +0xB0 sub-object's vtable +0x3C.
// func_800BF7A0 uses slot 0 / flags 6,0; func_800BF980 slot 1 / flags 7,1.
int cf::CfObjectMove::CfObject_armAnimSlot0(u32 arg1, u32 arg2) {
    int r = (int)cf::CfBdat::resolveWpnTok(arg1);
    this->field_710[0] = (u16)arg1;
    this->field_70C[0] = (u16)bdatBitFromCol(arg1, &lbl_eu_804FC550[0x7], 0);
    if (r == 0) {
        this->CfObjectMove_releaseSlotById(0);
    } else {
        this->field_70C[0] = (u16)((int (*)(u32))lookupExwpTag)(arg2);
        this->CfObject_setAnimSlotEntry(6, (u32)r);
        if (this->mSubObj98 != 0) {
            CfObjectMove_relaySubB0Slot3C(this, (u32)r, 0);
        }
    }
    return 1;
}
} // namespace cf

namespace cf {

// Slot 0xF0 (bdat id, slot index). Unlike the 39/42 pair the slot
// index is first converted to a name (CfBdat::getBdatStringEntry) and the arm
// path feeds that name back through lookupExwpTag. Slot 0 / flags 6,0.
int cf::CfObjectMove::CfObject_armAnimSlot0N(u32 arg1, u32 arg2) {
    int r;
    u32 name;
    name = (u32)cf::CfBdat::getBdatStringEntry((u16)arg2);
    r = (int)cf::CfBdat::resolveWpnTok(arg1);
    this->field_710[0] = (u16)arg1;
    this->field_70C[0] = (u16)bdatBitFromCol(arg1, &lbl_eu_804FC550[0x7], 0);
    if (r == 0) {
        this->CfObjectMove_releaseSlotById(0);
    } else {
        this->field_70C[0] = (u16)((int (*)(u32))lookupExwpTag)(name);
        this->CfObject_setAnimSlotEntry(6, (u32)r);
        if (this->mSubObj98 != 0) {
            CfObjectMove_relaySubB0Slot3C(this, (u32)r, 0);
        }
    }
    return 1;
}
} // namespace cf

namespace cf {

int cf::CfObjectMove::CfObject_armAnimSlot1(u32 arg1, u32 arg2) {
    int r = (int)cf::CfBdat::resolveWpnTok(arg1);
    this->field_710[1] = (u16)arg1;
    this->field_70C[1] = (u16)bdatBitFromCol(arg1, &lbl_eu_804FC550[0x7], 1);
    if (r == 0) {
        this->CfObjectMove_releaseSlotById(1);
    } else {
        this->field_70C[1] = (u16)((int (*)(u32))lookupExwpTag)(arg2);
        this->CfObject_setAnimSlotEntry(7, (u32)r);
        if (this->mSubObj98 != 0) {
            CfObjectMove_relaySubB0Slot3C(this, (u32)r, 1);
        }
    }
    return 1;
}
} // namespace cf

namespace cf {

// Slot 0xFC (bdat id, slot index). Same name round-trip as
// CfObject_UnkVirtualFunc40 but slot 1 / flags 7,1. r is declared first so
// MWCC colours it into r31 (retail keeps r in r31, the func_801424A8
// result in r30).
int cf::CfObjectMove::CfObject_armAnimSlot1N(u32 arg1, u32 arg2) {
    int r;
    u32 name;
    name = (u32)cf::CfBdat::getBdatStringEntry((u16)arg2);
    r = (int)cf::CfBdat::resolveWpnTok(arg1);
    this->field_710[1] = (u16)arg1;
    this->field_70C[1] = (u16)bdatBitFromCol(arg1, &lbl_eu_804FC550[0x7], 1);
    if (r == 0) {
        this->CfObjectMove_releaseSlotById(1);
    } else {
        this->field_70C[1] = (u16)((int (*)(u32))lookupExwpTag)(name);
        this->CfObject_setAnimSlotEntry(7, (u32)r);
        if (this->mSubObj98 != 0) {
            CfObjectMove_relaySubB0Slot3C(this, (u32)r, 1);
        }
    }
    return 1;
}
} // namespace cf

namespace cf {

// Slot 0x104 (bdat name/id, slot index). Look up the id via
// lookupExwpTag; when positive and the +0x98 sub-object and the indexed
// +0x6F8 slot both exist, stop the slot's animation model (vtable +0xC8) and
// re-arm it with the name (vtable +0xC4, flag 0). Retail re-tests the same
// two conditions around the first call (MWCC reuses the cr1/cr0 results), and
// reloads both sub-object pointers from memory after the call (no callee-saved
// registers free), so the members are re-read at each use site. The id is
// finally stored as a u16 in the +0x70C slot array.
void cf::CfObjectMove::CfObject_rearmAnimSlot(u32 value, u32 index) {
    int result = ((int (*)(u32))lookupExwpTag)(value);
    if (result > 0) {
        if (this->mSubObj98 != 0 && this->mField6F8[index] != 0) {
            if (this->mSubObj98 != 0 && this->mField6F8[index] != 0) {
                reinterpret_cast<CScnItemModel*>(this->mSubObj98)->vfuncC8((CScnItemModel*)this->mField6F8[index]);
            }
            reinterpret_cast<CScnItemModel*>(this->mSubObj98)->vfuncC4((CScnItemModel*)this->mField6F8[index], (const char*)value, 0);
        }
    }
    this->field_70C[index] = (u16)result;
}
} // namespace cf

namespace cf {
// Retail symbol is a bcctr thunk that leaves the caller's r4/r5/r6/f1/f2 live
// into CfResObjImpl::ResObj_NotifySound_C888 (slot +0x54).
extern "C" void CfObjectMove_relaySubB0Slot54(cf::CfObjectMove* moveObj, int a, int b, int c, float f1, float f2) {
    reinterpret_cast<cf::CfResImpl*>(moveObj->mSubObjB0)->ResObj_NotifySound_C888(a, b, c, f1, f2);
}
} // namespace cf

namespace cf {
extern "C" void CfObjectMove_relaySubB0Slot58(cf::CfObjectMove* moveObj, int arg2, int arg3) {
    reinterpret_cast<cf::CfResImpl*>(moveObj->mSubObjB0)->CfResObj_noop58(arg2, arg3);
}
} // namespace cf

// Slot +0x5C relay: nothing calls it, so retail dead-stripped it, but it
// places the weak CfResImpl::CfResObj_unk5C right after CfResObj_noop58.
void CfObjectMove_relaySubB0Slot5C(cf::CfObjectMove* moveObj, int arg2, int arg3, int arg4) {
    reinterpret_cast<cf::CfResImpl*>(moveObj->mSubObjB0)->CfResObj_unk5C(arg2, arg3, arg4);
}

namespace cf {
extern "C" void CfObjectMove_relaySubB0Slot60(cf::CfObjectMove* moveObj) {
    reinterpret_cast<cf::CfResImpl*>(moveObj->mSubObjB0)->ResObj_PollActive_C950();
}
} // namespace cf

namespace cf {
extern "C" void CfObjectMove_relaySubB0Slot28(cf::CfObjectMove* moveObj) {
    reinterpret_cast<cf::CfResImpl*>(moveObj->mSubObjB0)->CfResObj_noop28();
}
} // namespace cf

namespace cf {
extern "C" void CfObjectMove_relaySubB0Slot2C(void* moveObj) {
    reinterpret_cast<cf::CfResImpl*>(((cf::CfObjectMove*)moveObj)->mSubObjB0)->CfResObj_noop2C();
}
} // namespace cf


namespace cf {
extern "C" void CfObjectMove_relaySubB0Slot68(cf::CfObjectMove* moveObj) {
    reinterpret_cast<cf::CfResImpl*>(moveObj->mSubObjB0)->CfResObj_true68();
}
} // namespace cf

namespace cf {


// (isActive's `return 1` body is the already-FULL CfResObj_true68 twin; no
// separate method body - retail keeps one copy.)

// Retail CfObjectMove_setFlag6C9Bit0: insert the incoming bit into b0 of mFlags6C9
// (rlwimi r0,r4,0,31,31). (Old setBit6c9 method body moved verbatim onto
// the retail unmangled name.)
extern "C" void CfObjectMove_setFlag6C9Bit0(cf::CfObjectMove* moveObj, unsigned long bit) {
    moveObj->mMode6C9.b0 = bit;
}
} // namespace cf

namespace cf {

// Slot 0x168. Base call first, then the usual +0x38
// sub-object +0xE4 double-query; on success call the camera-time helper
// with (query result, 1.0f - value).
void cf::CfObjectMove::CfObject_syncModelRate(float value) {
    CfObjectModel::CfObject_syncModelRate(value);
    cf::CfObject* sub = (cf::CfObject*)this->mSubObj38;
    if (sub != 0) {
        if (((cf::CfSubObj38Slots*)sub)->getCharEffect() != 0) {
            int r = ((cf::CfSubObj38Slots*)this->mSubObj38)->getCharEffect();
            CharEffSetSlotFloat((void*)r, 1.0f - value);
        }
    }
}
} // namespace cf

namespace cf {

// Retail CfObjectMove_getSelfIfActive: return this when set (non-null and unk64 bit 3),
// else null. (Old testFlag8 method body moved verbatim onto the retail
// unmangled name.)
extern "C" cf::CfObjectMove* CfObjectMove_getSelfIfActive(cf::CfObjectMove* moveObj) {
    if (moveObj != NULL && (moveObj->unk64 & 8) != 0) {
        return moveObj;
    }
    return NULL;
}
} // namespace cf

