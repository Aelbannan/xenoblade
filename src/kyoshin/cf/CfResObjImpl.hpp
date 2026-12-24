#pragma once

#include <types.h>
#include "kyoshin/cf/CfResImpl.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

#include <nw4r/snd/snd_BasicSound.h>
class CScnItemModel; // fwd; real owner of parent+0x98 model (hot header)

namespace cf {

class CfObjectMove;      // fwd; CfObjectMove_initAnimTarget operand (real def in object/CfObjectMove.hpp)

// Slot entry returned by CfSoundMan_TouchSlotById (CfSoundMan slot lookup); +0x00 holds
// the active sound object, which playSound calls SetPlayerPriority on.
// cf::CfResObjImpl - plain-object resource impl (retail __vt__ at .data
// 0x80530F44: RTTI + 0 + 25 slots; base list names cf::CfResImpl).
class CfResObjImpl : public CfResImpl {
public:
    CfResObjImpl(CfObjectMove* parent);
    virtual ~CfResObjImpl() {}                                                  // 0x08
    virtual void update();                                                      // 0x0C
    virtual int isReady() const;                                                // 0x14
    virtual int getObjectTypeMask();                                            // 0x20
    virtual void setResId(int index, u32 value) {                               // 0x30
        if (index < 2) {
            mResIds[index] = value;
        }
    }
    virtual u32 getResId(int index);                                            // 0x34
    virtual void playSound(int soundId, int arg3, int priority, f32 volume, f32 maxVolume); // 0x54
    virtual int getSoundRecord() const;                                         // 0x60

    // State handlers run by update (name-guesses).
    void load();
    void idle();

    /* 0x14 */ u32 mResIds[2]; // resource tokens: 0 = motion, 1 = model
};

} // namespace cf

// ---------------------------------------------------------------------------
// C-ABI imports (retail unmangled names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------

#include "kyoshin/cf/IResInfo.hpp"  // ResInfoEntry, CfRes_findEntryById

// CfRes_getInstPtr170: return the manager's +0x170 region (entry-table base) if
// the CfRes manager exists (CfRes.cpp).
namespace cf { class CfObjectModel; } class CScnItemModelNw4r;
#include "kyoshin/cf/CMcaFile.hpp"
class CScn;
CScn* CfRes_getScene();
// (initAnimTarget moved to cf::CfObjectMove::initAnimTarget)
void CfObjectMove_setRegionAttached(void* parent, int flag);
#include "kyoshin/cf/CfSoundMan.hpp"

