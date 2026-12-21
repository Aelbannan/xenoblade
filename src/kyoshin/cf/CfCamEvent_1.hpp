#pragma once

namespace cf { class CfObjectMove; }

#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/CfCamUtil.hpp"
#include <types.h>
#include <monolib/math/CVec3.hpp>
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/cf/CfCamEventManager.hpp"
#include "kyoshin/code_802405F4.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)


// CActorParam now included directly

// Opaque stand-in type for generic cam-event object pointers passed
// through the event-cam APIs (replaces raw void* in signatures/locals).



// Vector block read by CamEvtCheckAimAngles: twelve f32 words at 0x9C..0xC8. The
// first two triplets (0x9C / 0xAC) are self-dotted (squared lengths) and
// validated through acos against a threshold.
struct CamEventVecBlock {
    u8  _9C[0x9C - 0x00];
    f32 f_9C;   // 0x9C
    f32 f_A0;   // 0xA0
    f32 f_A4;   // 0xA4
    f32 f_A8;   // 0xA8
    f32 f_AC;   // 0xAC
    f32 f_B0;   // 0xB0
    f32 f_B4;   // 0xB4
    f32 f_B8;   // 0xB8
    f32 f_BC;   // 0xBC
    f32 f_C0;   // 0xC0
    f32 f_C4;   // 0xC4
    f32 f_C8;   // 0xC8
};

// Typed 12-word region of the same block (three aim triplets starting AT the
// block base). CamEvtCheckAimAngles copies this whole struct to the stack before
// the slot update call, which reproduces retail's 12-word GPR block copy.
struct CamEventData {
    ml::CVec3 v0;   // +0x00 (block 0x9C)
    ml::CVec3 v1;   // +0x0C (block 0xAC)
    ml::CVec3 v2;   // +0x18 (block 0xB8)
};

// Element region used by CamEvtDeadStp: the retail body treats the element
// pointer argument as an element base (x4 at +0x04, previous element one stride
// back at -0x10) and also reads an s16 count through the same pointer at
// +0x4D2 (the caller passes the manager base, so +0x4D2 aliases
// sub_0x4D0.count).
struct CfCamEventShakeElem {
    f32 x0;                // +0x00
    f32 x4;                // +0x04 - value shaken toward the previous element
    f32 x8;                // +0x08
    u16 id;                // +0x0C
    u16 c;                 // +0x0E
    u16 d;                 // +0x10
    u8  _012[0x4D2 - 0x12];
    s16 count;             // +0x4D2
};

// Camera-data block read by CamEvtCopyBlk (source: object from
// CScn::findCamera). Three f32 triplets at 0x10C/0x118/0x138 and an f32 at
// 0x1E0 are copied into the manager's 0x54..0x78 range (bit patterns, so
// the triplet members are f32 to keep the lwz/stw copy schedule).
struct CfCamEventCopySrc {
    u8  _000[0x10C - 0x000];
    ml::CVec3 v_10C;   // 0x10C -> mgr 0x54
    ml::CVec3 v_118;   // 0x118 -> mgr 0x6C
    u8  _124[0x138 - 0x124];
    ml::CVec3 v_138;   // 0x138 -> mgr 0x60
    u8  _144[0x1E0 - 0x144];
    f32 f_1E0;   // 0x1E0 -> mgr 0x78
};

// Word-wise region of an ml::CVec3 (kept for reference; the ctor uses plain
// struct assigns which MWCC lowers to the same GPR block copy).
struct CfCamEventVecWords {
    u32 w[3];
};


// Camera event manager - only forward-declared elsewhere; the complete layout
// is reconstructed here from the cam-event accessors.
// Word region of a camera-vector triplet: retail copies/fills these triplets as
// raw GPR words; ml::CVec3 would emit default-ctor/__as__ calls.
struct CamEventVecWords {
    union {
        u32 w[3];
        // Anonymous nesting makes MWCC emit lwz/stw for struct copies.
        struct {
            f32 x, y, z;
        };
    };
};

// Cam data table stored at the global cfCamEventDataTable / 0x80570C90.
struct CfCamDataTable {
    u16 h00;   // 0x00
    u16 h02;
    u16 h04;
    u16 h06;
    u16 h08;
    u16 h0A;
    u16 h0C;
    u16 h0E;
    u16 h10;
    u8  _12[0x14 - 0x12];
    f32 f14;   // 0x14
    f32 f18;   // 0x18
    ml::CVec3 sPos;    // 0x1C - s_posx/y/z columns (x0.01)
    ml::CVec3 sLook;   // 0x28 - s_lookx/y/z
    ml::CVec3 ePos;    // 0x34 - e_posx/y/z
    ml::CVec3 eLook;   // 0x40 - e_lookx/y/z
    u32 _pad4C;   // retail .bss 0x50 (struct 0x4C + 4 pad)
};
// 9-word float block used by the CamEvtUpdateFrame rotation recurrence; kept as
// a struct so the composition steps compile to GPR block copies.
struct CamEventMtx {
    f32 m[9];
};
// Per-event camera shake parameters (CfCamEvent_1.cpp).
extern FxParams cfCamEventWeightTable[12];

// 0x28-byte camera-source region read by CamEvtDispatchState: two aim vectors at
// +0x00/+0x0C, a third triplet at +0x18, and a scalar at +0x24. The triplets
// are CVec3 so whole-vector copies keep the retail lwz/stw schedule.
struct CamEventVecSrc {
    ml::CVec3 v0;   // +0x00
    ml::CVec3 v1;   // +0x0C
    ml::CVec3 v2;   // +0x18
    f32 f_24;       // +0x24
};



#include <nw4r/math/math_triangular.h>
using nw4r::math::CosFIdx;
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
extern "C" CfCamDataTable cfCamEventDataTable;
#include "kyoshin/cf/CfGameManager.hpp"
extern "C" u32   Bdat_GetMaxRow_B1EC(void* self);
extern "C" void* Bdat_GetTable_AA34(void);
u32   Bdat_GetRowBase_B41C(void* bdat);
extern char  cfCamEventSdaFloat[8];   // sdata column-name buffer (digit at +4)
extern char  sCfCamEventCamName1[0xA]; // data column-name buffer (digit at +8)
using nw4r::math::Atan2FIdx;
class CScn;
CScn* CfRes_getScene();
void CamEvtCalcAimPoint(ml::CVec3* out, cf::CfObject* src);
// Vector-normalize helper (body provided by this TU).

#include <nw4r/db/db_assert.h>
using nw4r::db::Warning;

// CfGameManager cam-event hooks (defined in this TU; retail symbols unmangled).

// GameManager helpers used by the cam-event advance.
// cfCam_recomputeEyeTarget -> cf::CfCamFollow::recomputeEyeTarget
void CamEvtBlendSlotVecs(ml::CVec3* out, cf::CfObject* src, cf::CfObject* other, u16 mode,
                         u16 sel, const ml::CVec3* in);
int CamEvtMapActionToCampaign(int action, int param);

// Pose-solver helper called by CamEvtSolveAimPair.
void CamEvtSolveAimPair(ml::CVec3* out1, ml::CVec3* out2, cf::CfObjectActor* a,
                               cf::CfObjectActor* b, ml::CVec3* v1, ml::CVec3* v2,
                               u16 c1, u16 c2, u8 s0, u8 s1);
u32   CfRes_getAllocHandle(void);
using nw4r::math::SinFIdx;


#include "kyoshin/cf/CfCamEventApi.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
