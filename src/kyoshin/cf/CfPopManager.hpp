#pragma once

#include <types.h>
#include <monolib/math/CVec3.hpp>
#include "monolib/util/reslist.hpp"
#include "kyoshin/util/fixvector.hpp"
#include <cstring>

namespace cf { class CfObjectActor; class CfObjectEne; class CfPopManager; }

// Free functions of the enemy spawn points (CfPopManager.cpp). A spawn point is named by its row in the "pop" sheet of
// the current map.

// Spawns the enemies of the points the row names as its children: all of them, or only link `link` (1-8).
struct BdatHeader;

// Spawn point: a row of the map's "pop" sheet that names up to five enemy groups, and how many enemies of each group are
// there. The counts are indexed by the group number; 0 is not used.
struct CfPopPoint {
    enum Flag {
        FLAG_IN_RANGE = 0x1,        // the player is near enough
        FLAG_SPAWNED = 0x4,         // its enemies are there
        FLAG_PARTY = 0x8,           // its enemies form a party (CfPartyInfo)
        FLAG_FORCED = 0x10,         // spawned by CfPopManager::spawnById
        FLAG_RESPAWN = 0x20,        // the respawn time of a beaten FLAG_LARGE_FILES point is over
        FLAG_FAR = 0x40,            // seen from three times the distance
        FLAG_DEFEATED = 0x80,       // one of its enemies was beaten (FLAG_LARGE_FILES only)
        FLAG_NAMED_KIND = 0x100,        // has an enemy of the named kinds 2 or 3
        FLAG_LARGE_FILES = 0x200,   // has an enemy of the named kinds from 4 on, which bring their own files
        FLAG_HAS_ALIVE = 0x400,     // an enemy of it lives
        FLAG_NO_RESPAWN = 0x800     // the respawn time does not run
    };
    // "pop_type" (names are name-guess). 0 is the same as POP_SCATTER.
    enum PopType {
        POP_SCATTER = 0x1,          // anywhere inside the radius, facing anywhere
        POP_FORMATION = 0x2,        // keeps a formation even when the row has none
        POP_FLAG_4 = 0x4,           // sets bit 0x8000000 of the object flags and KIND_BIT_25
        POP_OWN_RANGE = 0x8,        // appears when the player is inside its own radius
        POP_APPEAR = 0x10,          // plays the appearance action
        POP_ACT_1 = 0x20,           // waits in action 1
        POP_OWN_RANGE_DELAYED = 0x40, // POP_OWN_RANGE, and its files are loaded with a delay
        POP_ACT_1_LOOP = 0x80       // waits in action 1, started with other arguments
    };
    // "ene_type" (names are name-guess).
    enum EneType {
        ENE_PARTY = 0x1,
        ENE_FAR = 0x4,              // see FLAG_FAR
        ENE_BY_CHILD_ONLY = 0x8,    // update() leaves it alone
        ENE_ANY_DISTANCE = 0x10,
        ENE_SAME_HEIGHT = 0x40      // only the height difference to the player counts
    };

    // An empty point for a row; position and radius are left to the caller.
    void init(u16 row, u16 flags) {
        mRespawnTimer = 0.0f;
        mRefillTimer = 0.0f;
        mScanRange = 0.0f;
        mRow = row;
        mFlags = flags;
        mPartySerial = 0;
        mFileBlocks = 0;
        mMaxFileBlocks = 0;
        memset(mAlive, 0, sizeof(mAlive));
        memset(mDefeated, 0, sizeof(mDefeated));
        memset(mPending, 0, sizeof(mPending));
        memset(mSpawned, 0, sizeof(mSpawned));
        setHasAlive(0);
    }
    CfPopPoint& operator=(const CfPopPoint& other) {
        memcpy(this, &other, sizeof(CfPopPoint));
        return *this;
    }
    void set(const ml::CVec3& pos, f32 radius, u8 popType, u16 eneType) {
        mPos = pos;
        mRadius = radius;
        mPopType = popType;
        mEneType = eneType;
        mScanRange = 0.0f;
    }
    bool isFlag(u32 mask) const { return (mFlags & mask) != 0; }
    void startRespawnTimer();
    void setHasAlive(int enable) {
        if (enable) {
            mFlags |= FLAG_HAS_ALIVE;
        } else {
            mFlags &= ~FLAG_HAS_ALIVE;
        }
    }
    // Lets it fill up again at once. The beaten enemies stay away until the refill time is over.
    void reset() { // name-guess
        mFlags &= (u16)~FLAG_SPAWNED;
        mRespawnTimer = 0.0f;
        if (mRefillTimer <= 0.0f) {
            memset(mDefeated, 0, sizeof(mDefeated));
        }
    }
    // Enemies of the group (1-8) that are still to be spawned.
    u8 getPending(u32 group) const { return mPending[group]; }
    bool hasAlive() { return (mFlags & FLAG_HAS_ALIVE) != 0; }
    bool isParty() { return (mFlags & FLAG_PARTY) != 0; }
    void releaseMember(cf::CfObjectActor* actor, bool isDefeated);

    /* 0x00 */ ml::CVec3 mPos;
    /* 0x0C */ f32 mRadius;
    /* 0x10 */ f32 mRespawnTimer;   // frames until all its enemies come back
    /* 0x14 */ f32 mRefillTimer;    // frames until the beaten enemies of a point that still has some come back
    /* 0x18 */ f32 mScanRange;      // distance the player was last tested with
    /* 0x1C */ u16 mRow;
    /* 0x1E */ u16 mFlags;          // Flag
    /* 0x20 */ u16 mEneType;        // EneType
    /* 0x22 */ u16 mPartySerial;    // CfPartyInfo::mSerial of its party
    /* 0x24 */ u8 mPopType;         // PopType
    /* 0x25 */ u8 mFileBlocks;      // memory blocks of 0xBD000 bytes for the files of its enemies
    /* 0x26 */ u8 mMaxFileBlocks;   // the most a single file needs
    /* 0x27 */ u8 mAlive[9];
    /* 0x30 */ u8 mDefeated[9];
    /* 0x39 */ u8 mPending[9];      // left the field unbeaten, or due again
    /* 0x42 */ u8 mSpawned[9];      // mAlive when the last one was spawned
};

namespace cf {
// A spawn point near the player, with its squared distance.
struct CfPartyInfoSortKey {
    /* 0x00 */ CfPopPoint* mPoint;
    /* 0x04 */ f32 mDistSq;
};
} // namespace cf

namespace cf {

// Enemy party: up to 16 enemies of one spawn point, the first of which leads. The struct name is in the RTTI string
// "reslist<cf::CfPartyInfo *>".
struct CfPartyInfo {
    enum { MEMBER_COUNT = 16 };
    enum Flag {
        FLAG_USED = 0x1,
        FLAG_STOCK = 0x2,           // see CChainActorEne::hasStock
        FLAG_NAMED_DROP = 0x4       // mDropRow is that of a named enemy
    };
    struct Member {
        /* 0x0 */ u32 mObjectId;    // 0 for none
        /* 0x4 */ u32 field_4;      // always 0
    };

    u32 getSerial() { return mSerial; }
    u16 getPointRow();
    void setFormationRange(float val) { mFormationRange = val; }
    CfObjectActor* getLeader();
    CfObjectActor* getMember(u32 idx);
    u32 getMemberId(unsigned long idx);
    // Index of the member, -1 when the object is none.
    int findMemberId(u32 objectId);
    // Adds an enemy; one of group 1 becomes the leader. Whether there was room.
    int addMember(CfObjectEne* obj, u32 row, u32 group);
    // Whether the object was a member. The party is given back with its last member.
    int removeMember(CfObjectActor* obj);
    bool hasMembers();
    void updateLeader();
    void cleanMembers(); // name-guess
    void clear();

    /* 0x00 */ Member mMembers[MEMBER_COUNT];
    /* 0x80 */ u8 mPad80[0xC];
    /* 0x8C */ f32 mFormationRange;
    /* 0x90 */ f32 field_90;        // only cleared
    /* 0x94 */ u32 mSerial;         // CfObjectEne::mPopSerial of its members, never 0
    /* 0x98 */ u16 mLeaderRow;      // enemy list row of the leader
    /* 0x9A */ u16 mDropRow;        // enemy list row its box is drawn from
    /* 0x9C */ u8 mPad9C[2];
    /* 0x9E */ u16 mPointRow;       // CfPopPoint::mRow
    /* 0xA0 */ u16 mFlags;          // Flag
    /* 0xA2 */ s16 mMemberCount;
};

// Enemies of the map: spawns those of the points near the player, counts them, and brings beaten ones back.
// name-guess: the sheet is "poplist...", its script functions addPopID and setPopSheet.
class CfPopManager {
public:
    CfPopManager();
    ~CfPopManager();

    // Party with a new serial, null when all are used.
    CfPartyInfo* createParty(u16 row);
    // Spawns the missing enemies of the point, all of them with needsRange 0. Returns its party if it has one.
    CfPartyInfo* spawnPoint(CfPopPoint* point, u8* outSpawned, int needsRange);
    void release();
    // Takes away all points, parties and their enemies.
    void removeAll();
    CfPopPoint* findPointOfRow(u16 row); // name-guess, copy of findPoint that is inlined
    void loadPoints();
    void collectNearPoints(const ml::CVec3* pos, f32 range);
    // Takes away the enemies whose quest or scenario condition does not hold any more. Whether there were any.
    int removeInactiveEnemies();
    void updateTimers();
    void update(f32 range);
    // Spawns the pending enemies of the first near point that has some.
    void spawnPending(f32 range);
    void releaseEmptyParties(); // name-guess
    CfPopPoint* findPoint(u32 row);
    void resetPoint(u32 row); // name-guess
    void releaseParty(u32 serial);
    CfPartyInfo* findParty(u32 serial);
    CfObjectActor* findPartyLeader(CfObjectEne* obj);
    CfPopPoint* findPointOf(CfObjectActor* obj);
    // Adds a point without enemies or position.
    void addPoint(u32 row);
    CfObjectEne* spawnEnemy(u16 id, u16 row, u16 group, CfPopPoint* point);
    void removeFromPoint(CfObjectActor* obj);
    void removeFromParty(CfObjectActor* obj, int isSilent, int canDrop);

    static u16 getLoadState();
    // The manager, null when there is none.
    static CfPopManager* getInstance();
    // Lets the spawn point fill up again without waiting for its respawn time.
    static void tryResetPoint(u32 row);
    // The same for the spawn point of the enemy, which gets its HP back.
    static void resetPointOf(CfObjectEne* ene);
    // The same for the maps and map marks, which walk mPoints.
    static CfPopManager* getInstanceForMap();
    static int pushOutOfEnemies(ml::CVec3* out, const ml::CVec3* pos, f32 range);
    static int pickSpawnPos(ml::CVec3* out, const ml::CVec3* base, bool onGround, f32 radius, f32 ownRadius);
    // name-guess: bits of a "POP_TIME" value.
    enum PopTime {
        POP_TIME_MORNING = 0x1,
        POP_TIME_DAY = 0x2,
        POP_TIME_EVENING = 0x4,
        POP_TIME_NIGHT = 0x8,
        POP_TIME_WEATHER_A = 0x10,
        POP_TIME_WEATHER_B = 0x20,
        POP_TIME_WEATHER_NORMAL = 0x40
    };
    // Whether the time of day (1-4) and the weather are among those of a "POP_TIME" value.
    static bool isPopTime(s32 timeOfDay, u32 popTime);
    static bool isNamedAlive(u32 flag);
    static void setNamedDefeated(u32 id);
    static bool canSpawnAgain(u16 eneId, u16 row, u16 group, CfPopPoint* point);
    // Spawns the enemies of the point now, wherever the player is. Whether there is such a point.
    static int spawnById(u32 row);
    // Spawns the enemies of the points the row names as its children: all of them, or only link `link` (1-8).
    static s32 spawnChildren(u32 row, u16 link);
    // Takes an enemy that was not beaten out of its spawn point and group (flags is not used, callers pass 1).
    static void removeEnemy(CfObjectEne* ene, int flags);
    // Records a beaten enemy and takes it out of its spawn point and group. It leaves a box unless isSilent is set or canDrop
    // is not.
    static void defeatEnemy(CfObjectEne* ene, u32 isSilent, u32 canDrop);
    static void spawnItemDrop(u32 id, u32 row, ml::CVec3* pos, u32 isParty, f32 angle);
    // Asks for a new scan of the spawn points, without the start delay; 0 takes the request back.
    static void requestScan(int isRequested);
    static void unlinkParty(reslist<CfPartyInfo*>* list, CfPartyInfo* const* key);

    /* 0x0000 */ fixvector<CfPopPoint, 0x200> mPoints;
    /* 0x9804 */ fixvector<CfPartyInfoSortKey, 0x200> mNear;
    /* 0xA808 */ reslist<CfPartyInfo*> mPartyList;
    /* 0xA828 */ CfPartyInfo mParties[16];
    /* 0xB268 */ f32 mDispRange;        // display range update() was called with
    /* 0xB26C */ f32 mScanRange;        // the same, adapted to the situation
    /* 0xB270 */ u16 mNextSerial;
    /* 0xB272 */ u16 mTimeOfDay;        // at the last scan
    /* 0xB274 */ u16 mNearCursor;       // next point of mNear to spawn
    /* 0xB276 */ s16 mStartDelay;       // frames before the first scan
    /* 0xB278 */ u16 mIsScanRequested;
};

} // namespace cf

// The manager, null when there is none.
extern cf::CfPopManager* spPopManager;
// The same, read by CfPopManager::getInstanceForMap.
extern cf::CfPopManager* spPopManagerForMap;

extern unsigned char sPopDropActive;
extern s16 sPopForcedBox;
extern s16 sPopLoadState;
inline u16 cf::CfPopManager::getLoadState() { return sPopLoadState; }
