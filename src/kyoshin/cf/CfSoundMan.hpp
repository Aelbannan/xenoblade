#pragma once

#include <types.h>
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include "monolib/math/CVec3.hpp"
#include <nw4r/snd.h>
#include "kyoshin/cf/CfGameManagerData.hpp"

#include "kyoshin/cf/FxSoundSlot.hpp"

namespace cf {

    struct CfSoundSlot;

    // A loaded sound archive and its player. Bit 0 of mFlag is set while the
    // player is set up.
    struct CfSoundRecord {
        CfSoundRecord();

        /* 0x00 */ u16 mFlag;
        u8 field_0x02[0x02];
        /* 0x04 */ u8* mData; // sound data
        /* 0x08 */ u32 mDataSize; // aligned data size
        /* 0x0C */ u32 mBufferSize; // of the buffer that starts with the data
        /* 0x10 */ u32 mPlayerMemSize;
        /* 0x14 */ void* mPlayerMem;
        /* 0x18 */ u32 mWorkSize;
        /* 0x1C */ u32 mIndex; // of this record in CfSoundMan
        /* 0x20 */ u8* mFreeBuffer; // rest of the buffer after the sound data
        /* 0x24 */ u32 mFreeSize; // and its size
        /* 0x28 */ u32 mMemRegion; // -1: mPlayerMem is not to be freed
        /* 0x2C */ nw4r::snd::MemorySoundArchive mArchive;
        /* 0x17C */ nw4r::snd::SoundArchivePlayer mArchivePlayer;

        inline void shutdown(); // CfSoundRecord.cpp
        void releaseRecord();
        bool loadRecordBuffer(u8* data, u32 size, u32 bufSize);
        bool commitRecordSetup(void* work, u32 workSize, u32 playableCount);
        void setRecordFxSend(nw4r::snd::AuxBus bus, float volume);
        void tickRecordPlayer();
        int lookupSoundByParam(s32 target);
        u32 startSlotSound(s32 id, float volume, u32 fadeFrames, CfSoundSlot* slotParam);
        u32 startRecordSound(s32 sound, float volume, u32 fadeFrames);
        u32 startTableSound(u32 sound, const ml::CVec3* pos, float volume, float range);
        u32 playSoundSimple(s32 sound, u32 objectId, float volume, float range);
        void pauseRecordVoices(bool pause, int fade);
        void stopRecordVoices(s32 mode);
        void setSoundVolume(u32 slotId, u32 fadeFrames, float volume);
        void stopRecordSounds(s32 sound, u32 fadeFrames);
        void stopSound(u32 slotId, s32 fadeFrames);
        void pauseRecordSounds(s32 sound, u32 pauseFlag, u32 fadeFrames);
        void setSoundPan(u32 slotId, float pan);
        void applySlotGain(u32 slotId, u32 flags);
    };

    class CfSoundMan;
}
extern cf::CfSoundMan* gSoundManInstance;
namespace cf {
    // Sound manager singleton: two effect buses and 13 sound archives.
    class CfSoundMan {
    public:
        CfSoundMan();
        ~CfSoundMan();

        // Null before the manager exists (name-guess).
        static CfSoundRecord* getRecords() {
            return gSoundManInstance ? gSoundManInstance->mRecords : 0;
        }
        static FxSoundPair* getFx() {
            return gSoundManInstance ? &gSoundManInstance->mFx : 0;
        }

        static u32 playActorSound(u32 idx, u32 sound, u32 fadeFrames, u32 inEvent, float volume);

        static void stopSlotsByMask(u32 mask, int stopFlag);
        static CfSoundSlot* findSlotById(u32 id);
        static void sweepIdleSlots();
        static void resetAllSlots(s32 stopFlag);
        static void stopSlotsOfSound(u32 objectId, s32 fadeFrames);
        // Called when a sound cannot be started; does nothing.
        static void playFailHook();
        static void pauseMatchingSlot(nw4r::snd::SoundHandle& handle);
        static void destroy();
        static void updateAllRecords();
        static void bindRecordBuffer(u32 idx, void* data, u32 size, u32 bufSize);
        static void closeRecord(u32 idx);
        static void openRecordPlayer(u32 idx, u32 playableCount, void* work, u32 workSize);
        static u32 isRecordActive(u32 idx);
        static CfSoundSlot* touchSlotById(u32 id);
        // Sets the world position of a playing slot.
        static void writeSlotParam(u32 id, const ml::CVec3* pos);
        static u32 playRequest(u32 idx, u32 sound, u32 fadeFrames, float volume);
        static u32 playLinkedParam(u32 idx, u32 sound, const ml::CVec3* pos, float volume, float range);
        // Plays sound `a` on record `idx` for the actor with id `b`; returns the slot id.
        static u32 playActorParam(u32 idx, u32 sound, u32 objectId, float volume, float range);
        static void setSlotVolume(s32 idx, u32 slotId, u32 fadeFrames, float volume);
        static void stopSlotByMode(s32 idx, s32 sound, u32 fadeFrames);
        static void applySlotStop(s32 idx, u32 slotId, u32 fadeFrames);
        static void stopSoundSlots(u32 idx, u32 objectId, s32 fadeFrames);
        static void pauseSlotByMode(u32 idx, s32 sound, bool pause, u32 fadeFrames);
        static void setSlotPan(s32 idx, u32 slotId, float pan);
        static void writeSlotGain(s32 idx, u32 slotId, u32 flags);
        // Fades to the volume over fadeTime seconds.
        static void setMasterVolume(float volume, float fadeTime);
        static float getMasterVolume();
        static void stopAllModes(s32 mode);
        static void stopMaskedSlots(u32 mask, int stopFlag);
        static void pauseAllRecords(bool pause, int fade);
        static void applyFxSendAll(int idx, int fxType, float volume);
        static void clearFxEffect(u32 index, u32 frame);

        /* 0x00 */ u16 field_0x00;
        u8 field_0x02[0x02];
        /* 0x04 */ FxSoundPair mFx;
        /* 0x9FC */ CfSoundRecord mRecords[13];
    }; // size: 0x2944

    // A playing sound: 64 of them in gCfSoundSlots.
    struct CfSoundSlot {
        // name-guess: bits of mFlags.
        enum SlotFlag {
            SLOT_POSITIONED = 0x1, // volume and pan follow its position
            SLOT_AT_OBJECT = 0x2,
            SLOT_AT_POINT = 0x4, // at a point of its object
            SLOT_FIXED = 0x8,
            SLOT_LOOPS = 0x10 // starts again when it comes back into range
        };

        CfSoundSlot();

        /* 0x00 */ nw4r::snd::SoundHandle mHandle;
        /* 0x04 */ u16 mId;
        u8 field_0x06[0x02];
        /* 0x08 */ ml::CVec3 mPos;
        /* 0x14 */ u32 mSoundId; // id of the object the sound belongs to
        /* 0x18 */ f32 mRange;           // silent beyond this distance
        /* 0x1C */ f32 mVolume;
        /* 0x20 */ CfSoundRecord* mRecord;
        /* 0x24 */ u32 mSoundIndex;       // in the archive of mRecord
        /* 0x28 */ u16 field_0x28;
        /* 0x2A */ u16 mFlags; // 1 positional, 2 on an object, 4 on its point, 8 fixed, 0x10 looping
        /* 0x2C */ u16 mPointId;          // effect point of the object, 0 = none
        /* 0x2E */ s16 mRecordIndex;

        s32 readSlotPosition(ml::CVec3* out);
        void updateSlot();
        inline void release(); // CfSoundRecord.cpp
    };

    // Parameters of a stop or pause request.
    struct CfSoundPauseParam {
        /* 0x00 */ s32 mSoundId; // -1 for all
        /* 0x04 */ u16 mFadeFrames;
        u8 field_0x06[0x02];
        /* 0x08 */ u32 mPause; // pause or resume
        /* 0x0C */ u32 field_0x0C;
    };
}

namespace cf {
    struct CfSoundSlotTable {
        CfSoundSlot mSlots[64];
    };
}
extern cf::CfSoundSlotTable gCfSoundSlots;



extern cf::CfSoundPauseParam gCfSoundPauseParam;
extern float gSoundMasterVolume;
extern u16 gSoundSlotIdCounter;
extern u8 gSoundSystemInitFlag;


class CScn;
