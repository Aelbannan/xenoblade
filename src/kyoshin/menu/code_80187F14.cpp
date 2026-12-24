// Auto-scaffolded catalog TU for kyoshin/menu/code_80187F14
// Sound effect management system for menu UI

#include <string.h>
#include "kyoshin/harness_catalog.hpp"
#include "monolib/lib/CLibCri.hpp"
#include "monolib/util/FixStr.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/menu/MenuSndApi.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::isSceneActive (owner)
#include "kyoshin/CTagProcessor.hpp"

// Retail owns two fixed-size name objects (char[0x20] + length) whose
// inline const-char* constructors initialize them from the empty string.
ml::FixStr<0x20> sMenuSndBgmNameBuffer("");
ml::FixStr<0x20> sMenuSndSeNameBuffer("");
MenuSndFlags gEventWindowFlags;
float sMenuSndFadeTarget = 0.0f;

float sMenuSndMasterVol = 1.0f; // name-guess: MenuSnd_GetMasterVol_95EC returns this .sdata float
float sMenuSndPushVol = 1.0f; // name-guess: push/multiplier volume in the MenuSnd volume product
float sMenuSndSeVol = 1.0f; // name-guess: MenuSnd_GetSeVol_96A0 returns this .sdata float
float sMenuSndMasterCurVol = 1.0f; // name-guess: ramped current master volume in MenuSnd_RampMasterVol_889D0
float sMenuSndFadeStep = 0.2f; // name-guess: per-frame fade clamp/step in MenuSnd_RampMasterVol_889D0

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
    return isBgmSlot(index) ? sMenuSndMasterVol * sMenuSndPushVol : sMenuSndSeVol;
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

// Playback request passed to MenuSnd_DispatchPlay_87F14. The constructor sets the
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
    u16 field_0x14;         // 0x14
    u16 field_0x16;         // 0x16
};

// --- FORWARD DECLARATIONS ---
void MenuSnd_StopSlot_882AC(SoundSlot*, float, u32);
void MenuSnd_SetSlotVolume_88488(SoundSlot*, u32, float, float, float);
s32 MenuSnd_RequestPlay_88B80(s32 index, const char* name, float f1, float f2, s32 flag);

s32 MenuSnd_DispatchPlay_87F14(SoundSlot* slot, SoundPlayParams* params, s32 flag);

// Sound-play dispatcher. slot holds a playing voice; params describe the
// requested sound (name, alloc handle, volumes, flags). If a voice with the
// same name is already playing, restart or restore it; otherwise start a new
// one and return the new CRI handle (-1 on failure).
s32 MenuSnd_DispatchPlay_87F14(SoundSlot* slot, SoundPlayParams* params, s32 flag) {
    CLibCri::getInstance();
    u32 handle = slot->live.handle;
    const char* name = params->path->mString;
    u32 allocHandle = params->allocHandle;
    u16 field14 = params->field_0x14;
    u16 field16 = params->field_0x16;
    float fadeTime = params->fadeTime;
    float vol = params->volume * params->groupVolume;

    if (isVoiceValid(handle) && isVoiceActive(handle)) {
        if (slot->live.name == name) {
            // The sound is already playing: resume it and fade to the new volume.
            slot->live.resume();
            slot->live.touch();
            CLibCri::fadeStreamVolume(slot->live.handle, vol, fadeTime, 0);
            slot->live.x = params->volume;
            slot->live.y = params->groupVolume;
            return slot->live.handle;
        }
        if (slot->backup.isValid() && slot->backup.name == name) {
            // It is the backed-up voice: bring it back in place of the live one.
            SoundEntry voice = slot->backup;
            slot->backup.reset();
            if (fadeTime && flag) {
                MenuSnd_StopSlot_882AC(slot, fadeTime, 2);
            } else {
                MenuSnd_StopSlot_882AC(slot, 0.0f, 2);
            }
            slot->live = voice;
            slot->live.touch();
            CLibCri::fadeStreamVolume(slot->live.handle, vol, fadeTime, 0);
            slot->live.x = params->volume;
            slot->live.y = params->groupVolume;
            return slot->live.handle;
        }
        if (fadeTime && flag) {
            MenuSnd_StopSlot_882AC(slot, fadeTime, 2);
        } else {
            MenuSnd_StopSlot_882AC(slot, 0.0f, 2);
        }
    }

    slot->live.name = name;
    slot->live.x = params->volume;
    slot->live.y = params->groupVolume;
    u32 newHandle = CLibCri::dispatchFilePlayback(slot->live.name.c_str(), allocHandle, 0);
    if (newHandle != -1) {
        slot->live.handle = newHandle;
        slot->live.field_0x54 = field14;
        slot->live.field_0x56 = field16;
        slot->live.field_0x48 = 0.0f;
        slot->live.status = 0;
        bool fade = fadeTime > 0.0f;
        if (fade && vol > 0.0f) {
            CLibCri::setStreamVolume(slot->live.handle, 0.0f);
            CLibCri::fadeStreamVolume(slot->live.handle, vol, fadeTime, 0);
            slot->live.touch();
        } else {
            CLibCri::setStreamVolume(slot->live.handle, vol);
        }
    }
    return newHandle;
}

void MenuSnd_StopSlot_882AC(SoundSlot* slot, float vol, u32 type) {
    CLibCri::getInstance();
    if (0.0f == vol) {
        CLibCri::getInstance();
        slot->backup.stop();
    }
    u32 handle = slot->live.handle;
    if (handle != -1) {
        slot->backup.reset();
        slot->live.x = 0.0f;
        if (vol <= 0.0f && type != 1) {
            CLibCri::stopStream(handle);
            slot->live.reset();
        } else {
            CLibCri::fadeStreamVolume(handle, 0.0f, vol, type);
            if (type == 2) {
                slot->backup.stop();
                slot->backup = slot->live;
                slot->live.reset();
            } else if (type == 1) {
                slot->live.status = 4;
            }
        }
    }
}

void MenuSnd_SetSlotVolume_88488(SoundSlot* slot, u32 type, float f1, float f2, float f3) {
    // Retail order: validity check on the raw handle word, then getInstance,
    // then cache the status halfword (no call between its read and last use).
    if (!slot->live.isValid()) return;
    CLibCri::getInstance();
    u16 st = slot->live.status;
    // Product and the reloaded handle are materialized after the call;
    // the status test follows them so MWCC schedules lhz/fmuls/lwz together.
    float prod = f1 * f2;
    s32 h = slot->live.handle;
    if (st == 4) return;
    if (f3 <= 0.0f || st == 5) {
        CLibCri::setStreamVolume(h, prod);
        slot->live.x = f1;
        slot->live.y = f2;
        return;
    }
    CLibCri::fadeStreamVolume(h, prod, f3, type);
    slot->live.x = f1;
    slot->live.y = f2;
    if (type == 2) {
        slot->live.reset();
    }
}

MenuSndManager::MenuSndManager() {
    sMenuSndPushVol = 1.0f;
    sMenuSndBgmNameBuffer.clear();
    sMenuSndSeNameBuffer.clear();
    gEventWindowFlags.clearAll();
    sMenuSndMasterCurVol = 1.0f;
    sMenuSndFadeTarget = 0.0f;
    sMenuSndFadeStep = 0.3f;
    for (int i = 0; i < 5; i++) {
        mSlots[i].reset();
    }
}

MenuSndManager::~MenuSndManager() {
    stopAllSlots();
}

void MenuSndManager::stopAllSlots() {
    for (u32 i = 0; i < 5; i++) {
        MenuSnd_StopSlot_882AC(&mSlots[i], 0.0f, 2);
    }
}

// First free slot of the range; when all are busy, the first one with a lower
// priority than wantId, whose voice is stopped. -1 when there is none.
s32 MenuSnd_FindFreeSlot_87C8(u32 wantId, s32 startIdx, s32 endIdx) {
    MenuSndManager* mgr = gmSubManager60;
    if (mgr != nullptr) {
        for (s32 i = startIdx; i <= endIdx; i++) {
            if (!mgr->mSlots[i].live.isValid()) return i;
        }
        // None free: take over the first one of a lower priority.
        for (s32 i = startIdx; i <= endIdx; i++) {
            if (wantId > mgr->mSlots[i].live.field_0x54) {
                MenuSnd_StopSlot_882AC(&mgr->mSlots[i], 0.0f, 2);
                return i;
            }
        }
    }
    return -1;
}

void MenuSnd_SetSlotsPause_8890(s32 active) {
    for (s32 i = 0; i < 5; i++) {
        SoundSlot* slot = MenuSndManager::getSlot(i);
        if (slot != nullptr && slot->live.isValid()) {
            CLibCri::getInstance();
            CLibCri::setStreamPause(slot->live.handle, active);
            if (active != 0) slot->live.status = 5;
            else slot->live.status = 2;
        }
    }
}

s32 MenuSnd_IsSlotLive_892C(s32 index) {
    SoundSlot* slot = MenuSndManager::getSlot(index);
    return slot != nullptr && slot->live.isValid();
}

// Slot index 0..1 plays the master-volume product, 2..4 use the backup
// volume. type and the two floats are forwarded from the caller.
void MenuSnd_PushSlotVolume_896C(s32 index, u32 type, float f1, float f2) {
    float vol = getSlotVolume(index);
    SoundSlot* slot = MenuSndManager::getSlot(index);
    if (slot != nullptr) MenuSnd_SetSlotVolume_88488(slot, type, f1, vol, f2);
}

// Per-frame cleanup: drop finished sounds from all 5 slots (handles whose
// CRI voice finished playing), then ramp the master volume toward its
// target and push the new volume to the two BGM slots (0 and 1).
void MenuSndManager::rampMasterVol() {
    for (u32 i = 0; i < 5; i++) {
        SoundSlot* slot = &mSlots[i];
        if (isVoiceValid(slot->backup.handle) && !isVoiceActive(slot->backup.handle)) {
            slot->backup.reset();
        }
        if (isVoiceValid(slot->live.handle) && !isVoiceActive(slot->live.handle)) {
            slot->live.reset();
        }
    }

    if (0.0f != sMenuSndFadeTarget) {
        float vol = sMenuSndMasterCurVol + sMenuSndFadeTarget;
        sMenuSndMasterCurVol = vol;
        if (vol < sMenuSndFadeStep) {
            vol = sMenuSndMasterCurVol = sMenuSndFadeStep;
            sMenuSndFadeTarget = 0.0f;
        } else if (vol >= 1.0f) {
            vol = sMenuSndMasterCurVol = 1.0f;
            sMenuSndFadeTarget = 0.0f;
        }
        SoundSlot* sub = getSlot(1);
        if (sub != nullptr) {
            scaleVoice(sub->live.handle, sMenuSndMasterCurVol);
        }
        SoundSlot* main = getSlot(0);
        if (main != nullptr) {
            scaleVoice(main->live.handle, sMenuSndMasterCurVol);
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

s32 MenuSnd_RequestPlay_88B80(s32 index, const char* name, float fadeTime, float vol, s32 flag) {
    if (index == -1) return 0;
    ml::FixStr<64> path;
    formatSoundPath(path, name);

    SoundPlayParams params;
    params.path = &path;
    params.field_0x14 = 2;
    params.field_0x16 = 1;
    params.allocHandle = mtl::MemManager::getHandleMEM2();
    params.groupVolume = getSlotVolume(index);
    params.volume = vol;
    params.fadeTime = fadeTime;

    s32 result = 0;
    SoundSlot* slot = MenuSndManager::getSlot(index);
    if (slot != nullptr) {
        result = MenuSnd_DispatchPlay_87F14(slot, &params, flag) != -1;
    }
    return result;
}

// "Stop/restart BGM": if no name is given, use the stored one; slot 1 holds
// the previous BGM. If the requested name matches slot 1's live name, move
// it back to slot 0 and return 1; otherwise stop slot 1 and start fresh.
extern "C" s32 MenuSnd_RestartBGM_88D34(const char* name, float fadeTime, float vol, s32 flag) {
    if (name == nullptr) {
        if (sMenuSndBgmNameBuffer.empty()) {
            // No stored name either: just stop slot 1.
            MenuSnd_StopSlot1_9424(fadeTime);
            return 0;
        }
        name = sMenuSndBgmNameBuffer.c_str();
    } else {
        sMenuSndBgmNameBuffer = name;
    }
    if (isPlayingSound(MenuSndManager::getSlot(1), name)) {
        SoundSlot* sub = MenuSndManager::getSlot(1);
        SoundSlot* main = MenuSndManager::getSlot(0);
        *main = *sub;
        sub->reset();
        return 1;
    }
    MenuSnd_StopSlot1_9424(fadeTime);
    return MenuSnd_RequestPlay_88B80(0, name, fadeTime, vol, flag);
}

// "Set BGM": if the formatted name matches slot 0's live name, move the
// current BGM to slot 1 (backup) and return 1; otherwise stop slot 0's
// sound, record the new name and start it via MenuSnd_RequestPlay_88B80.
extern "C" s32 MenuSnd_SetBGM_89034(const char* name, s32 flag, float fadeTime, float vol) {
    if (isPlayingSound(MenuSndManager::getSlot(0), name)) {
        SoundSlot* sub = MenuSndManager::getSlot(1);
        SoundSlot* main = MenuSndManager::getSlot(0);
        *sub = *main;
        main->reset();
        float base = sMenuSndMasterVol * sMenuSndPushVol;
        SoundSlot* slot = MenuSndManager::getSlot(1);
        if (slot != nullptr) {
            MenuSnd_SetSlotVolume_88488(slot, 0, vol, base, fadeTime);
        }
        return 1;
    }
    SoundSlot* slot = MenuSndManager::getSlot(0);
    if (slot != nullptr) {
        MenuSnd_StopSlot_882AC(slot, fadeTime, 1);
    }
    sMenuSndSeNameBuffer = name;
    return MenuSnd_RequestPlay_88B80(1, name, fadeTime, vol, flag);
}

void MenuSnd_StopSlot0Clear_9318(s32 clearName, float vol) {
    SoundSlot* slot = MenuSndManager::getSlot(0);
    if (slot != nullptr) MenuSnd_StopSlot_882AC(slot, vol, 2);
    if (clearName != 0) {
        if (!sMenuSndBgmNameBuffer.empty()) {
            sMenuSndBgmNameBuffer.clear();
        }
    }
}

void MenuSnd_StopSlot0Store_9390(const char* name) {
    SoundSlot* slot = MenuSndManager::getSlot(0);
    if (slot != nullptr) MenuSnd_StopSlot_882AC(slot, 0.0f, 2);
    if (name != nullptr) {
        sMenuSndBgmNameBuffer = name;
    } else {
        sMenuSndBgmNameBuffer.clear();
    }
}

void MenuSnd_StopSlot1_9424(float vol) {
    SoundSlot* slot = MenuSndManager::getSlot(1);
    if (slot != nullptr) MenuSnd_StopSlot_882AC(slot, vol, 2);
}

s32 MenuSnd_CanPlayGate_9450() {
    // While an event BGM is flagged, refuse as long as slot 0 or 1 still plays
    // a sound whose name has no "loop" in it; otherwise drop the flag.
    if (gEventWindowFlags.test(MenuSndFlags::EVENT_BGM)) {
        for (s32 i = 0; i <= 1; i++) {
            SoundSlot* slot = MenuSndManager::getSlot(i);
            if (slot != nullptr) {
                const char* name = i == 0 ? sMenuSndBgmNameBuffer.c_str() : sMenuSndSeNameBuffer.c_str();
                if (strstr(name, "loop") == nullptr && slot->live.isValid()) return 0;
            }
        }
        gEventWindowFlags.clear(MenuSndFlags::EVENT_BGM);
    }
    return 1;
}

void MenuSnd_SetMasterAndPush_9510(float f1) {
    sMenuSndMasterVol = f1;
    for (s32 i = 0; i <= 1; i++) {
        SoundSlot* slot = MenuSndManager::getSlot(i);
        if (slot != nullptr && slot->live.isValid()) {
            float x = slot->live.x;
            float vol = getSlotVolume(i);
            SoundSlot* target = MenuSndManager::getSlot(i);
            if (target != nullptr) MenuSnd_SetSlotVolume_88488(target, 0, x, vol, 0.0f);
        }
    }
}

float MenuSnd_GetMasterVol_95EC() { return sMenuSndMasterVol; }

void MenuSnd_SetSeVolPush_95F4(float f1) {
    sMenuSndSeVol = f1;
    for (s32 i = 2; i <= 4; i++) {
        float vol = getSlotVolume(i);
        SoundSlot* slot = MenuSndManager::getSlot(i);
        if (slot != nullptr) MenuSnd_SetSlotVolume_88488(slot, 0, 1.0f, vol, 0.0f);
    }
}

float MenuSnd_GetSeVol_96A0() { return sMenuSndSeVol; }

void MenuSnd_SetBalancePush_96A8(s32 index, float f1, float f2) {
    sMenuSndPushVol = f1;
    if (index != 0) return;
    for (s32 i = 0; i <= 1; i++) {
        SoundSlot* slot = MenuSndManager::getSlot(i);
        if (slot != nullptr && slot->live.isValid()) {
            float x = slot->live.x;
            float vol = getSlotVolume(i);
            SoundSlot* target = MenuSndManager::getSlot(i);
            if (target != nullptr) MenuSnd_SetSlotVolume_88488(target, 0, x, vol, f2);
        }
    }
}

extern "C" s32 MenuSnd_TryPlayGated_97A0(const char* name, s32 type, float vol) {
    if (cf::CfGameManager::isSceneActive()) return 0;
    // Bit 22 (0x400000) set and bit 18 (0x40000) clear -> refuse.
    if (gmTestGameFlags(0x400000) && !gmTestGameFlags(0x40000)) return 0;
    if (MenuSnd_QuerySlotLive_89A04(name) == 0) return 0;
    s32 slot = MenuSnd_FindFreeSlot_87C8(type, 2, 4);
    if (MenuSnd_RequestPlay_88B80(slot, name, vol, 1.0f, 0) != 0) return slot;
    return -1;
}

void MenuSnd_SilenceByName_8986C(const char* name, float vol) {
    if (name != nullptr) {
        ml::FixStr<64> path;
        formatSoundPath(path, name);
        s32 index = findSlotByName(path.c_str());
        if (index != -1) {
            SoundSlot* slot = MenuSndManager::getSlot(index);
            if (slot != nullptr) MenuSnd_StopSlot_882AC(slot, vol, 2);
        }
    } else {
        // No name: stop the three SE slots.
        for (s32 i = 2; i <= 4; i++) {
            SoundSlot* slot = MenuSndManager::getSlot(i);
            if (slot != nullptr) MenuSnd_StopSlot_882AC(slot, vol, 2);
        }
    }
}

extern "C" s32 MenuSnd_QuerySlotLive_89A04(const char* name) {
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

s32 MenuSnd_IsSlotFree_9BF4(s32 index) {
    SoundSlot* slot = MenuSndManager::getSlot(index);
    return slot != nullptr ? !slot->live.isValid() : 1;
}

const char* MenuSnd_GetNameBufB_9C34() { return sMenuSndSeNameBuffer.c_str(); }

// Pan and attenuate the slot's voice from its position relative to the camera.
void MenuSnd_SetSlotPan_9C40(s32 index, const ml::CVec3* pos, const CScnItemCamera* camera,
                             float minDist, float maxDist, float minVolume) {
    SoundSlot* slot = MenuSndManager::getSlot(index);
    if (slot == nullptr) return;
    CLibCri::setStreamPanVolume(slot->live.handle, pos, camera, minDist, maxDist, minVolume);
}

// Fade-target reset helpers sit after the slot cleanup in the retail TU.
void MenuSnd_ResetFadeTargetA_9C70() { sMenuSndFadeTarget = -0.3f; }

void MenuSnd_ResetFadeTargetB_9C7C() { sMenuSndFadeTarget = 0.07f; }

void MenuSnd_StopAllSlots_89C88() {
    for (s32 i = 0; i <= 4; i++) {
        SoundSlot* slot = MenuSndManager::getSlot(i);
        if (slot != nullptr) {
            if (isBgmSlot(i)) {
                CLibCri::getInstance();
                slot->backup.stop();
            } else {
                MenuSnd_StopSlot_882AC(slot, 0.0f, 2);
            }
        }
    }
}
