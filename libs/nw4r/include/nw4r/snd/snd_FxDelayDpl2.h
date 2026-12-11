#ifndef NW4R_SND_FX_DELAY_DPL2_H
#define NW4R_SND_FX_DELAY_DPL2_H
#include <nw4r/types_nw4r.h>

#include <nw4r/snd/snd_AxfxImpl.h>
#include <nw4r/snd/snd_FxBase.h>

#include <revolution/AXFX.h>

namespace nw4r {
namespace snd {

namespace detail {

struct FxDelayParam {
    FxDelayParam()
        : delay(160.0f), feedback(0.4f), outGain(1.0f), delayTimeMax(160.0f),
          iir(1.0f) {}

    f32 delay;        // at 0x0 => delayTime
    f32 feedback;     // at 0x4
    f32 outGain;      // at 0x8
    f32 delayTimeMax; // at 0xC => delayTimeMax
    f32 iir;          // at 0x10
};

} // namespace detail

class FxDelayDpl2 : public FxBase {
public:
    FxDelayDpl2();

    virtual ~FxDelayDpl2() {
        Shutdown();
        ReleaseWorkBuffer();
    } // at 0x8 (inline; unused here so discarded, like retail)

    virtual bool StartUp();  // at 0xC
    virtual void Shutdown(); // at 0x10

    virtual void UpdateBuffer(int channels, void** ppBuffer, u32 size,
                              SampleFormat format, f32 sampleRate,
                              OutputMode mode); // at 0x14

    virtual bool AssignWorkBuffer(void* pBuffer, u32 size); // at 0x18
    virtual void ReleaseWorkBuffer();                       // at 0x1C

    u32 GetRequiredMemSize();
    bool SetParam(const detail::FxDelayParam& rParam);
    void OnChangeOutputMode();

private:
    // Work-buffer memory state, kept flat so the param mirrors at +0x1C can
    // overlap where a nested AxfxImpl would place mIsActive.
    bool mIsActive;  // at 0xC
    int mOutputMode; // at 0x10
    MEMiHeapHead* mHeap; // at 0x14
    u32 mAllocCount;     // at 0x18

    detail::FxDelayParam mParam; // at 0x1C

    AXFX_DELAY_EXP mDelayExp;       // at 0x30
    AXFX_DELAY_EXP_DPL2 mDelayExpDpl2; // at 0x88

    detail::AxfxImpl* GetAxfxImpl() {
        return reinterpret_cast<detail::AxfxImpl*>(&mHeap);
    }
};

} // namespace snd
} // namespace nw4r

#endif
