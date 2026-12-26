// Sound manager object and the functions that call its records by index. A file of its own: the slot and record code
// has a second string pool.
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
#include "kyoshin/cf/CfRes.hpp"

using namespace cf;

CfSoundMan* gSoundManInstance;
f32 gSoundMasterVolume = 1.0f;

CfSoundMan::CfSoundMan() : field_0x00(0) {
    gSoundManInstance = this;
    if (!nw4r::snd::SoundSystem::IsInitializedSoundSystem()) {
        gSoundIsPositionalOff = 0;
        nw4r::snd::SoundSystem::InitSoundSystem(4, 3);
        nw4r::snd::detail::AxManager::GetInstance().SetOutputMode(
            CDeviceSC::isSoundModeMono() ? nw4r::snd::OUTPUT_MODE_MONO
                                         : nw4r::snd::OUTPUT_MODE_STEREO);
    }
}

CfSoundMan::~CfSoundMan() {
    if (gSoundManInstance != nullptr) {
        u32 i;
        CfSoundRecord* rec = CfSoundMan::getRecords();
        for (i = 0; i < RECORD_COUNT; i++) {
            rec->releaseRecord();
            rec++;
        }
        nw4r::snd::SoundSystem::ShutdownSoundSystem();
    }
    gSoundManInstance = nullptr;
}

void cf::CfSoundMan::destroy() {
    if (gSoundManInstance == nullptr) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords();
    for (u32 i = 0; i < RECORD_COUNT; i++) {
        rec[i].releaseRecord();
    }
    nw4r::snd::SoundSystem::ShutdownSoundSystem();
}

// Called every frame.
void cf::CfSoundMan::updateAllRecords() {
    sweepIdleSlots();
    CfSoundRecord* rec = CfSoundMan::getRecords();
    for (u32 i = 0; i < RECORD_COUNT; i++) {
        rec->tickRecordPlayer();
        rec++;
    }
}

void cf::CfSoundMan::bindRecordBuffer(u32 idx, void* data, u32 size, u32 bufSize) {
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    rec->loadRecordBuffer(static_cast<u8*>(data), size, bufSize);
    rec->mIndex = idx;
}

void cf::CfSoundMan::closeRecord(u32 idx) {
    CfSoundRecord* rec = CfSoundMan::getRecords();
    rec[idx].releaseRecord();
}

void cf::CfSoundMan::openRecordPlayer(u32 idx, u32 playableCount, void* work, u32 workSize) {
    CfSoundRecord* rec = CfSoundMan::getRecords();
    rec[idx].commitRecordSetup(work, workSize, playableCount);
}

bool cf::CfSoundMan::isRecordActive(u32 idx) {
    CfSoundRecord* rec = CfSoundMan::getRecords();
    return rec[idx].mFlag & CfSoundRecord::FLAG_READY;
}

CfSoundSlot* cf::CfSoundMan::getSlotById(u32 id) { return findSlotById(id); }

void cf::CfSoundMan::setSlotPosition(u32 id, const ml::CVec3* pos) {
    CfSoundSlot* slot = findSlotById(id);
    if (slot != nullptr) {
        slot->mPos = *pos;
    }
}

u32 cf::CfSoundMan::playSystemSound(u32 idx, u32 sound, u32 fadeFrames, float volume) {
    // During an event only the menus play sounds.
    if ((gmGameFlags & GAME_FLAG_EVENT) != 0 &&
        cf::CfGameManager::isFadeOutDone()) {
        if (!CSysWinSave::isCreated() && !CMenuSave::isCreated() &&
            !CMenuGameClear::isCreated() && !CMenuPause::isInitialized()) {
            return 0xFFFF;
        }
    } else if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) == 0 &&
               (gmGameFlags & GAME_FLAG_RESTORE_SAVE) != 0) {
        return 0xFFFF;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == nullptr) {
        return 0xFFFF;
    }
    return rec->startRecordSound(sound, volume, fadeFrames);
}

u32 cf::CfSoundMan::playSound(u32 idx, u32 sound, u32 fadeFrames, u32 inEvent, float volume) {
    // This one never sounds during an event.
    if (idx == RECORD_COMMON && (s32)sound == 0x1BB && (gmGameFlags & GAME_FLAG_EVENT) != 0) {
        return 0xFFFF;
    }
    if (gmTestGameFlags(GAME_FLAG_EVENT_STARTED) && inEvent != 0) {
        if (fadeFrames == 0 && cf::CfGameManager::isFadeOutDone()) {
            fadeFrames = 0x1E;
        }
    } else {
        if (gmTestGameFlags(GAME_FLAG_EVENT) &&
            cf::CfGameManager::isFadeOutDone()) {
            // During an event only the menus play sounds.
            if (!CSysWinSave::isCreated() && !CMenuSave::isCreated() &&
                !CMenuGameClear::isCreated() && !CMenuPause::isInitialized()) {
                return 0xFFFF;
            }
        } else if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) == 0) {
            if ((gmGameFlags & GAME_FLAG_RESTORE_SAVE) != 0) {
                return 0xFFFF;
            }
            // Follow the screen fade, except for system sounds in the pause menu.
            int isMenuSound = 0;
            if (CMenuPause::isActive() && idx == RECORD_COMMON) {
                isMenuSound = 1;
            }
            if (isMenuSound == 0) {
                CScn* scn = CfRes::getScene();
                if (scn != nullptr) {
                    ml::CCol4* fade = scn->getFadeColor();
                    volume = volume * (1.0f - fade->a);
                }
            }
        }
    }
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == nullptr) {
        return 0xFFFF;
    }
    return rec->startRecordSound(sound, volume, fadeFrames);
}

u32 cf::CfSoundMan::playSoundAt(u32 idx, u32 sound, const ml::CVec3* pos, float volume, float range) {
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == nullptr) {
        return 0xFFFF;
    }
    return rec->startSoundAt(sound, pos, volume, range);
}

u32 cf::CfSoundMan::playSoundAtObject(u32 idx, u32 sound, u32 objectId, float volume, float range) {
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == nullptr) {
        return 0xFFFF;
    }
    return rec->startSoundAtObject(sound, objectId, volume, range);
}

void cf::CfSoundMan::setSlotVolume(s32 idx, u32 slotId, u32 fadeFrames, float volume) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == nullptr) {
        return;
    }
    rec->setSoundVolume(slotId, fadeFrames, volume);
}

void cf::CfSoundMan::stopSound(s32 idx, s32 sound, u32 fadeFrames) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == nullptr) {
        return;
    }
    if (sound == -1) {
        rec->stopRecordVoices(0);
    } else {
        rec->stopRecordSounds(sound, fadeFrames);
    }
}

void cf::CfSoundMan::stopSlot(s32 idx, u32 slotId, u32 fadeFrames) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == nullptr) {
        return;
    }
    rec->stopSlot(slotId, fadeFrames);
}

// Stops all sounds of an object.
void cf::CfSoundMan::stopObjectSounds(u32 idx, u32 objectId, s32 fadeFrames) {
    if (objectId == 0) {
        return;
    }
    if (CfSoundMan::getRecords() + idx == nullptr) {
        return;
    }
    stopSlotsOfObject(objectId, fadeFrames);
}

void cf::CfSoundMan::pauseSound(u32 idx, s32 sound, bool pause, u32 fadeFrames) {
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == nullptr) {
        return;
    }
    if (sound == -1) {
        rec->pauseRecordVoices(pause, fadeFrames);
    } else {
        rec->pauseRecordSounds(sound, pause, fadeFrames);
    }
}

void cf::CfSoundMan::setSlotPan(s32 idx, u32 slotId, float pan) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == nullptr) {
        return;
    }
    rec->setSoundPan(slotId, pan);
}

void cf::CfSoundMan::setSlotFlags(s32 idx, u32 slotId, u32 flags) {
    if (idx < 0) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords() + idx;
    if (rec == nullptr) {
        return;
    }
    rec->setSlotFlags(slotId, flags);
}

void cf::CfSoundMan::setMasterVolume(float volume, float fadeTime) {
    gSoundMasterVolume = volume;
    nw4r::snd::detail::AxManager::GetInstance().SetMasterVolume(
        volume, (int)(1000.0f * fadeTime));
}

float cf::CfSoundMan::getMasterVolume() {
    nw4r::snd::detail::AxManager& ax =
        nw4r::snd::detail::AxManager::GetInstance();
    return ax.GetMasterVolume();
}

void cf::CfSoundMan::stopAllSounds(s32 fadeFrames) {
    if (!nw4r::snd::SoundSystem::IsInitializedSoundSystem()) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords();
    for (u32 i = 0; i < RECORD_COUNT; i++) {
        rec[i].stopRecordVoices(fadeFrames);
    }
    resetAllSlots(fadeFrames);
}

void cf::CfSoundMan::stopMaskedSlots(u32 mask, int fadeFrames) { stopSlotsByMask(mask, fadeFrames); }

void cf::CfSoundMan::pauseAllRecords(bool pause, int fade) {
    if (!nw4r::snd::SoundSystem::IsInitializedSoundSystem()) {
        return;
    }
    CfSoundRecord* rec = CfSoundMan::getRecords();
    for (u32 i = 0; i < RECORD_COUNT; i++) {
        rec[i].pauseRecordVoices(pause, fade);
    }
}

// Runs an effect on an aux bus and sends all records to it.
void cf::CfSoundMan::applyFxSendAll(int idx, int fxType, float volume) {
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
    for (i = 0; i < RECORD_COUNT; i++) {
        rec->setRecordFxSend((nw4r::snd::AuxBus)idx, volume);
        rec++;
    }
}

void cf::CfSoundMan::clearFxEffect(u32 index, u32 frame) {
    if (!nw4r::snd::SoundSystem::IsInitializedSoundSystem()) {
        return;
    }
    FxSoundPair* fx = CfSoundMan::getFx();
    if (fx == nullptr) {
        return;
    }
    fx->clearEffect(index, frame);
}
