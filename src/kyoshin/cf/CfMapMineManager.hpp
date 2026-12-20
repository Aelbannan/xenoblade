#pragma once

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CUIWindowManagerApi.hpp"

#include <types.h>
#include <string.h>
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/util/reslist.hpp"

#include "kyoshin/cf/CItemImpl.hpp"  // item-impl virtual interface (owner)

// ---------------------------------------------------------------------------
// C-linkage imports
// ---------------------------------------------------------------------------

class BdatFilePointer;
namespace cf { class CfMapMineManager; class CfObjectPoint; }

// External runtime / game functions (retail-unmangled symbols)
#include "kyoshin/plugin/ocBdat.hpp"  // getBdatStringColumnValue (owner)
#include "kyoshin/CUICfManager.hpp"
extern "C" u32 Bdat_GetMaxRow_B1EC(void* file);
u32 Bdat_GetRowBase_B41C(void* file);
class CScn;
CScn* CfRes_getScene();
u32 CfRes_getAllocHandle();
#include "monolib/util/MemManager.hpp"
extern "C" void* __construct_new_array(void* block, void* ctor, void* dtor,
                                       u32 size, u32 n);
#include "monolib/math/Random.hpp"
#include "monolib/core/CPadManager.hpp"
int lookupWorkAtAddr(void* obj);
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/CfMapObjList.hpp"
// CItem_initItemImplInstances: canonical decl from CfGameManager.hpp.
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
class UnkClass_805764CC;
struct CfSpawnRecord;
UnkClass_805764CC* getInstance();
extern "C" void ObjPoint_SetName_13FC(void* obj, void* name, u32 len);
int CMainMenu_IsOpen();


// External data (retail linker symbols)
extern "C" cf::CfMapMineManager* sMineManagerInstance;   // sbss: singleton instance
extern "C" u16 gmGlobalFlag42;                 // sbss: current area id
extern "C" u16 gmGlobalFlag44;                 // sbss: current area sub-id
extern "C" s32 sMineNameLength;                 // sbss: cached name length
extern "C" s8 sMineNameInitialized;                  // sbss: one-time init flag
extern "C" char sMineItemNameScratch[8];            // sdata: scratch name buffer
extern "C" u8 sMineRangeBounds[8];              // sdata: range-pair table
extern "C" u32 sMineLotteryBias[2];             // sdata: lottery bias table
extern "C" char lbl_eu_80508424[];              // rodata: bdat column names
extern char sMineItemNameScratch2[];              // data: scratch name buffer 2
extern "C" const f64 sMineZeroD;           // rodata: 0.0 double literal

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------

// One on-screen mine message (ring-buffer slot, 0x48 bytes).
struct MineMsg {
    MineMsg() {
        mText[0] = 0;
        mLen = 0;
    }
    MineMsg(const MineMsg& other) {
        mLen = strlen(other.mText);
        strcpy(mText, other.mText);
        mTime = other.mTime;
    }

    char mText[0x40];  // 0x00
    u32 mLen;          // 0x40
    f32 mTime;         // 0x44
};

// Sound-effect timeout entry.
struct MineSoundTimer {
    MineSoundTimer() : mId(0), mTime(0.0f) {}

    u32 mId;           // 0x0
    f32 mTime;         // 0x4
};

// Ring buffer of 16 messages, embedded at +0x44 of the manager.
struct MineMsgRing {
    MineMsgRing() : mBase(mSlots), mReadIdx(0), mCount(0), mCapacity(16) {}
    ~MineMsgRing() {
        mCount = 0;
        mReadIdx = 0;
    }

    MineMsg mSlots[16];    // 0x000..0x480
    MineMsg* mBase;        // 0x480  (= &mSlots[0])
    u32 mReadIdx;          // 0x484
    u32 mCount;            // 0x488
    u32 mCapacity;         // 0x48C  (= 16)
};

struct MineDrop;

namespace cf {

class CfMapMineManager {
public:
    // Mine point payload (0x24 bytes). Lives inside each reslist node at +0x08.
    struct MinePoint {
        MinePoint() : mObj0(0), mObj4(0), mTimer14(0.0f), mId18(0), mPointId1C(0) {
            mFlagId = 0;
            mFlagCount = 0;
        }

        cf::CfObjectEff* mObj0; // 0x00  point effect
        cf::CfObjectPoint* mObj4; // 0x04  point object (spawnMaskedObject 0x4000)
        f32 mPosX;        // 0x08
        f32 mPosY;        // 0x0C
        f32 mPosZ;        // 0x10
        f32 mTimer14;     // 0x14
        u16 mId18;        // 0x18
        s16 mCounter1A;   // 0x1A
        u16 mPointId1C;   // 0x1C
        u8 mArea1E;       // 0x1E
        u8 mAreaSub1F;    // 0x1F
        union {
            u32 mFlags;   // 0x20  raw
            struct {
                u32 mFlagId : 10;    // value bits 22-31
                u32 mFlagKind : 6;   // value bits 16-21
                u32 mFlagCount : 8;  // value bits 8-15
                u32 mFlagLow : 8;    // value bits 0-7
            };
        };
    };

    CfMapMineManager();
    ~CfMapMineManager();

    // Reset the singleton: clear the point list, the message ring and the
    // sound timers. Retail re-reads sMineManagerInstance between the stores.
    static void reset() {
        CfMapMineManager* mgr = sMineManagerInstance;
        if (mgr != 0) {
            mgr->mPoints.clear();
            MineSoundTimer init;
            sMineManagerInstance->mMsgs.mCount = init.mId;
            sMineManagerInstance->mMsgs.mReadIdx = init.mId;
            sMineManagerInstance->mTime = init.mTime;
            for (int i = 0; i < 16; i++) {
                mgr->mSnd[i] = init;
            }
        }
    }

    void ReleasePoints();
    int FillPointFromRow(u32 rowId, MinePoint* pt, int isNew);
    int RespawnPoint(MinePoint* pt);
    int DropItem(MinePoint* pt, MineDrop* item, u8* outFlag);
    void UpdatePoint(MinePoint* pt);
    void UpdateMsgRing();
    void UpdateAll();
    void ScanPoints();
    void PlayCollectSfx(u32 kind, void* pos);

    f32 mTime;                    // 0x000
    reslist<MinePoint> mPoints;   // 0x004  (0x40 bytes -> ends at 0x44)
    MineMsgRing mMsgs;            // 0x044  (0x490 bytes -> ends at 0x4D4)
    MineSoundTimer mSnd[16];      // 0x4D4..0x554
};

}  // namespace cf
