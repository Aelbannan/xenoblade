#pragma once

#include <types.h>

// Singleton gimmick container (kyoshin/code_801F3BE0): the object stored in
// lbl_eu_80664658 and returned by getUnk80664658(), plus the member
// functions that walk it.

namespace cf {
class CActorParam;
class CfGimmick;
class CfObject;
class CfObjectEne;
}
namespace ml {
struct CVec3;
}

// Singleton gimmick container (accessor getUnk80664658).
struct CGimmickGlobal {
    CGimmickGlobal();
    ~CGimmickGlobal();

    cf::CfGimmick* mGimmicks[0x80]; // 0x000 - up to 0x80 gimmick objects
    s32 field_0x200;                 // 0x200 - iteration start index
    s32 field_0x204;                 // 0x204 - iteration end index
    s32 field_0x208;                 // 0x208 - object sub-count
    s32 mGimmickCount;               // 0x20C - number of gimmicks in mGimmicks
    u32 field_0x210;                 // 0x210 - value set by CfGimmick_SetGlobalFlag80AndValue
    u32 mFlags;                      // 0x214 - flag word
    cf::CfObject* field_0x218;       // 0x218 - gimmick object latched by CfObjectImplWalker (cleared on teardown)
    f32 field_0x21C;                 // 0x21C - fade value

    u32 testFlag15(); // flag word bit 15 (out of line in code_800B06A4)

    bool isFlag(u32 flag) const { return (mFlags & flag) != 0; }
    void setFlag(u32 flag) { mFlags |= flag; }
    void clearFlag(u32 flag) { mFlags &= ~flag; }

    void spawnAll();
    void teardownAll();
    void releaseAll();
    bool spawnObjects();
    bool spawnLocks();
    bool spawnElevators();
    bool spawnWarps();
    bool spawnJumps();
    bool spawnItems();
    bool spawnSaveOffs();
    bool spawnEnemies();
    void updateGlobal();
    void pushRefreshValue(f32 value);
    void updateGimmicks();
    void setVisionResumeDist(f32 value);
    void dispatch14ByRow(s32 id);
    void dispatch18ByRow(s32 id);
    void dispatch1CType1(s32 id);
    void toggleElevatorLod(s32 id, int show);
    void deactivateLocks();
    void bindEnemyActor(cf::CfObjectEne* actor);
    void unbindEnemyActor(cf::CfObjectEne* actor);
    const ml::CVec3* findPosByRow(s32 id) const;
    int probeLockAccept(const ml::CVec3* pos);
};

CGimmickGlobal* getUnk80664658();
