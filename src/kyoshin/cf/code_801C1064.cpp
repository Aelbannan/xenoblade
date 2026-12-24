// Sound manager object and the functions that call its records by index. A
// source file of its own: the slot and record code has a second literal pool.
#include "kyoshin/cf/CfSoundMan.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/menu/CMenuPause.hpp"
#include "kyoshin/menu/CMenuGameClear.hpp"
#include "kyoshin/menu/CMenuSave.hpp"
#include "kyoshin/CSysWinSave.hpp"

using namespace cf;

CfSoundMan* gSoundManInstance;
f32 gSoundMasterVolume = 1.0f;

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

CfSoundMan::~CfSoundMan() {
    if (gSoundManInstance != 0) {
        u32 i;
        CfSoundRecord* rec = CfSoundMan::getRecords();
        for (i = 0; i < 13; i++) {
            rec->releaseRecord();
            rec++;
        }
        nw4r::snd::SoundSystem::ShutdownSoundSystem();
    }
    gSoundManInstance = 0;
}

void stopSoundMan() {
    if (gSoundManInstance == 0) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords();
    for (u32 i = 0; i < 13; i++) {
        rec[i].releaseRecord();
    }
    nw4r::snd::SoundSystem::ShutdownSoundSystem();
}

// Called every frame.
void CfSoundMan_UpdateAllRecords() {
    CfSoundMan_SweepIdleSlots();
    CfSoundRecord* rec = CfSoundMan::getRecords();
    for (u32 i = 0; i < 13; i++) {
        rec->tickRecordPlayer();
        rec++;
    }
}

void CfSoundMan_BindRecordBuffer(u32 idx, void* data, u32 size, u32 bufSize) {
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    rec->loadRecordBuffer(static_cast<u8*>(data), size, bufSize);
    rec->field_0x1C = idx;
}

void CfSoundMan_CloseRecord(u32 idx) {
    CfSoundRecord* rec = CfSoundMan::getRecords();
    rec[idx].releaseRecord();
}

void CfSoundMan_OpenRecordPlayer(u32 idx, u32 playableCount, void* work, u32 workSize) {
    CfSoundRecord* rec = CfSoundMan::getRecords();
    rec[idx].commitRecordSetup(work, workSize, playableCount);
}

u32 CfSoundMan_IsRecordActive(u32 idx) {
    CfSoundRecord* rec = CfSoundMan::getRecords();
    return rec[idx].mFlag & 1;
}

CfSoundSlot* CfSoundMan_TouchSlotById(u32 id) { return CfSoundMan_FindSlotById(id); }

void CfSoundMan_WriteSlotParam(u32 id, const ml::CVec3* pos) {
    CfSoundSlot* slot = CfSoundMan_FindSlotById(id);
    if (slot != 0) {
        slot->mPos = *pos;
    }
}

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
    CfSoundRecord* rec = CfSoundMan::getRecords() + a;
    if (rec == 0) {
        return 0xFFFF;
    }
    return rec->startRecordSound(b, volume, c);
}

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
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return 0xFFFF;
    }
    return rec->startRecordSound(a, volume, b);
}

// Plays sound `a` of record `idx` at a fixed position; returns the slot id.
u32 CfSoundMan_PlayLinkedParam(u32 idx, u32 a, u32 pos, float f1, float f2) {
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return 0xFFFF;
    }
    return rec->startTableSound(a, reinterpret_cast<const ml::CVec3*>(pos), f1, f2);
}

u32 CfSoundMan_PlayActorParam(u32 idx, u32 a, u32 b, float f1, float f2) {
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return 0xFFFF;
    }
    return rec->playSoundSimple(a, b, f1, f2);
}

void CfSoundMan_SetSlotVolume(s32 idx, u32 a, u32 b, float volume) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return;
    }
    rec->setSoundVolume(a, b, volume);
}

// Stops sound `mode` of a record, or all of them (-1).
void CfSoundMan_StopSlotByMode(s32 idx, s32 mode, u32 fadeFrames) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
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
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return;
    }
    rec->stopSound(a, b);
}

// Stops all sounds of an object.
void CfSoundMan_StopSoundSlots(u32 idx, u32 soundId, s32 stopFlag) {
    if (soundId == 0) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return;
    }
    CfSoundMan_StopSlotsOfSound(soundId, stopFlag);
}

// Pauses or resumes sound `mode` of a record, or all of them (-1).
void CfSoundMan_PauseSlotByMode(u32 idx, s32 mode, bool a, u32 b) {
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return;
    }
    if (mode == -1) {
        rec->pauseRecordVoices(a, b);
    } else {
        rec->pauseRecordSounds(mode, a, b);
    }
}

void CfSoundMan_SetSlotPan(s32 idx, u32 a, float pan) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return;
    }
    rec->setSoundPan(a, pan);
}

void CfSoundMan_WriteSlotGain(s32 idx, u32 a, u32 b) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return;
    }
    rec->applySlotGain(a, b);
}

void setMasterVolume(float f1, float f2) {
    gSoundMasterVolume = f1;
    nw4r::snd::detail::AxManager::GetInstance().SetMasterVolume(
        f1, (int)(1000.0f * f2));
}

float getMasterVolume() {
    nw4r::snd::detail::AxManager& ax =
        nw4r::snd::detail::AxManager::GetInstance();
    return ax.GetMasterVolume();
}

void CfSoundMan_StopAllModes(s32 mode) {
    if (!nw4r::snd::SoundSystem::IsInitializedSoundSystem()) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords();
    for (u32 i = 0; i < 13; i++) {
        rec[i].stopRecordVoices(mode);
    }
    CfSoundMan_ResetAllSlots(mode);
}

void CfSoundMan_StopSlotsByMask(u32 mask, int stopFlag);
void CfSoundMan_StopMaskedSlots(u32 mask, int stopFlag) { CfSoundMan_StopSlotsByMask(mask, stopFlag); }

void CfSoundMan_PauseAllRecords(bool pause, int fade) {
    if (!nw4r::snd::SoundSystem::IsInitializedSoundSystem()) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords();
    for (u32 i = 0; i < 13; i++) {
        rec[i].pauseRecordVoices(pause, fade);
    }
}

// Runs an effect on an aux bus and sends all records to it.
void CfSoundMan_ApplyFxSendAll(int idx, int fxType, float volume) {
    u32 i;
    if (!nw4r::snd::SoundSystem::IsInitializedSoundSystem()) {
        return;
    }
    FxSoundPair* fx = CfSoundMan::getFx();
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
    CfSoundRecord* rec = CfSoundMan::getRecords();
    for (i = 0; i < 13; i++) {
        rec->setRecordFxSend((nw4r::snd::AuxBus)idx, volume);
        rec++;
    }
}

void CfSoundMan_ClearFxEffect(u32 index, u32 frame) {
    if (!nw4r::snd::SoundSystem::IsInitializedSoundSystem()) {
        return;
    }
    FxSoundPair* fx = CfSoundMan::getFx();
    if (fx == nullptr) {
        return;
    }
    fx->clearEffect(index, frame);
}
