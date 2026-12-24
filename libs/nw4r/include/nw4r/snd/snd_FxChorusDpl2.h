#ifndef NW4R_SND_FX_CHORUS_DPL2_H
#define NW4R_SND_FX_CHORUS_DPL2_H
#include <nw4r/types_nw4r.h>

#include <nw4r/snd/snd_AxfxImpl.h>
#include <nw4r/snd/snd_FxBase.h>

#include <revolution/AXFX.h>

namespace nw4r {
namespace snd {

namespace detail {

// Parameters set through SetParam.
struct FxChorusParam {
    FxChorusParam()
        : delayTime(10.0f), depth(0.5f), rate(1.0f), feedback(0.0f),
          outGain(1.0f) {}

    f32 delayTime; // 0x0
    f32 depth;     // 0x4
    f32 rate;      // 0x8
    f32 feedback;  // 0xC
    f32 outGain;   // 0x10
};

}  // namespace detail

class FxChorusDpl2 : public FxBase {
public:
    FxChorusDpl2();

    virtual ~FxChorusDpl2() {
        Shutdown();
        ReleaseWorkBuffer();
    } // at 0x8

    virtual bool StartUp();  // at 0xC
    virtual void Shutdown(); // at 0x10

    virtual void UpdateBuffer(int channels, void** ppBuffer, u32 size,
                              SampleFormat format, f32 sampleRate,
                              OutputMode mode); // at 0x14

    virtual void OnChangeOutputMode(); // at 0x18

    virtual bool AssignWorkBuffer(void* pBuffer, u32 size); // at 0x1C
    virtual void ReleaseWorkBuffer();                       // at 0x20

    u32 GetRequiredMemSize();
    bool SetParam(const detail::FxChorusParam& rParam);

private:
    // The embedded heap sub-object occupies only {mHeap, mAllocCount};
    // detail::AxfxImpl's mIsActive member is not represented here (this class
    // keeps its own active flag at 0xC) and the AxfxImpl methods called on it
    // (HookAlloc/RestoreAlloc/GetHeapTotalSize/...) only touch those two fields.
    struct WorkHeap {
        WorkHeap() : mHeap(NULL), mAllocCount(0) {}

        MEMiHeapHead* mHeap; // at 0x14
        u32 mAllocCount;     // at 0x18
    };

    bool mIsActive;          // at 0xC
    s32 mOutputMode;         // at 0x10
    WorkHeap mWorkHeap;      // at 0x14
    detail::FxChorusParam mParam; // at 0x1C
    AXFX_CHORUS_EXP mMono;   // at 0x30
    AXFX_CHORUS_EXP_DPL2 mDpl2; // at 0xD0

    detail::AxfxImpl* GetImpl() {
        return reinterpret_cast<detail::AxfxImpl*>(&mWorkHeap);
    }
};

} // namespace snd
} // namespace nw4r

#endif
