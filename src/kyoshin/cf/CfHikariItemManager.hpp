#pragma once

#include <types.h>
#include <revolution/GX.h>
#include "monolib/scn/IScnRender.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/code_802B371C.hpp"

class CScn;

u32 CfRes_getAllocHandle();

namespace cf {
// Draws the glints that mark item drops. Registered as a render callback on
// gmScene; retail's RTTI base list names IScnRender.
class CfHikariItemManager : public IScnRender {
public:
    CfHikariItemManager();
    virtual ~CfHikariItemManager();
    virtual void cbRenderBefore(CScn* scene);
    void SetEnableBit0(u32 enable);

    /* 0x0000 vptr (IScnRender) */
    /* 0x0004 */ CfHikariItemRecord* records[0x40];
    /* 0x0104 */ CfHikariParticle mParticles[0x80]; // ring
    /* 0x1104 */ u32 mActiveSlotBits[4];            // live particles, one bit each
    /* 0x1114 */ GXTexObj mTexObjs[4];
    /* 0x1194 */ u32 mFlags;                        // bit 0: hidden; bit 1: advance next frame
    /* 0x1198 */ int mRecordCount;
    /* 0x119C */ int mParticleHead;                 // next ring slot to fill
    /* 0x11A0 */ int mParticleTail;                 // oldest live ring slot
};
} // namespace cf

// Hikari manager singleton, published by its constructor.
cf::CfHikariItemManager* ClearMenu_GetGlobal10();

void hikariRemoveRecordTarget(cf::CfHikariItemManager* manager, CfHikariItemRecord* target);
void hikariSetFlagBit1(cf::CfHikariItemManager* manager);
void hikariResetManagerRecords(cf::CfHikariItemManager* manager);
void hikariSpawnSlot(cf::CfHikariItemManager* manager, const ml::CVec3* pos, f32 spread, f32 rise, s16 type);
// C-linkage entry points (retail symbols are unmangled).
extern "C" CfHikariItemRecord* hikariAddRecord(cf::CfHikariItemManager* manager, const ml::CVec3* src,
                                               u16 value);
