// Sound manager of the game: two BGM slots and three sound effect slots.

#include <string.h>
#include "monolib/lib/CLibCri.hpp"
#include "monolib/util/FixStr.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/menu/MenuSnd.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CTagProcessor.hpp"

// The field BGM and the event or battle BGM asked for last.
ml::FixStr<0x20> sMenuSndBgmName("");
ml::FixStr<0x20> sMenuSndSubBgmName("");
MenuSndFlags gMenuSndFlags;
// The names of the volumes are guesses.
float sMenuSndDuckStep = 0.0f;    // change of the duck volume per frame

float sMenuSndBgmOptionVol = 1.0f; // from the option menu
float sMenuSndBgmVol = 1.0f;       // set by scripts
float sMenuSndSeOptionVol = 1.0f;  // from the option menu
float sMenuSndDuckVol = 1.0f;      // lowers the BGM while something else is heard
float sMenuSndDuckMin = 0.2f;      // lowest duck volume

static inline bool isBgmSlot(s32 index) { return MenuSndManager::SLOT_BGM <= index && index <= MenuSndManager::SLOT_SUB_BGM; }

static inline bool isVoiceValid(u32 handle) { return handle != 0xFFFFFFFF; }

// True while the CRI voice is still playing.
static inline bool isVoiceActive(s32 handle) {
    return (u32)handle == 0xFFFFFFFF ? false : CLibCri::getInstance()->isStreamActive(handle);
}

static inline void setVoiceVolumeScale(s32 handle, float scale) {
    if ((u32)handle != 0xFFFFFFFF) {
        CLibCri::setStreamVolumeScale(handle, scale);
    }
}

static inline void scaleVoice(u32 handle, float scale) {
    if (isVoiceValid(handle)) {
        setVoiceVolumeScale(handle, scale);
    }
}

static inline float getSlotVolume(s32 index) {
    return isBgmSlot(index) ? sMenuSndBgmOptionVol * sMenuSndBgmVol : sMenuSndSeOptionVol;
}

// Full path of a sound name: "snd/adx/<name>.adx" unless the name already has
// a directory or an extension.
static inline void formatSoundPath(ml::FixStr<64>& path, const char* name) {
    bool hasDot = strstr(name, ".") != nullptr;
    bool hasSlash = strstr(name, "/") != nullptr;
    path.format("%s%s%s", hasSlash ? "" : "snd/adx/", name, hasDot ? "" : ".adx");
}

// True when the slot's live voice is the named sound.
static inline bool isPlayingSound(const SoundSlot* slot, const char* name) {
    if (name != nullptr && slot != nullptr && slot->live.isValid()) {
        const char* playing = slot->live.name.c_str();
        ml::FixStr<64> path;
        formatSoundPath(path, name);
        return path == playing;
    }
    return false;
}

// What a sound slot is asked for.
struct SoundPlayParams {
    SoundPlayParams() {
        allocHandle = -1;
        volume = 1.0f;
        groupVolume = 1.0f;
        fadeTime = 0.0f;
        field_0x16 = 1;
    }

    ml::FixStr<64>* path;   // 0x00 formatted sound path
    u32 allocHandle;        // 0x04
    float fadeTime;         // 0x08
    float volume;           // 0x0C
    float groupVolume;      // 0x10 volume of the slot's BGM/SE group
    u16 priority;           // 0x14
    u16 field_0x16;         // 0x16
};

// Plays a sound in a slot. When the slot already plays it, it goes on or starts over. Returns the stream, -1 on
// failure.
s32 SoundSlot::play(SoundPlayParams* params, s32 fadeOld) {
    CLibCri::getInstance();
    u32 handle = live.handle;
    const char* name = params->path->mString;
    u32 allocHandle = params->allocHandle;
    u16 priority = params->priority;
    u16 param16 = params->field_0x16;
    float fadeTime = params->fadeTime;
    float vol = params->volume * params->groupVolume;

    if (isVoiceValid(handle) && isVoiceActive(handle)) {
        if (live.name == name) {
            // The sound is already playing: resume it and fade to the new volume.
            live.resume();
            live.touch();
            CLibCri::fadeStreamVolume(live.handle, vol, fadeTime, FADE_ACTION_NONE);
            live.volume = params->volume;
            live.groupVolume = params->groupVolume;
            return live.handle;
        }
        if (backup.isValid() && backup.name == name) {
            // It is the backed-up voice: bring it back in place of the live one.
            SoundEntry voice = backup;
            backup.reset();
            if (fadeTime && fadeOld) {
                fadeOut(fadeTime, FADE_ACTION_STOP);
            } else {
                fadeOut(0.0f, FADE_ACTION_STOP);
            }
            live = voice;
            live.touch();
            CLibCri::fadeStreamVolume(live.handle, vol, fadeTime, FADE_ACTION_NONE);
            live.volume = params->volume;
            live.groupVolume = params->groupVolume;
            return live.handle;
        }
        if (fadeTime && fadeOld) {
            fadeOut(fadeTime, FADE_ACTION_STOP);
        } else {
            fadeOut(0.0f, FADE_ACTION_STOP);
        }
    }

    live.name = name;
    live.volume = params->volume;
    live.groupVolume = params->groupVolume;
    u32 newHandle = CLibCri::dispatchFilePlayback(live.name.c_str(), allocHandle, 0);
    if (newHandle != -1) {
        live.handle = newHandle;
        live.priority = priority;
        live.field_0x56 = param16;
        live.field_0x48 = 0.0f;
        live.status = SoundEntry::STATUS_STARTED;
        bool fade = fadeTime > 0.0f;
        if (fade && vol > 0.0f) {
            CLibCri::setStreamVolume(live.handle, 0.0f);
            CLibCri::fadeStreamVolume(live.handle, vol, fadeTime, FADE_ACTION_NONE);
            live.touch();
        } else {
            CLibCri::setStreamVolume(live.handle, vol);
        }
    }
    return newHandle;
}

void SoundSlot::fadeOut(float fadeTime, u32 action) {
    CLibCri::getInstance();
    if (0.0f == fadeTime) {
        CLibCri::getInstance();
        backup.stop();
    }
    u32 handle = live.handle;
    if (handle != -1) {
        backup.reset();
        live.volume = 0.0f;
        if (fadeTime <= 0.0f && action != FADE_ACTION_PAUSE) {
            CLibCri::stopStream(handle);
            live.reset();
        } else {
            CLibCri::fadeStreamVolume(handle, 0.0f, fadeTime, action);
            if (action == FADE_ACTION_STOP) {
                backup.stop();
                backup = live;
                live.reset();
            } else if (action == FADE_ACTION_PAUSE) {
                live.status = SoundEntry::STATUS_FADING_TO_PAUSE;
            }
        }
    }
}

void SoundSlot::setVolume(u32 action, float volume, float groupVolume, float fadeTime) {
    if (!live.isValid()) return;
    CLibCri::getInstance();
    u16 status = live.status;
    float prod = volume * groupVolume;
    s32 h = live.handle;
    if (status == SoundEntry::STATUS_FADING_TO_PAUSE) return;
    if (fadeTime <= 0.0f || status == SoundEntry::STATUS_PAUSED) {
        CLibCri::setStreamVolume(h, prod);
        live.volume = volume;
        live.groupVolume = groupVolume;
        return;
    }
    CLibCri::fadeStreamVolume(h, prod, fadeTime, action);
    live.volume = volume;
    live.groupVolume = groupVolume;
    if (action == FADE_ACTION_STOP) {
        live.reset();
    }
}

MenuSndManager::MenuSndManager() {
    sMenuSndBgmVol = 1.0f;
    sMenuSndBgmName.clear();
    sMenuSndSubBgmName.clear();
    gMenuSndFlags.clearAll();
    sMenuSndDuckVol = 1.0f;
    sMenuSndDuckStep = 0.0f;
    sMenuSndDuckMin = 0.3f;
    for (int i = 0; i < SLOT_NUM; i++) {
        mSlots[i].reset();
    }
}

MenuSndManager::~MenuSndManager() {
    stopAllSlots();
}

void MenuSndManager::stopAllSlots() {
    for (u32 i = 0; i < SLOT_NUM; i++) {
        mSlots[i].fadeOut(0.0f, SoundSlot::FADE_ACTION_STOP);
    }
}

// First free slot of the range; when all are busy, the first one with a lower
// priority, whose voice is stopped. -1 when there is none.
s32 MenuSndManager::findFreeSlot(u32 priority, s32 first, s32 last) {
    MenuSndManager* mgr = gmMenuSound;
    if (mgr != nullptr) {
        for (s32 i = first; i <= last; i++) {
            if (!mgr->mSlots[i].live.isValid()) return i;
        }
        // None free: take over the first one of a lower priority.
        for (s32 i = first; i <= last; i++) {
            if (priority > mgr->mSlots[i].live.priority) {
                mgr->mSlots[i].fadeOut(0.0f, SoundSlot::FADE_ACTION_STOP);
                return i;
            }
        }
    }
    return -1;
}

void MenuSndManager::pauseAll(s32 pause) {
    for (s32 i = 0; i < SLOT_NUM; i++) {
        SoundSlot* slot = MenuSndManager::getSlot(i);
        if (slot != nullptr && slot->live.isValid()) {
            CLibCri::getInstance();
            CLibCri::setStreamPause(slot->live.handle, pause);
            if (pause != 0) slot->live.status = SoundEntry::STATUS_PAUSED;
            else slot->live.status = SoundEntry::STATUS_RESUMED;
        }
    }
}

bool MenuSndManager::isSlotLive(s32 index) {
    SoundSlot* slot = MenuSndManager::getSlot(index);
    return slot != nullptr && slot->live.isValid();
}

// Fade a slot to a volume, on top of the volume of its group.
void MenuSndManager::setVolume(s32 index, u32 action, float volume, float fadeTime) {
    float groupVolume = getSlotVolume(index);
    SoundSlot* slot = MenuSndManager::getSlot(index);
    if (slot != nullptr) slot->setVolume(action, volume, groupVolume, fadeTime);
}

// Clear the slots whose voice has ended, then move the duck volume by its step and pass it on to
// the two BGM slots.
void MenuSndManager::update() {
    for (u32 i = 0; i < SLOT_NUM; i++) {
        SoundSlot* slot = &mSlots[i];
        if (isVoiceValid(slot->backup.handle) && !isVoiceActive(slot->backup.handle)) {
            slot->backup.reset();
        }
        if (isVoiceValid(slot->live.handle) && !isVoiceActive(slot->live.handle)) {
            slot->live.reset();
        }
    }

    if (0.0f != sMenuSndDuckStep) {
        float vol = sMenuSndDuckVol + sMenuSndDuckStep;
        sMenuSndDuckVol = vol;
        if (vol < sMenuSndDuckMin) {
            vol = sMenuSndDuckVol = sMenuSndDuckMin;
            sMenuSndDuckStep = 0.0f;
        } else if (vol >= 1.0f) {
            vol = sMenuSndDuckVol = 1.0f;
            sMenuSndDuckStep = 0.0f;
        }
        SoundSlot* sub = getSlot(SLOT_SUB_BGM);
        if (sub != nullptr) {
            scaleVoice(sub->live.handle, sMenuSndDuckVol);
        }
        SoundSlot* main = getSlot(SLOT_BGM);
        if (main != nullptr) {
            scaleVoice(main->live.handle, sMenuSndDuckVol);
        }
    }
}

static inline s32 findSlotByName(const char* path) {
    if (gmMenuSound != nullptr) {
        for (s32 i = 0; i <= MenuSndManager::SLOT_SE_LAST; i++) {
            if (gmMenuSound->mSlots[i].live.isValid() && gmMenuSound->mSlots[i].live.name == path) {
                return i;
            }
        }
    }
    return -1;
}

s32 MenuSndManager::play(s32 index, const char* name, float fadeTime, float volume, s32 fadeOld) {
    if (index == -1) return 0;
    ml::FixStr<64> path;
    formatSoundPath(path, name);

    SoundPlayParams params;
    params.path = &path;
    params.priority = 2;
    params.field_0x16 = 1;
    params.allocHandle = mtl::MemManager::getHandleMEM2();
    params.groupVolume = getSlotVolume(index);
    params.volume = volume;
    params.fadeTime = fadeTime;

    s32 result = 0;
    SoundSlot* slot = MenuSndManager::getSlot(index);
    if (slot != nullptr) {
        result = slot->play(&params, fadeOld) != -1;
    }
    return result;
}

// Plays the field BGM; without a name, the last one again. When the sub BGM is the same sound, its voice moves over;
// otherwise the sub BGM stops.
s32 MenuSndManager::playBgm(const char* name, float fadeTime, float volume, s32 fadeOld) {
    if (name == nullptr) {
        if (sMenuSndBgmName.empty()) {
            stopSubBgm(fadeTime);
            return 0;
        }
        name = sMenuSndBgmName.c_str();
    } else {
        sMenuSndBgmName = name;
    }
    if (isPlayingSound(MenuSndManager::getSlot(SLOT_SUB_BGM), name)) {
        SoundSlot* sub = MenuSndManager::getSlot(SLOT_SUB_BGM);
        SoundSlot* main = MenuSndManager::getSlot(SLOT_BGM);
        *main = *sub;
        sub->reset();
        return 1;
    }
    stopSubBgm(fadeTime);
    return play(SLOT_BGM, name, fadeTime, volume, fadeOld);
}

// Plays an event or battle BGM. When the field BGM is the same sound, its voice moves over; otherwise the field BGM
// fades out and pauses.
s32 MenuSndManager::playSubBgm(const char* name, s32 fadeOld, float fadeTime, float volume) {
    if (isPlayingSound(MenuSndManager::getSlot(SLOT_BGM), name)) {
        SoundSlot* sub = MenuSndManager::getSlot(SLOT_SUB_BGM);
        SoundSlot* main = MenuSndManager::getSlot(SLOT_BGM);
        *sub = *main;
        main->reset();
        float groupVolume = sMenuSndBgmOptionVol * sMenuSndBgmVol;
        SoundSlot* slot = MenuSndManager::getSlot(SLOT_SUB_BGM);
        if (slot != nullptr) {
            slot->setVolume(SoundSlot::FADE_ACTION_NONE, volume, groupVolume, fadeTime);
        }
        return 1;
    }
    SoundSlot* slot = MenuSndManager::getSlot(SLOT_BGM);
    if (slot != nullptr) {
        slot->fadeOut(fadeTime, SoundSlot::FADE_ACTION_PAUSE);
    }
    sMenuSndSubBgmName = name;
    return play(SLOT_SUB_BGM, name, fadeTime, volume, fadeOld);
}

void MenuSndManager::stopBgm(s32 clearName, float fadeTime) {
    SoundSlot* slot = MenuSndManager::getSlot(SLOT_BGM);
    if (slot != nullptr) slot->fadeOut(fadeTime, SoundSlot::FADE_ACTION_STOP);
    if (clearName != 0) {
        if (!sMenuSndBgmName.empty()) {
            sMenuSndBgmName.clear();
        }
    }
}

// Stops the field BGM at once; the name is what playBgm plays next without a name.
void MenuSndManager::stopBgmAndSetName(const char* name) {
    SoundSlot* slot = MenuSndManager::getSlot(SLOT_BGM);
    if (slot != nullptr) slot->fadeOut(0.0f, SoundSlot::FADE_ACTION_STOP);
    if (name != nullptr) {
        sMenuSndBgmName = name;
    } else {
        sMenuSndBgmName.clear();
    }
}

void MenuSndManager::stopSubBgm(float fadeTime) {
    SoundSlot* slot = MenuSndManager::getSlot(SLOT_SUB_BGM);
    if (slot != nullptr) slot->fadeOut(fadeTime, SoundSlot::FADE_ACTION_STOP);
}

// 0 while the BGM of an event plays on; one with "loop" in its name never ends and does not count.
s32 MenuSndManager::checkEventBgmEnd() {
    if (gMenuSndFlags.test(MenuSndFlags::EVENT_BGM)) {
        for (s32 i = SLOT_BGM; i <= SLOT_SUB_BGM; i++) {
            SoundSlot* slot = MenuSndManager::getSlot(i);
            if (slot != nullptr) {
                const char* name = i == SLOT_BGM ? sMenuSndBgmName.c_str() : sMenuSndSubBgmName.c_str();
                if (strstr(name, "loop") == nullptr && slot->live.isValid()) return 0;
            }
        }
        gMenuSndFlags.clear(MenuSndFlags::EVENT_BGM);
    }
    return 1;
}

void MenuSndManager::setBgmOptionVolume(float value) {
    sMenuSndBgmOptionVol = value;
    for (s32 i = SLOT_BGM; i <= SLOT_SUB_BGM; i++) {
        SoundSlot* slot = MenuSndManager::getSlot(i);
        if (slot != nullptr && slot->live.isValid()) {
            float volume = slot->live.volume;
            float groupVolume = getSlotVolume(i);
            SoundSlot* target = MenuSndManager::getSlot(i);
            if (target != nullptr) target->setVolume(SoundSlot::FADE_ACTION_NONE, volume, groupVolume, 0.0f);
        }
    }
}

float MenuSndManager::getBgmOptionVolume() { return sMenuSndBgmOptionVol; }

void MenuSndManager::setSeOptionVolume(float value) {
    sMenuSndSeOptionVol = value;
    for (s32 i = SLOT_SE_FIRST; i <= SLOT_SE_LAST; i++) {
        float groupVolume = getSlotVolume(i);
        SoundSlot* slot = MenuSndManager::getSlot(i);
        if (slot != nullptr) slot->setVolume(SoundSlot::FADE_ACTION_NONE, 1.0f, groupVolume, 0.0f);
    }
}

float MenuSndManager::getSeOptionVolume() { return sMenuSndSeOptionVol; }

void MenuSndManager::setBgmVolume(s32 index, float volume, float fadeTime) {
    sMenuSndBgmVol = volume;
    if (index != SLOT_BGM) return;
    for (s32 i = SLOT_BGM; i <= SLOT_SUB_BGM; i++) {
        SoundSlot* slot = MenuSndManager::getSlot(i);
        if (slot != nullptr && slot->live.isValid()) {
            float slotVolume = slot->live.volume;
            float groupVolume = getSlotVolume(i);
            SoundSlot* target = MenuSndManager::getSlot(i);
            if (target != nullptr) target->setVolume(SoundSlot::FADE_ACTION_NONE, slotVolume, groupVolume, fadeTime);
        }
    }
}

s32 MenuSndManager::playSe(const char* name, s32 priority, float fadeTime) {
    if (cf::CfGameManager::isFadeOutDone()) return 0;
    if (gmTestGameFlags(GAME_FLAG_EVENT) && !gmTestGameFlags(GAME_FLAG_EVENT_STARTED)) return 0;
    if (!isSeStopped(name)) return 0;
    s32 slot = findFreeSlot(priority, SLOT_SE_FIRST, SLOT_SE_LAST);
    if (play(slot, name, fadeTime, 1.0f, 0) != 0) return slot;
    return -1;
}

void MenuSndManager::stopSe(const char* name, float fadeTime) {
    if (name != nullptr) {
        ml::FixStr<64> path;
        formatSoundPath(path, name);
        s32 index = findSlotByName(path.c_str());
        if (index != -1) {
            SoundSlot* slot = MenuSndManager::getSlot(index);
            if (slot != nullptr) slot->fadeOut(fadeTime, SoundSlot::FADE_ACTION_STOP);
        }
    } else {
        for (s32 i = SLOT_SE_FIRST; i <= SLOT_SE_LAST; i++) {
            SoundSlot* slot = MenuSndManager::getSlot(i);
            if (slot != nullptr) slot->fadeOut(fadeTime, SoundSlot::FADE_ACTION_STOP);
        }
    }
}

bool MenuSndManager::isSeStopped(const char* name) {
    if (name == nullptr) {
        for (s32 i = SLOT_SE_FIRST; i <= SLOT_SE_LAST; i++) {
            SoundSlot* slot = MenuSndManager::getSlot(i);
            if (slot != nullptr && slot->live.isValid()) return false;
        }
    } else {
        ml::FixStr<64> path;
        formatSoundPath(path, name);
        s32 index = findSlotByName(path.c_str());
        if (index != -1 && MenuSndManager::getSlot(index)->live.isValid()) return false;
    }
    return true;
}

bool MenuSndManager::isSlotFree(s32 index) {
    SoundSlot* slot = MenuSndManager::getSlot(index);
    return slot != nullptr ? !slot->live.isValid() : true;
}

const char* MenuSndManager::getSubBgmName() { return sMenuSndSubBgmName.c_str(); }

// Pan and attenuate the slot's voice from its position relative to the camera.
void MenuSndManager::setSlotPan(s32 index, const ml::CVec3* pos, const CScnItemCamera* camera,
                             float minDist, float maxDist, float minVolume) {
    SoundSlot* slot = MenuSndManager::getSlot(index);
    if (slot == nullptr) return;
    CLibCri::setStreamPanVolume(slot->live.handle, pos, camera, minDist, maxDist, minVolume);
}

// Lower the BGM quickly, and bring it back slowly.
void MenuSndManager::startDuck() { sMenuSndDuckStep = -0.3f; }

void MenuSndManager::endDuck() { sMenuSndDuckStep = 0.07f; }

void MenuSndManager::stopAll() {
    for (s32 i = 0; i <= SLOT_SE_LAST; i++) {
        SoundSlot* slot = MenuSndManager::getSlot(i);
        if (slot != nullptr) {
            if (isBgmSlot(i)) {
                CLibCri::getInstance();
                slot->backup.stop();
            } else {
                slot->fadeOut(0.0f, SoundSlot::FADE_ACTION_STOP);
            }
        }
    }
}
