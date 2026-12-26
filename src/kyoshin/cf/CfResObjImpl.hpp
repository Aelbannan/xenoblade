#pragma once

#include <types.h>
#include "kyoshin/cf/CfResImpl.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

#include <nw4r/snd/snd_BasicSound.h>
class CScnItemModel; // fwd; real owner of parent+0x98 model (hot header)

namespace cf {

class CfObjectMove;      // kyoshin/cf/object/CfObjectMove.hpp

// Resource driver of a plain object.
class CfResObjImpl : public CfResImpl {
public:
    // name-guess: values of mState, rows of the table that update() runs.
    enum State {
        STATE_NONE = 0, // no function
        STATE_LOAD = 1,
        STATE_READY = 2,
        STATE_COUNT = 3
    };

    CfResObjImpl(CfObjectMove* parent);
    virtual ~CfResObjImpl() {}                                                  // 0x08
    virtual void update();                                                      // 0x0C
    virtual bool isReady() const;                                                // 0x14
    virtual int getObjectTypeMask();                                            // 0x20
    virtual void setResId(int index, u32 value) {                               // 0x30
        if (index < 2) {
            mResIds[index] = value;
        }
    }
    virtual u32 getResId(int index);                                            // 0x34
    virtual void playSound(int soundId, int relayId, int priority, f32 volume, f32 maxVolume); // 0x54
    virtual int getSoundRecord() const;                                         // 0x60

    // State handlers run by update (name-guesses).
    void load();
    void idle();

    /* 0x14 */ u32 mResIds[2]; // resource tokens: 0 = motion, 1 = model
};

} // namespace cf

#include "kyoshin/cf/IResInfo.hpp"  // ResInfoEntry, ResInfoEntry::findEntryById

namespace cf { class CfObjectModel; } class CScnItemModelNw4r;
#include "kyoshin/cf/CMcaFile.hpp"
class CScn;
#include "kyoshin/cf/CfSoundMan.hpp"

