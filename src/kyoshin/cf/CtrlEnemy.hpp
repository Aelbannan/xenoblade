#pragma once
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include <nw4r/math/math_types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/object/CfObjectActor.hpp"

#include "kyoshin/cf/CtrlAct.hpp"

namespace ml {
struct CVec3;
}

namespace cf {

class CtrlMoveBase;

// Position block returned by sub-object vtable slots: x/y/z floats.
struct CtrlEnemyPos {
    u8 _pad00[0x0C];               // 0x00-0x0B
    f32 x;                         // 0x0C
    u8 _pad10[0x1C - 0x10];        // 0x10-0x1B
    f32 y;                         // 0x1C
    u8 _pad20[0x2C - 0x20];        // 0x20-0x2B
    f32 z;                         // 0x2C
};

// 16-byte position block returned by sub-object vtable slot 0xAC (paired
// (x,y) then (z,w) - PS math reads the full 16 bytes).
struct CtrlEnemyPos4 {
    f32 e0, e1, e2, e3;            // +0, +4, +8, +C
};

 
// Battle-actor +0x3F60 target: u16 flag word at +0x530 (bit 0 probed).
struct CtrlEnemySubFlag {
    u8 _pad00[0x530];                // 0x00-0x52F
    u16 field_530;                   // 0x530
};

// Enemy action controller: the CtrlAct whose aim/probe slots forward to the
// embedded enemy move controller (CtrlMoveEne at +0x84). Size 0x204.
class CtrlEnemy : public CtrlAct {
public:
    CtrlEnemy(void* parent);
    virtual ~CtrlEnemy();
    virtual void updateInput();                                            // 0x0C
    virtual int vfunc10() { return 1; }                                    // 0x10
    virtual int computeAimVec(ml::CVec3* out, u8* outFlag, const ml::CVec3* src,
                              int flag, int gate);                         // 0x64
    virtual int aimAtTarget(ml::CVec3* out, const CVoicePos* pos);         // 0x68
    virtual int faceTargetVec(ml::CVec3* out);                             // 0x6C
    virtual int probeTargetReset(ml::CVec3* out, int flag);                // 0x70
    virtual int checkBlockedProbe(ml::CVec3* out);                         // 0x74
    virtual void decideAction();                                           // 0x8C

    u8 _pad7C[0x80 - 0x7C];          // 0x7C-0x7F
    CfObjectActor* field_0x80;       // 0x80 (MapFx_ResolveOwner result, set by ctor)
    u8 mSub84[0x1E0 - 0x84];         // 0x84 move-controller sub-object (CtrlMoveEne)
    int field_0x1E0;                 // 0x1E0 (kept target actor id)
    u8 _pad1E4[0x200 - 0x1E4];       // 0x1E4-0x1FF
    u32 field_0x200;                 // 0x200 (flags)
    u8 _pad204[0x224 - 0x204];       // 0x204-0x223 (CfObjectMove allocates 0x224)
};

} // namespace cf

// C++-linkage imports (mangle to the retail __Fi forms).
void* findObjectById(int id);       // findObjectById__Fi


// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
extern "C" {
void __ct__Q22cf11CtrlMoveEneFPQ22cf9CtrlEnemy(void* self, cf::CtrlEnemy* parent);  // +0x84 sub-object ctor (CtrlMoveEne::CtrlMoveEne(CtrlEnemy*); free-function owner ctor cannot member-init it yet)
void* MapFx_ResolveOwner(void* source);              // voice/battle-list resolve
void CtrlMoveEne_ForwardBaseRefresh(void* self);                 // +0x84 sub-object dtor (blr)
int cachedMoveReq(cf::CtrlMoveBase* self, ml::CVec3* out, void* arg, f32 val);
void aimMoveTarget(cf::CtrlMoveBase* self, ml::CVec3* dst,
                   const ml::CVec3* src, int flag);
int moveBaseSeekTo(cf::CtrlMoveBase* self, ml::CVec3* out, u8* outFlag,
                  const ml::CVec3* src, int flag);
// getInstance__Q22cf14CBattleManagerFv is declared by
// kyoshin/cf/CBattleManager.hpp (via cf/CtrlPc.hpp's include chain).
// CfGameManager::getInstance / getPlayer are declared by kyoshin/cf/CfGameManager.hpp.
void unregisterBattleActor(void* mgr, void* target);
void CtrlMoveEne_UpdateBattleMove(void* sub);
void CtrlMoveEne_DispatchMoveHook(void* sub);
void CtrlMoveEne_UpdateBattleAI(void* sub);
int CtrlMoveEne_TryLatchTargetActor(void* sub, int obj);
int CtrlMoveEne_ConsumeTargetResolve(void* sub);
}
#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

// Enum-list helpers: C++ void* forms (match CfObjectImplMove.hpp / majority).
// The two flat retail names are C-linkage definitions in CfObjectEnumList.cpp.
void startEnumObjects(void* list, u32 a, u32 b);
extern "C" void* getObjectIdAt(void* list, int idx);
extern "C" void* __ct__800FB044(void* list, f32 f, void* obj, int a);
void* __ct__800FAE3C(void* list, void* vec, int a);
void* __ct__800FD0B4(void* list, int a);
void* __ct__800FC4FC(void* list, f32 f, int a);
#include "kyoshin/cf/CfObjectEnumListApi.hpp"  // rebuildByDistanceCone