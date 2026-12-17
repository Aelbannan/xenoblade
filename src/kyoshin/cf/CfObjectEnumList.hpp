#pragma once

#include "monolib/scn/code_804BD8E8.hpp"
#include <types.h>
#include "monolib/util/reslist.hpp"
#include "kyoshin/util/QSort.hpp"
#include "kyoshin/util/fixvector.hpp"

class CScn;

namespace cf {

class CfObject;

class CfObjEnumList : public reslist<CfObject*> {
public:
    struct sObjInfo {
        u32 objectId;
        CfObject* object;
        ml::CVec3 mScreenPos;  // 0x08 (CamMan_ProjectToScreen)
        float field_14;
        u8 field_18;   // flag bits (0x70 filter mark) - u8, not bool: retail stores the raw byte
    };

    // Pointer list over mObjInfo, sortable by sObjInfo::field_14. Layout:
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
    sObjInfo mObjInfo[384];    // 0x0630
    u32 mObjInfoCount;         // 0x3030
    u32 field_3034;
    u32 field_3038;
    CScn* field_303C;
    void clear() {
        mObjList.mCount = 0;
        mObjInfoCount = 0;
    }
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
    void* getObjectAt(u32 idx);

    // Filters: rebuild mObjList.mItems from a snapshot, marking rejected entries
    // in sObjInfo::field_18. Options bit 1 inverts the test, bit 0 keeps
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
};

} // namespace cf


// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// cone probe
extern "C" int ColiCheckMoveScaled(void* self, void* spot, float a, float b, float c);
extern "C" int ColiCheckMoveGate(void* self, void* spot, float threshold); // distance probe on aux+0x60C block

// sEneColiProbe / ColiQuerySegment come from the monolib coli headers.
#include "monolib/coli/code_804B2FF0.hpp"

// .sdata2 float constant (shared sdata2 pool, loaded via sda21).
extern const float lbl_eu_80666EF0;   // -1.0f (sdata2 word)

// 3x3 rotation matrix helper used by filterInSweep
// (Y-rotation rows: [c,0,s] / [0,1,0] / [-s,0,c]).
struct EnumRotMtx33 {
    float _00, _01, _02;
    float _10, _11, _12;
    float _20, _21, _22;
};

// nw4r db warning strings used by filterInSweep's non-finite distance guard
// (file string, line 0x273, format string).

// .bss probe-offset table written by probePartnerSegment (12 floats).
extern float gCfEnumListProbeOffsets[12];

// .sbss flag byte guarding the probe-offset table init (signed: retail
// lbz + extsb. tests the raw byte).
extern s8 gCfEnumProbeOffsetsInitFlag;
