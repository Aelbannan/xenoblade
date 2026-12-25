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
    struct sObjInfo {
        sObjInfo() { mMarks = 0; }

        u32 objectId;
        CfObject* object;
        ml::CVec3 mScreenPos;  // 0x08 (CamMan_ProjectToScreen)
        float mSortValue;
        u8 mMarks;   // 0x70: a filter rejected the object
    };

    // Pointer list over mObjInfo, sortable by sObjInfo::mSortValue. Layout:
    // fixvector base 0x000-0x603, QSort base vptr 0x604, own vptr 0x608,
    // mReverse 0x60C (value() negates the key when it is 1).
    class OBJ_LIST : public fixvector<sObjInfo*, 384>, public QSort<sObjInfo*, float> {
    public:
        virtual sObjInfo** get(int idx) { return &mItems[idx]; }
        virtual float value(int idx);

        int mReverse;
    };

    CfObjEnumList();

    OBJ_LIST mObjList;         // 0x0020 (items +0x20, count +0x620; reslist base 0x00-0x1F)
    fixvector<sObjInfo, 384> mObjInfo; // 0x0630 (count 0x3030)
    u32 mType;      // what startEnumObjects collects, see runEnumObjects
    u32 mOptions;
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
    u32 getObjCount(); // out of line in code_800B06A4.cpp (us-800ba2a0)
    void appendEnumEntries(CfObjEnumList* src);
    void appendObjectById(int objectId);
    u32 findFirstCleanObjectId();
    u32 findNextCleanObjectId(int index);
    u32 findPrevCleanObjectId(int index);
    void resortByActorValue();
    void sortEntriesByScreenX();
    void startEnumObjects(u32 type, u32 filter);
    void runEnumObjects(int flags, u32 options);
    void sortEntriesByDistance(ml::CVec3* spot);
    void rebuildByDistanceCone(ml::CVec3* spot, u32 flags, float range, float cone,
                               float angleOffset);
    void rebuildByDualCone(ml::CVec3* spot, u32 flags, float range, float cone,
                           float angleOffset, float cone2, float angleMax);
    u32 getObjectIdAt(int index);
    sObjInfo* getEntryAt(int index);
    CfObject* getObjectAt(u32 idx);

    // Filters: rebuild mObjList.mItems from a snapshot, marking rejected entries
    // in sObjInfo::mMarks. Options bit 1 inverts the test, bit 0 keeps
    // marked entries in the list.
    void filterOnScreen(CScn* scene, u32 options);
    void filterLineOfSight(ml::CVec3* eye, u32 options);
    void filterInRange(ml::CVec3* spot, u32 options, float range);
    void filterInSweep(ml::CVec3* spot, float range, float threshold, float angle,
                       u32 options);
    void filterBattleStatus(u32 tag, u32 options);
    void filterBattleStatus(u32 tag1, u32 tag2, u32 options);
    void filterActorStatus(u32 kind, u32 options);
    void filterActorStatus(u32 kind1, u32 kind2, u32 options);
    void filterValueBelow(u32 options, float threshold);
    void filterValueAtLeast(u32 options, float threshold);
    void filterValue2Below(u32 options, float threshold);
    void filterValue2AtLeast(u32 options, float threshold);
    void filterNotTargeting(u32 actorId, u32 options);
    void filterNotEngaged(u32 actorId, u32 options);
    void filterHasRival(u32 actorId, u32 options);
    void filterArtsGroup(int group, u32 options);
    void filterArtsKind(u32 options);
    void removeMarked();
    int probePartnerSegment(CfObjectMove* aux, const ml::CVec3* spot);
};

} // namespace cf


// sColiManager / ColiQuerySegment come from the monolib coli headers.
#include "monolib/coli/code_804B2FF0.hpp"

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
