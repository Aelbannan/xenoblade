#pragma once

#include <types.h>

namespace nw4r { namespace snd { namespace detail { class BasicSound; } } }

namespace cf {

class CfObjectMove;

// Base of what loads the files of an object (CfResObjImpl, CfResTboxImpl, CfResPcImpl, CfResReloadImpl).
class CfResImpl {
public:
    // name-guess: the bits of CfObject::mLoadFlags for the parts of an object. 0x4000 has no part.
    enum { LOAD_MASK_PARTS = 0x002773F0 };

    CfResImpl(CfObjectMove* parent)
        : mObject(parent), mLoadDelay(0.0f), mState(0), mEntryIndex(-1), mEntryNo(0), mSharedSlot(-1) {}
    CfResImpl() : mLoadDelay(0.0f), mState(0), mEntryIndex(-1), mEntryNo(0), mSharedSlot(-1) {}

    /* 0x00 */ CfObjectMove* mObject; // owning object
    /* 0x04 */ f32 mLoadDelay;        // name-guess: enemies wait this long before the model is built
    /* 0x08 */ u16 mState;            // row of the state table run by update()
    /* 0x0A */ s16 mEntryIndex;       // ResInfoEntry::mRow of its files (characters: their row in the table), -1 = none
    /* 0x0C */ u16 mEntryNo;          // ResInfoEntry::mEntryNo of its file (characters: of the head), 0 = none
    /* 0x0E */ s16 mSharedSlot;       // name-guess: 0..2, see ResInfoEntry::mSharedSlot; -1 = none

    // The virtual names are name-guesses from what the derived classes do.
    virtual ~CfResImpl() {}                                     // 0x08
    virtual void update() = 0;                                  // 0x0C: run the handler of mState
    virtual void countEntryUsers() {}                           // 0x10: count this object in its table entries
    virtual bool isReady() const = 0;                            // 0x14: models built, last state reached
    virtual bool isModelLoaded() const { return isReady(); }     // 0x18: also while waiting for mLoadDelay
    virtual void setupModel() {}                                // 0x1C: name, impl event and scale after a load
    virtual int getObjectTypeMask() = 0;                        // 0x20: CfObject::mKindFlags type bits served
    virtual void cancelRequests() {}                            // 0x24: cancel all pending reads
    virtual void release() {}                                   // 0x28: drop the models, start over
    virtual void forceReload() {}                               // 0x2C: invalidate the entry, then release
    virtual void setResId(int index, u32 value) = 0;            // 0x30
    virtual u32 getResId(int index) = 0;                        // 0x34
    virtual int requestBattleMotion() { return 0; }             // 0x38
    virtual int requestWeapon(u32 id, u32 hand) { return 0; }   // 0x3C
    virtual void setSuspended(int suspended) {}                 // 0x40
    virtual void releaseEffectRes() {}                          // 0x44
    virtual int requestModel(u32 id) { return 0; }              // 0x48
    virtual int requestMotion(int id) { return 0; }             // 0x4C
    virtual int requestWeaponMotion(int id) { return 0; }       // 0x50
    virtual void playSound(int soundId, int relayId, int priority, f32 volume, f32 maxVolume) = 0; // 0x54
    virtual void stopSound(int soundId, int fade) {}            // 0x58
    virtual void pauseSound(int soundId, bool pause, int fade) {} // 0x5C
    virtual int getSoundRecord() const = 0;                     // 0x60: CfSoundMan record, -1 = none
    virtual int vfunc64() { return 0; }                         // 0x64: 1 for CfResReloadImpl, never called
    virtual int getSizeUnits() { return 1; }                    // 0x68: weight in units of 0xBD000 bytes
};

} // namespace cf
