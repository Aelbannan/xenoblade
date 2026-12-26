#pragma once

#include <types.h>

// The gimmicks of the current map.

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
    // name-guess: bits of mFlags, named after their use.
    enum Flag {
        FLAG_NO_CONTROL = 0x2,           // the pad does not move the player
        FLAG_HAS_ENEMIES = 0x4,          // mEneBegin and mEneEnd are set
        FLAG_NO_SAVING = 0x8,
        FLAG_SOUNDS_STOPPED = 0x10,      // an event runs, the lifts, warps and jumps are silent
        FLAG_ACTORS_STOPPED = 0x20,      // set by setActorSpeed(0.0f)
        FLAG_STOP_ACTORS = 0x40,         // enemies and party stand still
        FLAG_AREA_WEATHER = 0x80,        // the map has the weather of mWeatherArea
        FLAG_OBJECT_TABLE = 0x100,       // the map has a table of this kind of gimmick
        FLAG_LOCK_TABLE = 0x200,
        FLAG_ELEVATOR_TABLE = 0x400,
        FLAG_WARP_TABLE = 0x800,
        FLAG_JUMP_TABLE = 0x1000,
        FLAG_ITEM_TABLE = 0x2000,
        FLAG_ENEMY_TABLE = 0x4000,
        FLAG_LOCK_ACTIVE = 0x8000,       // a lock gimmick closes its area
        FLAG_NO_ARTS = 0x10000,          // enemies and the arts menu wait
        FLAG_NO_DETECTION = 0x20000,     // enemies do not notice anybody
        FLAG_NO_MAP_JUMP = 0x40000,      // no landmark can be chosen on the map
        FLAG_NO_MENU = 0x80000,
        FLAG_HUD_HIDDEN = 0x100000,
        FLAG_NAVI_OFF = 0x200000,
        FLAG_HIDE_PARTY = 0x400000,      // hide the party in the next camera event
        FLAG_PARTY_HIDDEN = 0x800000,    // it is hidden
        FLAG_PC1_MOVES = 0x1000000,      // the second member looks for a spot, no gimmick counts him
        FLAG_PC2_MOVES = 0x2000000,      // the same for the third
        FLAG_TOUCH_WAIT = 0x4000000,     // mTouchTimer runs
        FLAG_PAUSED = 0x8000000,         // told the gimmicks to pause
        FLAG_EACH_FRAME = 0x3F804A       // set again by the gimmicks in every frame
    };

    CGimmickGlobal();
    ~CGimmickGlobal();

    cf::CfGimmick* mGimmicks[0x80]; // 0x000 - up to 0x80 gimmick objects
    s32 mEneBegin;                   // 0x200 - index of the first enemy gimmick
    s32 mEneEnd;                     // 0x204 - index behind the last one
    s32 mObjectCount;                // 0x208 - number of object gimmicks; they come first
    s32 mGimmickCount;               // 0x20C - number of gimmicks in mGimmicks
    u32 mWeatherArea;                // 0x210 - area whose weather the map uses while FLAG_AREA_WEATHER is set
    u32 mFlags;                      // 0x214 - see Flag
    cf::CfObject* mTouchedObject;    // 0x218 - marker the player touched, set by CfObjectImplWalker
    f32 mTouchTimer;                 // 0x21C - time until a marker can be touched again

    bool isLockActive() { return (mFlags >> 15) & 1; }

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
    void setActorSpeed(f32 value);
    void startGimmick(s32 id);
    void stopGimmick(s32 id);
    void finishGimmick(s32 id);
    void setElvGim(s32 id, int atB);
    void deactivateLocks();
    void bindEnemyActor(cf::CfObjectEne* actor);
    void unbindEnemyActor(cf::CfObjectEne* actor);
    const ml::CVec3& findPosByRow(s32 id) const;
    int probeLockAccept(const ml::CVec3* pos);
};

CGimmickGlobal* getGimmickGlobal();
