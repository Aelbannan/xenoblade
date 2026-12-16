// Decompiled unit kyoshin/cf/CtrlMoveNpc.
//
// CtrlMoveNpc - NPC movement controller. Derived from CtrlMoveBase (base
// occupies 0x00..0x4B; secondary vtable at 0x48 overwritten by the derived
// ctor). Own fields begin at 0x4C; mStateFunc (0x4C) is a ptmf, null by
// default and set to a real state function by beginNpcMove.
//
// Class layout lives in kyoshin/cf/CtrlMoveNpc.hpp.

#include "kyoshin/cf/CfBdat.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include <monolib/math/CVec3.hpp>
#include <revolution/MTX.h>
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/CtrlMoveNpc.hpp"
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }
#include "monolib/scn/code_804BC9EC.hpp"

// ---------------------------------------------------------------------------
// Types (unit-private)
// ---------------------------------------------------------------------------

// MWCC pointer-to-member-function (12 bytes). Layout matches Runtime/ptmf.c:
//   this_delta @+0, v_offset @+4, f_data @+8.
struct PTMF {
    int this_delta;
    int v_offset;
    int f_data;
};


using cf::CtrlMoveNpc;

// ---------------------------------------------------------------------------
// Imports
// ---------------------------------------------------------------------------

// Functions whose retail symbols are pre-mangled/unmangled names: declared with
// C linkage so the literal symbol name is resolved/emitted verbatim.
extern "C" {

// ptmf runtime.
long __ptmf_test(PTMF* ptmf);
void __ptmf_scall(...);

// initial state-function ptmf triple (retail .data 0x80532DA8, 12 bytes).
extern u32 sNpcMoveInitialStateFunc[3];

// bdat helpers / task helpers / movement helper (unmangled global symbols).
// Bdat_GetTable_AA34 and getBdatStringColumnValue come from kyoshin/code_801862C0.hpp.
// isNpcRowUsable is defined below; this prototype fixes its C linkage so the
// retail unmangled symbol name is emitted.

u32 Bdat_GetMaxRow_B1EC(void* bdat);
void ScnData_FwdB7D9C(void*, s8 v);
void ScnData_FwdB7DD4(void*, u8 v);
int isNpcRowUsable(u32 idx, const char* p1, const char* p2, const char* p3,
                  const char* p4, const char* p5, const char* p6, const char* p7);

// Movement base helpers / npc move helpers (unmangled global symbols).
void moveBaseUpdate(CtrlMoveNpc* ths, const ml::CVec3* a, const ml::CVec3* b,
                   int c, int d);
void moveBaseUnlink(CtrlMoveNpc* ths);
int  VecMath_CircleOverlapXZ(const ml::CVec3* sub, const ml::CVec3* v, f32 f1, f32 f2);



} // C-linkage import block
u32 Bdat_GetRowBase_B41C(void* bdat);
// Defined in CtrlMoveEne.cpp (C++ linkage).

// Linker-label data imports. MWCC emits global-variable names unmangled.


// Warning() file / format rodata strings.

// ptr member-function null constant (3 words).
extern int (CtrlMoveNpc::*const __ptmf_null)();

// sdata2 float literals referenced by beginNpcMove / tickNpcMove.
extern const f32 lbl_eu_80667C78[2];

// bdat column string table + row bitmap + other globals.
extern const char sNpcRowColumnNames[];
extern u32 sNpcRowUsableBitmap[];
extern u32 gCfTEventFrameCounter;     // global value copied into mStartFrame

// ---------------------------------------------------------------------------
// CtrlMoveNpc::CtrlMoveNpc - constructor
// ---------------------------------------------------------------------------
namespace cf {

CtrlMoveNpc::CtrlMoveNpc(void* owner) : CtrlMoveBase(owner) {
    this->mStateFunc = __ptmf_null;
}

}

// ---------------------------------------------------------------------------
// NpcMove_DispatchState - dispatch the state ptmf if set; return "was set".
// ---------------------------------------------------------------------------
namespace cf {

extern "C" void beginNpcMove(CtrlMoveNpc* ths, const ml::CVec3* vec, f32 scale, f32 paramB) {
    ths->mField64 = 4;
    ths->mTargetPos = *vec;
    ths->mMoveScale = scale;
    ths->mHeadAngleDeg = paramB;

    // The base data pointer is re-loaded for each access in the retail.
    ths->mMoveRateScale =
        *reinterpret_cast<float*>(ths->mpDataPtr->mPosObj->CfObject_getMoveRateScale());
    ths->mStartFrame = gCfTEventFrameCounter;
    ths->mApproachSpeed = 0.1f;
    ths->mpDataPtr->field_0x14 = 0.0f;

    // PS vector subtraction: delta = target - current position.
    ml::CVec3* pos = ths->mpDataPtr->mPosObj->CfObject_getPosVector();
    ml::CVec3 diff = *vec - *pos;
    float len2 = diff.x * diff.x + diff.z * diff.z;

    // Normalise the horizontal distance, guarding the epsilon case.
    float sq;
    sq = nw4r::math::FSqrt(len2);

    float t = 0.2f + 3.6f * sq / scale;
    if (t > ml::epsilon) {
        float v = t / ths->mMoveRateScale;
        ths->mApproachSpeed = v;
        ths->mApproachSpeed = (v < 0.1f) ? 0.1f : (v > 1.0f) ? 1.0f : v;
    }

    maskMoveChildFlags((maskMoveChildFlags_obj*)(cf::CtrlMoveBase*)ths);
    ths->mVelocity = ml::CVec3::zero;
    ths->mStateFunc = *reinterpret_cast<int (CtrlMoveNpc::*const*)()>(sNpcMoveInitialStateFunc);
}

}

// ---------------------------------------------------------------------------
// beginNpcMove - pick a movement target, initialise move fields and
// set the state fn. Approached-fraction is clamped into [0, max].
// ---------------------------------------------------------------------------
namespace cf {

extern "C" int NpcMove_DispatchState(CtrlMoveNpc* ths) {
    if (ths->mStateFunc) {
        (ths->*ths->mStateFunc)();
    }
    return ths->mStateFunc != 0 ? 1 : 0;
}

}


// NpcMove_ClearRowBmp - clear the 16-byte Npc row bitmap.
void NpcMove_ClearRowBmp() {
    memset(sNpcRowUsableBitmap, 0, 0x10);
}



// ---------------------------------------------------------------------------
// isNpcRowUsable - range check an Npc table row against row/value
// columns. Returns whether the row is "usable" for the current situation.
// C linkage inherited from the prototype above (retail symbol is unmangled).
// ---------------------------------------------------------------------------
int isNpcRowUsable(u32 idx, const char* p1, const char* p2, const char* p3,
                  const char* p4, const char* p5, const char* p6, const char* p7) {
    void* bdat = ::cf::CfBdat::spCurMapLodListFileData;
    // Column values live in address-taken slots (full-word stores after each
    // call); the u8/u16 casts at each use site lower to lbz/lhz (retail
    // shape, cf. CfGimmickSaveOff ctor).
    u32 v0 = getBdatStringColumnValue(bdat, sNpcRowColumnNames, idx);
    u32 f = gmGameFlags;
    u8 v0b = *(u8*)&v0;
    if ((f & (0x02000000u | 0x400u)) && v0b != 0) {
        return 0;
    }

    u16 range0 = (u16)cf::CfGameManager::getQueuedFileEventCount();
    u32 v20 = getBdatStringColumnValue(bdat, p4, idx);
    u32 v1c = getBdatStringColumnValue(bdat, p5, idx);
    u32 v18 = getBdatStringColumnValue(bdat, p6, idx);
    u32 v14 = getBdatStringColumnValue(bdat, p7, idx);
    int flag1 = 1;
    if (*(u16*)&v1c != 0 && (u32)*(u16*)&v20 <= (u32)range0 &&
        (u32)range0 <= (u32)*(u16*)&v1c) flag1 = 0;
    if (*(u16*)&v14 != 0 && (u32)*(u16*)&v18 <= (u32)range0 &&
        (u32)range0 <= (u32)*(u16*)&v14) flag1 = 0;

    u32 v10 = getBdatStringColumnValue(bdat, p1, idx);
    int flag2 = 1;
    if (*(u16*)&v10 != 0) {
        u16 range1 = (u16)cf::CfGameManager::getResourceFromTable((u32)*(u16*)&v10);
        u32 v0c = getBdatStringColumnValue(bdat, p2, idx);
        u32 v08 = getBdatStringColumnValue(bdat, p3, idx);
        u8 v08b = *(u8*)&v08;
        if ((u32)*(u8*)&v0c <= (u32)range1 && (u32)range1 <= (u32)v08b)
            flag2 = 0;

        if (*(u16*)&v1c != 0 || *(u16*)&v14 != 0) {
            int ret = 0;
            if (flag1 != 0 || flag2 != 0) {
                ret = 1;
            }
            return ret;
        }
        return flag2;
    }
    return flag1;
}


// ---------------------------------------------------------------------------
// Non-target functions kept from the scaffold so the unit still builds.
// ---------------------------------------------------------------------------
// ---------------------------------------------------------------------------
// tickNpcMove - approach-an Npc toward its movement target. Computes
// the target delta, drives the move helpers, and returns to idle (empty state
// fn) once the target is nearly reached or approach no longer applies.
// ---------------------------------------------------------------------------
namespace cf {
void tickNpcMove(CtrlMoveNpc* ths) {
    const ml::CVec3* pos =
        ths->mpDataPtr->mPosObj->CfObject_getPosVector();

    // PS vector subtraction: delta = target - current position.
    ml::CVec3 v2;
    ml::CVec3 v = ths->mTargetPos - *pos;

    // Horizontal (XZ) distance squared to the target.
    const f32 len2 = v.x * v.x + v.z * v.z;

    if (len2 > 0.040000003f) {
        f32 speed = ths->mApproachSpeed;
        if (len2 < 4.0f) {
            // Norm the horizontal distance, guarding the epsilon case.
            f32 len;
            len = nw4r::math::FSqrt(len2);
            speed = (ths->mApproachSpeed - 0.1f) * ((len - 0.2f) / 2.0f) + 0.1f;
        }

        v2.set(0.0f, 0.0f, 0.0f);
        moveBaseUpdate(ths, &v2, &ths->mTargetPos, 1, 0);
        setMoveFacing((cf::CtrlMoveBase*)ths, &v2, speed);
        if (VecMath_CircleOverlapXZ(pos, &ths->mTargetPos, speed, 0.2f) == 0) {
            return;
        }
    }

    // Idle tail: clear the approach rate; when paramB allows it, also run the
    // turn-rate helper before dropping back to the idle state function.
    ths->mpDataPtr->field_0x14 = 0.0f;
    if (ths->mHeadAngleDeg < lbl_eu_80667C78[0]) {
        ths->mpDataPtr->commitHeadAngle(
                      ths->mHeadAngleDeg * ml::deg2rad);
        ths->mStateFunc = __ptmf_null;
        moveBaseUnlink(ths);
    } else {
        ths->mStateFunc = __ptmf_null;
        moveBaseUnlink(ths);
    }
}
}


// ---------------------------------------------------------------------------
// refreshNpcRowFlags - walk the table rows, toggling a per-row bit in the
// bitmap and notifying LOD when the usable-flag flips.
// C linkage inherited from the CfGameManager.hpp declaration
// (retail symbol is the unmangled pre-mangled name).
// ---------------------------------------------------------------------------
void refreshNpcRowFlags() {
    Bdat_GetTable_AA34();
    void* bdat = ::cf::CfBdat::spCurMapLodListFileData;
    cf::CfGameManager::getGameSubManager();

    u32* bitmap;
    const char* str;
    s32 base = (s32)Bdat_GetRowBase_B41C(bdat);
    s32 count = (s32)Bdat_GetMaxRow_B1EC(bdat);
    bitmap = sNpcRowUsableBitmap;
    str = sNpcRowColumnNames;
    s32 end = base + count;

    for (s32 idx = base; idx < end; idx++) {
        // Byte-extract the row value: store the full call result to a stack
        // slot (address-taken local) and read the low byte back with lbz,
        // matching the retail shape (see CfGimmickSaveOff ctor pattern).
        u32 vfull = getBdatStringColumnValue(bdat, &str[0x38], idx);
        u8 v = *(u8*)&vfull;
        if (isNpcRowUsable(idx, &str[0x6], &str[0xe], &str[0x17],
                          &str[0x20], &str[0x26], &str[0x2c], &str[0x32]) != 0) {
            s32 word = idx >> 5;
            u32 w = bitmap[word];
            u32 bit = 1u << (idx & 31);
            if (w & bit) {
                bitmap[word] = w & ~bit;
                CTaskLOD::activateLOD(v);
                ScnData_FwdB7D9C(getScnHandle(), v);
            }
        } else {
            s32 word = idx >> 5;
            u32 w = bitmap[word];
            u32 bit = 1u << (idx & 31);
            if (!(w & bit)) {
                bitmap[word] = w | bit;
                CTaskLOD::deactivateLOD(v);
                ScnData_FwdB7DD4(getScnHandle(), v);
            }
        }
    }
}

// ============================================================================
// Retail data owned by this TU. Defined here at EOF so -ipa codegen for
// the functions above is unaffected.
// ============================================================================

// [.data] 0x80532DA8-0x80532DB4 (12B): ptmf-shaped triple {0, -1, tickNpcMove}.
// Named with the retail label: the word-typed declaration above round-trips
// the 12-byte copy into mStateFunc with identical codegen.
u32 sNpcMoveInitialStateFunc[3] = {
    0x00000000, 0xFFFFFFFF, (u32)&cf::tickNpcMove,
};

// [.bss] 0x805757E0-0x805757F0 (16B). The bss that follows belongs to
// COccCulling, CTaskCulling, CMenuVision and CSuddenCommu (JP splits).
u32 sNpcRowUsableBitmap[4];

// [.rodata] bdat column-name table (after the compiler-emitted RTTI name).
// name-guess: nine BDAT column names used only by isNpcRowUsable / refreshNpcRowFlags
__attribute__((used, aligned(8)))
const char sNpcRowColumnNames[0x40] = {
    0x65,0x72,0x61,0x73,0x65,0x00,0x71,0x75,0x65,0x73,0x74,0x49,0x44,0x00,0x71,0x73,
    0x74,0x5F,0x73,0x66,0x6C,0x67,0x00,0x71,0x73,0x74,0x5F,0x65,0x66,0x6C,0x67,0x00,
    0x73,0x66,0x6C,0x67,0x31,0x00,0x65,0x66,0x6C,0x67,0x31,0x00,0x73,0x66,0x6C,0x67,
    0x32,0x00,0x65,0x66,0x6C,0x67,0x32,0x00,0x6D,0x6F,0x64,0x65,0x6C,0x00,0x00,0x00,
};


// [.sdata2] 0x80667C58-0x80667C80 (40B): movement float table in retail order
// (splits .sdata2 80667C58-80): 0.1/0.0/0.2/3.6/1.0/~0.04/4.0/0.5/360.0+0.0.
// The ~0.04 slot uses the 0.040000003f spelling (same as CtrlNpc's table:
// plain 0.04f rounds to ...70A, retail is ...70B). lbl_eu_80667C78 is an
// 8-byte object (symbols.txt size 0x8), defined as an f32 pair; the code
// reads element [0]. Defined at EOF so the const values cannot propagate
// into the functions above (their lfs loads stay symbolic, as retail).
extern const f32 lbl_eu_80667C78[2] = { 360.0f, 0.0f };
