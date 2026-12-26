#pragma once

#include <types.h>
#include "monolib/lib/CLibCri.hpp"
#include "monolib/util/FixStr.hpp"

// One voice of the sound manager: the stream, the name of the sound, its volume and its fade.
struct SoundEntry {
    // Values of status. name-guess
    enum Status {
        STATUS_STARTED = 0,
        STATUS_RESUMED = 2,
        STATUS_FADING_TO_PAUSE = 4,
        STATUS_PAUSED = 5
    };

    void reset() {
        handle = -1;
        priority = 0;
        field_0x56 = 0;
        status = STATUS_STARTED;
        field_0x48 = 0.0f;
    }

    bool isValid() const { return handle != -1; }
    // Stop the voice, if any, and clear the record.
    void stop() {
        if (handle != -1) {
            CLibCri::stopStream(handle);
            reset();
        }
    }
    void resume() {
        if (handle != -1) {
            CLibCri::getInstance();
            CLibCri::setStreamPause(handle, 0);
            status = STATUS_RESUMED;
        }
    }
    // Asks for the volume and drops the answer.
    void touch() {
        if (handle != -1) {
            CLibCri::getInstance();
            CLibCri::getStreamVolume(handle);
        }
    }

    u32 handle;               // 0x00
    ml::FixStr<64> name;      // 0x04
    float field_0x48;         // 0x48
    float volume;             // 0x4C
    float groupVolume;        // 0x50: volume of the BGM or SE slots
    u16 priority;             // 0x54
    u16 field_0x56;           // 0x56
    u16 status;               // 0x58 a Status
};

struct SoundPlayParams;

// A sound slot: the voice it plays and the one it can go back to.
struct SoundSlot {
    // What happens at the end of a fade, see CLibCri::fadeStreamVolume. name-guess
    enum FadeAction {
        FADE_ACTION_NONE = 0,
        FADE_ACTION_PAUSE = 1,
        FADE_ACTION_STOP = 2
    };

    void reset() {
        live.reset();
        backup.reset();
    }

    s32 play(SoundPlayParams* params, s32 fadeOld);
    void fadeOut(float fadeTime, u32 action);
    void setVolume(u32 action, float volume, float groupVolume, float fadeTime);

    SoundEntry live;          // 0x00
    SoundEntry backup;        // 0x5C
};

// Flags of the sound manager. The names are guesses.
class MenuSndFlags {
public:
    // A BGM started by an event is playing: hold the field BGM back.
    enum { EVENT_BGM = 1 };

    MenuSndFlags() : mBits(0) {}
    bool test(u16 bits) const { return (mBits & bits) != 0; }
    void set(u16 bits) { mBits |= bits; }
    void clear(u16 bits) { mBits &= ~bits; }
    void clearAll() { mBits = 0; }

private:
    u16 mBits; // 0x0
};
extern MenuSndFlags gMenuSndFlags;

class MenuSndManager;
extern MenuSndManager* gmMenuSound;

// The sound manager with its five slots.
class MenuSndManager {
public:
    // The slots: two for BGM, three for sound effects. name-guess
    enum Slot {
        SLOT_BGM = 0,     // the field BGM
        SLOT_SUB_BGM = 1, // the BGM of an event or a battle
        SLOT_SE_FIRST = 2,
        SLOT_SE_LAST = 4,
        SLOT_NUM = 5
    };

    MenuSndManager();
    ~MenuSndManager();

    void stopAllSlots();
    void update();

    static SoundSlot* getSlot(s32 index) {
        MenuSndManager* mgr = gmMenuSound;
        return mgr != nullptr ? &mgr->mSlots[index] : nullptr;
    }

    static s32 findFreeSlot(u32 priority, s32 first, s32 last);
    static void pauseAll(s32 pause);
    static bool isSlotLive(s32 index);
    // action: a SoundSlot::FadeAction
    static void setVolume(s32 index, u32 action, float volume, float fadeTime);
    static s32 play(s32 index, const char* name, float fadeTime, float volume, s32 fadeOld);
    static s32 playBgm(const char* name, float fadeTime, float volume, s32 fadeOld);
    // fadeOld: also fade the sound that played in the slot, instead of cutting it off.
    static s32 playSubBgm(const char* name, s32 fadeOld, float fadeTime, float volume);
    static void stopBgm(s32 clearName, float fadeTime);
    static void stopBgmAndSetName(const char* name);
    static void stopSubBgm(float fadeTime);
    static s32 checkEventBgmEnd();
    static void setBgmOptionVolume(float value);
    static float getBgmOptionVolume();
    static void setSeOptionVolume(float value);
    static float getSeOptionVolume();
    static void setBgmVolume(s32 index, float volume, float fadeTime);
    // Plays the sound in a free SE slot. Returns the slot, 0 when the screen is black, an event is not running yet or
    // the sound is playing already, -1 when it cannot be played.
    static s32 playSe(const char* name, s32 priority, float fadeTime);
    static void stopSe(const char* name, float fadeTime);
    // Whether the sound is not playing; without a name, whether no sound effect is.
    static bool isSeStopped(const char* name);
    static bool isSlotFree(s32 index);
    // Name of the event or battle BGM asked for last.
    static const char* getSubBgmName();
    static void setSlotPan(s32 index, const ml::CVec3* pos, const CScnItemCamera* camera, float minDist,
                           float maxDist, float minVolume);
    static void startDuck();
    static void endDuck();
    static void stopAll();

    SoundSlot mSlots[SLOT_NUM];      // 0x000
    u32 pad_398;
};


