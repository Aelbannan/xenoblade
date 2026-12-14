// Auto-scaffolded catalog TU for kyoshin/code_801A929C
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/code_801A929C.hpp"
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

// Shared ctrl-state singleton pointer (retail .sbss).
CtrlWork* CtrlWork::spInstance;

// Camera/scene gate query declared by the owning CfCamEvent_1.hpp.


// name-guess: CtrlState::clearHandle. Applied to every entry through a
// pointer to member by CtrlWork::reset.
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
        CtrlWork* pTarget = CtrlWork::spInstance;
        if (pTarget != 0 && pTarget->mPairValid != 0) {
            useTargetObj = 1;
            aim = pTarget->mPos;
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
            CtrlWork* t = CtrlWork::spInstance;
            ml::CVec3 v1 = t->mTarget - t->mPos;
            angSelf = 0.024543693f * nw4r::math::Atan2FIdx(v1.x, v1.z);
        }
        float delta;
        {
            CtrlWork* t = CtrlWork::spInstance;
            ml::CVec3 v2 = *targetPos - t->mTarget;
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
// CtrlState::tick - per-frame update of one ctrl-sound state object.
// Picks the listener aim point (game-manager position, overridden by the
// shared ctrl-state singleton when presentation bit 13 / camera gate allow),
// optionally syncs the entry position from a map object, then either scans
// bdat rows for the nearest matching position (mode 2), stops the entry sound
// when close enough, or (re)starts it and applies distance/flag volume.
// ----------------------------------------------------------------------------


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


#include <nw4r/snd/snd_BasicSound.h>
// Sound-slot record returned by CfSoundMan_TouchSlotById (+0x00 active sound object).
struct SndSlotRef {
    nw4r::snd::detail::BasicSound* mSound;
};

union SndConv {
    u32 w[2];
    f64 d;
};

class CScn;

CScn* CfRes_getScene();
float VecMath_ClosestPtSeg(const ml::CVec3& a, const ml::CVec3& b,
                               const ml::CVec3& c, float* outT, ml::CVec3* out);
SndSlotRef* CfSoundMan_TouchSlotById(u16 handle);

void CtrlState::tick(ml::CVec3* unk4, int farArg) {
    GmRoot* root = (GmRoot*)cf::CfGameManager::getCameraDataBlock();
    if (root == NULL) {
        return;
    }
    ml::CVec3 aim = root->field_C->mPos;

    if (mCaster != 0) {
        MapProxy* obj = (MapProxy*)cf::CfMapObjList::getEntry(mCaster);
        if (obj == NULL) {
            return;
        }
        mPos = *obj->unkB0();
    }

    // Presentation bit 13 or the camera gate enables the shared-singleton
    // aim override.
    if ((gmGameFlags & 0x40000) != 0 || CamEvtGetFl46() != 0) {
        CtrlWork* tgt = CtrlWork::spInstance;
        if (tgt != NULL && tgt->mPairValid != 0) {
            aim = tgt->mPos;
        }
    }

    mPrevPos = mPos;

    if (mFixed != 0) {
        if (mFixed == 2) {
            // Nearest-position scan: rows m30 of the shared bdat table,
            // columns built from the name blob + index suffix (signed words
            // converted with a 32-bit sign reinterpretation).
            BdatFileData* tbl = cf::CfBdat::spCurMapSeListFileData;
            f32 best = 1e+07f;
            f32 scale = 0.01f;
            f32 thr = ml::epsilon;
            ml::CVec3 prev = mPos;
            char colStorage[sizeof(ml::FixStr<32>)];
            ml::FixStr<32>& col = *reinterpret_cast<ml::FixStr<32>*>(colStorage);
            SndConv conv;
            for (s32 i = 1; i <= 10; i++) {
                ml::CVec3 cur;
                col.format("PosX_L%d", (char)i);
                conv.w[1] = getBdatStringColumnValue(tbl, colStorage, m30) ^ 0x8000;
                cur.x = (f32)(s32)(conv.w[1] ^ 0x80000000) * scale;

                col.format("PosY_L%d", (char)i);
                conv.w[1] = getBdatStringColumnValue(tbl, colStorage, m30) ^ 0x8000;
                cur.y = (f32)(s32)(conv.w[1] ^ 0x80000000) * scale;

                col.format("PosZ_L%d", (char)i);
                conv.w[1] = getBdatStringColumnValue(tbl, colStorage, m30);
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
                        mPrevPos = closest;
                    }
                }
                prev = cur;
            }
        }

        // Distance gate against the updated position.
        ml::CVec3 diff = mPrevPos - aim;
        f32 lenSq = diff.x * diff.x + diff.z * diff.z;
        f32 dist = nw4r::math::FSqrt(lenSq);
        // Close enough (or y-delta small): stop the entry sound and clear it.
        if (dist >= mRadius || (f32)__fabs((f64)diff.y) < mRadius) {
            if (m2C != 0xFFFF) {
                CfSoundMan_ApplySlotStop(1, m2C, 0);
            }
            m2C = 0xFFFF;
            return;
        }
    }

    // Start the sound if nothing is playing (priority depends on the mode).
    if (m2C == 0xFFFF) {
        m20 = 1.0f;
        m1C = mVolume;
        u32 prio = 0x78;
        if (mFixed != 0) {
            m1C = 1.0f;
            prio = 0;
        }
        u16 h = (u16)cf::CfSoundMan::playActorSound(1, m2E, prio, 0,
                                                    m1C);
        m2C = h;
        SndSlotRef* slot = (SndSlotRef*)CfSoundMan_TouchSlotById((u16)h);
        if (slot != NULL && slot->mSound != NULL) {
            slot->mSound->SetPlayerPriority(0x50);
        }
    }

    if (m2C == 0xFFFF) {
        return;
    }

    if (mFixed == 0) {
        // Looping path: plain distance-attenuated volume updates.
        f32 vol = mVolume;
        CScn* scene = CfRes_getScene();
        if (scene != NULL) {
            vol *= 1.0f - scene->getFadeColor()->a;
        }
        if ((gmGameFlags & 0x40000) != 0) {
            if (m32 != 0) {
                m32--;
                return;
            }
            vol *= m28;
        } else {
            m28 = 1.0f;
            m32 = 0;
        }
        if (mInOut != 0) {
            if (farArg == 0) {
                vol *= 0.5f;
            }
        } else {
            if ((mSeType & 1) != 0 && farArg == 0) {
                vol *= 0.5f;
            }
        }
        CfSoundMan_SetSlotVolume(1, m2C, 0x1e, vol);
        return;
    }

    // Directed path: recompute the blend toward the scene pose target, then
    // apply the same D80/presentation-bit volume chain.
    DirSrc* pose = (DirSrc*)gmScene->findCamera(-1);
    BattleWork_ComputeAim((ml::CVec3*)&m20, &m1C, pose,
                  &gmAimPoint, &mPrevPos,
                  0.5f, 0.5f + mRadius);
    f32 vol = m1C * mVolume;
    CScn* scene = CfRes_getScene();
    if (scene != NULL) {
        vol *= 1.0f - scene->getFadeColor()->a;
    }
    if ((gmGameFlags & 0x40000) != 0) {
        if (m32 != 0) {
            m32--;
        }
        vol *= m28;
    } else {
        m28 = 1.0f;
        m32 = 0;
    }
    if (m32 == 0) {
        CfSoundMan_SetSlotVolume(1, m2C, 0, vol);
    }
    CfSoundMan_SetSlotPan(1, m2C, m20);
}

// ----------------------------------------------------------------------------
// CtrlWork::CtrlWork - set the listener override (pos (0,1,0), target zero),
// clear the flags, default-construct the 128 entries, reset them and publish
// the object as the singleton.
// ----------------------------------------------------------------------------
CtrlWork::CtrlWork()
    : mPos(0.0f, 1.0f, 0.0f), mTarget(0.0f, 0.0f, 0.0f), mPairValid(0), mGate(0),
      mDisabled(0), mRestrict(0), mCursor(1) {
    reset();
    spInstance = this;
}

CtrlWork::~CtrlWork() {
    spInstance = NULL;
}

// ----------------------------------------------------------------------------
// CtrlWork::reset - stop every entry handle and rewind the cursor.
// ----------------------------------------------------------------------------
void CtrlWork::reset() {
    mCursor = 1;
    mPairValid = 0;
    std::mem_fun_ref_t<void, CtrlState> clear = std::mem_fun_ref(&CtrlState::clearHandle);
    std::for_each(mEntries, &mEntries[128], clear);
}

// ----------------------------------------------------------------------------
// CtrlWork::fill - fill the ctrl-state work entries from the shared bdat table:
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


void CtrlWork::fill() {
    BdatFileData* tbl = cf::CfBdat::spCurMapSeListFileData;
    s32 i = Bdat_GetRowBase_B41C(tbl);   // first row of the range
    s32 end = i + Bdat_GetMaxRow_B1EC(tbl);

    for (; i < end; i++) {
        CtrlState& e = mEntries[i];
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
// CtrlWork::tick - per-frame ctrl-state update driver.
// Walks the shared bdat table rows, refreshing each ctrl-state entry: reads
// named columns (rodata name blob), gates on play conditions (time window,
// resource counts, far/near flags, presentation bits), then either starts /
// updates the entry sound through CtrlState::tick or stops it.
// ----------------------------------------------------------------------------




// Shared bdat column reader taking a pre-resolved column handle (defining
// TU: ocBdat.cpp).
extern "C" u32 Bdat_ReadCell_B434(void* table, const char* col, u32 colHandle,
                              s32 row);

void CtrlWork::tick() {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == NULL) {
        return;
    }
    if (CfSoundMan_IsRecordActive(1) == 0) {
        return;
    }
    BdatFileData* tbl = cf::CfBdat::spCurMapSeListFileData;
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
        CtrlWork* work = spInstance;
        BdatFileData* table = cf::CfBdat::spCurMapSeListFileData;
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
        CtrlWork* work = spInstance;
        BdatFileData* table = cf::CfBdat::spCurMapSeListFileData;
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
    if ((u8)gate14 != mGate) {
        mGate = gate14;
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
        if (mCursor >= endRow) {
            mCursor = 1;
        }
        s16 idx = mCursor;
        CtrlState* entry = &mEntries[idx];
        u16 sid = entry->m2E;

        // Gate column + clock/phase checks decide whether the entry plays.
        ColVal t5f;
        t5f.v = Bdat_ReadCell_B434(tbl, "weather", colH[11], idx);
        int gate = 0;
        if (t5f.b[0] == 0 || (u32)t5f.b[0] == (u32)secs) {
            gate = 1;
        }
        if (1 <= sid && sid <= 3 && keyFlag == 0) {
            gate = 1;
        }

        u8 farGate = cf::CfGameManager::getGlobalFlag34();
        ColVal t49;
        t49.v = Bdat_ReadCell_B434(tbl, "in_out", colH[10], idx);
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
            t67.v = Bdat_ReadCell_B434(tbl, "playtime1", colH[9], idx);
            modes[0] = t67.b[0];
            t71.v = Bdat_ReadCell_B434(tbl, "playtime2", colH[8], idx);
            modes[1] = t71.b[0];
            t7b.v = Bdat_ReadCell_B434(tbl, "playtime3", colH[7], idx);
            modes[2] = t7b.b[0];
            // When a later slot is zero it is skipped and the previous
            // selector result stays live (retail reuses the register).
            int v = 0;
            for (int i = 0; i < 3; i++) {
                if (i == 0 || modes[i] != 0) {
                    if (modes[i] == 0) {
                        v = 1;
                    } else {
                        v = testModePhase(phase, area, modes[i]);
                    }
                }
                gate |= (v != 0);
            }
        }

        int doPlay = 0;
        if (mDisabled != 0) {
            doPlay = 0;
        } else if (gate != 0) {
            ColVal t85;
            ColVal t91;
            ColVal t9e;
            t85.v = Bdat_ReadCell_B434(tbl, "pos_questID", colH[6], idx);
            u16 resId = t85.h[0];
            t91.v = Bdat_ReadCell_B434(tbl, "pos_qst_sflg", colH[5], idx);
            u8 loCnt = t91.b[0];
            t9e.v = Bdat_ReadCell_B434(tbl, "pos_qst_eflg", colH[4], idx);
            u8 hiCnt = t9e.b[0];
            int rangeOk = 1;
            if (resId != 0) {
                u32 resCount = cf::CfGameManager::getResourceFromTable(resId);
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
                tab.v = Bdat_ReadCell_B434(tbl, "pos_sflg1", colH[3], idx);
                u16 loA = tab.h[0];
                tbb.v = Bdat_ReadCell_B434(tbl, "pos_eflg1", colH[2], idx);
                u16 hiB = tbb.h[0];
                tbf.v = Bdat_ReadCell_B434(tbl, "pos_sflg2", colH[1], idx);
                u16 loC = tbf.h[0];
                tc92.v = Bdat_ReadCell_B434(tbl, "pos_eflg2", colH[0], idx);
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
        if (mGate != 0) {
            if (mRestrict == 0 || sid < 1 || sid > 6) {
                doPlay = 0;
            }
        }

        if (doPlay != 0) {
            entry->tick(player->CfObject_getPosVector(), prio);
        } else {
            // Not playing this frame: fade out and clear any active handle.
            if (entry->m2C != 0xFFFF) {
                CfSoundMan_ApplySlotStop(1, entry->m2C, 0x3c);
            }
            entry->m2C = 0xFFFF;
        }

        mCursor = mCursor + 1;
        iter++;
        if (iter >= limit) {
            break;
        }
        row++;
    }
}

int CtrlWork::testModePhase(int phase, int area, int mode) {
    // Else-if chain over the mode: retail presets r3=0, exits immediately on
    // a match, and funnels the last test through the shared epilogue.
    int result = 0;
    if (mode == 1 && phase == 1) result = 1;
    else if (mode == 2 && phase == 2) result = 1;
    else if (mode == 3 && phase == 3) result = 1;
    else if (mode == 4 && phase == 4) result = 1;
    else if (mode == 5 && (unsigned int)area <= 2) result = 1;
    else if (mode == 6 && (unsigned int)(area - 3) <= 2) result = 1;
    else if (mode == 7 && (unsigned int)(area - 6) <= 2) result = 1;
    else if (mode == 8 && (unsigned int)(area - 9) <= 2) result = 1;
    else if (mode == 9 && (unsigned int)(area - 0xc) <= 2) result = 1;
    else if (mode == 0xa && (unsigned int)(area - 0xf) <= 2) result = 1;
    else if (mode == 0xb && (unsigned int)(area - 0x12) <= 2) result = 1;
    else if (mode == 0xc) {
        // Nested form keeps retail's bnelr/bgtlr epilogue funnelling.
        if ((unsigned int)(area - 0x15) <= 2) result = 1;
    }
    return result;
}


// Bdat row queries; canonical extern "C" decls live in CfObjectEne.hpp /
// CItem.hpp, whose full include closure clashes with this TU.
u32 Bdat_GetRowBase_B41C(void* bdat);   // bdat first row

// Sound-slot play entry (defined in CfSoundMan.cpp); C linkage so the call
// reloc binds to the retail-unmangled name.


// ----------------------------------------------------------------------------
// CtrlWork::checkEffectTableReady - scan the shared ctrl-state singleton's entry table starting
// at the bdat table's first-row index for the table's row count, returning
// whether any entry's key (+0x2E) equals id.
// ----------------------------------------------------------------------------
bool CtrlWork::checkEffectTableReady(u32 id) {
    if (cf::CfGameManager::getEffectFlagState() == 0) {
        return false;
    }
    BdatFileData* table = cf::CfBdat::spCurMapSeListFileData;
    if (spInstance == nullptr || table == nullptr) {
        return false;
    }
    s32 row = Bdat_GetRowBase_B41C(table);   // first row of the range
    s32 count = Bdat_GetMaxRow_B1EC(table); // number of rows
    // Re-read the singleton: scan its entry table from 'row' for 'count' rows.
    CtrlWork* work2 = spInstance;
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
// CtrlWork::applyVolume - apply a sound-volume update over the shared ctrl-state
// singleton's entry range (bdat table rows). For every entry whose key (+0x30)
// equals id (or when id == 0, all entries) and whose sound index (+0x2C) is
// valid, play index scaled by the entry's volume (+0x24) times scale. When
// store is set, persist scale and kind into the entry.
// The singleton global is re-read before each access, matching retail.
// ----------------------------------------------------------------------------
void CtrlWork::applyVolume(u32 id, u32 kind, int store, float scale) {
    if (cf::CfGameManager::getEffectFlagState() == 0) {
        return;
    }
    BdatFileData* table = cf::CfBdat::spCurMapSeListFileData;
    if (spInstance == nullptr || table == nullptr) {
        return;
    }
    s32 row = Bdat_GetRowBase_B41C(table);   // first row of the range
    s32 endRow = row + Bdat_GetMaxRow_B1EC(table); // number of rows
    for (; row < endRow; row++) {
        // The singleton global is re-read for every statement (retail never
        // caches it across statements).
        if (id != 0 &&
            spInstance->mEntries[row].m30 != id) {
            continue;
        }
        if (spInstance->mEntries[row].m2C != 0xFFFF) {
            CfSoundMan_SetSlotVolume(
                1, spInstance->mEntries[row].m2C,
                kind,
                scale * spInstance->mEntries[row].m1C);
        }
        if (store != 0) {
            spInstance->mEntries[row].m28 = scale;
            spInstance->mEntries[row].m32 = kind;
        }
    }
}

// Retail 0x8 thunk: pass r3/r4/f1 through, force store = 1 and tail-call
// applyVolume.
void CtrlWork::applyVolumeStore(u32 id, u32 kind, float scale) {
    applyVolume(id, kind, 1, scale);
}

void CtrlWork::setDisabled(u8 v) {
    // Retail .sdata2 zero literal (0x80667D64). The TU's literal pool order
    // (1.0, 0.0, 0.5, ...) is not reproduced yet, so a plain 0.0f lands in a
    // different slot.
    extern const f32 lbl_eu_80667D64;
    CtrlWork* p = spInstance;
    if (p == 0) return;
    p->mDisabled = v;
    if (v == 0) return;
    applyVolume(0, 0, 0, lbl_eu_80667D64);
}

void CtrlWork::setRestrict(u8 v) {
    CtrlWork* p = spInstance;
    if (p) p->mRestrict = v;
}

// Publish the listener position/target override pair and flag it valid.
void CtrlWork::setPair(ml::CVec3* pos, ml::CVec3* target) {
    if (spInstance == nullptr) return;
    spInstance->mPos = *pos;
    spInstance->mTarget = *target;
    spInstance->mPairValid = 1;
}

void CtrlWork::clearPair() {
    CtrlWork* p = spInstance;
    if (p) p->mPairValid = 0;
}
