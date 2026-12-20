#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"

namespace cf { class CfCam; }
struct CfCamEventCopySrc;
struct CfCamDataTable;
struct CamEventVecSrc;
struct CamEventTargetInfo;
namespace cf { class CfObjectActor; }

// Single element of the manager's internal shake table (0x14 bytes each,
// element 0 base sits at manager offset 0x1F8). Only +0x04 is used for the
// shake update; the rest of the stride is padding.
struct CfCamEventElem {
    f32 x0;       // +0x00
    f32 x4;       // +0x04 - value that gets shaken toward the previous element
    f32 x8;       // +0x08
    u16 id;       // +0x0C - time point
    u16 c;        // +0x0E - waveform kind (1=bell, 2=bump, 4=sine, 3=clamp-sine)
    u16 d;        // +0x10
};

// Shake table payload (0x160 bytes): elements start AT the base (no count
// word - the count lives in the enclosing state at +0x166), followed by the
// base anchor triplet at +0x154. The union payload of CfCamEventShakeUnit and
// the manager's tab0 state both start with this shape.
struct CfCamEventTable {
    CfCamEventElem elems[16];    // +0x00
    u8  _140[0x154 - 0x140];     // +0x140 gap (padding before the base anchor)
    f32 baseX;                   // +0x154
    f32 baseY;                   // +0x158
    f32 baseZ;                   // +0x15C
};

// Full 0x178-byte shake state as embedded at the manager's tab0 (0x7C):
// table payload + the tail flags/counts/values at +0x160..+0x178. Same
// layout as CfCamEventShakeUnit and CfCamShakeState; the manager's legacy
// field_0x1DC/0x1DE/0x1E2/... names map onto this tail.
struct CfCamEventShakeTable {
    CfCamEventElem elems[16];    // +0x00
    u8  _140[0x154 - 0x140];     // +0x140 gap
    f32 baseX;                   // +0x154
    f32 baseY;                   // +0x158
    f32 baseZ;                   // +0x15C
    u16 field_0x160;             // +0x160 (abs 0x1DC) - spline method word
    u8  flag_active;             // +0x162 (abs 0x1DE)
    u8  field_0x163;             // +0x163 (abs 0x1DF)
    u8  flag_finish;             // +0x164 (abs 0x1E0)
    u8  field_0x165;             // +0x165 (abs 0x1E1)
    s16 count;                   // +0x166 (abs 0x1E2) - shake element count
    s16 field_0x168;             // +0x168 (abs 0x1E4)
    f32 field_0x16C;             // +0x16C (abs 0x1E8)
    f32 field_0x170;             // +0x170 (abs 0x1EC)
    f32 field_0x174;             // +0x174 (abs 0x1F0)
};

// 0x178-byte shake unit; two instances at manager 0x1F4 / 0x36C. Unit 0
// carries the 16-entry shake-table element array at +0x00; unit 1 carries a
// full CfCamEventTable (count first) at +0x00. Both units share the tail
// fields at +0x160..+0x174 (u16 id, flag bytes, s16 counts, f32 triplet) -
// the manager ctor clears +0x162..+0x168 in a 0x178-stride loop.
struct CfCamEventShakeUnit {
    union {
        CfCamEventElem elems[16];   // +0x00 - unit0: shake table 1 elements
        CfCamEventTable tab;        // +0x00 - unit1: shake table 2
        u8 _raw[0x160];             // +0x00 opaque payload
    } u;
    u16 field_0x160;   // +0x160 (abs 0x354 / 0x4CC)
    u8  field_0x162;   // +0x162 (abs 0x356 / 0x4CE)
    u8  field_0x163;   // +0x163 (abs 0x357 / 0x4CF)
    u8  field_0x164;   // +0x164 (abs 0x358 / 0x4D0)
    u8  field_0x165;   // +0x165 (abs 0x359 / 0x4D1)
    s16 field_0x166;   // +0x166 (abs 0x35A / 0x4D2) shake element count
    s16 field_0x168;   // +0x168 (abs 0x35C / 0x4D4)
    f32 field_0x16C;   // +0x16C (abs 0x360 / 0x4D8)
    f32 field_0x170;   // +0x170 (abs 0x364 / 0x4DC)
    f32 field_0x174;   // +0x174 (abs 0x368 / 0x4E0)
};

// Camera-event manager (0x4E4), owned by cf::CfGameManager (+0xB4) and
// published as cfCamEventManagerPtr while alive.
struct MenuFxList;

class CfCamEventManager {
public:
    CfCamEventManager();
    ~CfCamEventManager();

    static CfCamEventManager* getInstance();
    cf::CfCam* getSlot(u32 idx);
    cf::CfCam* getActiveCam();
    void stopShake();
    void releaseAllSlots();
    void releaseMappedSlot(u32 idx);
    int classId(int idx);
    void copyFrom(CfCamEventCopySrc* src);
    int advanceEvent();
    int pickWeightedRow(int type_, cf::CfObjectActor* src, CamEventTargetInfo* other, u32* outRow,
                        u32* outCol);
    void* setupFollowCam(int unk34, void* srcArg, CfCamDataTable* cam);
    void* buildFollowState(int unk34, void* srcArg, u32 rowOverride);
    void* releaseThenFire(u32 idx, u32 param);
    u32 start(u32 first, u32 second, u32 third, u32 fourth, u32 fifth);
    void dispatchState(u32 a, u32 b, CamEventVecSrc* c, u32 d);
    void pushCamEntry(int add, ml::CVec3* p5, ml::CVec3* aimVec, int p7, int p8, f32 p1);
    void stepShake();
    bool isShakeActive();
    int updateFrame();
    int advanceBusy();
    void checkAimAngles();

    cf::CfCam* slots[3];  // 0x00 - camera slots (0: CfCamFollow, 1/2: event cams)
    u8  _00C[0x10 - 0x0C];
    u32 field_0x10;      // 0x10
    u8  _14[0x24 - 0x14];
    u32 field_0x24;      // 0x24
    u8  _28[0x34 - 0x28];
    u32 field_0x34;      // 0x34 - pointer/result slot
    MenuFxList* mFxList; // 0x38 camera shake entries
    s16 field_0x3C;     // 0x3C (retail lha)
    s16 field_0x3E;     // 0x3E - cam state id
    u16 field_0x40;     // 0x40
    u8  field_0x42;     // 0x42
    u8  field_0x43;     // 0x43
    u16 field_0x44;     // 0x44 (retail lhz)
    bool field_0x46;     // 0x46
    u8  field_0x47;     // 0x47
    u32 field_0x48;     // 0x48 - flag/state word
    u32 field_0x4C;     // 0x4C
    u32 field_0x50;     // 0x50 - flags word
    // Vector regions: implicit CVec3 assignment reproduces retail's GPR
    // word copies from the zero global without a ctor or __as__ call.
    ml::CVec3 field_0x54;       // 0x54
    ml::CVec3 field_0x60;       // 0x60
    ml::CVec3 field_0x6C;       // 0x6C
    f32 field_0x78;     // 0x78
    CfCamEventShakeTable tab0;  // 0x7C - full 0x178 shake state (table payload
                                // + tail flags/counts). The state tail doubles
                                // as the legacy field_0x1DC/0x1DE/0x1E2/...
                                // region of the manager.
    CfCamEventShakeUnit shake[2];  // 0x1F4 - units at 0x1F4 / 0x36C
};

extern CfCamEventManager* cfCamEventManagerPtr;
