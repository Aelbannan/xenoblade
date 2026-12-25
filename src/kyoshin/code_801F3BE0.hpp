#pragma once

#include <types.h>

// Singleton gimmick container (kyoshin/code_801F3BE0): the object stored in
// spGimmickGlobal and returned by getGimmickGlobal(), plus the member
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

// All gimmicks of the map. name-guess: members and methods named by use, except startGimmick, stopGimmick, finishGimmick
// (script setGimmick) and setElvGim (script command of that name).
struct CGimmickGlobal {
    CGimmickGlobal();
    ~CGimmickGlobal();

    cf::CfGimmick* mGimmicks[0x80]; // 0x000 - up to 0x80 gimmick objects
    s32 mEneBegin;                   // 0x200 - index of the first enemy gimmick
    s32 mEneEnd;                     // 0x204 - index behind the last one
    s32 mObjectCount;                // 0x208 - number of object gimmicks; they come first
    s32 mGimmickCount;               // 0x20C - number of gimmicks in mGimmicks
    u32 mWeatherArea;                // 0x210 - area whose weather the map uses while flag 0x80 is set
    u32 mFlags;                      // 0x214 - flag word
    cf::CfObject* mTouchedObject;    // 0x218 - marker the player touched, set by CfObjectImplWalker
    f32 mTouchTimer;                 // 0x21C - time until a marker can be touched again

    u32 testFlag15() { return (mFlags >> 15) & 1; }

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
    void startGimmick(s32 id);
    void stopGimmick(s32 id);
    void finishGimmick(s32 id);
    void setElvGim(s32 id, int atB);
    void deactivateLocks();
    void bindEnemyActor(cf::CfObjectEne* actor);
    void unbindEnemyActor(cf::CfObjectEne* actor);
    const ml::CVec3* findPosByRow(s32 id) const;
    int probeLockAccept(const ml::CVec3* pos);
};

CGimmickGlobal* getGimmickGlobal();
