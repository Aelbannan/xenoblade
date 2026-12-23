#include "kyoshin/cf/CfAward.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/code_800A3B24.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // canonical isResourceFlagSet decl
#include "kyoshin/cf/CfSoundMan.hpp"     // real CfSoundMan::playActorSound
#include "monolib/math/Random.hpp"       // real ml::math::mtRand
#include <nw4r/math/math_triangular.h>   // real SinRad / CosRad
#include <nw4r/db/db_assert.h>           // real nw4r::db::Warning
#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/cf/CPartsChange.hpp"
#include "kyoshin/cf/CfSpawnPose.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"  // real CActorParam virtuals at primary-vtable slots
#include "kyoshin/cf/object/CfObjectActor.hpp"  // real actor hierarchy (CfObjectMove at +0x3E9C)
#include "kyoshin/cf/object/CfObjectTbox.hpp"  // real Tbox object (field_73C)
#include "kyoshin/cf/object/CfObjectEne.hpp"  // spawned enemies (drop flag / level / kind words)
#include "monolib/util/reslist.hpp"  // real _reslist_base layout for the manager list
#include "monolib/util/fixed_vector.hpp"
#include "kyoshin/cf/CfTFile.hpp"  // CfT_DispatchFrameCounts
#include "kyoshin/plugin/ocBdat.hpp"  // BdatValue cell narrowing
#include "kyoshin/cf/CfMapEffectManager.hpp"  // MapFx_ResolveOwner
#include "kyoshin/cf/CfMapItemManager.hpp"  // testActorStatus
#include "monolib/scn/CScn.hpp"  // real CScn scene type for the frame-delta query
#include "monolib/util/CPathUtil.hpp"
#include <string.h>
#include <algorithm>
#include "kyoshin/code_801F3BE0.hpp"  // getUnk80664658
#include "monolib/math/FloatUtils.hpp"  // ml::epsilon
#include "kyoshin/action/CActParamAnim.hpp"
#include "monolib/math/MathCalls.hpp"  // out-of-line CVec3 constructors
#include "kyoshin/cf/CfCam.hpp"  // cfCam_getBit27_64
#include "kyoshin/cf/CItem.hpp"  // Bdat_GetRowBase_B41C / Bdat_GetMaxRow_B1EC
#include "kyoshin/code_800AA008.hpp"  // Tok_ParseFile
#include "kyoshin/cf/CfResReloadImpl.hpp"  // CfRes_getResFileSize
#include "kyoshin/cf/CBattleManager.hpp"  // CBattleManager::listHasValue
#include "monolib/scn/code_804BD8E8.hpp"  // ScnRes_* ground-ray queries
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }

using cf::CfSpawnPose;
using cf::CfPartyInfo;
using cf::CfPartyInfoSortKey;

// ---- retail data labels / runtime helpers ----------------------------------
extern u32 gmGameFlags;

// Manager-instance globals.
extern unsigned char sPartsChangeEntryActive;
extern s16 sPartsChangeScratch;
extern s16 sPartsChangeLoadState;

// C-linkage import from CMenuLvUp.cpp (menu-owned, defined extern "C";
// getBdatStringColumnValue and the award helpers come from ocBdat.hpp /
// CfAward.hpp).
extern "C" void fireLvUpMode2(u32 actorId);

// The element whose row id matches (none for id 0). Defined here so MWCC
// inlines the scan at the call sites below (retail keeps a real call only
// in CPartsChangeMan::FindEntryById).
inline CfPartsElem4C* cf::CPartsChangeMan::findElemById(u32 id) {
    if (id != 0) {
        u32 n = mElemCount;
        CfPartsElem4C* p = mElems;
        for (u32 i = 0; i < n; i++) {
            if (id == p->field_1C) return &mElems[i];
            p++;
        }
    }
    return 0;
}

u32 CfRes_getAllocHandle();
int CPartsChange_CountListNodes(reslist<CfPartyInfo*>* list);
void CPartsChange_RemoveListNode(reslist<CfPartyInfo*>* list, CfPartyInfo* const* key);

extern u32 gCurFldMapRow;

// 0xA0: re-seed one party-change element: clear flag 0x4, read the BDAT row
// (0 means 1), set the 0x14 delay to 1800 and the 0x10 timer to 60 * 30 *
// (float)row, then wipe the 9-byte name at +0x42.
static inline void reseedTimer(CfPartsElem4C* elem) {
    elem->field_1E &= (u16)~0x4u;
    u32 val = getBdatStringColumnValue(::cf::CfBdat::spFldMapListFileData, "e_repoptime",
                                       (s32)gCurFldMapRow);
    u8 row = BdatValue::toU8(val);
    if (row == 0) row = 1;
    f32 v = 60.0f * (30.0f * (f32)row);
    elem->field_10 = v;
    elem->field_14 = 1800.0f;
    memset(elem->field_42, 0, 9);
}

void CPartsChange_ReseedElemTimer(CfPartsElem4C* elem) {
    reseedTimer(elem);
}

// 0x15C: full manager construction -- the reslist member's base+derived
// vtables with a self-linked sentinel, counters/flags, the 0xA40 work-buffer
// wipe, the manager globals, then a freshly reserved 16-slot actor list.
// The reslist<cf::CfPartyInfo*> / _reslist_base dtors referenced by its
// vtables are emitted right after it as template instances.
cf::CPartsChangeMan::CPartsChangeMan() : mElemCount(0), mNearCount(0) {
    mFieldB268 = 1.0f;
    mFieldB26C = 1.0f;
    mFieldB270 = 1;
    mFieldB276 = 0xF;
    mFieldB278 = 1;
    spPartsLandmarkTable = this;
    spPartsActorTable = this;
    sPartsChangeEntryActive = 0;
    sPartsChangeLoadState = 0;
    memset(mWork, 0, sizeof(mWork));
    mPartyList.reserve(CfRes_getAllocHandle(), 16);
}

// 0x138: unregister the manager globals and destroy the party list; the
// member reslist dtor runs inline behind its own null guard.
cf::CPartsChangeMan::~CPartsChangeMan() {
    spPartsLandmarkTable = 0;
    spPartsActorTable = 0;
    mPartyList.destroy();
}

cf::CPartsChangeMan* CPartsChange_GetActorTable() { return spPartsActorTable; }

// 0x98: find the live party-change entry for an id, clear its 0x1E "fired"
// bit, snap its 0x10 gauge to zero, and if it had not started falling wipe
// the 9-byte 0x30 block.
void CPartsChange_FireIdEffect(u32 id) {
    cf::CPartsChangeMan* mgr = spPartsActorTable;
    if (mgr == 0) return;
    CfPartsElem4C* entry = mgr->findElemById(id);
    if (entry == 0) return;
    u16 flags = entry->field_1E;
    flags &= ~0x4u;                     // u16 mask -> retail's `andi.`
    entry->field_1E = flags;
    entry->field_10 = 0.0f;
    if (entry->field_14 <= 0.0f) {
        memset(entry->field_30, 0, 9);
    }
}

static inline cf::CfObjectActor* PcActorOf(u32 id) {
    return static_cast<cf::CfObjectActor*>(static_cast<cf::CfObjectMove*>(findObjectById((int)id)));
}

inline CfPartsElem4C* cf::CPartsChangeMan::findElem(u16 key) {
    if (key != 0) {
        for (u32 i = 0; i < mElemCount; i++) {
            if (key == mElems[i].field_1C) {
                return &mElems[i];
            }
        }
    }
    return 0;
}

// 0xF4: when the object is flagged (0x3F00 bit 3, live 0x45C0) clear the
// element selected by 0x456C >> 4 after the 0xa8 virtual runs: drop flag 0x4,
// zero the 0x10 timer, and clear the 9-byte name when the 0x14 timer expired.
void CPartsChange_ClearElemTimerForObj(cf::CfObjectEne* ene) {
    cf::CPartsChangeMan* mgr = spPartsActorTable;
    if (mgr == 0) return;
    if ((ene->unk64 & 0x4) == 0) return;
    if (ene->field_0x45c0 == 0) return;
    int key = ene->mGroupId >> 4;
    ene->CActorParam_commitArtsStatus(1);
    CfPartsElem4C* found = mgr->findElem(key);
    if (found == 0) return;
    found->field_1E &= (u16)~0x4u;
    found->field_10 = 0.0f;
    if (found->field_14 <= 0.0f) {
        memset(found->field_30, 0, 9);
    }
}

cf::CPartsChangeMan* CPartsChange_GetLandmarkTable() { return spPartsLandmarkTable; }

void cf::CPartsChangeMan::DispatchChangeList() { FlushChangeList(); }


// Walk the party-change list at this+0xA80C: for each node whose slot
// table has bit0 set, resolve up to 16 object ids through findObjectById,
// keep those that pass lookupWorkAtAddr, then notify each via gmFileObject
// and reset the list / 0xA40-byte work buffer.
void cf::CPartsChangeMan::FlushChangeList() {
    mtl::fixed_vector<cf::CfObjectMove*, 96> found;
    for (reslist<cf::CfPartyInfo*>::iterator it = mPartyList.begin(); it != mPartyList.end(); ++it) {
        cf::CfPartyInfo* work = *it;
        if ((work->mFieldA0 & 1) != 0) {
            for (int i = 0; i < 16; i++) {
                cf::CfObjectActor* actor = PcActorOf(work->mSlots[i][0]);
                if (actor != 0 && lookupWorkAtAddr(actor) != 0) {
                    found.push_back(actor);
                }
            }
        }
    }
    for (cf::CfObjectMove** obj = found.begin(); obj != found.end(); obj++) {
        gmFileObject(*obj);
    }
    mElemCount = 0;
    mNearCount = 0;
    mPartyList.clear();
    memset(mWork, 0, sizeof(mWork));
    mFieldB274 = 0;
    mFieldB270 = 1;
    mFieldB272 = 5;
    sPartsChangeLoadState = 0;
}

// 0x10C: append a change record for `id` -- bail when the id is already
// present (or zero), otherwise build the 0x4C record on the stack (three zero
// floats, the id, flag word 1 with bit 0x400 cleared, four zeroed 9-byte
// names) and memcpy it past the tail of the array before bumping the count.
void cf::CPartsChangeMan::InitChangeRecord(u32 id) {
    Bdat_GetTable_AA34();
    if (id == 0) return;
    CfPartsElem4C* p = mElems;
    CfPartsElem4C* end = mElems + mElemCount;
    while (p != end) {
        if (id == p->field_1C) return;
        p++;
    }
    CfPartsElem4C rec;
    rec.field_10 = 0.0f;
    rec.field_14 = 0.0f;
    rec.field_18 = 0.0f;
    rec.field_1C = (u16)id;
    rec.field_1E = 1;
    rec.field_22 = 0;
    rec.field_25 = 0;
    rec.field_26 = 0;
    memset(rec.field_27, 0, 9);
    memset(rec.field_30, 0, 9);
    memset(rec.field_39, 0, 9);
    memset(rec.field_42, 0, 9);
    rec.field_1E &= (u16)~0x400u;
    u32 n = mElemCount;
    mElemCount = n + 1;
    memcpy(mElems + n, &rec, 0x4C);
}

void CfPartsElem4C::SetFlag400(int enable) { if (enable) field_1E |= 0x400; else field_1E &= ~0x400; }

u32 cf::CfPartyInfo::GetField94() { return mField94; }

// The work slot stamped with serial id (none for id 0); the rebuild inlines
// this scan, FindActorById keeps an out-of-line copy.
inline cf::CfPartyInfo* cf::CPartsChangeMan::findWorkSlot(u32 id) {
    CfPartyInfo* result = 0;
    if (id != 0) {
        for (u32 i = 0; i < 16; i++) {
            if (id == mWork[i].mField94) {
                result = &mWork[i];
                break;
            }
        }
    }
    return result;
}

// Scan 16 actor slots at table+0xA828 (stride 0xA4); match word at +0xA8BC.
cf::CfPartyInfo* cf::CPartsChangeMan::FindActorById(u32 id) {
    // Shared null epilogue (retail or r3,r7). Pure reg_swap vs retail p/result
    // colours is accepted via witness when FULL is not reached.
    CfPartyInfo* result = 0;
    if (id != 0) {
        for (u32 i = 0; i < 16; i++) {
            if (id == mWork[i].mField94) {
                result = &mWork[i];
                break;
            }
        }
    }
    return result;
}

// Wipe the 0x80-byte slot table then re-seed the 0x90..0xA2 block.
inline void cf::CfPartyInfo::reset() {
    memset(mSlots, 0, sizeof(mSlots));
    mFieldA2 = 0;
    mFieldA0 = 0;
    mField90 = 0.0f;
    mField94 = 0;
    mField98 = 0;
    mField9A = 0;
}

// Claim the first free work slot (bit 0 of +0xA0 clear) for id: reset it,
// stamp it with the running serial (which skips 0 on wrap) and queue it on
// the +0xA808 list. Returns the slot, or null when all 16 are taken.
cf::CfPartyInfo* cf::CPartsChangeMan::AcquireWorkSlot(u16 id) {
    cf::CfPartyInfo* slot = 0;
    for (int i = 0; i < 16; i++) {
        if ((mWork[i].mFieldA0 & 1) == 0) {
            slot = &mWork[i];
            mWork[i].reset();
            mWork[i].mField94 = mFieldB270;
            mWork[i].mFieldA0 |= 1;
            mWork[i].mField9E = id;
            mFieldB270++;
            if (mFieldB270 == 0) {
                mFieldB270++;
            }
            mPartyList.push_back(slot);
            break;
        }
    }
    return slot;
}
// 0x54: wipe the 0x80-byte actor entry then re-seed its 0x90..0x9A block.
void cf::CfPartyInfo::Init() {
    reset();
}

u16 cf::CfPartyInfo::GetField9E() { return mField9E; }

// Per-group columns of the map's enemy table ('?' is patched to the group digit).
char* sLoadEneIdKey = "ene?ID";
char* sLoadEneNumKey = "ene?num";

// Rebuild the spawn records from the current map's enemy table: one record per
// row that names at least one enemy group, with its position, radius and flag
// words. Groups whose enemies stream their own model files add the number of
// 0xBD000-byte blocks those files take (each file counted once per record).
void cf::CPartsChangeMan::LoadBdatTables() {
    Bdat_GetTable_AA34();
    BdatHeader* bdat = CfGameManager::getGlobalPtr6409C();
    BdatHeader* eneList = CfBdat::spBtlEneListFileData;
    void* curEneList = CfBdat::spCurBtlEneListFileData;
    FlushChangeList();
    if (bdat == 0) {
        return;
    }
    u32 rowBase = Bdat_GetRowBase_B41C(bdat);
    int rowCount = Bdat_GetMaxRow_B1EC(bdat);    mtl::fixed_vector<u32, 9> files;
    for (int i = 0; i < rowCount; i++) {        u32 row = i + rowBase;
        ml::CVec3 pos;
        pos.x = BdatValue::toS16(getBdatStringColumnValue(bdat, "posX", row));
        pos.y = BdatValue::toS16(getBdatStringColumnValue(bdat, "posY", row));
        pos.z = BdatValue::toS16(getBdatStringColumnValue(bdat, "posZ", row));
        f32 radius = BdatValue::toU16(getBdatStringColumnValue(bdat, "Radius", row));
        u32 spawnFlags = BdatValue::toU8(getBdatStringColumnValue(bdat, "pop_type", row));        u32 recFlags = BdatValue::toU8(getBdatStringColumnValue(bdat, "ene_type", row));
        getBdatStringColumnValue(bdat, "form", row);
        u8 posScale = BdatValue::toU8(getBdatStringColumnValue(bdat, "posATR", row));
        if (posScale == 1) {
            nw4r::math::VEC3Scale(pos, pos, 0.1f);
        } else if (posScale == 2) {
            nw4r::math::VEC3Scale(pos, pos, 0.01f);
        }
        bool hasEnemies = false;
        CfPartsElem4C rec;
        rec.field_10 = 0.0f;
        rec.field_14 = 0.0f;
        rec.field_18 = 0.0f;
        rec.field_1C = row;
        rec.field_1E = 0;
        rec.field_22 = 0;
        rec.field_25 = 0;
        rec.field_26 = 0;
        memset(rec.field_27, 0, 9);
        memset(rec.field_30, 0, 9);
        memset(rec.field_39, 0, 9);
        memset(rec.field_42, 0, 9);
        rec.field_1E &= (u16)~0x400u;
        files.clear();
        for (u32 j = 1; j <= 5; j++) {
            char* idKey = sLoadEneIdKey;
            char* numKey = sLoadEneNumKey;
            idKey[3] = '0' + j;
            numKey[3] = '0' + j;
            f32 idValue = BdatValue::toU16(getBdatStringColumnValue(bdat, idKey, row));            int id = idValue;
            f32 numValue = BdatValue::toU8(getBdatStringColumnValue(bdat, sLoadEneNumKey, row));
            int num = numValue;
            rec.field_27[j] = 0;
            rec.field_42[j] = 0;
            if ((u16)id == 0 || (u16)num == 0) {
                continue;
            }
            hasEnemies = true;
            u8 kind = BdatValue::toU8(getBdatStringColumnValue(curEneList, "named", (u16)id));
            if (kind >= 4) {
                rec.field_1E |= 0x200;
                u32 file = Tok_ParseFile((const char*)getBdatStringColumnValue(eneList, "resource", (u16)id));
                bool known = false;
                if (file == 0) {
                    continue;
                }
                for (int k = 1; k < files.size(); k++) {
                    if (file == files[k]) {
                        known = true;
                        break;
                    }
                }
                if (known) {
                    continue;
                }
                int size = CfRes_getResFileSize(file);
                int blocks = size / 0xBD000;
                if (size % 0xBD000 != 0) {
                    blocks++;
                }
                rec.field_25 += blocks;
                if (rec.field_26 < blocks) {
                    rec.field_26 = blocks;
                }
                files.push_back(file);
            } else if ((u16)(kind - 2) <= 1) {
                rec.field_1E |= 0x100;
            }
        }
        if (!hasEnemies) {
            continue;
        }
        rec.mPos = pos;
        rec.mRadius = radius;
        rec.mFlags24 = spawnFlags;
        rec.field_20 = recFlags;
        rec.field_18 = 0.0f;
        if (recFlags & 1) {
            rec.field_1E |= 8;
        }
        u32 n = mElemCount;
        mElemCount = n + 1;
        memcpy(mElems + n, &rec, 0x4C);
    }
}

// 0x180: sum the per-item offsets the B48 gimmick list reports and average
// them (falling back to the second argument's vector when nothing matched).
// Each item contributes through two virtual slots: 0xE0 (a float) and 0xAC (a
// pointer) which, with the incoming float and the caller's vector, feed
// VecMath_PushApartCircles into a scratch vector that is accumulated on success.
// The gimmick list returned by getReslistB48 is a real reslist of
// cf::CfObject pointers (the CfObjectMove sub-object base).

int CPartsChange_AverageGimmickOffsets(ml::CVec3* out, const ml::CVec3* pos, f32 f1) {
    *out = ml::CVec3::zero;
    ml::CVec3 tmp;
    s32 count = 0;
    reslist<cf::CfObject*>* list = getReslistB48();
    reslist<cf::CfObject*>::iterator it = list->begin();
    while (it != list->end()) {
        cf::CfObject* item = *it;
        ++it;
        f32 a = item->CfObject_getObjScale();
        ml::CVec3* p = item->CfObject_getPosVector();
        if (VecMath_PushApartCircles(*pos, *p, &tmp, f1, a)) {
            nw4r::math::VEC3Add(*out, *out, tmp);
            count++;
        }
    }
    if (count > 0) {
        f32 s = 1.0f / (f32)count;
        nw4r::math::VEC3Scale(*out, *out, s);
    } else {
        *out = *pos;
    }
    return count > 0;
}

// Per-attempt radius falloff for the spawn scatter: the first try may land at
// the full radius, each retry pulls in closer until the last one sits on base.
static f32 sSpawnScatterFalloff[5] = { 1.0f, 0.75f, 0.5f, 0.25f, 0.0f };

// Scatter out around base: up to five tries at a random heading and a random
// fraction of radius (scaled by the falloff table). Without probing the first
// try is taken as is; otherwise a try counts once a ground probe below it hits
// (snapping onto the ground and nudging off nearby gimmicks). Returns the last
// heading drawn, in degrees.
int CPartsChange_ComputeSpawnPoseBlend(ml::CVec3* out, const ml::CVec3* base, bool probe, f32 radius, f32 gimmickRadius) {
    int angle;
    for (int i = 0; i < 5; i++) {
        angle = ml::math::mtRand(360);
        int percent = ml::math::mtRand(100);
        *out = *base;
        f32 dist = radius * (sSpawnScatterFalloff[i] * (0.01f * (f32)percent));
        f32 rad = (f32)angle * ml::deg2rad;
        out->x += dist * nw4r::math::CosRad(rad);
        out->z += dist * nw4r::math::SinRad(rad);
        if (!probe) {
            return angle;
        }
        ml::CVec3 ground;
        if (VecMath_GroundProbeDown(out, &ground, 0x44A11, 40.0f, nw4r::math::SinRad(45.0f * ml::deg2rad))) {
            *out = ground;
            ml::CVec3 avg;
            if (CPartsChange_AverageGimmickOffsets(&avg, out, 2.0f * gimmickRadius)) {
                *out = avg;
            }
            return angle;
        }
    }
    return angle;
}

// Spawn one enemy of group (1..8) for the record from its BDAT row: place it
// around the record (or at the row's fixed angle when the record is hidden),
// give up when the player is out of reach, then apply the record's spawn
// animation and flags and stamp the enemy with its row/group.
extern f32 sReslistGaugeB;
u32 call47A8flag0(f32 scale, const ml::CVec3* posA, const ml::CVec3* posB, int modeNear, int modeScale, f32* outDist, u8* outHit);
cf::CfObjectEne* cf::CPartsChangeMan::SpawnEnemy(u16 id, u16 row, u16 group, CfPartsElem4C* elem) {
    f32 dist;
    bool shown;
    BdatHeader* bdat = CfGameManager::getGlobalPtr6409C();
    BdatValue pv;
    pv.w = getBdatStringColumnValue(bdat, "snap", row);
    ml::CVec3 pos;
    pos.set(elem->mPos);
    shown = true;
    int scatter = pv.b;
    if (elem->mFlags24 != 0) {
        bool visible = (elem->mFlags24 & 1) && !(elem->mFlags24 & 0x10);
        if (!visible) {
            shown = false;
        }
    }
    int angle;
    if (shown) {
        f32 radius = elem->mRadius;
        if (radius <= ml::epsilon && group > 1) {
            radius = 2.0f;
        }
        angle = CPartsChange_ComputeSpawnPoseBlend(&pos, &elem->mPos, scatter != 0, radius, 1.0f);
    } else {
        BdatValue av;
        av.w = getBdatStringColumnValue(bdat, "Dir", row);
        angle = av.h;
    }
    CfObjectMove* player = CfGameManager::getPlayer(0);
    u8 blocked;
    u32 inRange = call47A8flag0(10.0f + mFieldB268, player->CfObject_getPosVector(), &pos, 1,
                                (elem->field_1E >> 6) & 1, &dist, &blocked);
    u16 flags = elem->field_20;
    if (flags & 0x10) {
        inRange = true;
    } else if (flags & 0x40) {
        f32 limit = 0.75f * sReslistGaugeB;
        inRange = ml::math::abs(player->CfObject_getPosVector()->y - pos.y) < limit;
    }
    if (!inRange) {
        return 0;
    }
    CfObjectEne* ene = static_cast<CfObjectEne*>(
        CfGameManager::func_80081A40("BTL_enelist", id, row, group));
    if (ene != 0) {
        if (scatter) {
            ene->CfObject_applyMoveOffset(&pos, 1000.0f);
        } else {
            ene->unk64 |= 0x08000000;
            ene->CfObject_setMoveBusyState(1);
            ene->CfObject_syncMoveTarget(&pos);
        }
        if (!shown) {
            if ((elem->mFlags24 & 0x10) && !(elem->field_1E & 0x10)) {
                ene->setAnimModeArgs(0x1C, 0, -1, 1);
                ene->field_0x45ca |= 2;
            } else if (elem->mFlags24 & 0x20) {
                ene->setAnimModeArgs(1, 1, 0, 1);
                ene->field_0x45ca |= 4;
            } else if (elem->mFlags24 & 0x80) {
                ene->setAnimModeArgs(1, 1, 1, 1);
                ene->field_0x45ca |= 8;
            }
            if (elem->mFlags24 & 0x40) {
                ene->setSubB0ScaledRate(5.0f);
            }
        }
        if (elem->mFlags24 & 4) {
            ene->mFlags68 |= 0x08000000;
            ene->unk64 |= 0x02000000;
        }
        if (!shown) {
            ene->mFlags68 |= 0x04000000;
        }
        ene->CfObject_syncMoveHead(angle);
        ene->mGroupId = (row << 4) + group;
        BdatValue gv;
        gv.w = getBdatStringColumnValue(bdat, "routeID", row);
        ene->field_0x45c2 = gv.h;
    }
    return ene;
}

// 0x11C: reload-parameter gate. Flags low nibble + the reload id (0..2) select
// the ok path; then the same low nibble must name this slot (1..4) or the
// whole gate passes vacuously when no low-nibble flag is set.
u32 getReloadParam2();
int CPartsChange_CheckReloadGate(s32 slotId, u32 flags) {
    if (flags == 0) return 1;
    u32 v = getReloadParam2();
    int ok = 0;
    if ((flags & 0x40) != 0 && (u16)v == 0) {
        ok = 1;
    } else if ((flags & 0x10) != 0 && (u16)v == 1) {
        ok = 1;
    } else if ((flags & 0x20) != 0 && (u16)v == 2) {
        ok = 1;
    }
    if (!ok) return 0;
    if ((flags & 0xF) == 0) return 1;
    if ((flags & 1) != 0 && slotId == 1) return 1;
    if ((flags & 2) != 0 && slotId == 2) return 1;
    if ((flags & 4) != 0 && slotId == 3) return 1;
    if ((flags & 8) != 0 && slotId == 4) return 1;
    return 0;
}

// Spawn gates read from a BDAT row (columns questID / quest_STFLG and
// S_FLG_MIN / S_FLG_MAX of the column-name block).
//
// The scenario window holds while the scenario flag lies in [S_FLG_MIN, S_FLG_MAX].
static inline bool inScenarioWindow(BdatHeader* bdat, u16 row) {
    u16 now = cf::CfGameManager::getQueuedFileEventCount();
    u16 lo = BdatValue::toU16(getBdatStringColumnValue(bdat, "S_FLG_MIN", row));
    u16 hi = BdatValue::toU16(getBdatStringColumnValue(bdat, "S_FLG_MAX", row));
    return lo <= now && now <= hi;
}

// A row is live when its quest gate and its scenario window both hold. The
// quest gate holds when the row has no quest, or its quest is at a matching
// step -- any step 1..0xFC, or exactly quest_STFLG when set.
static inline bool isRowActive(BdatHeader* bdat, u16 row) {
    u16 questId = BdatValue::toU16(getBdatStringColumnValue(bdat, "questID", row));
    u16 first = 1;
    u16 last = 0xFC;
    u32 step = cf::CfGameManager::getResourceFromTable(questId);
    if (step != 0) {
        u8 exact = BdatValue::toU8(getBdatStringColumnValue(bdat, "quest_STFLG", row));
        if (exact != 0) {
            last = exact;
            first = exact;
        }
    }
    bool questOk;
    if (questId != 0 && (first > step || step > last)) {
        questOk = false;
    } else {
        questOk = true;
    }
    if (!questOk) {
        return false;
    }
    return inScenarioWindow(bdat, row);
}

// Re-check every enemy that belongs to a spawn group row: one whose row is
// out of its scenario window is flagged 0x40 (despawn); one whose row is
// in its window but whose quest gate closed is flagged 0x60, unless it is
// already flagged or still busy. Returns whether any enemy was flagged 0x60.
int cf::CPartsChangeMan::FindActorForFileEvent() {
    reslist<cf::CfObject*>* list = getReslistB48();
    if (list->empty()) {
        return 0;
    }
    BdatHeader* bdat = cf::CfGameManager::getGlobalPtr6409C();
    int changed = 0;
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectMove* obj = static_cast<cf::CfObjectMove*>(*it);
        int group = obj->mGroupId >> 4;
        if (group == 0) {
            continue;
        }
        u16 row = group;
        if (isRowActive(bdat, row)) {
            continue;
        }
        if (!inScenarioWindow(bdat, group)) {
            obj->mFlags68 |= 0x40;
        } else if ((obj->mFlags68 & 0x20) == 0) {
            cf::CfObjectActor* owner = MapFx_ResolveOwner(obj);
            u32 state = *owner->CActorState::unk4->getStateData();
            if (testActorStatus(owner, &state, 0x803) == 0 && !owner->CActorParam_isBattleLocked()) {
                obj->mFlags68 |= 0x60;
                changed = 1;
            }
        }
    }
    return changed;
}

// Tag every spawn record the player is close enough to reload, and collect
// the ones inside the reload radius (with their squared distance) in the
// near list. A record is in range when the distance test passes against
// its own reload radius (fixed, or measured from the player's radius), or
// when it only needs the player to be level with it.
extern u32 gmPauseFlags;
extern f32 sReslistGaugeB;
u32 call47A8flag1(f32 scale, const ml::CVec3* posA, const ml::CVec3* posB, int modeNear, int modeScale, f32* outDist, u8* outHit);
void cf::CPartsChangeMan::CheckPlayerReload(const ml::CVec3* pos, f32 radius) {
    int paused;
    u32 frame = CfT_DispatchFrameCounts();
    BdatHeader* bdat = CfGameManager::getGlobalPtr6409C();
    CfGameManager::getPlayer(0);
    paused = (gmPauseFlags >> 4) & 1;
    f32 radiusSq = radius * radius;
    mFieldB272 = frame;
    mNearCount = 0;
    for (CfPartsElem4C* rec = mElems; rec != mElems + mElemCount; rec++) {
        f32 range = radius;
        bool shown = true;
        if (rec->mFlags24 != 0) {
            bool visible = (rec->mFlags24 & 1) && !(rec->mFlags24 & 0x10);
            if (!visible) {
                shown = false;
            }
        }
        rec->field_1E &= ~1;
        bool fixedRange = (rec->mFlags24 & 0x48) != 0;
        if (fixedRange) {
            range = rec->mRadius;
        } else if (shown) {
            range = ml::math::abs(radius - rec->mRadius);
        } else if ((rec->mFlags24 & 2) && (rec->field_20 & 1) && radius > 5.0f) {
            range = radius - 5.0f;
        }
        u16 flags = rec->field_20;
        bool near = false;
        if ((flags & 4) && paused == 0) {
            near = true;
            if (fixedRange) {
                near = false;
            }
        }
        if (near) {
            rec->field_1E |= 0x40;
        } else {
            rec->field_1E &= ~0x40;
        }
        rec->field_18 = range;
        f32 dist;
        u8 blocked;
        u32 hit = call47A8flag1(range, pos, &rec->mPos, 1, near, &dist, &blocked);
        bool inRange = hit & (blocked == 0);
        if (flags & 0x10) {
            dist = 1.0f;
            inRange = true;
        } else if (flags & 0x40) {
            dist = 1.0f;
            inRange = ml::math::abs(pos->y - rec->mPos.y) < 0.75f * sReslistGaugeB;
        }
        if (inRange && isRowActive(bdat, rec->field_1C)) {
            BdatValue gate;
            gate.w = getBdatStringColumnValue(bdat, "POP_TIME", rec->field_1C);
            if (CPartsChange_CheckReloadGate(frame, gate.b)) {

                if (near) {
                    dist *= (1.0f / 3.0f);
                }
                CfPartyInfoSortKey entry;
                entry.mElem = rec;
                rec->field_1E |= 1;
                entry.mDistSq = dist * dist;
                if (entry.mDistSq < radiusSq) {
                    mNear[mNearCount++] = entry;
                }
            }
        }
    }
}

class CScn;

CScn* CfRes_getScene();


// Per-frame speed decay across the party-change element array.
void cf::CPartsChangeMan::UpdateElemSpeeds() {
    CScn* scene = CfRes_getScene();
    f32 step = scene->getFrameDelta();
    for (CfPartsElem4C* e = mElems; e != mElems + mElemCount; e++) {
        if (e->field_1E & 0x400) {
            e->field_14 = 1800.0f;
        } else if (e->field_14 > 0.0f) {
            e->field_14 -= step;
            if (e->field_14 < 0.0f) e->field_14 = 0.0f;
        }
        if ((e->field_1E & 0x4) != 0) continue;
        if (!(e->field_10 > 0.0f)) continue;
        if (e->isFlag(0x800)) continue;
        e->field_10 -= step;
        if (!(e->field_10 > 0.0f)) {
            e->field_10 = 0.0f;
            if ((e->field_1E & 0x200) != 0 && (e->field_1E & 0x80) != 0) {
                e->field_1E |= 0x20;
            }
            memset(&e->field_30[0], 0, 9);
        }
    }
}

u32 CfPartsElem4C::TestFlag400() { return (field_1E >> 10) & 0x1u; }

#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/ObjListAccess.hpp"

// True when the record's sub-state bit (flag id offset into the 0x1D44 bit
// range) has not been touched yet; flag 0 means no sub-state.
int CPartsChange_IsSubStateClear(u32 flag) {
    if (flag == 0) return 0;
    return CtrlRemote_TouchBitByArg(flag + 0x1D44) == 0;
}

// 0xB8: one-shot collection bookkeeping when the 0x400000 gate is clear:
// set the shared bit, award the collect count, then (when the id is a
// collepedia id) flip every set resource flag and fire the player level-up
// callback for the first three players.
void CPartsChange_UpdateCollectionState(u32 id) {
    if (id == 0) return;
    if ((gmGameFlags & 0x400000u) != 0) return;
    CtrlRemote_SetSharedBit(id + 0x1D44, 1);
    awardCollectCount(id);
    if (isCollepediaId(id) == 0) return;
    for (s32 i = 1; i <= 8; i++) {
        if (cf::CfGameManager::isResourceFlagSet((u32)i) != 0) {
            CtrlObjectParam_GetCharEntry((u16)i)->bumpArtsCounter(1);
        }
    }
    for (s32 j = 0; j < 3; j++) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(j);
        if (player != 0) {
            fireLvUpMode2(player->field_0x74);
        }
    }
}

// 0x64: a live name-entry flag forces a BDAT row lookup; rows above 3 fail.
int CPartsChange_CheckNameEntry(u16 eneId, u16 row, u16 group, CfPartsElem4C* actor) {
    int ok = 1;
    if ((actor->field_1E & 0x20) != 0) {
        // Retail keeps the raw u32 result in a stack slot and reads its
        // first byte (big-endian stw+lbz), i.e. a byte view of the value.
        u32 val = getBdatStringColumnValue(::cf::CfBdat::spCurBtlEneListFileData, "named",
                                           (s32)eneId);
        u8 v = BdatValue::toU8(val);
        if (v > 3) ok = 0;
    }
    return ok;
}

// 0x78: walk the +0xA80C list for the entry whose id matches the object's
// 0x45C0 halfword, then resolve its object id through the actor table.
cf::CfObjectActor* cf::CPartsChangeMan::FindActorByObj(CfObjectEne* obj) {
    _reslist_node<CfPartyInfo*>* sentinel;
    CfPartyInfo* e;
    _reslist_node<CfPartyInfo*>* node;
    cf::CfObjectActor* result = 0;
    u32 id = obj->field_0x45c0;
    if (id != 0) {
        sentinel = mPartyList.mStartNodePtr;
        node = sentinel->mNext;
        while (node != sentinel) {
            e = node->mItem;
            if (id == e->mField94) {
                result = PcActorOf(e->mSlots[0][0]);
                break;
            }
            node = node->mNext;
        }
    }
    return result;
}


// Per-group spawn columns ('?' is patched to the group digit 1..5).
char sSpawnIdKey[] = "ene?ID";
char sSpawnPerKey[] = "ene?Per";
char sSpawnNumKey[] = "ene?num";

// Top up one spawn record: for every enemy group of its BDAT row, roll the
// group's spawn chance for each enemy still missing and spawn it. Linked
// records (flag 0x8) own a work slot that the spawned enemies are filed into;
// the slot is returned. outSpawned reports whether anything spawned.
cf::CfPartyInfo* cf::CPartsChangeMan::DispatchChangeRecord(CfPartsElem4C* elem, u8* outSpawned, int force) {
    CfPartyInfo* slot = 0;
    BdatHeader* bdat = CfGameManager::getGlobalPtr6409C();
    CfT_DispatchFrameCounts();
    *outSpawned = 0;
    bool spawned = false;
    if (elem->field_1E & 4) {
        return 0;
    }
    if ((elem->field_1E & 1) || force == 0) {
        u16 row = elem->field_1C;
        getBdatStringColumnValue(bdat, "move_type", row);
        if (elem->TestFlag8()) {
            if (elem->field_10 > 0.0f) {
                return 0;
            }
            BdatValue lv;
            lv.w = getBdatStringColumnValue(bdat, "form", row);
            int level = lv.b;
            BdatValue sv;
            sv.w = getBdatStringColumnValue(bdat, "form_range", row);
            f32 scale = sv.b;
            if (0.0f == scale) {
                scale = 2.0f;
            }
            if (elem->field_22 != 0) {
                slot = FindActorById(elem->field_22);
            } else {
                slot = AcquireWorkSlot(row);
            }
            if (slot == 0) {
                return slot;
            }
            elem->field_22 = slot->GetField94();
            if (elem->field_14 <= 0.0f) {
                if (elem->TestFlag400()) {
                    elem->field_14 = 1800.0f;
                } else {
                    memset(elem->field_30, 0, 9);
                }
            }
            for (int j = 1; j <= 5u; j++) {
                sSpawnIdKey[3] = '0' + j;
                BdatValue idv;
                idv.w = getBdatStringColumnValue(bdat, sSpawnIdKey, row);
                if (idv.h == 0) {
                    continue;
                }
                sSpawnNumKey[3] = '0' + j;
                BdatValue nv;
                nv.w = getBdatStringColumnValue(bdat, sSpawnNumKey, row);
                int missing = nv.b - (elem->field_27[j] + elem->field_30[j]);
                for (int k = 0; k < missing; k++) {
                    sSpawnPerKey[3] = '0' + j;
                    BdatValue pv;
                    pv.w = getBdatStringColumnValue(bdat, sSpawnPerKey, row);
                    int percent = pv.b;
                    bool reseed = false;
                    int dropFlag = 0;
                    if (j == 1) {
                        BdatValue fv;
                        fv.w = getBdatStringColumnValue(bdat, "NAMED_FLG", row);
                        u32 flag = fv.b;
                        if (flag != 0) {
                            if (CPartsChange_IsSubStateClear(flag)) {
                                dropFlag = flag;
                                percent = 100;
                            } else {
                                reseed = true;
                            }
                        }
                    }
                    if (ml::math::mtRand(100) >= percent) {
                        if (reseed) {
                            CPartsChange_ReseedElemTimer(elem);
                        }
                        continue;
                    }
                    if (!CPartsChange_CheckNameEntry(idv.h, row, j, elem)) {
                        continue;
                    }
                    CfObjectEne* ene = SpawnEnemy(idv.h, row, j, elem);
                    if (ene == 0) {
                        continue;
                    }
                    spawned = true;
                    slot->RegisterEntry(ene, row, (u16)j);
                    slot->SetField8C(scale);
                    ene->SetField45C4(level);
                    ene->SetField45C8(dropFlag);
                    elem->field_27[j]++;
                    elem->SetFlag400(1);
                    elem->field_42[j] = elem->field_27[j];
                    if (elem->field_39[j] != 0) {
                        elem->field_39[j]--;
                    }
                    if (!(elem->mFlags24 & 2) && level == 0) {
                        continue;
                    }
                    if (j <= 1) {
                        continue;
                    }
                    ml::CVec3 out;
                    ml::CVec3 pos;
                    CfSpawnPose info;
                    info.InitRecord(__ct__Q22ml5CVec3FRCQ22ml5CVec3(&pos, ene->CfObject_getPosVector()), ene->CfObject_getMoveHeadAngle(),
                                    level, ene->GetField45C6(), scale,
                                    ene->getColi()->GetExtent()->x + ene->getColi()->GetExtent()->x);
                    if (static_cast<CfObjectMove&>(*ene).getBit27_64()) {
                        info.SetField2D(0);
                    }
                    __ct__Q22ml5CVec3Fv(&out);
                    if (info.ComputeSpawnPose(&out)) {
                        if (static_cast<CfObjectMove&>(*ene).getBit27_64()) {
                            ene->CfObject_setMoveTargetVec(&out);
                        } else {
                            ene->CfObject_applyMoveOffset(&out, 50.0f);
                        }
                    }
                }
            }
            if (slot->HasAnyEntry()) {
                elem->field_1E |= 4;
                slot->ResolveSlotReplayIds();
            } else {
                ResolveActorEntry(elem->field_22);
            }
        } else {
            if (elem->field_10 > 0.0f) {
                return 0;
            }
            for (int j = 1; j <= 5u; j++) {
                sSpawnIdKey[3] = '0' + j;
                BdatValue idv;
                idv.w = getBdatStringColumnValue(bdat, sSpawnIdKey, row);
                if (idv.h == 0) {
                    continue;
                }
                u8 have = elem->field_27[j];
                sSpawnNumKey[3] = '0' + j;
                BdatValue nv;
                nv.w = getBdatStringColumnValue(bdat, sSpawnNumKey, row);
                int target = nv.b - elem->field_30[j];
                for (int k = 0; k < target; k++) {
                    if (have >= target) {
                        continue;
                    }
                    int roll = ml::math::mtRand(100);
                    sSpawnPerKey[3] = '0' + j;
                    BdatValue pv;
                    pv.w = getBdatStringColumnValue(bdat, sSpawnPerKey, row);
                    int percent = pv.b;
                    bool reseed = false;
                    int dropFlag = 0;
                    if (j == 1) {
                        BdatValue fv;
                        fv.w = getBdatStringColumnValue(bdat, "NAMED_FLG", row);
                        u32 flag = fv.b;
                        if (flag != 0) {
                            if (CPartsChange_IsSubStateClear(flag)) {
                                dropFlag = flag;
                                percent = 100;
                            } else {
                                reseed = true;
                            }
                        }
                    }
                    if (roll >= percent) {
                        if (reseed) {
                            CPartsChange_ReseedElemTimer(elem);
                        }
                        continue;
                    }
                    if (!CPartsChange_CheckNameEntry(idv.h, row, j, elem)) {
                        continue;
                    }
                    CfObjectEne* ene = SpawnEnemy(idv.h, row, j, elem);
                    if (ene == 0) {
                        continue;
                    }
                    ene->SetField45C8(dropFlag);
                    elem->field_27[j]++;
                    elem->SetFlag400(1);
                    elem->field_42[j] = elem->field_27[j];
                    if (elem->field_39[j] != 0) {
                        elem->field_39[j]--;
                    }
                    spawned = true;
                }
            }
            if (spawned) {
                elem->field_1E |= 4;
            }
        }
        *outSpawned = spawned;
    }
    return slot;
}

u32 CfPartsElem4C::TestFlag8() { return (field_1E >> 3) & 0x1u; }

void cf::CfPartyInfo::SetField8C(float val) { mField8C = val; }

void cf::CfObjectEne::SetField45C4(u16 val) { field_0x45c4 = val; }

void cf::CfObjectEne::SetField45C8(u16 val) { field_0x45c8 = val; }

u16 cf::CfObjectEne::GetField45C6() { return field_0x45c6; }

ml::CVec3* CColiNode::GetExtent() { return &mExtent; }

CColiNode* cf::CfObjectMove::getColi() { return &mColi; }

void CfSpawnPose::SetField2D(u8 val) { field_2D = val; }

// 0xD0: look the id up in the manager's element table (count at +0x9800,
// 0x4C stride, id at +0x1C) and, when found, arm the element: flag 0x1, both
// timers cleared, manager spawn helper, then clear 0x20 bit 3 and set the
// 0x810 armed flags. Returns whether an element matched.
int CPartsChange_SpawnById(u32 id) {
    cf::CPartsChangeMan* mgr = spPartsActorTable;
    CfPartsElem4C* found = mgr->findElem(id);
    u8 zero = 0;
    if (found != 0) {
        found->field_1E |= 0x1;
        found->field_10 = 0.0f;
        found->field_14 = 0.0f;
        mgr->DispatchChangeRecord(found, &zero, 0);
        found->field_20 &= (u16)~0x8u;
        found->field_1E |= 0x810;
    }
    return found != 0;
}

// True when any of the eight part slots (bytes 0x28..0x2F) is set.
static inline bool HasAnyPartSlot(const CfPartsElem4C* e) {
    bool any = false;
    if (e->field_27[1] != 0) {
        any = true;
    } else if (e->field_27[2] != 0) {
        any = true;
    } else if (e->field_27[3] != 0) {
        any = true;
    } else if (e->field_27[4] != 0) {
        any = true;
    } else if (e->field_27[5] != 0) {
        any = true;
    } else if (e->field_27[6] != 0) {
        any = true;
    } else if (e->field_27[7] != 0) {
        any = true;
    } else if (e->field_27[8] != 0) {
        any = true;
    }
    return any;
}

// Walks the spawn chain starting at `id` (column +0xBC of each row names the
// next one, up to 8 links) and dispatches a change record for every linked
// element; `slot` != 0 restricts it to that link. An element with no part
// slots set first has its 0x4 / 0x400 flags dropped and its gauge reset.
// Returns whether anything was dispatched (0 on a failed dispatch).
// OPEN ITEM (33%, 0x280/0x288): MWCC hoists the lookup's mgr+0x10000 count
// address out of the loop (one more saved GPR); retail recomputes it per lookup.
s32 CPartsChange_SubmitSpawnRequest(u32 id, u16 slot) {
    int count = 0;
    BdatHeader* bdat = cf::CfGameManager::getGlobalPtr6409C();
    cf::CPartsChangeMan* mgr = spPartsActorTable;
    if (gmGameFlags & 0x4000000) return 0;
    for (u32 i = 1; i <= 8; i++) {
        BdatValue col;
        col.w = getBdatStringColumnValue(bdat, "child_ID", id);
        id = col.h;
        if (id == 0) break;
        if (slot != 0 && i != slot) continue;
        CfPartsElem4C* e = mgr->findElemById(id);
        if (e == 0) break;
        if (!HasAnyPartSlot(e)) {
            CfPartsElem4C* entry = mgr->findElemById(id);
            if (entry != 0) {
                entry->field_1E &= (u16)~0x4u;
                entry->field_10 = 0.0f;
                if (entry->field_14 <= 0.0f) {
                    memset(entry->field_30, 0, 9);
                }
            }
            e->field_1E &= (u16)~0x400u;
        }
        e->field_10 = 0.0f;
        e->field_14 = 0.0f;
        u8 rec;
        if (mgr->DispatchChangeRecord(e, &rec, 0)) {
            count++;
            if (slot != 0) break;
        } else {
            return 0;
        }
    }
    return count != 0;
}

// Near-list order: closest first.
inline bool CompareSortKey(const CfPartyInfoSortKey& a, const CfPartyInfoSortKey& b) {
    return a.mDistSq < b.mDistSq;
}


// Per-frame driver: work out the reload radius for the current mode, re-scan
// the spawn records when anything that affects them changed, then dispatch
// the nearest live records (a few per frame, or all of them when an event
// forces a full refresh).
extern u32 gEventSequenceFlags;
void cf::CPartsChangeMan::UpdatePartyState(f32 radius) {
    Bdat_GetTable_AA34();
    BdatHeader* bdat = CfGameManager::getGlobalPtr6409C();
    u32 table = CfGameManager::getGlobalWord640A4();
    CfObjectMove* player = CfGameManager::getPlayer(0);
    mFieldB268 = radius;
    if (bdat == 0) {
        return;
    }
    if (table == 0) {
        return;
    }
    if ((gmPauseFlags & 0x20) && mFieldB276 > 0) {
        mFieldB276 = 0;
    }
    if (mFieldB276 > 0) {
        mFieldB276--;
        mFieldB278 = 1;
        return;
    }
    if (CfGameManager::isFieldBlockedByFlag()) {
        return;
    }
    if (gmGameFlags & 0x02000400) {
        return;
    }
    if ((gmGameFlags & 0x00400000) && !(gmPauseFlags & 0x30)) {
        return;
    }
    if (CfGameManager::isSceneLoading()) {
        return;
    }
    if (player == 0) {
        return;
    }
    UpdateElemSpeeds();
    bool busy = (gmPauseFlags & 0x30) != 0;
    int forced = (gEventSequenceFlags >> 8) & 1;
    int frame = CfT_DispatchFrameCounts();
    u32 eventFrame = gCfTEventFrameCounter;
    int scaledA = (gmPauseFlags >> 4) & 1;
    int scaledB = (gmPauseFlags >> 6) & 1;
    int gimmickSlow = getUnk80664658() ? (getUnk80664658()->mFlags >> 15) & 1 : 0;
    bool countdown = gmFieldCountdown > ml::epsilon;
    int scaledC = (gmPauseFlags >> 5) & 1;
    if (scaledA && scaledB) {
        radius = 10.0f;
    } else if (countdown) {
        radius = 30.0f;
    } else if (gimmickSlow) {
        radius *= 0.5f;
    } else if (scaledA) {
        radius *= 0.5f;
    } else if (scaledC && scaledB) {
        radius = 30.0f;
    } else if (scaledC) {
        radius *= 0.5f;
    }
    bool radiusChanged = mFieldB26C != radius;
    mFieldB26C = radius;
    if (mFieldB278 != 0 || (eventFrame & 3) == 0 || frame != mFieldB272 || busy || forced || radiusChanged) {
        for (int i = 0; i < 16; i++) {
            if ((mWork[i].mFieldA0 & 1) && mWork[i].mFieldA2 == 0) {
                CfPartsElem4C* elem = spPartsActorTable->findElemById(mWork[i].mField9E);
                if (elem != 0 && elem->field_22 != 0) {
                    elem->field_22 = 0;
                }
                mWork[i].mField94 = 0;
                mWork[i].mFieldA0 &= ~1;
            }
        }
        CheckPlayerReload(player->CfObject_getPosVector(), radius);
        if (!busy && !forced && mFieldB278 == 0) {
            return;
        }
        mFieldB278 = 0;
    }
    FindActorForFileEvent();
    if (frame != mFieldB272 && !forced) {
        return;
    }
    if (getReslistB48()->size() >= 0x20) {
        return;
    }
    std::sort(mNear, mNear + mNearCount, CompareSortKey);
    RebuildPartyTable(radius);
    u32 count = mNearCount;
    int spawned = 0;
    int limit = 16;
    if (forced) {
        mFieldB274 = 0;
        limit = count;
        gEventSequenceFlags &= ~0x100;
    } else if (busy) {
        int half = count >> 1;
        if (half > 16) {
            limit = half;
        }
    }
    for (u32 i = 0; i < count && (int)i < limit; i++) {
        mFieldB274++;
        if (mFieldB274 >= count) {
            mFieldB274 = 0;
        }
        CfPartsElem4C* elem = mNear[mFieldB274].mElem;
        u16 row = elem->field_1C;
        if (isRowActive(bdat, row) && !(elem->field_20 & 8) && (!forced || (elem->field_1E & 0x200))) {
            u8 dispatched;
            DispatchChangeRecord(elem, &dispatched, 1);
            if (dispatched) {
                spawned++;
                if (!busy) {
                    return;
                }
                if (spawned > 8) {
                    return;
                }
            }
        }
    }
}



// Column-name template for the per-enemy id columns; the rebuild writes the
// slot digit over the '?'.
char sEneIdKey[] = "ene?ID";


// True when any of the 16 actor entries is in use.
inline bool cf::CfPartyInfo::hasActor() {
    for (int i = 0; i < 16; i++) {
        if (mSlots[i][0] != 0) {
            return true;
        }
    }
    return false;
}

// Spawn the enemies still owed by the nearest live records (refilling each
// group's remaining count from its pending count once the record's timers
// ran out), tie them to the record's work slot, and stop after the first
// record that spawned anything.
void cf::CPartsChangeMan::RebuildPartyTable(f32 radius) {
    BdatHeader* bdat = CfGameManager::getGlobalPtr6409C();
    CfT_DispatchFrameCounts();
    u32 count = mNearCount;
    for (int i = 0; i < count && i < 16; i++) {
        CfPartsElem4C* elem = mNear[i].mElem;
        CfPartyInfo* slot = 0;
        if (!(elem->field_1E & 1)) {
            continue;
        }
        u16 row = elem->field_1C;
        BdatValue lv;
        lv.w = getBdatStringColumnValue(bdat, "form", row);
        int level = lv.b;
        BdatValue sv;
        sv.w = getBdatStringColumnValue(bdat, "form_range", row);
        f32 scale = sv.b;
        if (0.0f == scale) {
            scale = 2.0f;
        }
        if ((elem->field_1E & 1) && elem->field_14 <= 0.0f && elem->field_10 <= 0.0f && !(elem->field_1E & 0x400)) {
            for (int j = 1; j <= 8; j++) {
                if (elem->field_30[j] != 0) {
                    elem->field_39[j] += elem->field_30[j];
                    elem->field_30[j] = 0;
                }
            }
        }
        bool spawned = false;
        for (int j = 1; j <= 8; j++) {
            int remaining = elem->field_39[j];
            if (remaining <= 0) {
                continue;
            }
            sEneIdKey[3] = '0' + j;
            BdatValue idv;
            idv.w = getBdatStringColumnValue(bdat, sEneIdKey, row);
            u8 dropFlag = 0;
            if (j == 1) {
                BdatValue fv;
                fv.w = getBdatStringColumnValue(bdat, "NAMED_FLG", row);
                dropFlag = fv.b;
                if (dropFlag != 0) {
                    bool unset = CtrlRemote_TouchBitByArg(dropFlag + 0x1D44) == 0;
                    if (!unset) {
                        dropFlag = 0;
                    }
                }
            }
            for (int k = 0; k < remaining; k++) {
                CfObjectEne* ene = SpawnEnemy(idv.h, row, j, elem);
                if (ene == 0) {
                    continue;
                }
                if ((elem->field_1E & 8) && slot == 0) {
                    if (elem->field_22 == 0) {
                        slot = AcquireWorkSlot(row);
                        elem->field_22 = slot->mField94;
                    } else {
                        slot = findWorkSlot(elem->field_22);
                    }
                    if (slot == 0) {
                        break;
                    }
                }
                ene->field_0x45c8 = dropFlag;
                spawned = true;
                elem->field_27[j]++;
                elem->field_1E |= 0x400;
                elem->field_39[j]--;
                if (!(elem->field_1E & 8)) {
                    continue;
                }
                CfPartyInfo* owner = findWorkSlot(elem->field_22);
                owner->RegisterEntry(ene, row, (u16)j);
                owner->mField8C = scale;
                ene->field_0x45c4 = level;
                if (!(elem->mFlags24 & 2) && level == 0) {
                    continue;
                }
                if (j <= 1) {
                    continue;
                }
                u16 kind = ene->field_0x45c6;
                ml::CVec3 out;
                ml::CVec3 pos;
                pos.set(*ene->CfObject_getPosVector());
                CfSpawnPose info;
                info.InitRecord(&pos, ene->CfObject_getMoveHeadAngle(), level, kind, scale,
                                ene->mColi.mExtent.x + ene->mColi.mExtent.x);
                if (ene->unk64 & 0x08000000) {
                    info.field_2D = 0;
                }
                if (info.ComputeSpawnPose(&out)) {
                    if (ene->unk64 & 0x08000000) {
                        ene->CfObject_setMoveTargetVec(&out);
                    } else {
                        ene->CfObject_applyMoveOffset(&out, 50.0f);
                    }
                }
            }
        }
        if (!spawned) {
            continue;
        }
        if (!(elem->field_1E & 8)) {
            return;
        }
        if (elem->field_22 == 0) {
            slot = AcquireWorkSlot(row);
        } else {
            slot = findWorkSlot(elem->field_22);
        }
        if (slot == 0) {
            return;
        }
        elem->field_22 = slot->mField94;
        if (slot->hasActor()) {
            slot->ResolveSlotReplayIds();
            elem->field_1E |= 4;
        }
        return;
    }
}

CfPartsElem4C* cf::CPartsChangeMan::FindEntryById(u32 id) {
    // Ascending i < n → mtctr + cmpli/ble (PATTERNS); shared null epilogue.
    return findElemById(id);
}

// The element an enemy actor was spawned from: the row id lives in the high
// 12 bits of its group id (only for actors flagged as parts-change spawns).
inline CfPartsElem4C* cf::CPartsChangeMan::findActorElem(cf::CfObjectActor* actor) {
    if ((actor->unk64 & 0x4) != 0) {
        u16 raw = actor->mGroupId;
        u32 idx = (u32)((s32)raw >> 4);
        if (idx != 0) {
            CfPartsElem4C* p = mElems;
            u32 id = (u32)(u16)idx;
            for (u32 i = 0; i < mElemCount; i++) {
                if (id == p->field_1C) {
                    return &mElems[i];
                }
                p++;
            }
        }
        return 0;
    }
    return 0;
}

// Out-of-line copy of findActorElem for the movement code.
CfPartsElem4C* cf::CPartsChangeMan::FindPartsElem(CfObjectActor* obj) {
    if ((obj->unk64 & 0x4) != 0) {
        u16 raw = obj->mGroupId;
        u32 idx = (u32)((s32)raw >> 4);
        if (idx != 0) {
            CfPartsElem4C* p = mElems;
            u32 id = (u32)(u16)idx;
            for (u32 i = 0; i < mElemCount; i++) {
                if (id == p->field_1C) {
                    return &mElems[i];
                }
                p++;
            }
        }
        return 0;
    }
    return 0;
}


// Whether the actor is still engaged: battle-locked, or flagged busy.
static inline bool isActorEngaged(cf::CfObjectActor* actor) {
    return actor->CActorParam_isBattleLocked() || (actor->field_0x6C & 0x08000000) != 0;
}

// Move one spawned enemy out of its element's live count: into the engaged
// count when it is still fighting, otherwise into the defeated count.
inline void CfPartsElem4C::releaseMember(cf::CfObjectActor* actor, bool engaged) {
    u32 slot = actor->mGroupId & 0xF;
    u16 j = slot > 8 ? 8 : slot;
    if (field_27[j] != 0) {
        field_27[j]--;
        if (engaged) {
            field_30[j]++;
        } else {
            field_39[j]++;
        }
    }
}

// Drop a removed enemy from the parts-change bookkeeping. When it leaves a
// battle on its own, its battle-slot partners are released with it; then its
// own element is updated, re-seeding the respawn timer once every group has
// its full engaged count, and the element's live flag cleared when no
// members remain.
void cf::CPartsChangeMan::RemoveBattleEntry(cf::CfObjectActor* obj) {
    if ((obj->unk64 & 0x4) == 0) return;
    bool engaged = isActorEngaged(obj);
    if ((obj->unk64 & 0x04000000) != 0) {
        CBattleManager* battle = CBattleManager::getInstance();
        if (!engaged) {
            CfPartyInfo* slot = findWorkSlot(static_cast<CfObjectEne*>(obj)->field_0x45c0);
            if (slot != 0) {
                for (int i = 0; i < 16; i++) {
                    cf::CfObjectActor* member = PcActorOf(slot->mSlots[i][0]);
                    if (member == 0) continue;
                    if (battle != 0 && battle->listHasValue(member) && obj != member) continue;
                    bool memberEngaged = isActorEngaged(member);
                    CfPartsElem4C* elem = findActorElem(member);
                    if (elem != 0) {
                        elem->releaseMember(member, memberEngaged);
                    }
                    member->mFlags68 |= 0x40;
                    if (member != obj) {
                        slot->UnregisterEntry(member);
                    }
                }
            }
        }
    }
    bool selfEngaged = isActorEngaged(obj);
    CfPartsElem4C* elem = findActorElem(obj);
    if (elem != 0) {
        elem->releaseMember(obj, selfEngaged);
    }
    if (elem != 0 && engaged) {
        bool full = true;
        for (u32 j = 1; j < 9; j++) {
            if (elem->field_30[j] < elem->field_42[j]) {
                full = false;
                break;
            }
        }
        if (full) {
            reseedTimer(elem);
        } else {
            elem->field_14 = 1800.0f;
        }
    }
    if (elem != 0) {
        bool alive = false;
        for (u32 j = 1; j < 9; j++) {
            if (elem->field_27[j] != 0) {
                alive = true;
                break;
            }
        }
        if (!alive) {
            elem->field_1E &= (u16)~0x400u;
        }
    }
}

// 0x88: clear the actor's slot entry (0x9E index), reset the actor entry,
// then unlink it from the +0xA808 list if that list is non-empty.
void cf::CPartsChangeMan::ResolveActorEntry(u32 id) {
    CfPartyInfo* actor = FindActorById(id);
    if (actor != 0) {
        u16 v = actor->GetField9E();
        CfPartsElem4C* entry = FindEntryById(v);
        if (entry != 0) entry->field_22 = 0;
        actor->Init();
        if (CPartsChange_CountListNodes(&mPartyList) != 0) {
            CPartsChange_RemoveListNode(&mPartyList, &actor);
        }
    }
}

int CPartsChange_CountListNodes(reslist<CfPartyInfo*>* list) {
    // Retail colours: end=r5, cur=r4, n=r3. Declare cur before end so the
    // allocator gives end the later volatile (r5) after cur claims r4.
    _reslist_node<CfPartyInfo*>* cur;
    _reslist_node<CfPartyInfo*>* end;
    int n;
    end = list->mStartNodePtr;
    n = 0;
    cur = end->mNext;
    while (cur != end) {
        cur = cur->mNext;
        n++;
    }
    return n;
}

// 0x58: drop the container from the live manager (unlink + count-0 delete).
void CPartsChange_TeardownContainer(cf::CfObjectEne* ene, int flags) {
    if (ene == 0) return;
    if (spPartsActorTable == 0) return;
    spPartsActorTable->RemoveBattleEntry(ene);
    spPartsActorTable->ReleaseEntryWithDrop(ene, 0, 0);
}

// 0xC8: only when a live manager exists and the object reports ready (its
// 0x2bc virtual, or the +0x3F08 bit 27): run the pending collection update,
// then drop the container from the manager.
void CPartsChange_ResetBattleEntry(cf::CfObjectEne* ene, u32 a, u32 b) {
    if (ene == 0) return;
    if (spPartsActorTable == 0) return;
    bool flag = false;
    if (ene->CActorParam_isBattleLocked() || (ene->field_0x6C & 0x08000000) != 0) {
        flag = true;
    }
    if (flag) {
        u16 v = ene->field_0x45c8;
        if (v != 0) {
            CPartsChange_UpdateCollectionState(v);
            ene->field_0x45c8 = 0;
        }
    }
    spPartsActorTable->RemoveBattleEntry(ene);
    spPartsActorTable->ReleaseEntryWithDrop(ene, (int)a, (int)b);
}

// 0x17C: spawn the item-drop actor for `id` unless it is already in the
// TboxInfo reslist, the overflow flag blocks spawning, or no box row rolls.
// The actor gets the position (raised by the 0x80667AE8 offset) through the
// 0x9C slot, the angle through 0xC4, the 0x80667B24 constant through 0xDC,
// the id at +0x73C, the Tbox copy, and a per-row sound.
s32 CItem_rollBoxContents(u32 row, u32 flag);
void evictTboxOverflow();
// Sound played for each box roll result (name-guess).
u16 sPartsChangeDropSoundIds[4] = {0, 0x1CC, 0x1CD, 0x1CE};

// name-guess: isDropBoxSpawned. Retail leaves the search with a bool (set to 1
// or 0 and then tested), so it was an inlined helper; in place it differs.
static inline bool isDropBoxSpawned(u32 id) {
    reslist<cf::CfObject*>* list = getReslistC08();
    _reslist_node<cf::CfObject*>* node;
    _reslist_node<cf::CfObject*>* sentinel = list->mStartNodePtr;
    node = sentinel->mNext;
    while (node != sentinel) {
        if (static_cast<cf::CfObjectTbox*>(node->mItem)->field_73C == id) {
            return true;
        }
        node = node->mNext;
    }
    return false;
}

void CPartsChange_SpawnItemDrop(u32 id, u32 row, ml::CVec3* pos, u32 fromSlot, f32 angle) {
    f32 ang = angle;
    if (isDropBoxSpawned(id)) return;
    if ((gmGameFlags & 0x04000000) != 0) return;
    s32 n;
    u16 forced = sPartsChangeScratch;
    if (forced != 0) {
        n = forced;
    } else {
        n = CItem_rollBoxContents(row, fromSlot);
    }
    sPartsChangeEntryActive = 0;
    if (n == 0) return;
    evictTboxOverflow();
    cf::CfObjectTbox* actor = spawnVoiceActor(n, row, pos, ang);
    ml::CVec3 vec = *pos;
    vec.y += 0.1f;
    actor->CfObject_setMoveTargetVec(&vec);
    actor->CfObject_setMoveHeadAngle(ang);
    actor->CfObject_setObjScale(1.5f);
    actor->field_73C = id;
    copyTboxFromObj(actor);
    cf::CfSoundMan::playActorSound(0, sPartsChangeDropSoundIds[n], 0, 0, 1.0f);
}

// A removed enemy leaves its work slot. When that empties a slot whose run
// is not finished, the element's claim on the slot is dropped and the slot
// leaves the party list; an enemy that was beaten (engaged, not silenced,
// drops enabled) leaves an item drop keyed on the slot's row -- or on its
// own row when it never belonged to a slot.
void cf::CPartsChangeMan::ReleaseEntryWithDrop(cf::CfObjectActor* obj, int silent, int dropEnabled) {
    bool engaged = isActorEngaged(obj);
    u16 slotId = static_cast<CfObjectEne*>(obj)->field_0x45c0;
    CfPartyInfo* slot = findWorkSlot(slotId);
    if (slot != 0) {
        if (slot->UnregisterEntry(obj) == 0) {
            return;
        }
        if ((slot->mFieldA0 & 1) == 0) {
            CfPartsElem4C* elem = findActorElem(obj);
            if (elem != 0) {
                elem->field_22 = 0;
                if (engaged && (elem->field_1E & 0x200) != 0) {
                    elem->field_1E |= 0x80;
                }
            }
            mPartyList.remove(slot);
            if (engaged && silent == 0 && dropEnabled != 0) {
                u16 row = slot->mField9A;
                u32 dropId = obj->field_0x74;
                CPartsChange_SpawnItemDrop(dropId, row, obj->CfObject_getPosVector(), 1, obj->CfObject_getMoveHeadAngle());
            }
        }
    } else if (slotId == 0 && engaged && silent == 0 &&
               dropEnabled != 0) {
        u16 row = obj->getDataIndex();
        u32 dropId = obj->field_0x74;
        CPartsChange_SpawnItemDrop(dropId, row, obj->CfObject_getPosVector(), 0, obj->CfObject_getMoveHeadAngle());
    }
    if (slot == 0) {
        CfPartsElem4C* elem = findActorElem(obj);
        if (elem != 0 && engaged && (elem->field_1E & 0x200) != 0) {
            elem->field_1E |= 0x80;
        }
    }
}

cf::CPartsChangeMan* spPartsLandmarkTable;
cf::CPartsChangeMan* spPartsActorTable;
unsigned char sPartsChangeEntryActive;
short sPartsChangeScratch;
short sPartsChangeLoadState;
void CPartsChange_SetLoadFlag(int arg) {
    if (spPartsActorTable == 0) return;
    spPartsActorTable->mFieldB278 = (unsigned short)arg;
    if (arg == 0) return;
    spPartsActorTable->mFieldB276 = 0;
}

// 0x14C: first of the 16 eight-byte slots whose leading word is zero, found
// by a fully unrolled scan. Slot 0 doubles as scratch: when the caller passes
// flag 1 and the free slot is not slot 0, slot 0's payload is moved into the
// free slot and slot 0 becomes the target. Fills the slot with the object's
// 0x3F10 id (second word cleared), mirrors the id/count into the object and
// bumps the live-slot count. Returns 0 when all 16 slots are occupied.
int cf::CfPartyInfo::RegisterEntry(CfObjectEne* obj, u32 arg3, u32 flags) {
    s32 slot = -1;
    for (u32 i = 0; i < 16; i++) {
        if (mSlots[i][0] == 0) {
            slot = (s32)i;
            break;
        }
    }
    if (slot >= 0) {
    if (slot > 0 && flags == 1) {
        u32 idx = (u32)slot;
        mSlots[idx][0] = mSlots[0][0];
        slot = 0;
        mSlots[idx][1] = mSlots[0][1];
    }
    u32 idx2 = (u32)slot;
    mSlots[idx2][0] = obj->field_0x74;
    mSlots[idx2][1] = 0;
    obj->field_0x45c0 = (u16)mField94;
    obj->field_0x45c6 = (u16)slot;
    mFieldA2 = (s16)(mFieldA2 + 1);
    return 1;
    }
    return 0;
}

// 0x8C: clear the actor-entry slot holding obj's 0x3F10 id and decrement the
// live-slot counter; when it hits zero the entry is marked empty.
int cf::CfPartyInfo::UnregisterEntry(CfObjectActor* obj) {
    // One combined guard keeps a single shared `li r3,0` epilogue (retail jumps
    // both early-outs and the loop fall-through to the same block).
    if (obj != 0 && obj->field_0x74 != 0) {
        u32 (*p)[2] = mSlots;
        for (u32 i = 0; i < 16; i++) {
            // Retail re-reads the 0x3F10 id every iteration: the loop reads it
            // through the const accessor, which CSE keeps apart from the
            // guard's plain field load.
            if ((*p)[0] == obj->getTargetId()) {
                mSlots[i][0] = 0;
                mSlots[i][1] = 0;
                s16 c = mFieldA2 - 1;
                mFieldA2 = c;
                if (c <= 0) {
                    mFieldA2 = 0;
                    mField94 = 0;
                    mFieldA0 &= ~1u;
                }
                return 1;
            }
            p++;
        }
    }
    return 0;
}

cf::CfObjectActor* cf::CfPartyInfo::ResolveLinkedObj() {
    return PcActorOf(mSlots[0][0]);
}

int cf::CfPartyInfo::HasAnyEntry() {
    // Scan the 16 {id, data} records for a live id. The 16-count loop
    // unrolls 8x into the retail two-trip CTR form and keeps the dead
    // per-iteration induction update (li r4,0 / addi r4,r4,7).
    for (s32 i = 0; i < 16; i++) {
        if (mSlots[i][0] != 0) return 1;
    }
    return 0;
}

// 0xE4: 16-slot, 8-byte-stride search for a non-zero voice id (MWCC unrolls
// it 8x under a 2x counted outer loop); -1 when absent.
int cf::CfPartyInfo::FindVoiceIndex(u32 key) {
    if (key != 0) {
        for (s32 i = 0; i < 16; i++) {
            if (mSlots[i][0] == key) return i;
        }
    }
    return -1;
}

u32 cf::CfPartyInfo::GetSlotEntryAt(unsigned long idx) {
    return mSlots[idx][0];
}

cf::CfObjectActor* cf::CfPartyInfo::GetEnemySlotAt(u32 idx) {
    return PcActorOf(mSlots[idx][0]);
}

// 0x1A8: three sweeps over the 16 eight-byte id slots at self+0.
//  1. resolve each slot: live actors lose 0x20 from their 0x3F00 flags,
//     dead slots whose id still resolves are zeroed;
//  2. the first slot arms the object's 0x40000 flag and mirrors the actor's
//     0x3F28 replay id into self+0x98/0x9A (the 0x9A mirror is skipped when
//     bit 2 of self+0xA0 is set and 0x9A is already non-zero);
//  3. each live slot's 0x3F28 id is looked up in the BDAT name column: a
//     "2" result commits that id and breaks out, otherwise a 1-in-100 roll
//     (<= 30) commits it while the 0x9A mirror is unset.
void cf::CfPartyInfo::ResolveSlotReplayIds() {
    cf::CfPartyInfo* slot = this;
    for (s32 i = 0; i < 16; i++) {
        cf::CfObjectActor* act = PcActorOf(slot->mSlots[i][0]);
        if (act != 0) {
            act->unk64 &= ~0x04000000u;
        } else if (PcActorOf(slot->mSlots[i][0]) != 0) {
            slot->mSlots[i][0] = 0;
        }
    }
    cf::CfObjectActor* act0 = PcActorOf(slot->mSlots[0][0]);
    if (act0 != 0) {
        act0->unk64 |= 0x04000000u;
        slot->mField98 = act0->unk8C_3;
        if ((slot->mFieldA0 & 4) == 0 || slot->mField9A == 0) {
            slot->mField9A = act0->unk8C_3;
        }
    } else {
        slot->mField98 = 0;
    }
    u16 replay = 0;
    void* bdat = ::cf::CfBdat::spCurBtlEneListFileData;
    for (s32 i = 0; i < 16; i++) {
        cf::CfObjectActor* act = PcActorOf(slot->mSlots[i][0]);
        if (act != 0) {
            replay = act->unk8C_3;
            u32 val = getBdatStringColumnValue(
                bdat, "named", (s32)replay);
            u8 b = BdatValue::toU8(val);
            if (b == 2) {
                slot->mField9A = replay;
                slot->mFieldA0 |= 4;
                break;
            }
            if (ml::math::mtRand(100) <= 30) {
                if ((slot->mFieldA0 & 4) == 0 ||
                    slot->mField9A == 0) {
                    slot->mField9A = replay;
                }
            }
        } else if (slot->mSlots[i][0] != 0) {
            slot->mSlots[i][0] = 0;
        }
    }
}

void CPartsChange_RemoveListNode(reslist<CfPartyInfo*>* list, CfPartyInfo* const* key) {
    // Same shape as matched unlinkNodesByKey (code_800B06A4): next before
    // cur, next loaded first in the loop body → cur r8 / next r7.
    _reslist_node<CfPartyInfo*>* sentinel = list->mStartNodePtr;
    _reslist_node<CfPartyInfo*>* next;
    _reslist_node<CfPartyInfo*>* cur = sentinel->mNext;
    while (cur != sentinel) {
        next = cur->mNext;
        if (cur->mItem == *key) {
            _reslist_node<CfPartyInfo*>* prev = cur->mPrev;
            prev->mNext = next;
            next->mPrev = prev;
            cur->mNext = nullptr;
        }
        cur = next;
    }
}
