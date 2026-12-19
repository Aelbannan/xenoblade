// Auto-scaffolded catalog TU for kyoshin/cf/code_801C2C14
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/code_801C2C14.hpp"

#include <new>

#include <nw4r/db/db_assert.h>

namespace nw4r {
namespace snd {
namespace detail {

// Minimal view of the nw4r AxManager (the real class lives in the nw4r snd
// unit; member names resolve through the symbol map).  The per-bus fade
// volume array at 0x54 (16-byte MoveValue entries) is read directly by the
// effect-apply code to refuse starting an effect while a bus fade is running.
class AxManager {
public:
    struct FadeVolume {
        f32 mOrigin;   // 0x00
        f32 mTarget;   // 0x04
        int mFrame;    // 0x08
        int mCounter;  // 0x0C

        bool IsFinished() const { return mCounter >= mFrame; }
    };

    static AxManager& GetInstance();
    void ClearEffect(AuxBus bus, int frame);
    bool AppendEffect(AuxBus bus, FxBase* pFx);

private:
    int mOutputMode;         // 0x00
    u8* mZeroBufferAddress;  // 0x04
    u8 mPad08[0x10];         // 0x08..0x17
    u8 mPad18[0x38];         // 0x18..0x4F
    s32 mResetReadyCounter;  // 0x50

public:
    FadeVolume mAuxFadeVolume[3]; // 0x54
};

} // namespace detail

} // namespace snd
} // namespace nw4r

// SDA2 default-FX parameter constants (this TU's .sdata2 pool). Referenced by
// name so the SDA21 relocations match the stripped retail object.

// Panic() arguments: retail keeps these assert strings in this TU's .data
// (the AxManager bus-range assertion inlined into applyFxSlotEffect).
char sAxManagerBusBoundsFmt[] = "bus is out of bounds(%d)\n%d <= bus < %d not satisfied.";
char sAxManagerFileName[] = "AxManager.h";


namespace {

// Shared "clear effect on a slot" helper used by the slot & pair dtors and by
// clearFxSlotEffect. Inlined at every call site to reproduce the retail inline
// expansion (ClearEffect + by-type ReleaseWorkBuffer + deactivate).
inline void ClearSlotEffect(FxSoundSlot* slot) {
    if (!slot->mActive)
        return;
    nw4r::snd::detail::AxManager::GetInstance()
        .ClearEffect((nw4r::snd::AuxBus)slot->mBusId, 0);
    if (slot->mFxType == 0)
        slot->mReverb.ReleaseWorkBuffer();
    else if (slot->mFxType == 1)
        slot->mChorus.ReleaseWorkBuffer();
    else if (slot->mFxType == 2)
        slot->mDelay.ReleaseWorkBuffer();
    slot->mActive = 0;
}

} // namespace

// FX-slot constructor: the parameter blocks take the nw4r defaults and the
// three DPL2 effects are constructed (member order), then the slot header is
// cleared and the game's tuned parameters are written.
FxSoundSlot::FxSoundSlot() {
    memset(&mActive, 0, 0xC);

    mReverbParam.iirType = 5;
    mReverbParam.preDelayTimeMax = 0.06f;
    mReverbParam.preDelayTime = 0.02f;
    mReverbParam.fusedMode = 3;
    mReverbParam.fusedTime = 4.0f;
    mReverbParam.coloration = 0.6f;
    mReverbParam.damping = 0.6f;
    mReverbParam.earlyGain = 0.2f;
    mReverbParam.fusedGain = 0.8f;
    mReverbParam.outGain = 0.9f;
    mChorusParam.delayTime = 25.0f;
    mChorusParam.depth = 0.5f;
    mChorusParam.rate = 1.0f;
    mChorusParam.feedback = 0.0f;
    mChorusParam.outGain = 1.0f;
    mDelayParam.delayTimeMax = 250.0f;
    mDelayParam.delay = 200.0f;
    mDelayParam.feedback = 0.6f;
    mDelayParam.outGain = 0.7f;
    mDelayParam.iir = 1.0f;
}





// FX-slot destructor: clears any active effect; the three DPL2 members are
// then destroyed (their inline dtors shut down and release the work buffer).
FxSoundSlot::~FxSoundSlot() {
    ClearSlotEffect(this);
}

// Applies an FX effect to one slot object (retail applyFxSlotEffect).
//
// 1. If the slot already has an active effect, clears it (ClearEffect plus the
//    matching DPL2 sub-object's ReleaseWorkBuffer) and deactivates the slot.
// 2. Refuses to run while the AxManager's per-bus fade volume is mid-fade
//    (IsFinished() false) - the retail returns 0 in that case.
// 3. Pushes the stored parameter block into the chosen DPL2 sub-object, then
//    starts it with (memSize, size) and appends it to the bus effect chain.
bool applyFxSlotEffect(FxSoundSlot* self, u32 fxType, u32 memSize, u32 size) {
    // The retail builds a {&mReverb, &mChorus, &mDelay} address array on the
    // stack and indexes it by fxType (lwzx); kept as an explicit local array
    // to reproduce that shape.  `pFx` is the pointer handed to AppendEffect.
    nw4r::snd::FxBase* pFxList[3] = { &self->mReverb, &self->mChorus, &self->mDelay };
    u32 busId;
    nw4r::snd::FxBase* pFx = pFxList[fxType];

    if (self->mActive) {
        nw4r::snd::detail::AxManager::GetInstance()
            .ClearEffect((nw4r::snd::AuxBus)self->mBusId, 0);
        if (self->mFxType == 0) {
            self->mReverb.ReleaseWorkBuffer();
        } else if (self->mFxType == 1) {
            self->mChorus.ReleaseWorkBuffer();
        } else if (self->mFxType == 2) {
            self->mDelay.ReleaseWorkBuffer();
        }
        self->mActive = 0;
    }

    busId = self->mBusId;
    nw4r::snd::detail::AxManager& mgr = nw4r::snd::detail::AxManager::GetInstance();
    bool busOk = false;
    if (busId <= 2) {
        busOk = true;
    }
    if (!busOk) {
        nw4r::db::Panic(sAxManagerFileName, 0x6e, sAxManagerBusBoundsFmt, busId, 0, 3);
    }
    if (!mgr.mAuxFadeVolume[busId].IsFinished()) {
        return 0;
    }

    if (fxType == 0) {
        self->mReverb.SetParam(self->mReverbParam);
        self->mReverb.GetRequiredMemSize();
        self->mActive = memSize;
        self->mWorkBufferSize = size;
        self->mFxType = fxType;
        self->mReverb.AssignWorkBuffer(reinterpret_cast<void*>(memSize), size);
    } else if (fxType == 1) {
        self->mChorus.SetParam(self->mChorusParam);
        self->mChorus.GetRequiredMemSize();
        self->mActive = memSize;
        self->mWorkBufferSize = size;
        self->mFxType = fxType;
        self->mChorus.AssignWorkBuffer(reinterpret_cast<void*>(memSize), size);
    } else if (fxType == 2) {
        self->mDelay.SetParam(self->mDelayParam);
        self->mDelay.GetRequiredMemSize();
        self->mActive = memSize;
        self->mWorkBufferSize = size;
        self->mFxType = fxType;
        self->mDelay.AssignWorkBuffer(reinterpret_cast<void*>(memSize), size);
    }

    return nw4r::snd::detail::AxManager::GetInstance()
        .AppendEffect((nw4r::snd::AuxBus)self->mBusId, pFx);
}

// Two-slot holder: the slots drive aux buses A (0) and B (1).
FxSoundPair::FxSoundPair() {
    mSlot[0].mBusId = 0;
    mSlot[1].mBusId = 1;
}

// Clears both slots' active effects before the slot array is destroyed.
FxSoundPair::~FxSoundPair() {
    ClearSlotEffect(&mSlot[0]);
    ClearSlotEffect(&mSlot[1]);
}

// Clears the effect on slots[index]; returns whether the slot was active.
int clearFxSlotEffect(FxSoundSlot* slots, int index, int frame) {
    int result;
    FxSoundSlot* slot;
    slot = &slots[index];
    result = (slot->mActive != 0);
    if (slot->mActive) {
        nw4r::snd::detail::AxManager::GetInstance()
            .ClearEffect((nw4r::snd::AuxBus)slot->mBusId, frame);
        if (frame == 0) {
            if (slot->mFxType == 0)
                slot->mReverb.ReleaseWorkBuffer();
            else if (slot->mFxType == 1)
                slot->mChorus.ReleaseWorkBuffer();
            else if (slot->mFxType == 2)
                slot->mDelay.ReleaseWorkBuffer();
            slot->mActive = 0;
        }
    }
    return result;
}

// Forwards the "apply effect" request for slots[index] to applyFxSlotEffect.
bool func_801C358C(FxSoundSlot* slots, int idx, int fxType, u32 memSize, u32 size) {
    return applyFxSlotEffect(&slots[idx], fxType, memSize, size);
}
