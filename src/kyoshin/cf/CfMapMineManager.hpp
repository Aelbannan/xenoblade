#pragma once

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CUIWindowManagerApi.hpp"

#include <types.h>
#include <string.h>
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "macros.h"
#include "monolib/math/CVec3.hpp"
#include "monolib/util/FixStr.hpp"
#include "monolib/util/fixed_ring.hpp"
#include "monolib/util/reslist.hpp"

#include "kyoshin/cf/CItemImpl.hpp"  // item-impl virtual interface (owner)

// External runtime / game functions (retail-unmangled symbols)
#include "kyoshin/plugin/ocBdat.hpp"  // getBdatStringColumnValue (owner)
#include "kyoshin/CUICfManager.hpp"
class CScn;
CScn* CfRes_getScene();
u32 CfRes_getAllocHandle();
#include "monolib/util/MemManager.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/core/CPadManager.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/CfMapObjList.hpp"
// CItem_initItemImplInstances: canonical decl from CfGameManager.hpp.
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
class UnkClass_805764CC;
struct CfSpawnRecord;
UnkClass_805764CC* getInstance();
extern "C" void ObjPoint_SetName_13FC(cf::CfObjectPoint* ths, const char* name, int val);
int CMainMenu_IsOpen();


// External data (retail linker symbols)
extern "C" u16 gmGlobalFlag42;                 // sbss: current area id
extern "C" u16 gmGlobalFlag44;                 // sbss: current area sub-id

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------

// One on-screen mine message (ring-buffer slot, 0x48 bytes).
struct MineMsg {
    ml::FixStr<64> mText; // 0x00
    f32 mTime;            // 0x44
};

// Sound-effect timeout entry.
struct MineSoundTimer {
    MineSoundTimer() : mId(0), mTime(0.0f) {}

    u32 mId;           // 0x0
    f32 mTime;         // 0x4
};

// One mine point in the save data (CfNandManager keeps 150 of them).
struct MineSaveRecord {
    u16 mTimer; // 0x0
    u8 mCount;  // 0x2
    u8 mRow;    // 0x3  0 ends the list
    u8 mArea;   // 0x4
    u8 mSub;    // 0x5
};

void mineResetAll();
int mineHasNoActivePoint(u32 pointId, int area, int sub);
void mineSnapshotActivePoints(MineSaveRecord* records);
void mineLoadFromSave(const MineSaveRecord* records);

namespace cf {

class CfMapMineManager {
public:
    // Mine point payload (0x24 bytes). Lives inside each reslist node at +0x08.
    struct MinePoint {
        MinePoint() : mObj0(0), mObj4(0), mTimer14(0.0f), mId18(0), mPointId1C(0) {
            mFlagId = 0;
            mFlagCount = 0;
        }

        bool isLod() const { return mFlagLod; }
        bool canMine() const { return mFlagNearby && mFlagCount != 0; }

        // Drop the scene objects that are still alive.
        void release() {
            if (mObj0 != NULL && lookupWorkAtAddr(mObj0) != 0) {
                gmFileObject(mObj0);
                mObj0 = NULL;
            }
            if (mObj4 != NULL && lookupWorkAtAddr(mObj4) != 0) {
                gmFileObject(mObj4);
                mObj4 = NULL;
            }
            mObj0 = NULL;
            mObj4 = NULL;
        }

        cf::CfObjectEff* mObj0; // 0x00  point effect
        cf::CfObjectPoint* mObj4; // 0x04  point object (spawnMaskedObject 0x4000)
        ml::CVec3 mPos;   // 0x08
        f32 mTimer14;     // 0x14
        u16 mId18;        // 0x18
        s16 mCounter1A;   // 0x1A
        u16 mPointId1C;   // 0x1C
        u8 mArea1E;       // 0x1E
        u8 mAreaSub1F;    // 0x1F
        u32 mFlagId : 10;     // 0x20  MNU mine list row
        u32 mUnkFlag10 : 2;   // cleared when a save is loaded
        u32 mUnkFlag12 : 1;
        u32 mFlagInRange : 1; // the party's progress is inside the row's sflg1..eflg1
        u32 mFlagNearby : 1;  // the leader stands next to the point
        u32 mFlagLod : 1;     // the point is shown through a LOD parameter (rare points)
        u32 mFlagCount : 8;   // times it can still be mined
        u32 mFlagLow : 8;
    };

    CfMapMineManager();
    ~CfMapMineManager();

    // Empty the message ring and the sound timers.
    void clearTimers() {
        mMsgs.clear();
        MineSoundTimer init;
        for (int i = 0; i < ARRAY_SIZE(mSnd); i++) {
            mSnd[i] = init;
        }
        mTime = 0.0f;
    }

    // The point of list row `row` on map `area`/`sub`, or NULL.
    _reslist_node<MinePoint>* findPoint(u16 row, u16 sub, u16 area) {
        _reslist_node<MinePoint>* node;
        for (node = mPoints.mStartNodePtr->mNext; node != mPoints.mStartNodePtr;
             node = node->mNext) {
            if (row == node->mItem.mFlagId && area == node->mItem.mArea1E &&
                sub == node->mItem.mAreaSub1F) {
                return node;
            }
        }
        return NULL;
    }

    static int rollCount(u32 row);
    void delaySound(u16 id);
    void ReleasePoints();
    int FillPointFromRow(u32 rowId, MinePoint* pt, int isNew);
    int RespawnPoint(MinePoint* pt);
    int DropItem(MinePoint* pt, CItemData* item, u8* outFlag);
    void UpdatePoint(MinePoint* pt);
    void UpdateMsgRing();
    void UpdateSounds();
    void UpdateAll();
    void ScanPoints();
    reslist<MinePoint>::iterator findNearestPoint(reslist<MinePoint>& points,
                                                  const ml::CVec3& pos);
    void PlayCollectSfx(u32 kind, void* pos);

    static CfMapMineManager* sInstance;

    f32 mTime;                    // 0x000
    reslist<MinePoint> mPoints;   // 0x004  (0x40 bytes -> ends at 0x44)
    mtl::fixed_ring<MineMsg, 16> mMsgs; // 0x044  (0x490 bytes -> ends at 0x4D4)
    MineSoundTimer mSnd[16];      // 0x4D4..0x554
};

}  // namespace cf
