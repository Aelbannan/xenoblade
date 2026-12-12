#pragma once
// Shared views for the cf::CtrlPc family: the helpers and data views its pad
// handlers use. The player actor at CtrlAct+0x5C is the real cf::CfObjectPc
// (called through cf::CfObjectActor). Kept apart from CtrlPc.hpp so
// CtrlAct.hpp can use them before cf::CtrlPc is defined (CtrlPc derives from
// CtrlAct).
#include "kyoshin/menu/CMenuZeal.hpp"
#include <types.h>
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

namespace cf { class CCtrlMovePC; }
// Declared fully in CtrlMovePC.hpp (not includable here - conflicting views);
// retail C-ABI names for the CCtrlMovePC tick helpers used by CtrlPc_UpdatePadState.
extern "C" void movePcTopTickDispatch(cf::CCtrlMovePC* self);
void func_8019A9C4(cf::CCtrlMovePC* self);

// ---------------------------------------------------------------------------
// Small layout views shared by the pad-handler functions (defined before the
// cf namespace so CtrlPc can use them as member/return types).
// ---------------------------------------------------------------------------


// 0x20-byte AI-action parameter slot (same layout as CVision.cpp's
// CVisionFxParam); installed on player->mField3380 via aiRingPrepend.
struct CVisionFxParam {
    u32 w00;             // 0x00 (enum-list hit id / source word)
    u8 pad04[2];         // 0x04
    u8 b_06;             // 0x06 (action kind: 6 / 0x25)
    u8 pad07[0xD - 0x07];
    u8 b_0D;             // 0x0D (arts slot index)
    u8 b_0E;             // 0x0E (0x64 = level/weight)
    u8 pad0F;            // 0x0F
    u16 h_10;            // 0x10 (pad mask 0x804 / 0x1800)
    u16 h_12;            // 0x12
    f32 f_14;            // 0x14
    u8 unk18[0x20 - 0x18];
};

namespace cf {
class CtrlPc;
class CtrlRemote;
class CtrlPad;
} // namespace cf

// Enum list returned by CfEnumListHolder::get(): element count at +0x620.
struct CfEnumList {
    u8 _00[0x620];
    u32 count;  // 0x620
};

// CBattleManager view for the fields this TU touches. Named distinctly from
// include/kyoshin/cf/CfGameManager.hpp's CBattleManagerView (different field
// set); cast the shared getInstance result to this at the use sites.
struct CBattleManagerViewPc {
    u8 _00[0x1A8];
    u8 mField1A8;            // 0x1A8 chain region (handed to CChain_TryActivateChain)
    u8 _1A9[0x1AA - 0x1A9];
    u8 mField1AA;            // 0x1AA battle-state byte
    u8 _1AB[0x20C8 - 0x1AB];
    s16 mField20C8;          // 0x20C8 chain/timer state (signed)
};

// Object behind Selector_GetInstance (lbl_eu_80663F14): actor-id word at +0x90E4.
struct CfObj90E4 {
    u8 _00[0x90E4];
    u32 mField90E4;  // 0x90E4
};

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
extern "C" int moveBaseSway(cf::CCtrlMoveBase* self, ml::CVec3* out);
extern "C" void aimMoveTarget(cf::CCtrlMoveBase* self, ml::CVec3* dst,
                              const ml::CVec3* src, int flag);
extern "C" int moveBaseSeekTo(cf::CCtrlMoveBase* self, ml::CVec3* out, u8* outFlag,
                             const ml::CVec3* src, int flag);
extern "C" int cachedMoveReq(cf::CCtrlMoveBase* self, ml::CVec3* out, void* arg, f32 val);
// CfObjEnumList stack-holder helpers (retail C-ABI names).
extern "C" void startEnumObjects(void* list, u32 type, u32 filter);
extern "C" void* __ct__800FB044(void* list, f32 radius, void* pos, int arg);
extern "C" void* getObjectIdAt(void* list, int index);
// CBattleManager singleton + actor-id query helper (retail C-ABI names).
// Voice/AI-action helpers + C-ABI imports used by the pad-handler funcs.
// (testActorStatus comes from CtrlMovePC.hpp.)
class UnkClass_800821F8View;   // defined below (getCameraDataBlock result view)
extern "C" void clrAnimEff(void* obj);
extern "C" void aiRingPrepend(void* a, void* b);
extern "C" void* __dynamic_cast(void* src, long offset, const void* src_type,
                                const void* dst_type, void* src2dst);
// Declared by kyoshin/CMainMenu.hpp.
extern "C" void cfCam_andcUnk04(void* obj, u32 mask);
extern "C" void cfCam_setClear04(void* obj, u32 mask, int flag);
// (getCameraDataBlock__Q22cf13CfGameManagerFv: single winning decl on
// CfGameManagerApi.hpp - canonical UnkClass_800821F8* view; call sites cast
// to the UnkClass_800821F8View vtable proxy defined below.)
#include "kyoshin/cf/CfGameManagerApi.hpp"
// In-TU function, C-linkage so the call reloc is the retail name.
extern "C" void* CtrlPc_FindSyncSource(cf::CtrlPc* self);
extern "C" u32 getPadConfigEntry(int index);
// (getCfObjectPc(cf::CfObjectMove*) is declared by
// kyoshin/cf/object/CfObjectObj.hpp, returning the real cf::CfObjectPc*.)

// player->mField3F60 (voice/battle target): flag word at +0x4EC (bits 2/3)
// and a status word at +0x0C (bit 2 tested).
struct CtrlPlayerSub3F60 {
    u8 _00[0xC];
    u32 mFieldC;             // 0x0C (bit 1 tested)
    u8 _10[0x4EC - 0x10];
    u32 mField4EC;           // 0x4EC (bits 1/4 set/clear)
    u8 _4F0[0x4F8 - 0x4F0];
    f32 mField4F8;           // 0x4F8 active timer
    u8 _4FC[0x508 - 0x4FC];
    f32 mField508;           // 0x508 height threshold
    u8 _50C[0x510 - 0x50C];
    f32 mField510;           // 0x510 (target position y snapshot)
};

// Retail CtrlPc_HandleMenuSelect / CtrlPc_InstallArtsAction imports.
// GetZealObjPtr result view: selector word at +0xB8.
struct Fd44State {
    u8 _00[0xB8];
    u32 mFieldB8;
};

extern "C" int GetZealResult(Fd44State* state);
struct ArtsSelStateViewPc {
    s8 byte0;   // 0x00
    s8 byte1;   // 0x01
    s8 byte2;   // 0x02
};
ArtsSelStateViewPc* CMenuArtsSelect_getSelectState(void);

extern "C" void CfObjectMove_setAnimModeArgs(u8* owner, int a, int b, int c, int d); // u8* (not void*) to match CfObjectMove.hpp/CfObjectMoveApi.hpp - distinct extern "C" first-param types are an illegal overload when co-visible
extern "C" void appendObjectById(void* list, u32 id);  // matches CAIAction.hpp (co-visible extern "C" decls must agree)
// void* parameter form matches CAIAction.hpp's declaration (two extern "C"
// overloads of the same name are illegal).
extern "C" void* findFirstCleanObjectId(void* list);
// Enum list with the extra word at +0x3030 cleared by CtrlPc_InstallArtsAction.
struct CfListBig : CfEnumList {
    u8 _624[0x3030 - 0x624];
    u32 mField3030;  // 0x3030
};
// C-linkage so call relocs keep the retail unmangled names (and MWCC does
// not inline the in-TU bodies).
extern "C" void CtrlPc_InstallArtsAction(cf::CtrlPc* self, char arg1, char arg2);
extern "C" void CtrlPc_DispatchPadAction(cf::CtrlPc* self, s8 arg);

namespace cf { class CAttackParam; }

struct CtrlPlayerSub2A4 {        // vf2A4() result (vptr at 0)
    void* mVtbl;                 // 0x00
    u32 mField4;                 // 0x04
    u8 _8[0x48 - 0x8];
    u32 mField48;                // 0x48 (combo step count copy)
    u32 mField4C;                // 0x4C
    cf::CAttackParam* mField50;  // 0x50 (selected arts/combo param)
    u8 _54[0x78 - 0x54];
    u32 mField78;                // 0x78 (flag word, bits 0x400/0x800 tested)
};

// ---------------------------------------------------------------------------
// Helper views used by the pad-handler functions in this TU.
// ---------------------------------------------------------------------------

// getCameraDataBlock result (game-manager sub-object): flag word at +0x04 and a
// slot-0x2C dispatcher.
class UnkClass_800821F8View {
public:
    virtual void vf00();  virtual void vf01();  virtual void vf02();
    virtual void vf03();  virtual void vf04();  virtual void vf05();
    virtual void vf06();  virtual void vf07();  virtual void vf08();
    virtual void vf09(void* arg);          // 0x2C
    u32 mField4;                           // 0x04 (after implicit vptr)
};

// Pad-config writer used by the __ct__cf_CtrlPad loop (retail 0x800995A8).
extern "C" void setPadConfigEntry(int index, u32 value);

