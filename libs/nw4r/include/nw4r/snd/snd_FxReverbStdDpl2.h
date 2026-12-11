#ifndef NW4R_SND_FX_REVERB_STD_DPL2_H
#define NW4R_SND_FX_REVERB_STD_DPL2_H
#include <nw4r/types_nw4r.h>

#include <nw4r/snd/snd_AxfxImpl.h>
#include <nw4r/snd/snd_FxBase.h>

#include <revolution/AXFX.h>

namespace nw4r {
namespace snd {

namespace detail {

// The parameter blob consumed by SetParam and stored as mParam. Lives in
// detail so the SetParam mangled name matches retail
// (SetParam__...FRCQ44nw4r3snd6detail16FxReverbStdParam).
struct FxReverbStdParam {
    FxReverbStdParam()
        : preDelayTime(0.02f), fusedTime(3.0f), coloration(0.6f), damping(0.4f),
          outGain(1.0f), iirType(5), preDelayTimeMax(0.02f), fusedMode(0),
          earlyGain(0.0f), fusedGain(1.0f) {}

    f32 preDelayTime;     // 0x0
    f32 fusedTime;        // 0x4
    f32 coloration;       // 0x8
    f32 damping;          // 0xC
    f32 outGain;          // 0x10
    u32 iirType;          // 0x14
    f32 preDelayTimeMax;  // 0x18
    u32 fusedMode;        // 0x1C
    f32 earlyGain;        // 0x20
    f32 fusedGain;        // 0x24
};

} // namespace detail

// Retail .sdata2 float constants referenced by name so the SDA21 relocations
// match the stripped retail object (MWCC_CASES §1b float pools).

// FxReverbStdDpl2's vtable is emitted by MWCC from this real FxBase-derived
// class; the retail deleting dtor is defined in kyoshin/cf/code_801C2C14.cpp.
class FxReverbStdDpl2 : public FxBase {
public:
    FxReverbStdDpl2();

    virtual ~FxReverbStdDpl2() { Shutdown(); ReleaseWorkBuffer(); }

    virtual bool StartUp();  // vtable 0xC
    virtual void Shutdown(); // vtable 0x10

    virtual void UpdateBuffer(int channels, void** ppBuffer, u32 size,
                              SampleFormat format, f32 sampleRate,
                              OutputMode mode); // vtable 0x14

    virtual void OnChangeOutputMode(); // vtable 0x18

    virtual bool AssignWorkBuffer(void* pBuffer, u32 size); // vtable 0x1C
    virtual void ReleaseWorkBuffer();                       // vtable 0x20

    u32 GetRequiredMemSize();
    bool SetParam(const detail::FxReverbStdParam& rParam);

private:
    bool mIsActive;                   // 0xC
    s32 mOutputMode;                  // 0x10
    MEMiHeapHead* mHeap;              // 0x14
    u32 mAllocCount;                  // 0x18
    detail::FxReverbStdParam mParam;  // 0x1C (0x28 bytes -> 0x44)
    AXFX_REVERBSTD_EXP mMono;         // 0x44 (0xE8 bytes)
    AXFX_REVERBSTD_EXP_DPL2 mDpl2;    // 0x12C (0x104 bytes)

    detail::AxfxImpl* GetImpl() {
        return reinterpret_cast<detail::AxfxImpl*>(&mHeap);
    }
};

} // namespace snd
} // namespace nw4r

#endif
