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
    rec->mIndex = idx;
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

u32 CfSoundMan_PlayRequest(u32 idx, u32 sound, u32 fadeFrames, float volume) {
    // During an event only the menus play sounds.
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
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return 0xFFFF;
    }
    return rec->startRecordSound(sound, volume, fadeFrames);
}

u32 cf::CfSoundMan::playActorSound(u32 idx, u32 sound, u32 fadeFrames, u32 inEvent, float volume) {
    // Not during an event.
    if (idx == 0 && (s32)sound == 0x1BB && (gmGameFlags & 0x400000) != 0) {
        return 0xFFFF;
    }
    if (gmTestGameFlags(0x40000) && inEvent != 0) {
        if (fadeFrames == 0 && cf::CfGameManager::isSceneActive() != 0) {
            fadeFrames = 0x1E;
        }
    } else {
        if (gmTestGameFlags(0x400000) &&
            cf::CfGameManager::isSceneActive() != 0) {
            // During an event only the menus play sounds.
            if (CSysWinSave::isCreated() == 0 && CMenuSave::isCreated() == 0 &&
                CMenuGameClear::isCreated() == 0 && !CMenuPause::isInitialized()) {
                return 0xFFFF;
            }
        } else if ((gmPauseFlags & 0x1000000) == 0) {
            if ((gmGameFlags & 0x100000) != 0) {
                return 0xFFFF;
            }
            // Follow the screen fade, except for system sounds in the pause menu.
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
    return rec->startRecordSound(sound, volume, fadeFrames);
}

// Plays sound `a` of record `idx` at a fixed position; returns the slot id.
u32 CfSoundMan_PlayLinkedParam(u32 idx, u32 sound, const ml::CVec3* pos, float volume, float range) {
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return 0xFFFF;
    }
    return rec->startTableSound(sound, pos, volume, range);
}

u32 CfSoundMan_PlayActorParam(u32 idx, u32 sound, u32 objectId, float volume, float range) {
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return 0xFFFF;
    }
    return rec->playSoundSimple(sound, objectId, volume, range);
}

void CfSoundMan_SetSlotVolume(s32 idx, u32 slotId, u32 fadeFrames, float volume) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return;
    }
    rec->setSoundVolume(slotId, fadeFrames, volume);
}

// Stops sound `mode` of a record, or all of them (-1).
void CfSoundMan_StopSlotByMode(s32 idx, s32 sound, u32 fadeFrames) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return;
    }
    if (sound == -1) {
        rec->stopRecordVoices(0);
    } else {
        rec->stopRecordSounds(sound, fadeFrames);
    }
}

void CfSoundMan_ApplySlotStop(s32 idx, u32 slotId, u32 fadeFrames) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return;
    }
    rec->stopSound(slotId, fadeFrames);
}

// Stops all sounds of an object.
void CfSoundMan_StopSoundSlots(u32 idx, u32 objectId, s32 fadeFrames) {
    if (objectId == 0) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return;
    }
    CfSoundMan_StopSlotsOfSound(objectId, fadeFrames);
}

// Pauses or resumes sound `mode` of a record, or all of them (-1).
void CfSoundMan_PauseSlotByMode(u32 idx, s32 sound, bool pause, u32 fadeFrames) {
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return;
    }
    if (sound == -1) {
        rec->pauseRecordVoices(pause, fadeFrames);
    } else {
        rec->pauseRecordSounds(sound, pause, fadeFrames);
    }
}

void CfSoundMan_SetSlotPan(s32 idx, u32 slotId, float pan) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return;
    }
    rec->setSoundPan(slotId, pan);
}

void CfSoundMan_WriteSlotGain(s32 idx, u32 slotId, u32 flags) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == 0) {
        return;
    }
    rec->applySlotGain(slotId, flags);
}

void setMasterVolume(float volume, float fadeTime) {
    gSoundMasterVolume = volume;
    nw4r::snd::detail::AxManager::GetInstance().SetMasterVolume(
        volume, (int)(1000.0f * fadeTime));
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
