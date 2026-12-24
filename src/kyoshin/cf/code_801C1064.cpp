// Sound manager object and the record-index entry points that wrap it. Retail
// compiles this apart from the slot/record code in CfSoundMan.cpp: .sdata2 holds
// two literal pools (each with its own 1.0f), and .sbss restarts on an 8-byte
// boundary after gSoundManInstance.
#include "kyoshin/cf/CfSoundMan.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/menu/CMenuPause.hpp"
#include "kyoshin/menu/CMenuGameClear.hpp"
#include "kyoshin/menu/CMenuSave.hpp"
#include "kyoshin/CSysWinSave.hpp"

using namespace cf;

CfSoundMan* gSoundManInstance;
f32 gSoundMasterVolume = 1.0f;

// Sound manager: constructs the two FX slots and the 13 records, publishes
// itself, and initializes the nw4r sound system on first use (output mode
// depends on the console's sound mode).
CfSoundMan::CfSoundMan() : field_0x00(0) {
    gSoundManInstance = this;
    if (!nw4r::snd::SoundSystem::IsInitializedSoundSystem()) {
        gSoundSystemInitFlag = 0;
        nw4r::snd::SoundSystem::InitSoundSystem(4, 3);
        nw4r::snd::detail::AxManager::GetInstance().SetOutputMode(
            CDeviceSC::isSoundModeMono() ? nw4r::snd::OUTPUT_MODE_MONO
                                         : nw4r::snd::OUTPUT_MODE_STEREO);
    }
}

// Shuts every record and the sound system down, then unpublishes itself
// before the records and FX slots are destroyed.
// The shutdown loop repeats stopSoundMan's body (this TU builds with
// -inline noauto); the double beq after the manager compare reuses one CR0
// result (early skip + ?: record-base resolver).
CfSoundMan::~CfSoundMan() {
    if (gSoundManInstance != 0) {
        u32 i;
        CfSoundRecord* rec = gSoundManInstance ? gSoundManInstance->mRecords : 0;
        for (i = 0; i < 13; i++) {
            rec->releaseRecord();
            rec++;
        }
        nw4r::snd::SoundSystem::ShutdownSoundSystem();
    }
    gSoundManInstance = 0;
}

// Shuts down every sound-slot record (13 records, 0x268 stride) via
// CfSoundMan_ReleaseRecord, then shuts down the nw4r sound system itself. The double
// null-check shape (one cmpwi, two beq targets) comes from the early return
// on the manager pointer plus the ?: record-base resolver reusing the same
// CR0 result.
void stopSoundMan() {
    if (gSoundManInstance == 0) {
        return;
    }
    CfSoundRecord* rec = gSoundManInstance ? gSoundManInstance->mRecords : 0;
    for (u32 i = 0; i < 13; i++) {
        (rec + i)->releaseRecord();
    }
    nw4r::snd::SoundSystem::ShutdownSoundSystem();
}

// Per-frame update: sweeps the 64-entry slot table teardown state
// (CfSoundMan_SweepIdleSlots), then advances each of the 13 sound-slot records
// (CfSoundMan_TickRecordPlayer, 0x268-byte stride).
void CfSoundMan_UpdateAllRecords() {
    CfSoundMan_SweepIdleSlots();
    CfSoundRecord* rec = gSoundManInstance ? gSoundManInstance->mRecords : 0;
    for (u32 i = 0; i < 13; i++) {
        rec->tickRecordPlayer();
        rec++;
    }
}

void CfSoundMan_BindRecordBuffer(u32 idx, u32 p1, u32 p2, u32 p3) {
    CfSoundRecord* rec = (gSoundManInstance ? gSoundManInstance->mRecords : 0) + idx;
    rec->loadRecordBuffer((u8*)p1, p2, p3);
    rec->field_0x1C = idx;
}

// Resolve sound slot idx (record array at manager+0x9FC, 0x268-byte stride)
// and delegate to CfSoundMan_ReleaseRecord.
extern "C" void CfSoundMan_CloseRecord(u32 idx) {
    CfSoundRecord* rec = gSoundManInstance ? gSoundManInstance->mRecords : 0;
    (rec + idx)->releaseRecord();
}

void CfSoundMan_OpenRecordPlayer(u32 idx, u32 p1, u32 p2, u32 p3) {
    CfSoundRecord* rec = gSoundManInstance ? gSoundManInstance->mRecords : 0;
    (rec + idx)->commitRecordSetup(p2, p3, p1);
}

u32 CfSoundMan_IsRecordActive(u32 idx) {
    CfSoundRecord* rec = gSoundManInstance ? gSoundManInstance->mRecords : 0;
    return rec[idx].mFlag & 1;
}

extern "C" CfSoundSlot* CfSoundMan_TouchSlotById(u32 id) { return CfSoundMan_FindSlotById(id); }

// Resolve the sound slot for id, then copy the 12-byte parameter block
// into the slot record at +0x08.
extern "C" void CfSoundMan_WriteSlotParam(u32 id, const ml::CVec3* pos) {
    const CfSoundSlotParam* param = (const CfSoundSlotParam*)pos;
    CfSoundSlot* slot = CfSoundMan_FindSlotById(id);
    if (slot != 0) {
        slot->field_0x08 = param->field_0x00;
        slot->field_0x0C = param->field_0x04;
        slot->field_0x10 = param->field_0x08;
    }
}

// Sound-start dispatch gate: while the game is in a cutscene/presentation
// state (gmGameFlags bit 9) with no blocking UI, or in the pause/event
// state (bit 11 without bit 7 of gmPauseFlags), refuses the request and
// returns 0xFFFF. Otherwise resolves the record slot and starts playback via
// CfSoundMan_StartRecordSound, returning its result.
u32 CfSoundMan_PlayRequest(u32 a, u32 b, u32 c, float volume) {
    // While a cutscene is running (gmGameFlags bit 22) with no blocking
    // UI, refuse the request. Any blocking UI falls through to the record
    // lookup, skipping the pause-state check below.
    if ((gmGameFlags & 0x400000) != 0 &&
        cf::CfGameManager::isSceneActive() != 0) {
        if (CSysWinSave::isCreated() == 0 && CMenuSave::isCreated() == 0 &&
            CMenuGameClear::isCreated() == 0 && CMenuPause::isInitialized() == 0) {
            return 0xFFFF;
        }
    } else if ((gmPauseFlags & 0x1000000) == 0 &&
               (gmGameFlags & 0x100000) != 0) {
        return 0xFFFF;
    }
    CfSoundRecord* rec =
        (gSoundManInstance ? gSoundManInstance->mRecords : 0) + a;
    if (rec == 0) {
        return 0xFFFF;
    }
    return rec->startRecordSound(b, volume, c);
}

// Actor-linked sound start (retail playActorSound): gates the request on the
// global event/presentation flags, optionally overrides the fade-frame count
// during presentations, scales the volume by the scene's remaining display
// time, and delegates to CfSoundMan_StartRecordSound on the requested record.
u32 cf::CfSoundMan::playActorSound(u32 idx, u32 a, u32 b, u32 c, float volume) {
    // HUD/menu jingle on record 0 is blocked while event bit 22 is latched.
    if (idx == 0 && (s32)a == 0x1BB && (gmGameFlags & 0x400000) != 0) {
        return 0xFFFF;
    }
    if (gmTestGameFlags(0x40000) && c != 0) {
        // Presentation mode: force a 30-frame fade when the caller left the
        // fade count free and the game manager allows sound.
        if (b == 0 && cf::CfGameManager::isSceneActive() != 0) {
            b = 0x1E;
        }
    } else {
        if (gmTestGameFlags(0x400000) &&
            cf::CfGameManager::isSceneActive() != 0) {
            // During an event, any active UI layer (movie wipe, talk window,
            // staff roll, pause menu) cancels the request.
            if (CSysWinSave::isCreated() == 0 && CMenuSave::isCreated() == 0 &&
                CMenuGameClear::isCreated() == 0 && !CMenuPause::isInitialized()) {
                return 0xFFFF;
            }
        } else if ((gmPauseFlags & 0x1000000) == 0) {
            if ((gmGameFlags & 0x100000) != 0) {
                return 0xFFFF;
            }
            // Scale the volume by the scene's remaining display time unless
            // the pause overlay covers record 0.
            int covered = 0;
            if (CMenuPause::isActive() != 0 && idx == 0) {
                covered = 1;
            }
            if (covered == 0) {
                CScn* scn = CfRes_getScene();
                if (scn != NULL) {
                    ml::CCol4* fade = scn->getFadeColor();
                    volume = volume * (1.0f - fade->a);
                }
            }
        }
    }
    CfSoundRecord* rec =
        (gSoundManInstance ? gSoundManInstance->mRecords : 0) + idx;
    if (rec == 0) {
        return 0xFFFF;
    }
    return rec->startRecordSound(a, volume, b);
}

// Slot-resolver wrappers (see CfSoundMan_CloseRecord): resolve manager->mRecords[idx]
// (0x268-byte stride) with a null guard, then delegate. The trailing a/b
// params are part of the retail signature - forwarded to the callee - and
// keep r4/r5 live so the record base allocates into r6 (byte-identity key).
// The two floats pass through untouched to CfSoundMan_StartTableSound (retail never
// touches f1/f2 in the tail call).
u32 CfSoundMan_PlayLinkedParam(u32 idx, u32 a, u32 b, float f1, float f2) {
    CfSoundRecord* rec =
        (gSoundManInstance ? gSoundManInstance->mRecords : 0) + idx;
    if (rec == 0) {
        return 0xFFFF;
    }
    return rec->startTableSound(a, (CfSoundSlotParam*)b, f1, f2);
}

extern "C" u32 CfSoundMan_PlayActorParam(u32 idx, u32 a, u32 b, float f1, float f2) {
    CfSoundRecord* rec =
        (gSoundManInstance ? gSoundManInstance->mRecords : 0) + idx;
    if (rec == 0) {
        return 0xFFFF;
    }
    return rec->playSoundSimple(a, b, f1, f2);
}

void CfSoundMan_SetSlotVolume(s32 idx, u32 a, u32 b, float volume) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec =
        (gSoundManInstance ? gSoundManInstance->mRecords : 0) + idx;
    if (rec == 0) {
        return;
    }
    rec->setSoundVolume(a, b, volume);
}

// Slot-resolver dispatcher: validates the slot, then routes to
// CfSoundMan_StopRecordVoices (mode == -1, with a zeroed second arg) or CfSoundMan_StopRecordSounds
// (mode + fadeFrames passed through). Both tail calls; fadeFrames rides in
// r5 so the record-base temp must allocate to r6 (retail byte identity).
void CfSoundMan_StopSlotByMode(s32 idx, s32 mode, u32 fadeFrames) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec =
        (gSoundManInstance ? gSoundManInstance->mRecords : 0) + idx;
    if (rec == 0) {
        return;
    }
    if (mode == -1) {
        rec->stopRecordVoices(0);
    } else {
        rec->stopRecordSounds(mode, fadeFrames);
    }
}

void CfSoundMan_ApplySlotStop(s32 idx, u32 a, u32 b) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec =
        (gSoundManInstance ? gSoundManInstance->mRecords : 0) + idx;
    if (rec == 0) {
        return;
    }
    rec->stopSound(a, b);
}

// Slot-resolver + stop dispatcher: validates the record slot exists, then
// forwards (soundId, stopFlag) to the 64-entry table sweeper (tail call).
void CfSoundMan_StopSoundSlots(u32 idx, u32 soundId, s32 stopFlag) {
    if (soundId == 0) {
        return;
    }
    CfSoundRecord* rec =
        (gSoundManInstance ? gSoundManInstance->mRecords : 0) + idx;
    if (rec == 0) {
        return;
    }
    CfSoundMan_StopSlotsOfSound(soundId, stopFlag);
}

// Slot-resolver dispatcher: validates the slot, then routes to
// CfSoundMan_PauseRecordVoices (mode == -1, three args) or CfSoundMan_PauseRecordSounds (slot only).
void CfSoundMan_PauseSlotByMode(u32 idx, s32 mode, bool a, u32 b) {
    CfSoundRecord* rec =
        (gSoundManInstance ? gSoundManInstance->mRecords : 0) + idx;
    if (rec == 0) {
        return;
    }
    if (mode == -1) {
        rec->pauseRecordVoices(a, b);
    } else {
        rec->pauseRecordSounds(mode, a, b);
    }
}

// Same as CfSoundMan_PlayLinkedParam but one pass-through param (retail base in r5) and a
// pass-through float (f1 rides through untouched to CfSoundMan_SetSoundPan).
void CfSoundMan_SetSlotPan(s32 idx, u32 a, float pan) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec =
        (gSoundManInstance ? gSoundManInstance->mRecords : 0) + idx;
    if (rec == 0) {
        return;
    }
    rec->setSoundPan(a, pan);
}

void CfSoundMan_WriteSlotGain(s32 idx, u32 a, u32 b) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec =
        (gSoundManInstance ? gSoundManInstance->mRecords : 0) + idx;
    if (rec == 0) {
        return;
    }
    rec->applySlotGain(a, b);
}

// Records the requested master volume in the global backing store, then
// applies it to the nw4r AxManager with the frame count scaled by the ramp
// multiplier.
void setMasterVolume(float f1, float f2) {
    gSoundMasterVolume = f1;
    nw4r::snd::detail::AxManager::GetInstance().SetMasterVolume(
        f1, (int)(1000.0f * f2));
}

// Returns the current master volume from the nw4r AxManager. The inline
// MoveValue::GetValue interpolates between the origin and target volumes
// while the ramp is in flight (mCounter < mFrame); once finished it returns
// the target directly (retail inlines the whole ramp evaluation).
float getMasterVolume() {
    nw4r::snd::detail::AxManager& ax =
        nw4r::snd::detail::AxManager::GetInstance();
    return ax.GetMasterVolume();
}

// Stops every sound slot (mode) when the sound system is initialized:
// sweeps the 13 records, then resets the whole 64-entry slot table.
void CfSoundMan_StopAllModes(s32 mode) {
    if (!nw4r::snd::SoundSystem::IsInitializedSoundSystem()) {
        return;
    }
    CfSoundRecord* rec = gSoundManInstance ? gSoundManInstance->mRecords : 0;
    for (u32 i = 0; i < 13; i++) {
        (rec + i)->stopRecordVoices(mode);
    }
    CfSoundMan_ResetAllSlots(mode);
}

void CfSoundMan_StopSlotsByMask(u32 mask, int stopFlag);
void CfSoundMan_StopMaskedSlots(u32 mask, int stopFlag) { CfSoundMan_StopSlotsByMask(mask, stopFlag); }

// Pauses/resumes all 13 sound-slot records when the sound system is
// initialized, delegating each to CfSoundMan_PauseRecordVoices (record stride 0x268).
void CfSoundMan_PauseAllRecords(bool pause, int fade) {
    if (!nw4r::snd::SoundSystem::IsInitializedSoundSystem()) {
        return;
    }
    CfSoundRecord* rec = gSoundManInstance ? gSoundManInstance->mRecords : 0;
    for (u32 i = 0; i < 13; i++) {
        (rec + i)->pauseRecordVoices(pause, fade);
    }
}

// Applies an FX effect to manager FX-slot `idx` and sweeps all 13 records
// with the new FX-send volume. The work buffer comes from
// KyoshinHeap::getFxBuffer; the whole op is guarded on the sound system being
// initialized (checked twice, around the effect application) and the
// FX-slot array being present.
void CfSoundMan_ApplyFxSendAll(int idx, int fxType, float volume) {
    u32 i;
    if (!nw4r::snd::SoundSystem::IsInitializedSoundSystem()) {
        return;
    }
    FxSoundPair* fx = gSoundManInstance ? &gSoundManInstance->mFx : nullptr;
    if (fx == nullptr) {
        return;
    }
    void* buffer = KyoshinHeap::getFxBuffer(idx);
    if (!fx->applyEffect(idx, fxType, buffer, 0x20000)) {
        return;
    }
    if (!nw4r::snd::SoundSystem::IsInitializedSoundSystem()) {
        return;
    }
    CfSoundRecord* rec;
    if (gSoundManInstance != 0) {
        rec = gSoundManInstance->mRecords;
    } else {
        rec = 0;
    }
    i = 0;
    for (;;) {
        (rec + i)->setRecordFxSend((nw4r::snd::AuxBus)idx, volume);
        i++;
        if (i >= 13) break;
    }
}

// Clears the FX effect on manager FX-slot `index` with the given fade frame
// count, guarded on the sound system being initialized
// and the FX-slot array being present.
void CfSoundMan_ClearFxEffect(u32 index, u32 frame) {
    if (!nw4r::snd::SoundSystem::IsInitializedSoundSystem()) {
        return;
    }
    FxSoundPair* fx = gSoundManInstance ? &gSoundManInstance->mFx : nullptr;
    if (fx == nullptr) {
        return;
    }
    fx->clearEffect(index, frame);
}
