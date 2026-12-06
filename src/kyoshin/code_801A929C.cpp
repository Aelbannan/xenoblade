// Auto-scaffolded catalog TU for kyoshin/code_801A929C
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/plugin/ocBdat.hpp"  // getBdatStringColumnValue
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/object/CfObject.hpp" // owner of the +0xAC player slot (UVF23)
#include "kyoshin/cf/CfCamEventApi.hpp"
#include <math.h>
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CTaskREvent.hpp"
#include <algorithm>
#include <functional>

// Global runtime-flag word

class CtrlWork;

// Shared ctrl-state singleton pointer (retail .sbss).
CtrlWork* gpBattleCtrlWork;

// Camera/scene gate query declared by the owning CfCamEvent_1.hpp.

// One 0x38-byte ctrl-state entry, filled from one bdat row by
// BattleWork_FillStateWork.
struct CtrlState {
    ml::CVec3 mPos;  // +0x00 posX/posY/posZ
    u8 _0C[0xC];
    f32 mRadius;     // +0x18 Radius
    f32 m1C;         // +0x1C
    f32 m20;         // +0x20
    f32 mVolume;     // +0x24 volume
    f32 m28;         // +0x28
    u16 m2C;         // +0x2C sound handle, 0xFFFF = stopped
    u16 m2E;         // +0x2E se_id
    s16 m30;         // +0x30 bdat row
    u8 m32;
    u8 mFixed;       // +0x33 fixed
    u8 mInOut;       // +0x34 in_out
    u8 mCaster;      // +0x35 caster
    u8 mLoop;        // +0x36 loop
    u8 mSeType;      // +0x37 se_TYPE

    void clearHandle();
};

// name-guess: CtrlState::clearHandle. Applied to every entry through a
// pointer to member by BattleWork_InitStateWork / BattleWork_InitCtrlWork.
void CtrlState::clearHandle() {
    m2C = 0xFFFF;
}

// Retail exports the blend helper under a plain C symbol, so the definition
// keeps C linkage for call-site reloc parity.

// ----------------------------------------------------------------------------
// BattleWork_ComputeAim - compute a blend weight and attack direction toward a target.
// Weight falls linearly from 1 to 0 between the outer/inner radii; direction
// comes either from the source matrix transform or, when the shared target
// singleton is active, from wrapped atan2 angle differences.
// ----------------------------------------------------------------------------
// Source object carrying a transform matrix (+0xCC) and position (+0x10C).
struct DirSrc {
    u8 _00[0xCC];
    u8 mMatrix[0x40]; // +0xCC, Mtx44-style 3x4 matrix
    ml::CVec3 mPos;   // +0x10C
};

// Helper: view a raw byte block as an SDK matrix.
inline Mtx* mtxOf(u8* p) { return (Mtx*)p; }

// Shared target singleton view: current + previous positions and active flag.
struct DirTargetInfo {
    ml::CVec3 m00;  // +0x00
    ml::CVec3 m0C;  // +0x0C
    u8 mFlag18;     // +0x18
};

extern "C" void BattleWork_ComputeAim(ml::CVec3* outDir, float* outWeight, DirSrc* src,
                   ml::CVec3* posB, ml::CVec3* targetPos,
                   float innerRadius, float outerRadius) {

    // Choose the aim point: when the presentation flag is clear and the camera
    // gate query passes, blend the source position with posB; otherwise aim at
    // the shared target singleton (when active) or the source itself.
    // NOTE: retail re-reads the singleton global at each use (no caching).
    s32 useTargetObj = 0;
    ml::CVec3 aim;
    if ((gmGameFlags & 0x40000) != 0 || CamEvtGetFl46() != 0) {
        DirTargetInfo* pTarget = (DirTargetInfo*)gpBattleCtrlWork;
        if (pTarget != 0 && pTarget->mFlag18 != 0) {
            useTargetObj = 1;
            aim = pTarget->m00;
        } else {
            aim = src->mPos;
        }
    } else {
        aim = (src->mPos + *posB) * 0.5f;
    }

    float mag = PSVECMag(*targetPos - aim);

    // Linear falloff: 0 at/below innerRadius, 1 at/beyond outerRadius.
    *outWeight = 1.0f;
    if (mag < outerRadius) {
        if (mag < innerRadius) {
            *outWeight = 1.0f;
        } else {
            *outWeight =
                1.0f - (mag - innerRadius) / (outerRadius - innerRadius);
        }
    }

    if (useTargetObj != 0) {
        // Direction from the signed difference of two heading angles around
        // the target object, wrapped into [-pi, pi]. Each block re-reads the
        // singleton global, matching retail's separate loads around the calls.
        float angSelf;
        {
            DirTargetInfo* t = (DirTargetInfo*)gpBattleCtrlWork;
            ml::CVec3 v1 = t->m0C - t->m00;
            angSelf = 0.024543693f * nw4r::math::Atan2FIdx(v1.x, v1.z);
        }
        float delta;
        {
            DirTargetInfo* t = (DirTargetInfo*)gpBattleCtrlWork;
            ml::CVec3 v2 = *targetPos - t->m0C;
            delta = 0.024543693f * nw4r::math::Atan2FIdx(v2.x, v2.z) - angSelf;
        }
        while (ml::pi <= delta) delta -= ml::tau;
        while (delta < -ml::pi) delta += ml::tau;
        outDir->x = -nw4r::math::SinFIdx(40.743664f * delta);
    } else {
        // Transform the target through the source matrix and normalize; fall
        // back to the zero vector when the length squared matches exactly.
        ml::CVec3 dir;
        PSMTXMultVec(*mtxOf(src->mMatrix), (Vec*)targetPos, (Vec*)&dir);
        float lenSq = dir.y * dir.y + (dir.x * dir.x + dir.z * dir.z);
        if (lenSq == 1.0f) {
            dir = ml::CVec3::zero;
        } else {
            PSVECNormalize((Vec*)&dir, (Vec*)&dir);
        }
        outDir->x = dir.x;
    }
}

// ----------------------------------------------------------------------------
// BattleWork_TickSndCtrl - per-frame update of one ctrl-sound state object.
// Picks the listener aim point (game-manager position, overridden by the
// shared ctrl-state singleton when presentation bit 13 / camera gate allow),
// optionally syncs the entry position from a map object, then either scans
// bdat rows for the nearest matching position (mode 2), stops the entry sound
// when close enough, or (re)starts it and applies distance/flag volume.
// ----------------------------------------------------------------------------

// One 0x38-byte ctrl-sound state object (the unit's per-entry record).
struct SndCtrlObj {
    ml::CVec3 mVec0; // +0x00 current position
    ml::CVec3 mVec1; // +0x0C previous/best position
    f32 m18;         // +0x18 distance gate
    f32 m1C;         // +0x1C blend weight / volume factor
    f32 m20;         // +0x20 direction (written through BattleWork_ComputeAim)
    f32 m24;         // +0x24 base volume
    f32 m28;         // +0x28 stored volume scale
    u16 m2C;         // +0x2C sound handle (0xFFFF = stopped)
    u16 m2E;         // +0x2E sound id
    u16 m30;         // +0x30 bdat row index
    u8 m32;          // +0x32 fade counter
    u8 m33;          // +0x33 mode (0=volume path, 2=nearest search)
    u8 m34;          // +0x34 flag: alternate play entry
    u8 m35;          // +0x35 map-object id for position sync
    u8 pad36;
    u8 m37;          // +0x37 bit0: far-volume attenuation flag
};

// Game-manager query chain: root -> +0xC node -> position at +0x10C.
struct GmPosNode {
    u8 _00[0x10C];
    ml::CVec3 mPos;
};
struct GmRoot {
    u8 _00[0xC];
    GmPosNode* field_C;
};

// Map object returned by ArtsSelect_GetEntry (catalog decl): the +0xB0 slot returns
// the object's current position triplet. Real owner is MapProxy (vtable
// __vt__Q22cf16CfObjectImplMove); MapProxy::unkB0 is that slot (CfObject view: UVF24).

// Scene pose block carrying a D80-flagged volume object pointer.
struct D80VolObj {
    u8 _00[0xC];
    f32 field_0xC;
};

#include <nw4r/snd/snd_BasicSound.h>
// Sound-slot record returned by CfSoundMan_TouchSlotById (+0x00 active sound object).
struct SndSlotRef {
    nw4r::snd::detail::BasicSound* mSound;
};

union SndConv {
    u32 w[2];
    f64 d;
};

int CfRes_getD80Flag();
D80VolObj* Scn_QueryUnk80State();
float VecMath_ClosestPtSeg(const ml::CVec3& a, const ml::CVec3& b,
                               const ml::CVec3& c, float* outT, ml::CVec3* out);
SndSlotRef* CfSoundMan_TouchSlotById(u16 handle);
extern const char lbl_eu_80526324[]; // nw4r::db::Warning source string
extern const char lbl_eu_80526300[]; // nw4r::db::Warning format string
struct BdatTable;
extern BdatTable* gpBattleCtrlBdatTable;

extern "C" void BattleWork_TickSndCtrl(SndCtrlObj* self, ml::CVec3* unk4, int farArg,
                               int entryBase) {
    GmRoot* root = (GmRoot*)cf::CfGameManager::getCameraDataBlock();
    if (root == NULL) {
        return;
    }
    ml::CVec3 aim = root->field_C->mPos;

    if (self->m35 != 0) {
        MapProxy* obj = (MapProxy*)ArtsSelect_GetEntry(self->m35);
        if (obj == NULL) {
            return;
        }
        self->mVec0 = *obj->unkB0();
    }

    // Presentation bit 13 or the camera gate enables the shared-singleton
    // aim override.
    if ((gmGameFlags & 0x40000) != 0 || CamEvtGetFl46() != 0) {
        DirTargetInfo* tgt = (DirTargetInfo*)gpBattleCtrlWork;
        if (tgt != NULL && tgt->mFlag18 != 0) {
            aim = tgt->m00;
        }
    }

    self->mVec1 = self->mVec0;

    if (self->m33 != 0) {
        if (self->m33 == 2) {
            // Nearest-position scan: rows self->m30 of the shared bdat table,
            // columns built from the name blob + index suffix (signed words
            // converted with a 32-bit sign reinterpretation).
            BdatTable* tbl = gpBattleCtrlBdatTable;
            f32 best = 1e+07f;
            f32 scale = 0.01f;
            f32 thr = ml::epsilon;
            ml::CVec3 prev = self->mVec0;
            char colStorage[sizeof(ml::FixStr<32>)];
            ml::FixStr<32>& col = *reinterpret_cast<ml::FixStr<32>*>(colStorage);
            SndConv conv;
            for (s32 i = 1; i <= 10; i++) {
                ml::CVec3 cur;
                col.format("PosX_L%d", (char)i);
                conv.w[1] = getBdatStringColumnValue(tbl, colStorage, self->m30) ^ 0x8000;
                cur.x = (f32)(s32)(conv.w[1] ^ 0x80000000) * scale;

                col.format("PosY_L%d", (char)i);
                conv.w[1] = getBdatStringColumnValue(tbl, colStorage, self->m30) ^ 0x8000;
                cur.y = (f32)(s32)(conv.w[1] ^ 0x80000000) * scale;

                col.format("PosZ_L%d", (char)i);
                conv.w[1] = getBdatStringColumnValue(tbl, colStorage, self->m30);
                cur.z = (f32)(s32)(conv.w[1] ^ 0x80000000) * scale;

                // All three coordinates within threshold: accept the current
                // best and stop scanning.
                int allClose = 0;
                if ((f32)__fabs((f64)cur.x) < thr && (f32)__fabs((f64)cur.y) < thr) {
                    if ((f32)__fabs((f64)cur.z) < thr) {
                        allClose = 1;
                    }
                }
                if (allClose == 0) {
                    float tOut;
                    ml::CVec3 closest;
                    f32 dist = VecMath_ClosestPtSeg(prev, cur, aim, &tOut, &closest);
                    if (dist < best) {
                        best = dist;
                        self->mVec1 = closest;
                    }
                }
                prev = cur;
            }
        }

        // Distance gate against the updated position.
        ml::CVec3 diff = self->mVec1 - aim;
        f32 lenSq = diff.x * diff.x + diff.z * diff.z;
        if (lenSq >= 1.0f) {
            nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
        }
        f32 dist;
        if (lenSq < 1.0f) {
            dist = lenSq * nw4r::math::FrSqrt(lenSq);
        } else {
            dist = 1.0f;
        }
        // Close enough (or y-delta small): stop the entry sound and clear it.
        if (dist >= self->m18 || (f32)__fabs((f64)diff.y) < self->m18) {
            if (self->m2C != 0xFFFF) {
                CfSoundMan_ApplySlotStop(1, self->m2C, 0);
            }
            self->m2C = 0xFFFF;
            return;
        }
    }

    // Start the sound if nothing is playing (priority depends on the mode).
    if (self->m2C == 0xFFFF) {
        self->m20 = 1.0f;
        self->m1C = self->m24;
        u32 prio = 0x78;
        if (self->m33 != 0) {
            self->m1C = 1.0f;
            prio = 0;
        }
        u16 h = (u16)cf::CfSoundMan::playActorSound(1, self->m2E, prio, 0,
                                                    self->m1C);
        self->m2C = h;
        SndSlotRef* slot = (SndSlotRef*)CfSoundMan_TouchSlotById((u16)h);
        if (slot != NULL && slot->mSound != NULL) {
            slot->mSound->SetPlayerPriority(0x50);
        }
    }

    if (self->m2C == 0xFFFF) {
        return;
    }

    if (self->m33 == 0) {
        // Looping path: plain distance-attenuated volume updates.
        f32 vol = self->m24;
        if (CfRes_getD80Flag()) {
            vol *= 1.0f - Scn_QueryUnk80State()->field_0xC;
        }
        if ((gmGameFlags & 0x40000) != 0) {
            if (self->m32 != 0) {
                self->m32--;
                return;
            }
            vol *= self->m28;
        } else {
            self->m28 = 1.0f;
            self->m32 = 0;
        }
        if (self->m34 != 0) {
            if (farArg == 0) {
                vol *= 0.5f;
            }
        } else {
            if ((self->m37 & 1) != 0 && farArg == 0) {
                vol *= 0.5f;
            }
        }
        CfSoundMan_SetSlotVolume(1, self->m2C, 0x1e, vol);
        return;
    }

    // Directed path: recompute the blend toward the scene pose target, then
    // apply the same D80/presentation-bit volume chain.
    DirSrc* pose = (DirSrc*)Scn_FindCamItem(gmScene, -1);
    BattleWork_ComputeAim((ml::CVec3*)&self->m20, &self->m1C, pose,
                  &gmAimPoint, &self->mVec1,
                  0.5f, 0.5f + self->m18);
    f32 vol = self->m1C * self->m24;
    if (CfRes_getD80Flag()) {
        vol *= 1.0f - Scn_QueryUnk80State()->field_0xC;
    }
    if ((gmGameFlags & 0x40000) != 0) {
        if (self->m32 != 0) {
            self->m32--;
        }
        vol *= self->m28;
    } else {
        self->m28 = 1.0f;
        self->m32 = 0;
    }
    if (self->m32 == 0) {
        CfSoundMan_SetSlotVolume(1, self->m2C, 0, vol);
    }
    CfSoundMan_SetSlotPan(1, self->m2C, self->m20);
}

// ----------------------------------------------------------------------------
// BattleWork_InitStateWork - construct the 128-entry state work object: fill the header
// floats/flags, default-initialize every entry, then invoke the shared
// member-function callback (pointer-to-member-function blob in .data) on all
// 128 entries and publish the object as the singleton.
// ----------------------------------------------------------------------------
class CtrlWork {
public:
    f32 m00; // +0x00
    f32 m04; // +0x04
    f32 m08;
    f32 m0C;
    f32 m10;
    f32 m14;
    u8 m18; // +0x18, cleared
    u8 m19;
    u8 m1A;
    u8 m1B;
    u16 m1C; // +0x1C, set to 1
    u8 pad1E[2];
    CtrlState mEntries[128]; // +0x20 .. +0x1C20

    void reset() {
        m1C = 1;
        m18 = 0;
        std::for_each(mEntries, &mEntries[128], std::mem_fun_ref(&CtrlState::clearHandle));
    }
};

extern "C" CtrlWork* BattleWork_InitStateWork(CtrlWork* work) {
    work->m00 = 1.0f;
    work->m04 = 1.0f;
    work->m08 = 1.0f;
    work->m0C = 1.0f;
    work->m10 = 1.0f;
    work->m14 = 1.0f;
    work->m18 = 0;
    work->m19 = 0;
    work->m1A = 0;
    work->m1B = 0;
    work->m1C = 1;

    // Default-initialize all 128 entries.
    CtrlState* cur = &work->mEntries[0];
    CtrlState* stop = &work->mEntries[128];
    for (; cur < stop; ++cur) {
        cur->m1C = 1.0f;
        cur->m20 = 1.0f;
        cur->m28 = 1.0f;
        cur->m2C = -1;
        cur->m2E = 0;
        cur->m30 = 0;
        cur->m32 = 0;
    }

    work->reset();

    // Singleton pointer (declared as raw bytes elsewhere in this TU).
    gpBattleCtrlWork = work;
    return work;
}

// C linkage inherited from the CfGameManager.hpp declaration; repeating
// extern "C" here trips MWCC error 10197.
void* __dt__801A9F78(void* self, int dealloc) {
    if (self != nullptr) {
        gpBattleCtrlWork = 0;
        if (dealloc > 0) {
            operator delete(self);
        }
    }
    return self;
}

// ----------------------------------------------------------------------------
// BattleWork_InitCtrlWork - run the shared member-function callback over all 128 work
// entries and reset the entry-count/flag header fields.
// ----------------------------------------------------------------------------

void BattleWork_InitCtrlWork(CtrlWork* work) {
    work->reset();
}

// ----------------------------------------------------------------------------
// BattleWork_FillStateWork - fill the ctrl-state work entries from the shared bdat table:
// for every row of the table's row range, read the named columns into that
// row's 0x38-byte entry. Positions and volume are scaled by 0.01f.
// ----------------------------------------------------------------------------

// Column-value view: retail spills every narrow-column call result to its own
// stack word, then re-reads it narrowed (stw/lhz or stw/lbz round-trip).
union ColVal {
    u32 v;
    u16 h[2];
    u8 b[4];
};

// Bdat table handle owning the ctrl-state row range (import from split1).
struct BdatTable;
extern BdatTable* gpBattleCtrlBdatTable;

extern "C" void BattleWork_FillStateWork(void* param) {
    CtrlWork* work = static_cast<CtrlWork*>(param);
    BdatTable* tbl = gpBattleCtrlBdatTable;
    s32 i = Bdat_GetRowBase_B41C(tbl);   // first row of the range
    s32 end = i + Bdat_GetMaxRow_B1EC(tbl);

    for (; i < end; i++) {
        CtrlState& e = work->mEntries[i];
        ml::CVec3 pos;
        pos.x = (f32)(s32)getBdatStringColumnValue(tbl, "posX", i) * 0.01f;
        pos.y = (f32)(s32)getBdatStringColumnValue(tbl, "posY", i) * 0.01f;
        pos.z = (f32)(s32)getBdatStringColumnValue(tbl, "posZ", i) * 0.01f;
        e.mPos = pos;
        ColVal radius;
        radius.v = getBdatStringColumnValue(tbl, "Radius", i);
        e.mRadius = (f32)radius.h[0];
        e.m30 = i;
        ColVal seId;
        seId.v = getBdatStringColumnValue(tbl, "se_id", i);
        e.m2E = seId.h[0];
        ColVal fixed;
        fixed.v = getBdatStringColumnValue(tbl, "fixed", i);
        e.mFixed = fixed.b[0];
        ColVal loop;
        loop.v = getBdatStringColumnValue(tbl, "loop", i);
        e.mLoop = loop.b[0];
        ColVal volume;
        volume.v = getBdatStringColumnValue(tbl, "volume", i);
        e.mVolume = (f32)volume.b[0] * 0.01f;
        ColVal inOut;
        inOut.v = getBdatStringColumnValue(tbl, "in_out", i);
        e.mInOut = inOut.b[0];
        ColVal caster;
        caster.v = getBdatStringColumnValue(tbl, "caster", i);
        e.mCaster = caster.b[0];
        ColVal seType;
        seType.v = getBdatStringColumnValue(tbl, "se_TYPE", i);
        e.mSeType = seType.b[0];
        e.m2C = 0xFFFF;
    }
}

// ----------------------------------------------------------------------------
// BattleWork_TickDriver - per-frame ctrl-state update driver.
// Walks the shared bdat table rows, refreshing each ctrl-state entry: reads
// named columns (rodata name blob), gates on play conditions (time window,
// resource counts, far/near flags, presentation bits), then either starts /
// updates the entry sound through BattleWork_TickSndCtrl or stops it.
// ----------------------------------------------------------------------------


extern "C" u32 getResourceFromTable__Q22cf13CfGameManagerFv(u32 resourceId);

// One 0x38-byte ctrl-state entry (fields touched by the update driver).
struct UpdEntry {
    u8 _00[0x2E];
    u16 m2E;      // +0x2E sound id / match key
    u8 _30[0x1C];
    u16 mHandle;  // +0x4C active sound handle (0xFFFF = stopped)
};

// Work-object header layout used by the driver (entries at +0x20).
class UpdWork {
public:
    u8 _00[0x19];
    u8 mFlag19;   // +0x19 mirror of the presentation/camera gate
    u8 mFlag1A;   // +0x1A update-disable flag
    u8 mFlag1B;   // +0x1B restrict-to-ids-1..6 flag
    s16 mCount;   // +0x1C iteration cursor
    u8 _1E[2];
    UpdEntry mEntries[128]; // +0x20
};

// Shared bdat column reader with per-entry context (defining TU: ocBdat.cpp;
// retail call passes an extra entry-base argument).
extern "C" u32 Bdat_ReadCell_B434(void* table, const char* col, u32 colHandle,
                              s32 row, void* entryBase);

// Defined later in this TU (C linkage so call-site relocs bind to the
// retail-unmangled names).
extern "C" int BattleWork_TestModePhase(int self, int phase, int area, int mode);

extern "C" void BattleWork_TickDriver(UpdWork* self) {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == NULL) {
        return;
    }
    if (CfSoundMan_IsRecordActive(1) == 0) {
        return;
    }
    BdatTable* tbl = gpBattleCtrlBdatTable;
    if (tbl == NULL) {
        return;
    }

    u32 phase = cf::CfGameManager::getCurrentSlotIndex();
    u16 area = (u16)cf::CfGameManager::getControllerWordA33C();
    cf::CfGameManager::getControllerWordA37C(); // result discarded (retail calls it)

    s32 row = Bdat_GetRowBase_B41C(tbl);          // first row of the range
    s32 endRow = row + Bdat_GetMaxRow_B1EC(tbl); // one past the last row
    u16 secs = getReloadParam0();            // chapter/episode clock
    u16 counter = (u16)cf::CfGameManager::getQueuedFileEventCount();

    // Key scans: is any entry keyed 0x65 (else 0x66) present in the singleton?
    int keyFlag = 0;
    if (cf::CfGameManager::getEffectFlagState() != 0) {
        CtrlWork* work = gpBattleCtrlWork;
        BdatTable* table = gpBattleCtrlBdatTable;
        if (work != NULL && table != NULL) {
            s32 r = Bdat_GetRowBase_B41C(table);
            s32 e = r + Bdat_GetMaxRow_B1EC(table);
            CtrlState* it = &work->mEntries[r];
            for (; r < e; r++) {
                if (it->m2E == 0x65) {
                    keyFlag = 1;
                    break;
                }
                ++it;
            }
        }
    }
    if (keyFlag == 0 && cf::CfGameManager::getEffectFlagState() != 0) {
        CtrlWork* work = gpBattleCtrlWork;
        BdatTable* table = gpBattleCtrlBdatTable;
        if (work != NULL && table != NULL) {
            s32 r = Bdat_GetRowBase_B41C(table);
            s32 e = r + Bdat_GetMaxRow_B1EC(table);
            CtrlState* it = &work->mEntries[r];
            for (; r < e; r++) {
                if (it->m2E == 0x66) {
                    keyFlag = 1;
                    break;
                }
                ++it;
            }
        }
    }

    // Presentation-gate latch: bit 22 enables, unless bit 14 of the re-read
    // word clears it again; the scene query forces it on.
    int gate14 = 0;
    u32 flagWord = *(volatile u32*)&gmGameFlags;
    if ((flagWord & 0x400000) != 0) {
        gate14 = 1;
        u32 flagWord2 = *(volatile u32*)&gmGameFlags;
        if ((flagWord2 & 0x40000) == 0) {
            gate14 = 0;
        }
    }
    if (cf::CfGameManager::isSceneActive()) {
        gate14 = 1;
    }
    if ((u8)gate14 != self->mFlag19) {
        self->mFlag19 = gate14;
    }

    // Resolve all column handles once up front (retail spills these to a
    // contiguous stack block, highest slot first).
    u32 colH[12];
    colH[11] = (u32)Bdat_FindColumnEntry(tbl, "weather");
    colH[10] = (u32)Bdat_FindColumnEntry(tbl, "in_out");
    colH[9] = (u32)Bdat_FindColumnEntry(tbl, "playtime1");
    colH[8] = (u32)Bdat_FindColumnEntry(tbl, "playtime2");
    colH[7] = (u32)Bdat_FindColumnEntry(tbl, "playtime3");
    colH[6] = (u32)Bdat_FindColumnEntry(tbl, "pos_questID");
    colH[5] = (u32)Bdat_FindColumnEntry(tbl, "pos_qst_sflg");
    colH[4] = (u32)Bdat_FindColumnEntry(tbl, "pos_qst_eflg");
    colH[3] = (u32)Bdat_FindColumnEntry(tbl, "pos_sflg1");
    colH[2] = (u32)Bdat_FindColumnEntry(tbl, "pos_eflg1");
    colH[1] = (u32)Bdat_FindColumnEntry(tbl, "pos_sflg2");
    colH[0] = (u32)Bdat_FindColumnEntry(tbl, "pos_eflg2");

    // Entries visited this frame: full range once the row span exceeds 15,
    // otherwise a third of it.
    s32 limit;
    if (endRow <= 0xf) {
        limit = endRow / 3;
    } else {
        limit = endRow;
    }

    s32 iter = 0;
    while (row < endRow) {
        if (self->mCount >= endRow) {
            self->mCount = 1;
        }
        s16 idx = self->mCount;
        u32 entryOff = idx * 0x38;
        UpdEntry* entry = (UpdEntry*)((char*)self + entryOff);
        u16 sid = entry->m2E;

        // Gate column + clock/phase checks decide whether the entry plays.
        ColVal t5f;
        t5f.v = Bdat_ReadCell_B434(tbl, "weather", colH[11], idx, entry);
        int gate = 0;
        if (t5f.b[0] == 0 || (u32)t5f.b[0] == (u32)secs) {
            gate = 1;
        }
        if (sid >= 1 && sid <= 3 && keyFlag == 0) {
            gate = 1;
        }

        u8 farGate = cf::CfGameManager::getGlobalFlag34();
        ColVal t49;
        t49.v = Bdat_ReadCell_B434(tbl, "in_out", colH[10], idx, entry);
        int volOk = 1;
        if (t49.b[0] == 1) {
            if (farGate == 0) {
                volOk = 0;
            }
        } else if (t49.b[0] == 2 && farGate != 0) {
            volOk = 0;
        }
        // Priority override when the entry id sits in the 0x65/0x66 band.
        int prio = 1;
        if ((u32)(sid - 0x65) <= 1 && farGate != 0) {
            prio = 0;
        }

        if (gate != 0 && volOk != 0) {
            // Three mode columns feed the shared direction/mode selector.
            ColVal t67;
            ColVal t71;
            ColVal t7b;
            u16 modes[3];
            t67.v = Bdat_ReadCell_B434(tbl, "playtime1", colH[9], idx, entry);
            modes[0] = t67.b[0];
            t71.v = Bdat_ReadCell_B434(tbl, "playtime2", colH[8], idx, entry);
            modes[1] = t71.b[0];
            t7b.v = Bdat_ReadCell_B434(tbl, "playtime3", colH[7], idx, entry);
            modes[2] = t7b.b[0];
            // When a later slot is zero it is skipped and the previous
            // selector result stays live (retail reuses the register).
            int v = 0;
            for (int i = 0; i < 3; i++) {
                if (i == 0 || modes[i] != 0) {
                    if (modes[i] == 0) {
                        v = 1;
                    } else {
                        v = BattleWork_TestModePhase((int)self, phase, area, modes[i]);
                    }
                }
                gate |= (v != 0);
            }
        }

        int doPlay = 0;
        if (self->mFlag1A != 0) {
            doPlay = 0;
        } else if (gate != 0) {
            ColVal t85;
            ColVal t91;
            ColVal t9e;
            t85.v = Bdat_ReadCell_B434(tbl, "pos_questID", colH[6], idx, entry);
            u16 resId = t85.h[0];
            t91.v = Bdat_ReadCell_B434(tbl, "pos_qst_sflg", colH[5], idx, entry);
            u8 loCnt = t91.b[0];
            t9e.v = Bdat_ReadCell_B434(tbl, "pos_qst_eflg", colH[4], idx, entry);
            u8 hiCnt = t9e.b[0];
            int rangeOk = 1;
            if (resId != 0) {
                u32 resCount = getResourceFromTable__Q22cf13CfGameManagerFv(resId);
                if (!((u32)loCnt <= resCount && resCount <= (u32)hiCnt)) {
                    rangeOk = 0;
                }
            }
            if (rangeOk != 0) {
                // Time-window check against two alternative [lo,hi] pairs.
                ColVal tab;
                ColVal tbb;
                ColVal tbf;
                ColVal tc92;
                tab.v = Bdat_ReadCell_B434(tbl, "pos_sflg1", colH[3], idx, entry);
                u16 loA = tab.h[0];
                tbb.v = Bdat_ReadCell_B434(tbl, "pos_eflg1", colH[2], idx, entry);
                u16 hiB = tbb.h[0];
                tbf.v = Bdat_ReadCell_B434(tbl, "pos_sflg2", colH[1], idx, entry);
                u16 loC = tbf.h[0];
                tc92.v = Bdat_ReadCell_B434(tbl, "pos_eflg2", colH[0], idx, entry);
                u16 hiD = tc92.h[0];
                int ok = 0;
                if ((u16)counter >= loA && (u16)counter <= hiB && hiB != 0) {
                    ok = 1;
                } else if ((u16)counter >= loC && (u16)counter <= hiD &&
                           hiD != 0) {
                    ok = 1;
                }
                doPlay = ok;
            }
        }
        if (self->mFlag19 != 0) {
            if (self->mFlag1B == 0 || sid < 1 || sid > 6) {
                doPlay = 0;
            }
        }

        if (doPlay != 0) {
            // Retail forwards the +0xAC position pointer into r4 (unused by
            // the callee); keep the forwarding so the call shape matches.
            BattleWork_TickSndCtrl((SndCtrlObj*)((char*)entry + 0x20),
                          player->CfObject_getPosVector(), prio,
                          (int)((char*)entry));
        } else {
            // Not playing this frame: fade out and clear any active handle.
            if (entry->mHandle != 0xFFFF) {
                CfSoundMan_ApplySlotStop(1, entry->mHandle, 0x3c);
            }
            entry->mHandle = 0xFFFF;
        }

        self->mCount = self->mCount + 1;
        iter++;
        if (iter >= limit) {
            break;
        }
        row++;
    }
}

extern "C" int BattleWork_TestModePhase(int self, int b, int c, int d) {
    // Else-if chain over the mode: retail presets r3=0, exits immediately on
    // a match, and funnels the last test through the shared epilogue.
    int result = 0;
    if (d == 1 && b == 1) result = 1;
    else if (d == 2 && b == 2) result = 1;
    else if (d == 3 && b == 3) result = 1;
    else if (d == 4 && b == 4) result = 1;
    else if (d == 5 && (unsigned int)c <= 2) result = 1;
    else if (d == 6 && (unsigned int)(c - 3) <= 2) result = 1;
    else if (d == 7 && (unsigned int)(c - 6) <= 2) result = 1;
    else if (d == 8 && (unsigned int)(c - 9) <= 2) result = 1;
    else if (d == 9 && (unsigned int)(c - 0xc) <= 2) result = 1;
    else if (d == 0xa && (unsigned int)(c - 0xf) <= 2) result = 1;
    else if (d == 0xb && (unsigned int)(c - 0x12) <= 2) result = 1;
    else if (d == 0xc) {
        // Nested form keeps retail's bnelr/bgtlr epilogue funnelling.
        if ((unsigned int)(c - 0x15) <= 2) result = 1;
    }
    return result;
}


// Bdat row queries; canonical extern "C" decls live in CfObjectEne.hpp /
// CItem.hpp, whose full include closure clashes with this TU.
u32 Bdat_GetRowBase_B41C(void* bdat);   // bdat first row

// Sound-slot play entry (defined in CfSoundMan.cpp); C linkage so the call
// reloc binds to the retail-unmangled name.

// Bdat table handle owning the ctrl-state row range (import from split1).
struct BdatTable;
extern BdatTable* gpBattleCtrlBdatTable;

// ----------------------------------------------------------------------------
// BattleWork_CheckEffectTableReady - scan the shared ctrl-state singleton's entry table starting
// at the bdat table's first-row index for the table's row count, returning
// whether any entry's key (+0x2E) equals id.
// ----------------------------------------------------------------------------
bool BattleWork_CheckEffectTableReady(u32 id) {
    if (cf::CfGameManager::getEffectFlagState() == 0) {
        return false;
    }
    BdatTable* table = gpBattleCtrlBdatTable;
    if (gpBattleCtrlWork == nullptr || table == nullptr) {
        return false;
    }
    s32 row = Bdat_GetRowBase_B41C(table);   // first row of the range
    s32 count = Bdat_GetMaxRow_B1EC(table); // number of rows
    // Re-read the singleton: scan its entry table from 'row' for 'count' rows.
    CtrlWork* work2 = gpBattleCtrlWork;
    s32 endRow = row + count;
    CtrlState* it = &work2->mEntries[row];
    for (; row < endRow; row++) {
        if (id == it->m2E) {
            return true;
        }
        ++it;
    }
    return false;
}

// ----------------------------------------------------------------------------
// BattleWork_ApplyVolume - apply a sound-volume update over the shared ctrl-state
// singleton's entry range (bdat table rows). For every entry whose key (+0x30)
// equals id (or when id == 0, all entries) and whose sound index (+0x2C) is
// valid, play index scaled by the entry's volume (+0x24) times scale. When
// store is set, persist scale and kind into the entry.
// The singleton global is re-read before each access, matching retail.
// ----------------------------------------------------------------------------
extern "C" void BattleWork_ApplyVolume(u32 id, u32 kind, int store, float scale) {
    if (cf::CfGameManager::getEffectFlagState() == 0) {
        return;
    }
    BdatTable* table = gpBattleCtrlBdatTable;
    if (gpBattleCtrlWork == nullptr || table == nullptr) {
        return;
    }
    s32 row = Bdat_GetRowBase_B41C(table);   // first row of the range
    s32 endRow = row + Bdat_GetMaxRow_B1EC(table); // number of rows
    for (; row < endRow; row++) {
        // The singleton global is re-read for every statement (retail never
        // caches it across statements).
        if (id != 0 &&
            gpBattleCtrlWork->mEntries[row].m30 != id) {
            continue;
        }
        if (gpBattleCtrlWork->mEntries[row].m2C != -1) {
            CfSoundMan_SetSlotVolume(
                1, gpBattleCtrlWork->mEntries[row].m2C,
                kind,
                scale * gpBattleCtrlWork->mEntries[row].m1C);
        }
        if (store != 0) {
            gpBattleCtrlWork->mEntries[row].m28 = scale;
            gpBattleCtrlWork->mEntries[row].m32 = kind;
        }
    }
}

// Retail 0x8 thunk: pass r3/r4/f1 through, force r5 (store) = 1, tail-call
// BattleWork_ApplyVolume. Three-param + float pass-through emits just li r5,1; b.
extern "C" void BattleWork_ApplyVolumeStore(u32 a, u32 b, float s){ BattleWork_ApplyVolume(a, b, 1, s); }

extern "C" void func_801AAC78(u8 v) {
    extern const f32 lbl_eu_80667D64; // retail .sdata2 zero literal (0x80667D64)
    CtrlWork* p = gpBattleCtrlWork;
    if (p == 0) return;
    p->m1A = v;
    if (v == 0) return;
    BattleWork_ApplyVolume(0, 0, 0, lbl_eu_80667D64);
}

extern "C" void BattleWork_StoreFlagByte1B(unsigned char v) {
    CtrlWork* p = gpBattleCtrlWork;
    if (p) p->m1B = v;
}

extern "C" void BattleWork_CopyPairToWork(unsigned int* pSrcA, unsigned int* pSrcB) {
    void* p = gpBattleCtrlWork;
    if (!p) return;
    unsigned int *dst = *(unsigned int **)p;
    unsigned int *src1 = pSrcA;
    unsigned int *src2 = pSrcB;
    dst[0] = src1[0];
    dst[1] = src1[1];
    dst[2] = src1[2];
    dst[3] = src2[0];
    dst[4] = src2[1];
    dst[5] = src2[2];
    ((unsigned char *)dst)[0x18] = 1;
}

extern "C" void func_801AAD08() {
    CtrlWork* p = gpBattleCtrlWork;
    if (p) p->m18 = 0;
}
