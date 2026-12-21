#pragma once

/**
 * Script / OC instance helpers (unit kyoshin/code_801862C0).
 * Names are still placeholder ``func_*`` until symbol recovery; signatures
 * match observed call sites in plugin TUs (VMThread in, OC object out).
 */

#include <types.h>
#include "kyoshin/code_800B06A4Api.hpp"
#include "monolib/vm/yvm2.h"
#include "kyoshin/plugin/ocBdat.hpp"

namespace cf { class CfObject; }

// CArtsSelectSlot: one (object id, object) entry.
struct CArtsSelectSlot {
    u32 unk00;            // +0x00: object id (CfObject +0x74; 0 = free slot)
    cf::CfObject* unk04;  // +0x04: the registered object
};

// One hash bucket: 46 entries x 8 bytes = 0x170 stride.
class CArtsSelectBucket {
public:
    CArtsSelectSlot slots[46];
};

// Arts-select container: 16 hash buckets of 46 (id, ptr) slots plus a
// fast-path cache pair at 0x1700/0x1704.
class CArtsSelectContainer {
public:
    CArtsSelectBucket buckets[16]; // 0x000..0x16FF
    u32 field_1700;                // cached id
    cf::CfObject* field_1704;      // cached object
};

// Object-id registry helpers (defined in code_801862C0.cpp).
CArtsSelectContainer* ArtsSelect_GetContainer();
void ArtsSelect_Clear(CArtsSelectContainer* container);
u32 ArtsSelect_Insert(CArtsSelectContainer* container, cf::CfObject* obj);
u32 ArtsSelect_CacheEntry(CArtsSelectContainer* container, cf::CfObject* obj);
void* ArtsSelect_Remove(CArtsSelectContainer* container, cf::CfObject* obj);
cf::CfObject* ArtsSelect_Lookup(CArtsSelectContainer* container, int id);

#include "kyoshin/cf/CfMapObjList.hpp"
extern "C" void* memset(void*, int, unsigned long);

// Imported data symbols (other splits) referenced by ArtsSelect_GetContainer
// One-time init guard flag in SDA.
extern s8 sArtsContainerInitFlag;

// Game-state flag words (CUICfManager .sbss) read by ArtsSelect_SyncRows.
extern u32 gmGameFlags;
extern u32 gmPauseFlags;

// Column-name pool for the map-object spawn table (.rodata, other split).
extern u8 lbl_eu_805038C8[];
// Bdat table pointer singleton (.sbss, set up by the bdat manager).

struct Vec3f {
    f32 x;
    f32 y;
    f32 z;
};

#include "monolib/math/CVec3.hpp"


class CScnItemModel;

// Notifier at widget+0x98 is a CScnItemModel (retail vfunc88(int) at
// vtable+0x88). See libs/monolib/src/scn/CScnItemModel.hpp.

// Entry at 0x158 is cf::CfObject::CfObject_UnkVirtualFunc66(int) (0x158).
// Real class is cf::CfObject; entry objects are CfObject instances.
namespace cf { class CfObject; }

// Widget slot viewed via raw offsets to avoid a local pad type.
struct ArtsWidgetView {
    u8 pad_00[0x98];
    CScnItemModel* field_98;
};


// bdat column reader and table-state helpers (Bdat_GetTable_AA34,
// Bdat_GetMaxRow_B1EC, Bdat_GetRowBase_B41C): plugin/ocBdat.hpp (above).

