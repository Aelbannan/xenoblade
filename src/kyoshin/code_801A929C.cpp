// Auto-scaffolded catalog TU for kyoshin/code_801A929C
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CfCamBase.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/code_801A929C.hpp"
#include "kyoshin/code_800A3B24.hpp"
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
CtrlState::CtrlState()
    : m1C(1.0f), m20(0.0f), m28(1.0f), m2C(0xFFFF), m2E(0), m30(0), m32(0) {}

void CtrlState::clearHandle() {
    m2C = 0xFFFF;
}

// ----------------------------------------------------------------------------
// BattleWork_ComputeAim - volume weight and stereo pan of a positioned sound.
// The weight is 1 within innerRadius of the listener, falls linearly to 0 at
// outerRadius and stays 0 beyond it. The pan is the sideways component of the
// target direction: in camera space, or relative to the override pair's heading
// when CtrlWork::setPair is active.
// Retail exports it under a plain C symbol.
// ----------------------------------------------------------------------------
extern "C" void BattleWork_ComputeAim(f32* outPan, f32* outWeight, CScnItemCamera* camera,
                   ml::CVec3* aimPoint, ml::CVec3* targetPos,
                   f32 innerRadius, f32 outerRadius) {
    // Listener: halfway between the camera and the aim point; during an event the
    // override pair's position, or the camera itself.
    bool useOverride = false;
    ml::CVec3 aim;
    bool eventScene = gmGameFlags & 0x40000;
    if (eventScene || CamEvtGetFl46()) {
        CtrlWork* work = CtrlWork::spInstance;
        if (work != NULL && work->mPairValid != 0) {
            useOverride = true;
            aim = work->mPos;
        } else {
            aim = camera->mTransform.mPrevPos;
        }
    } else {
        aim = (camera->mTransform.mPrevPos + *aimPoint) * 0.5f;
    }

    f32 dist = PSVECMag(*targetPos - aim);

    *outWeight = 0.0f;
    if (dist < outerRadius) {
        if (dist < innerRadius) {
            *outWeight = 1.0f;
        } else {
            *outWeight = 1.0f - (dist - innerRadius) / (outerRadius - innerRadius);
        }
    }

    if (useOverride) {
        ml::CVec3 heading = CtrlWork::spInstance->mTarget - CtrlWork::spInstance->mPos;
        f32 headingAngle = ml::math::atan2Rad(heading.x, heading.z);
        ml::CVec3 toTarget = *targetPos - CtrlWork::spInstance->mTarget;
        f32 delta = ml::math::atan2Rad(toTarget.x, toTarget.z) - headingAngle;
        while (ml::pi <= delta) delta -= ml::tau;
        while (delta < -ml::pi) delta += ml::tau;
        *outPan = -ml::math::sin(delta);
    } else {
        ml::CVec3 dir;
        camera->mTransform.mLocalMatInv.mul(dir, *targetPos);
        dir.normalizeSub();
        *outPan = dir.x;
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




#include <nw4r/snd/snd_BasicSound.h>
class CScn;

CScn* CfRes_getScene();

void CtrlState::tick(ml::CVec3* unk4, int farArg) {
    cf::CfCam* cam = cf::CfGameManager::getCameraDataBlock();
    if (cam == NULL) {
        return;
    }
    ml::CVec3 aim = cam->mCamera->mTransform.mPrevPos;

    if (mCaster != 0) {
        cf::CfObject* obj = cf::CfMapObjList::getEntry(mCaster);
        if (obj == NULL) {
            return;
        }
        mPos = *obj->CfObject_getPosTriple();
    }

    // Presentation bit 13 or the camera gate enables the shared-singleton
    // aim override.
    bool eventScene = gmGameFlags & 0x40000;
    if (eventScene || CamEvtGetFl46()) {
        CtrlWork* tgt = CtrlWork::spInstance;
        if (tgt != NULL && tgt->mPairValid != 0) {
            aim = tgt->mPos;
        }
    }

    mPrevPos = mPos;

    if (mFixed != 0) {
        if (mFixed == 2) {
            // Nearest point of the row's PosX/Y/Z_L1..10 polyline, which starts
            // at mPos and ends at the first all-zero point.
            f32 best = 1e+07f;
            BdatHeader* tbl = cf::CfBdat::spCurMapSeListFileData;
            ml::CVec3 prev;
            prev = mPos;
            ml::FixStr<32> col;
            for (int i = 1; i <= 10; i++) {
                ml::CVec3 cur;
                col.format("PosX_L%d", i);
                cur.x = (f32)(s32)getBdatStringColumnValue(tbl, col.c_str(), m30) * 0.01f;
                col.format("PosY_L%d", i);
                cur.y = (f32)(s32)getBdatStringColumnValue(tbl, col.c_str(), m30) * 0.01f;
                col.format("PosZ_L%d", i);
                cur.z = (f32)(s32)getBdatStringColumnValue(tbl, col.c_str(), m30) * 0.01f;
                if (cur.isZero()) {
                    break;
                }
                f32 t;
                ml::CVec3 closest;
                f32 dist = VecMath_ClosestPtSeg(prev, cur, aim, &t, &closest);
                if (dist < best) {
                    best = dist;
                    mPrevPos = closest;
                }
                prev = cur;
            }
        }

        // Out of the radius: stop the sound.
        ml::CVec3 diff = mPrevPos - aim;
        f32 dist = ml::math::sqrt(diff.x * diff.x + diff.z * diff.z);
        if (dist >= mRadius || ml::math::abs(diff.y) >= mRadius) {
            stop(0);
            return;
        }
    }

    // Start the sound if nothing is playing (priority depends on the mode).
    if (m2C == 0xFFFF) {
        m20 = 0.0f;
        m1C = mVolume;
        u32 prio = 0x78;
        if (mFixed != 0) {
            m1C = 0.0f;
            prio = 0;
        }
        u16 h = (u16)cf::CfSoundMan::playActorSound(1, m2E, prio, 0,
                                                    m1C);
        m2C = h;
        cf::CfSoundSlot* slot = CfSoundMan_TouchSlotById(h);
        if (slot != NULL && slot->mHandle.IsAttachedSound()) {
            slot->mHandle.detail_GetAttachedSound()->SetPlayerPriority(0x50);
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
            const ml::CCol4* fade = scene->getFadeColor();
            vol *= 1.0f - fade->a;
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
            CfSoundMan_SetSlotVolume(1, m2C, 0x1e, vol);
            return;
        }
        if ((mSeType & 1) != 0 && farArg == 0) {
            vol *= 0.5f;
        }
        CfSoundMan_SetSlotVolume(1, m2C, 0x1e, vol);
        return;
    }

    // Directed path: recompute the blend toward the scene pose target, then
    // apply the same D80/presentation-bit volume chain.
    BattleWork_ComputeAim(&m20, &m1C, gmScene->findCamera(-1),
                  &gmAimPoint, &mPrevPos,
                  0.5f, 0.5f + mRadius);
    f32 vol = m1C * mVolume;
    CScn* scene = CfRes_getScene();
    if (scene != NULL) {
        const ml::CCol4* fade = scene->getFadeColor();
        vol *= 1.0f - fade->a;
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
    mCursor = 1;
    mPairValid = 0;
    std::mem_fun_ref_t<void, CtrlState> clear = std::mem_fun_ref(&CtrlState::clearHandle);
    std::for_each(mEntries, &mEntries[128], clear);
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

void CtrlWork::fill() {
    BdatHeader* tbl = cf::CfBdat::spCurMapSeListFileData;
    s32 first = Bdat_GetRowBase_B41C(tbl);
    s32 end = first + Bdat_GetMaxRow_B1EC(tbl);
    for (s32 i = first; i < end; i++) {
        ml::CVec3 pos;
        pos.x = (f32)(s32)getBdatStringColumnValue(tbl, "posX", i) * 0.01f;
        pos.y = (f32)(s32)getBdatStringColumnValue(tbl, "posY", i) * 0.01f;
        pos.z = (f32)(s32)getBdatStringColumnValue(tbl, "posZ", i) * 0.01f;
        CtrlState& e = mEntries[i];
        e.mPos = pos;
        BdatValue radius;
        radius.w = getBdatStringColumnValue(tbl, "Radius", i);
        mEntries[i].mRadius = (f32)radius.h;
        mEntries[i].m30 = i;
        BdatValue seId;
        seId.w = getBdatStringColumnValue(tbl, "se_id", i);
        mEntries[i].m2E = seId.h;
        BdatValue fixed;
        fixed.w = getBdatStringColumnValue(tbl, "fixed", i);
        mEntries[i].mFixed = fixed.b;
        BdatValue loop;
        loop.w = getBdatStringColumnValue(tbl, "loop", i);
        mEntries[i].mLoop = loop.b;
        BdatValue volume;
        volume.w = getBdatStringColumnValue(tbl, "volume", i);
        mEntries[i].mVolume = (f32)volume.b * 0.01f;
        BdatValue inOut;
        inOut.w = getBdatStringColumnValue(tbl, "in_out", i);
        mEntries[i].mInOut = inOut.b;
        BdatValue caster;
        caster.w = getBdatStringColumnValue(tbl, "caster", i);
        mEntries[i].mCaster = caster.b;
        BdatValue seType;
        seType.w = getBdatStringColumnValue(tbl, "se_TYPE", i);
        mEntries[i].mSeType = seType.b;
        mEntries[i].m2C = 0xFFFF;
    }
}

// ----------------------------------------------------------------------------
// CtrlWork::tick - decide for each table row whether its sound plays (weather,
// time of day, inside/outside, quest progress, story window) and start, update
// or stop it. Small tables are visited a third per frame.
// ----------------------------------------------------------------------------
void CtrlWork::tick() {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == NULL) {
        return;
    }
    if (!CfSoundMan_IsRecordActive(1)) {
        return;
    }
    BdatHeader* tbl = cf::CfBdat::spCurMapSeListFileData;
    if (tbl == NULL) {
        return;
    }

    int phase = cf::CfGameManager::getCurrentSlotIndex();
    u16 area = cf::CfGameManager::getControllerWordA33C();
    cf::CfGameManager::getControllerWordA37C(); // retail drops the result

    s32 first = Bdat_GetRowBase_B41C(tbl);
    s32 endRow = first + Bdat_GetMaxRow_B1EC(tbl);
    u16 weather = getReloadParam0();
    u16 story = cf::CfGameManager::getQueuedFileEventCount();

    // The rain sounds 1-3 are kept on while the table has sound 0x65 or 0x66.
    bool hasRainSe = checkEffectTableReady(0x65) || checkEffectTableReady(0x66);

    u32 visited = 0;
    bool gate = false;
    if (gmTestGameFlags(0x400000)) {
        gate = true;
        if (gmTestGameFlags(0x40000)) {
            gate = false;
        }
    }
    if (cf::CfGameManager::isSceneActive()) {
        gate = true;
    }
    if (gate != mGate) {
        mGate = gate;
    }

    BdatColEntry* colWeather = CBdat::findColumnEntry(tbl, "weather");
    BdatColEntry* colInOut = CBdat::findColumnEntry(tbl, "in_out");
    BdatColEntry* colTime1 = CBdat::findColumnEntry(tbl, "playtime1");
    BdatColEntry* colTime2 = CBdat::findColumnEntry(tbl, "playtime2");
    BdatColEntry* colTime3 = CBdat::findColumnEntry(tbl, "playtime3");
    BdatColEntry* colQuestId = CBdat::findColumnEntry(tbl, "pos_questID");
    BdatColEntry* colQuestStart = CBdat::findColumnEntry(tbl, "pos_qst_sflg");
    BdatColEntry* colQuestEnd = CBdat::findColumnEntry(tbl, "pos_qst_eflg");
    BdatColEntry* colStart1 = CBdat::findColumnEntry(tbl, "pos_sflg1");
    BdatColEntry* colEnd1 = CBdat::findColumnEntry(tbl, "pos_eflg1");
    BdatColEntry* colStart2 = CBdat::findColumnEntry(tbl, "pos_sflg2");
    BdatColEntry* colEnd2 = CBdat::findColumnEntry(tbl, "pos_eflg2");

    u32 limit;
    if (endRow > 15) {
        limit = endRow;
    } else {
        limit = endRow / 3;
    }

    for (s32 row = first; row < endRow; row++) {
        if (mCursor >= endRow) {
            mCursor = 1;
        }
        int idx = mCursor;
        int seId = mEntries[idx].m2E;

        BdatValue weatherCell;
        weatherCell.w = CBdat::readCell(tbl, "weather", colWeather, idx);
        u32 rowWeather = weatherCell.b;
        bool weatherOk = false;
        if (rowWeather == 0 || rowWeather == weather) {
            weatherOk = true;
        }
        if (1 <= seId && seId <= 3 && !hasRainSe) {
            weatherOk = true;
        }

        bool inside = cf::CfGameManager::getGlobalFlag34();
        BdatValue inOutCell;
        inOutCell.w = CBdat::readCell(tbl, "in_out", colInOut, idx);
        u32 inOut = inOutCell.b;
        bool placeOk = true;
        int fullVolume = 1;
        if (inOut != 0) {
            if (inOut == 1 && !inside) {
                placeOk = false;
            } else if (inOut == 2 && inside) {
                placeOk = false;
            }
            if ((seId == 0x65 || seId == 0x66) && inside) {
                fullVolume = 0;
            }
        }

        bool timeOk = false;
        if (weatherOk && placeOk) {
            u16 times[3];
            BdatValue time1;
            time1.w = CBdat::readCell(tbl, "playtime1", colTime1, idx);
            times[0] = time1.b;
            BdatValue time2;
            time2.w = CBdat::readCell(tbl, "playtime2", colTime2, idx);
            times[1] = time2.b;
            BdatValue time3;
            time3.w = CBdat::readCell(tbl, "playtime3", colTime3, idx);
            times[2] = time3.b;
            for (int i = 0; i < 3; i++) {
                // An empty first column means "always"; the others are optional.
                if (i == 0 || times[i] != 0) {
                    int match;
                    if (times[i] == 0) {
                        match = 1;
                    } else {
                        match = testModePhase(phase, area, times[i]);
                    }
                    timeOk |= match;
                }
            }
        }

        bool play = false;
        if (mDisabled) {
            play = false;
        } else if (timeOk) {
            BdatValue questId;
            questId.w = CBdat::readCell(tbl, "pos_questID", colQuestId, idx);
            BdatValue questStartCell;
            questStartCell.w = CBdat::readCell(tbl, "pos_qst_sflg", colQuestStart, idx);
            u32 questStart = questStartCell.b;
            BdatValue questEndCell;
            questEndCell.w = CBdat::readCell(tbl, "pos_qst_eflg", colQuestEnd, idx);
            u32 questEnd = questEndCell.b;
            bool questOk = true;
            if (questId.h != 0) {
                u32 progress = cf::CfGameManager::getResourceFromTable(questId.h);
                questOk = questStart <= progress && progress <= questEnd;
            }
            if (questOk) {
                BdatValue start1;
                start1.w = CBdat::readCell(tbl, "pos_sflg1", colStart1, idx);
                BdatValue end1;
                end1.w = CBdat::readCell(tbl, "pos_eflg1", colEnd1, idx);
                BdatValue start2;
                start2.w = CBdat::readCell(tbl, "pos_sflg2", colStart2, idx);
                BdatValue end2;
                end2.w = CBdat::readCell(tbl, "pos_eflg2", colEnd2, idx);
                if ((story >= start1.h && story <= end1.h && end1.h != 0) ||
                    (story >= start2.h && story <= end2.h && end2.h != 0)) {
                    play = true;
                }
            }
        }
        if (mGate) {
            if (!mRestrict || 1 > seId || seId > 6) {
                play = false;
            }
        }

        if (play) {
            mEntries[idx].tick(player->CfObject_getPosVector(), fullVolume);
        } else {
            CtrlState& state = mEntries[idx];
            state.stop(60);
        }

        mCursor++;
        if (++visited >= limit) {
            break;
        }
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
    BdatHeader* table = cf::CfBdat::spCurMapSeListFileData;
    if (spInstance == nullptr || table == nullptr) {
        return false;
    }
    s32 row = Bdat_GetRowBase_B41C(table);
    s32 endRow = row + Bdat_GetMaxRow_B1EC(table);
    CtrlState* entries = spInstance->mEntries;
    for (; row < endRow; row++) {
        if (entries[row].m2E == id) {
            return true;
        }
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
    BdatHeader* table = cf::CfBdat::spCurMapSeListFileData;
    if (spInstance == nullptr || table == nullptr) {
        return;
    }
    s32 first = Bdat_GetRowBase_B41C(table);
    s32 endRow = first + Bdat_GetMaxRow_B1EC(table);
    for (s32 row = first; row < endRow; row++) {
        // The singleton global is re-read for every statement (retail never
        // caches it across statements).
        if (id != 0 &&
            (s32)spInstance->mEntries[row].m30 != (s32)id) {
            continue;
        }
        if (spInstance->mEntries[row].isPlaying()) {
            CfSoundMan_SetSlotVolume(
                1, spInstance->mEntries[row].m2C,
                kind,
                scale * spInstance->mEntries[row].mVolume);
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
    CtrlWork* p = spInstance;
    if (p == 0) return;
    p->mDisabled = v;
    if (v == 0) return;
    applyVolume(0, 0, 0, 0.0f);
}

void CtrlWork::setRestrict(u8 v) {
    CtrlWork* p = spInstance;
    if (p) p->mRestrict = v;
}

// Publish the listener position/target override pair and flag it valid.
void CtrlWork::setPair(const ml::CVec3& pos, const ml::CVec3& target) {
    if (spInstance == nullptr) return;
    spInstance->mPos = pos;
    spInstance->mTarget = target;
    spInstance->mPairValid = 1;
}

void CtrlWork::clearPair() {
    CtrlWork* p = spInstance;
    if (p) p->mPairValid = 0;
}
