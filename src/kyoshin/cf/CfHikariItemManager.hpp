#pragma once

#include <types.h>
#include <revolution/GX.h>
#include "monolib/scn/IScnRender.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfHikariItem.hpp"

class CScn;


namespace cf {
// Draws the glints of items on the map. Registered as a render callback of gmScene.
class CfHikariItemManager : public IScnRender {
public:
    // name-guess: bits of mFlags.
    enum Flag {
        FLAG_HIDDEN = 0x1,
        FLAG_ADVANCE = 0x2 // the glints move on in the next frame
    };

    CfHikariItemManager();
    virtual ~CfHikariItemManager();
    virtual void cbRenderBefore(CScn* scene);
    void setVisible(u32 visible);

    // Hikari manager singleton, published by its constructor.
    static CfHikariItemManager* getInstance();
    CfHikariItemRecord* addRecord(const ml::CVec3* src, u32 type);
    void removeRecord(CfHikariItemRecord* target);
    void requestAdvance(); // the glints move on in the next frame
    void resetRecords();
    void spawnParticle(const ml::CVec3* pos, f32 spread, f32 rise, s16 type);

    /* 0x0000 vptr (IScnRender) */
    /* 0x0004 */ CfHikariItemRecord* records[0x40];
    /* 0x0104 */ CfHikariParticle mParticles[0x80]; // ring
    /* 0x1104 */ u32 mActiveSlotBits[4];            // live particles, one bit each
    /* 0x1114 */ GXTexObj mTexObjs[4];
    /* 0x1194 */ u32 mFlags;                        // Flag
    /* 0x1198 */ int mRecordCount;
    /* 0x119C */ int mParticleHead;                 // next ring slot to fill
    /* 0x11A0 */ int mParticleTail;                 // oldest live ring slot
};
} // namespace cf


