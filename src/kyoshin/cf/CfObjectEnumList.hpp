#pragma once

#include "monolib/math/CVec3.hpp"
#include "monolib/scn/ScnColi.hpp"
#include <types.h>
#include "monolib/util/reslist.hpp"
#include "kyoshin/util/QSort.hpp"
#include "kyoshin/util/fixvector.hpp"
#include "kyoshin/cf/object/CfObject.hpp"

class CScn;

namespace cf {

class CfObjectMove;

class CfObjEnumList : public reslist<CfObject*> {
public:
    // What startEnumObjects collects; several can be combined. name-guess, after the objects that runEnumObjects takes.
    enum EnumKind {
        ENUM_ALL = 0x1,
        ENUM_TARGET = 0x4,            // the object the player has selected
        ENUM_MAP = 0x8,
        ENUM_LEADER = 0x10,           // player 0
        ENUM_PC = 0x20,
        ENUM_ENE = 0x100,
        ENUM_NPC = 0x200,
        ENUM_OBJ = 0x400,
        ENUM_POINT = 0x800,           // points and areas
        ENUM_TBOX = 0x1000,
        ENUM_FIGHTER = 0x4000,        // the actors of the battle
        ENUM_FIGHTER_PC = 0x8000,
        ENUM_FIGHTER_NOT_ENE = 0x10000,
        ENUM_FIGHTER_NOT_NPC = 0x20000,
        ENUM_TARGET_OR_LEADER = 0x40000,
        ENUM_EFFECT = 0x80000,
        ENUM_MEMBER_2 = 0x100000,     // player 1
        ENUM_MEMBER_3 = 0x200000,     // player 2
        ENUM_ENE_NOT_LISTED = 0x400000,       // enemies with ACTOR_FLAG_NOT_LISTED, which ENUM_ENE leaves out
        // Presets with their own options.
        ENUM_BATTLE_ENE = 0x80000000,
        ENUM_BATTLE_NPC = 0x80000001,
        ENUM_BATTLE_ENE_2 = 0x80000002, // the same as ENUM_BATTLE_ENE
        ENUM_TARGET_ENE = 0x80000003,
        ENUM_TARGET_ANY = 0x80000004  // everything the player can select
    };

    // Options of startEnumObjects. name-guess
    enum EnumOption {
        ENUM_OPT_NOT_READY = 0x1,  // also objects that are not ready
        ENUM_OPT_VISIBLE = 0x2,    // only visible ones
        ENUM_OPT_SKIP_E5 = 0x100,  // none with status 0xE5
        ENUM_OPT_SKIP_E6 = 0x200,  // none with status 0xE6 or too slow
        ENUM_OPT_ALIVE = 0x800,    // none that is dead or has BATTLE_STATUS_PLAY_DEAD
        ENUM_OPT_NOT_FALLEN = 0x1000, // no dead one, in some kinds only after its motion has ended
        ENUM_OPT_IN_BATTLE = 0x2000,
        ENUM_OPT_IN_CONE = 0x4000, // CfObjectSelectorObj: only in the selection cone
        ENUM_OPT_BIT_15 = 0x8000   // no point with the data index 0x12F or 0x130, meaning not known
    };

    // Options of the filters. name-guess
    enum FilterOption {
        FILTER_KEEP = 0x1,     // the rejected ones stay in the list, with a mark
        FILTER_INVERT = 0x2,   // rejects those that would stay
        FILTER_LINE_FREE = 0x8 // also needs a free line to the object, see isLineFree
    };

    // Bits of sObjInfo::mMarks. name-guess
    enum Mark {
        MARK_DONE = 0x1,          // the screen position is computed
        MARK_HIDDEN = 0x10,
        MARK_OUT_OF_RANGE = 0x20,
        MARK_OUT_OF_CONE = 0x40,
        MARK_REJECTED = MARK_HIDDEN | MARK_OUT_OF_RANGE | MARK_OUT_OF_CONE
    };

    struct sObjInfo {
        sObjInfo() { mMarks = 0; }

        u32 objectId;
        CfObject* object;
        ml::CVec3 mScreenPos;
        float mSortValue;
        u8 mMarks;   // see Mark
    };

    // Pointer list over mObjInfo, sortable by sObjInfo::mSortValue; mReverse turns the order round.
    class OBJ_LIST : public fixvector<sObjInfo*, 384>, public QSort<sObjInfo*, float> {
    public:
        virtual sObjInfo** get(int idx) { return &mItems[idx]; }
        virtual float value(int idx);

        int mReverse;
    };

    CfObjEnumList();

    OBJ_LIST mObjList;         // 0x0020 (items +0x20, count +0x620; reslist base 0x00-0x1F)
    fixvector<sObjInfo, 384> mObjInfo; // 0x0630 (count 0x3030)
    u32 mType;      // see EnumKind
    u32 mOptions;   // see EnumOption
    CScn* mScene;   // scene of filterOnScreen
    void clear() {
        mObjList.mCount = 0;
        mObjInfo.mCount = 0;
    }
    // Append `object` to the table and to the sortable list.
    void addObject(CfObject* object) {
        sObjInfo info;
        info.object = object;
        info.objectId = object->mObjectId;
        mObjInfo.push_back(info);
        mObjList.push_back(&mObjInfo.back());
    }
    u32 getObjCount(); // defined in CfObjectManager.cpp
    void appendEnumEntries(CfObjEnumList* src);
    void appendObjectById(int objectId);
    u32 findFirstUnmarkedId();
    u32 findNextUnmarkedId(int index);
    u32 findPrevUnmarkedId(int index);
    void sortEntriesByHp();
    void sortEntriesByScreenX();
    void startEnumObjects(u32 type, u32 filter);
    void runEnumObjects(int flags, u32 options);
    void sortEntriesByDistance(ml::CVec3* spot);
    void keepOrMark(sObjInfo* info, bool rejected, u32 mark, u32 options);
    u32 getObjectIdAt(int index);
    sObjInfo* getEntryAt(int index);
    CfObject* getObjectAt(u32 idx);

    // Filters: they keep the objects that their name says and drop the others. options: see FilterOption.
    void filterOnScreen(CScn* scene, u32 options);
    void filterLineOfSight(ml::CVec3* eye, u32 options);
    void filterInRange(ml::CVec3* spot, u32 options, float range);
    void filterInCone(ml::CVec3* spot, u32 options, float range, float cone, float angle);
    void filterInTwoCones(ml::CVec3* spot, u32 options, float range, float cone, float angle, float cone2,
                          float angle2);
    void filterNearLine(ml::CVec3* spot, float range, float width, float angle, u32 options);
    void filterBattleStatus(u32 status, u32 options);
    void filterBattleStatus(u32 status1, u32 status2, u32 options);
    void filterActorStatus(u32 status, u32 options);
    void filterActorStatus(u32 status1, u32 status2, u32 options);
    void filterHpRatioBelow(u32 options, float ratio);
    void filterHpRatioAtLeast(u32 options, float ratio);
    void filterTpRatioBelow(u32 options, float ratio);
    void filterTpRatioAtLeast(u32 options, float ratio);
    void filterTargeting(u32 actorId, u32 options);
    void filterFreeOpponents(u32 actorId, u32 options);
    void filterUntargeted(u32 actorId, u32 options);
    void filterArtsGroup(int group, u32 options);
    void filterArtsKind(u32 options);
    void removeMarked();
    int isLineFree(CfObjectMove* move, const ml::CVec3* spot);
};

} // namespace cf


#include "monolib/coli/ColiShape.hpp"

// Whether `pos` lies within `range` of `origin` and inside the sector of width
// `cone` around the heading `angle`.
static inline bool isInCone(const ml::CVec3& pos, float range, float cone, float angle, const ml::CVec3& origin) {
    ml::CVec3 diff = pos - origin;
    float dist = PSVECMag(diff);
    float ang = ml::math::atan2Rad(diff.x, diff.z) - angle;
    while (ml::pi <= ang) {
        ang -= ml::tau;
    }
    while (ang < -ml::pi) {
        ang += ml::tau;
    }
    if (range >= dist && -(cone / 2.0f) <= ang && ang <= cone / 2.0f) {
        return true;
    }
    return false;
}
