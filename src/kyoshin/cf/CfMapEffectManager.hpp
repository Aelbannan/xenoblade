#pragma once

#include <types.h>
#include "kyoshin/cf/object/IObjectInfo.hpp"

struct BdatHeader;

namespace cf {

class CfObject;
class CfObjectEff; // effect object array elements

// Map-effect manager. The game manager owns the single instance
// (CfGameManager +0xA0); the static accessors work on sInstance. It owns the
// effects it spawns (CfObjectEff::mFieldB0), which call releaseEffect when they
// go away. The base is private: retail's destructor record destroys an
// IObjectInfo at +0 while the class's RTTI lists no base, and MWCC leaves only
// non-public bases out of that list.
class CfMapEffectManager : IObjectInfo {
public:
    CfMapEffectManager();
    virtual ~CfMapEffectManager();
    virtual void releaseEffect(CfObjectEff* target);

    void releaseHandle();
    void resetSlots();
    int checkRowRange(int index);
    void forwardReload();
    void updateSceneFx();
    void updateRow(int index, BdatHeader* bdat);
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

// name-guess: flash scale that leaving battle restores with setGlobalFloat.
extern const float gMapEffectDefaultFlashScale;

// Retail C-ABI battle/map owner resolver defined in CfMapEffectManager.cpp:
// the object's actor (CfObjectMove at actor +0x3E9C) when its flags mark it
// as a PC/enemy (bit 1 / bit 2), else null. Single canonical declaration;
// other TUs include this owning header.
extern "C" cf::CfObjectActor* MapFx_ResolveOwner(void* obj);
