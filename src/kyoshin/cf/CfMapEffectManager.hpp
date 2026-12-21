#pragma once

#include <types.h>

namespace cf {

class CfObject;
class CfObjectEff; // effect object array elements

// Map-effect manager (RTTI "cf::CfMapEffectManager", no bases). The game
// manager owns the single instance (CfGameManager +0xA0); the static
// accessors work on sInstance. Vtable: ~CfMapEffectManager, releaseObject.
// The manager registers itself as the owner (CfObjectEff::mFieldB0) of the
// effects it spawns; its two vtable slots line up with IObjectInfo's
// (~dtor, releaseEffect), which is how the effect calls releaseObject back.
// Retail RTTI lists no base class, so it is not declared as an IObjectInfo.
class CfMapEffectManager {
public:
    CfMapEffectManager();
    virtual ~CfMapEffectManager();
    virtual void releaseObject(CfObject* target);

    void releaseHandle();
    void resetSlots();
    int checkRowRange(int index);
    void forwardReload();
    void updateSceneFx();
    void updateRow(int index, u8* bdat);
    void reloadFromBdat();
    int matchKind(int b, int c, int d);
    void setSlotFlag(int flag);
    static void setPointEnabled(int enable);
    static void pushFlash(float first, float second);
    static void setGlobalFloat(float val);

    static CfMapEffectManager* sInstance;

    s16 field_0x4;                    // 0x04
    s16 field_0x6;                    // 0x06
    s16 field_0x8;                    // 0x08
    s16 field_0xA;                    // 0x0A
    CfObjectEff* field_0x0C[0x24];    // 0x0C effect objects (36 entries)
    u16 field_0x9C[0x24];             // 0x9C per-slot u16 counter bank 1
    u16 field_0xE4[0x24];             // 0xE4 per-slot u16 counter bank 2
    s16 field_0x12C;                  // 0x12C
    s16 field_0x12E;                  // 0x12E
    s16 field_0x130;                  // 0x130
    CfObjectEff* field_0x134;         // 0x134 scene effect (released via gmFileObject)
    u8 field_0x138;                   // 0x138 active flag
};

class CfObjectActor;

} // namespace cf

// Retail C-ABI battle/map owner resolver defined in CfMapEffectManager.cpp:
// the object's actor (CfObjectMove at actor +0x3E9C) when its flags mark it
// as a PC/enemy (bit 1 / bit 2), else null. Single canonical declaration;
// other TUs include this owning header.
extern "C" cf::CfObjectActor* MapFx_ResolveOwner(void* obj);
