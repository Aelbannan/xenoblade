// Sound manager of the game: two BGM slots and three sound effect slots.

#include <string.h>
#include "kyoshin/harness_catalog.hpp"
#include "monolib/lib/CLibCri.hpp"
#include "monolib/util/FixStr.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/menu/MenuSnd.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::isSceneActive (owner)
#include "kyoshin/CTagProcessor.hpp"

// Retail owns two fixed-size name objects (char[0x20] + length) whose
// inline const-char* constructors initialize them from the empty string.
ml::FixStr<0x20> sMenuSndBgmName("");
ml::FixStr<0x20> sMenuSndSubBgmName("");
MenuSndFlags gEventWindowFlags;
// The names of the volumes are guesses.
float sMenuSndDuckStep = 0.0f;    // change of the duck volume per frame

float sMenuSndBgmOptionVol = 1.0f; // from the option menu
float sMenuSndBgmVol = 1.0f;       // set by scripts
float sMenuSndSeOptionVol = 1.0f;  // from the option menu
float sMenuSndDuckVol = 1.0f;      // lowers the BGM while something else is heard
float sMenuSndDuckMin = 0.2f;      // lowest duck volume

// Slots 0 and 1 hold the BGM, 2..4 the sound effects.
static inline bool isBgmSlot(s32 index) { return 0 <= index && index <= 1; }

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

// Retail loads the volume, then tests the handle here and again in the callee.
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

// Playback request passed to SoundSlot::play. The constructor sets the
// defaults; the requester then fills in what it needs.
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


// Sound-play dispatcher. slot holds a playing voice; params describe the
// requested sound (name, alloc handle, volumes, flags). If a voice with the
// same name is already playing, restart or restore it; otherwise start a new
// one and return the new CRI handle (-1 on failure).
s32 SoundSlot::play(SoundPlayParams* params, s32 fadeOld) {
    CLibCri::getInstance();
    u32 handle = live.handle;
    const char* name = params->path->mString;
    u32 allocHandle = params->allocHandle;
    u16 priority = params->priority;
    u16 field16 = params->field_0x16;
    float fadeTime = params->fadeTime;
    float vol = params->volume * params->groupVolume;

    if (isVoiceValid(handle) && isVoiceActive(handle)) {
        if (live.name == name) {
            // The sound is already playing: resume it and fade to the new volume.
            live.resume();
            live.touch();
            CLibCri::fadeStreamVolume(live.handle, vol, fadeTime, 0);
            live.volume = params->volume;
            live.groupVolume = params->groupVolume;
            return live.handle;
        }
        if (backup.isValid() && backup.name == name) {
            // It is the backed-up voice: bring it back in place of the live one.
            SoundEntry voice = backup;
            backup.reset();
            if (fadeTime && fadeOld) {
                fadeOut(fadeTime, 2);
            } else {
                fadeOut(0.0f, 2);
            }
            live = voice;
            live.touch();
            CLibCri::fadeStreamVolume(live.handle, vol, fadeTime, 0);
            live.volume = params->volume;
            live.groupVolume = params->groupVolume;
            return live.handle;
        }
        if (fadeTime && fadeOld) {
            fadeOut(fadeTime, 2);
        } else {
            fadeOut(0.0f, 2);
        }
    }

    live.name = name;
    live.volume = params->volume;
    live.groupVolume = params->groupVolume;
    u32 newHandle = CLibCri::dispatchFilePlayback(live.name.c_str(), allocHandle, 0);
    if (newHandle != -1) {
        live.handle = newHandle;
        live.priority = priority;
        live.field_0x56 = field16;
        live.field_0x48 = 0.0f;
        live.status = 0;
        bool fade = fadeTime > 0.0f;
        if (fade && vol > 0.0f) {
            CLibCri::setStreamVolume(live.handle, 0.0f);
            CLibCri::fadeStreamVolume(live.handle, vol, fadeTime, 0);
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
        if (fadeTime <= 0.0f && action != 1) {
            CLibCri::stopStream(handle);
            live.reset();
        } else {
            CLibCri::fadeStreamVolume(handle, 0.0f, fadeTime, action);
            if (action == 2) {
                backup.stop();
                backup = live;
                live.reset();
            } else if (action == 1) {
                live.status = 4;
            }
        }
    }
}

void SoundSlot::setVolume(u32 action, float volume, float groupVolume, float fadeTime) {
    // Retail order: validity check on the raw handle word, then getInstance,
    // then cache the status halfword (no call between its read and last use).
    if (!live.isValid()) return;
    CLibCri::getInstance();
    u16 status = live.status;
    // Product and the reloaded handle are materialized after the call;
    // the status test follows them so MWCC schedules lhz/fmuls/lwz together.
    float prod = volume * groupVolume;
    s32 h = live.handle;
    if (status == 4) return;
    if (fadeTime <= 0.0f || status == 5) {
        CLibCri::setStreamVolume(h, prod);
        live.volume = volume;
        live.groupVolume = groupVolume;
        return;
    }
    CLibCri::fadeStreamVolume(h, prod, fadeTime, action);
    live.volume = volume;
    live.groupVolume = groupVolume;
    if (action == 2) {
        live.reset();
    }
}

MenuSndManager::MenuSndManager() {
    sMenuSndBgmVol = 1.0f;
    sMenuSndBgmName.clear();
    sMenuSndSubBgmName.clear();
    gEventWindowFlags.clearAll();
    sMenuSndDuckVol = 1.0f;
    sMenuSndDuckStep = 0.0f;
    sMenuSndDuckMin = 0.3f;
    for (int i = 0; i < 5; i++) {
        mSlots[i].reset();
    }
}

MenuSndManager::~MenuSndManager() {
    stopAllSlots();
}

void MenuSndManager::stopAllSlots() {
    for (u32 i = 0; i < 5; i++) {
        mSlots[i].fadeOut(0.0f, 2);
    }
}

// First free slot of the range; when all are busy, the first one with a lower
// priority, whose voice is stopped. -1 when there is none.
s32 MenuSndManager::findFreeSlot(u32 priority, s32 first, s32 last) {
    MenuSndManager* mgr = gmSubManager60;
    if (mgr != nullptr) {
        for (s32 i = first; i <= last; i++) {
            if (!mgr->mSlots[i].live.isValid()) return i;
        }
        // None free: take over the first one of a lower priority.
        for (s32 i = first; i <= last; i++) {
            if (priority > mgr->mSlots[i].live.priority) {
                mgr->mSlots[i].fadeOut(0.0f, 2);
                return i;
            }
        }
    }
    return -1;
}

void MenuSndManager::pauseAll(s32 pause) {
    for (s32 i = 0; i < 5; i++) {
        SoundSlot* slot = MenuSndManager::getSlot(i);
        if (slot != nullptr && slot->live.isValid()) {
            CLibCri::getInstance();
            CLibCri::setStreamPause(slot->live.handle, pause);
            if (pause != 0) slot->live.status = 5;
            else slot->live.status = 2;
        }
    }
}

s32 MenuSndManager::isSlotLive(s32 index) {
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
    for (u32 i = 0; i < 5; i++) {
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
        SoundSlot* sub = getSlot(1);
        if (sub != nullptr) {
            scaleVoice(sub->live.handle, sMenuSndDuckVol);
        }
        SoundSlot* main = getSlot(0);
        if (main != nullptr) {
            scaleVoice(main->live.handle, sMenuSndDuckVol);
        }
    }
}

static inline s32 findSlotByName(const char* path) {
    MenuSndManager* mgr = gmSubManager60;
    if (mgr != nullptr) {
        for (s32 i = 0; i <= 4; i++) {
            if (mgr->mSlots[i].live.isValid() && mgr->mSlots[i].live.name == path) {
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

// Play the field BGM in slot 0; without a name, the last one again. When slot 1 already plays
// it, the voice moves over; otherwise slot 1 stops.
s32 MenuSndManager::playBgm(const char* name, float fadeTime, float volume, s32 fadeOld) {
    if (name == nullptr) {
        if (sMenuSndBgmName.empty()) {
            // No stored name either: just stop slot 1.
            stopSubBgm(fadeTime);
            return 0;
        }
        name = sMenuSndBgmName.c_str();
    } else {
        sMenuSndBgmName = name;
    }
    if (isPlayingSound(MenuSndManager::getSlot(1), name)) {
        SoundSlot* sub = MenuSndManager::getSlot(1);
        SoundSlot* main = MenuSndManager::getSlot(0);
        *main = *sub;
        sub->reset();
        return 1;
    }
    stopSubBgm(fadeTime);
    return play(0, name, fadeTime, volume, fadeOld);
}

// Play an event or battle BGM in slot 1. When slot 0 already plays it, the voice moves over;
// otherwise slot 0 fades out and pauses.
s32 MenuSndManager::playSubBgm(const char* name, s32 fadeOld, float fadeTime, float volume) {
    if (isPlayingSound(MenuSndManager::getSlot(0), name)) {
        SoundSlot* sub = MenuSndManager::getSlot(1);
        SoundSlot* main = MenuSndManager::getSlot(0);
        *sub = *main;
        main->reset();
        float groupVolume = sMenuSndBgmOptionVol * sMenuSndBgmVol;
        SoundSlot* slot = MenuSndManager::getSlot(1);
        if (slot != nullptr) {
            slot->setVolume(0, volume, groupVolume, fadeTime);
        }
        return 1;
    }
    SoundSlot* slot = MenuSndManager::getSlot(0);
    if (slot != nullptr) {
        slot->fadeOut(fadeTime, 1);
    }
    sMenuSndSubBgmName = name;
    return play(1, name, fadeTime, volume, fadeOld);
}

void MenuSndManager::stopBgm(s32 clearName, float fadeTime) {
    SoundSlot* slot = MenuSndManager::getSlot(0);
    if (slot != nullptr) slot->fadeOut(fadeTime, 2);
    if (clearName != 0) {
        if (!sMenuSndBgmName.empty()) {
            sMenuSndBgmName.clear();
        }
    }
}

void MenuSndManager::stopBgmAndKeepName(const char* name) {
    SoundSlot* slot = MenuSndManager::getSlot(0);
    if (slot != nullptr) slot->fadeOut(0.0f, 2);
    if (name != nullptr) {
        sMenuSndBgmName = name;
    } else {
        sMenuSndBgmName.clear();
    }
}

void MenuSndManager::stopSubBgm(float fadeTime) {
    SoundSlot* slot = MenuSndManager::getSlot(1);
    if (slot != nullptr) slot->fadeOut(fadeTime, 2);
}

s32 MenuSndManager::checkEventBgmEnd() {
    // While an event BGM is flagged, refuse as long as slot 0 or 1 still plays
    // a sound whose name has no "loop" in it; otherwise drop the flag.
    if (gEventWindowFlags.test(MenuSndFlags::EVENT_BGM)) {
        for (s32 i = 0; i <= 1; i++) {
            SoundSlot* slot = MenuSndManager::getSlot(i);
            if (slot != nullptr) {
                const char* name = i == 0 ? sMenuSndBgmName.c_str() : sMenuSndSubBgmName.c_str();
                if (strstr(name, "loop") == nullptr && slot->live.isValid()) return 0;
            }
        }
        gEventWindowFlags.clear(MenuSndFlags::EVENT_BGM);
    }
    return 1;
}

void MenuSndManager::setBgmOptionVolume(float value) {
    sMenuSndBgmOptionVol = value;
    for (s32 i = 0; i <= 1; i++) {
        SoundSlot* slot = MenuSndManager::getSlot(i);
        if (slot != nullptr && slot->live.isValid()) {
            float volume = slot->live.volume;
            float groupVolume = getSlotVolume(i);
            SoundSlot* target = MenuSndManager::getSlot(i);
            if (target != nullptr) target->setVolume(0, volume, groupVolume, 0.0f);
        }
    }
}

float MenuSndManager::getBgmOptionVolume() { return sMenuSndBgmOptionVol; }

void MenuSndManager::setSeOptionVolume(float value) {
    sMenuSndSeOptionVol = value;
    for (s32 i = 2; i <= 4; i++) {
        float groupVolume = getSlotVolume(i);
        SoundSlot* slot = MenuSndManager::getSlot(i);
        if (slot != nullptr) slot->setVolume(0, 1.0f, groupVolume, 0.0f);
    }
}

float MenuSndManager::getSeOptionVolume() { return sMenuSndSeOptionVol; }

void MenuSndManager::setBgmVolume(s32 index, float volume, float fadeTime) {
    sMenuSndBgmVol = volume;
    if (index != 0) return;
    for (s32 i = 0; i <= 1; i++) {
        SoundSlot* slot = MenuSndManager::getSlot(i);
        if (slot != nullptr && slot->live.isValid()) {
            float slotVolume = slot->live.volume;
            float groupVolume = getSlotVolume(i);
            SoundSlot* target = MenuSndManager::getSlot(i);
            if (target != nullptr) target->setVolume(0, slotVolume, groupVolume, fadeTime);
        }
    }
}

s32 MenuSndManager::playSe(const char* name, s32 priority, float fadeTime) {
    if (cf::CfGameManager::isSceneActive()) return 0;
    // Bit 22 (0x400000) set and bit 18 (0x40000) clear -> refuse.
    if (gmTestGameFlags(0x400000) && !gmTestGameFlags(0x40000)) return 0;
    if (isSeStopped(name) == 0) return 0;
    s32 slot = findFreeSlot(priority, 2, 4);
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
            if (slot != nullptr) slot->fadeOut(fadeTime, 2);
        }
    } else {
        // No name: stop the three SE slots.
        for (s32 i = 2; i <= 4; i++) {
            SoundSlot* slot = MenuSndManager::getSlot(i);
            if (slot != nullptr) slot->fadeOut(fadeTime, 2);
        }
    }
}

s32 MenuSndManager::isSeStopped(const char* name) {
    if (name == nullptr) {
        // Busy if any SE slot (2..4) still holds a voice.
        for (s32 i = 2; i <= 4; i++) {
            SoundSlot* slot = MenuSndManager::getSlot(i);
            if (slot != nullptr && slot->live.isValid()) return 0;
        }
    } else {
        ml::FixStr<64> path;
        formatSoundPath(path, name);
        s32 index = findSlotByName(path.c_str());
        if (index != -1 && MenuSndManager::getSlot(index)->live.isValid()) return 0;
    }
    return 1;
}

s32 MenuSndManager::isSlotFree(s32 index) {
    SoundSlot* slot = MenuSndManager::getSlot(index);
    return slot != nullptr ? !slot->live.isValid() : 1;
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
    for (s32 i = 0; i <= 4; i++) {
        SoundSlot* slot = MenuSndManager::getSlot(i);
        if (slot != nullptr) {
            if (isBgmSlot(i)) {
                CLibCri::getInstance();
                slot->backup.stop();
            } else {
                slot->fadeOut(0.0f, 2);
            }
        }
    }
}
