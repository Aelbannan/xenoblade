#pragma once

#include <types.h>

namespace nw4r { namespace snd { namespace detail { class BasicSound; } } }

namespace cf {

struct SoundSlotEntry {
    /* 0x00 */ nw4r::snd::detail::BasicSound* field_00;
    u8 field_04[0x26];
    /* 0x2A */ u16 field_2A;
};

struct CfResFindEntry {
    u8 field_00[0x0C];
    /* 0x0C */ u32 field_0C;
};

class CfObjectMove;

// Abstract base of the cf resource-impl family (CfResObjImpl, CfResTboxImpl,
// CfResPcImpl, CfResReloadImpl). Retail RTTI: every derived base list names
// "cf::CfResImpl" (CfResObjImpl.o .sdata). The data members come first, so
// MWCC places the vptr after them at +0x10.
//
// The default bodies are in-class: MWCC emits them as weak copies after the
// first CfObjectMove function that calls them (retail CfObjectMove.o), and the
// rest at the CfResObjImpl.o tail (ZeroStubA/ZeroStubB/Noop_CD64 survive
// there). Slots every derived class overrides are pure.
class CfResImpl {
public:
    CfResImpl(CfObjectMove* parent)
        : field_00(parent), field_04(0.0f), field_08(0), field_0A(-1), field_0C(0), field_0E(-1) {}
    CfResImpl() : field_04(0.0f), field_08(0), field_0A(-1), field_0C(0), field_0E(-1) {}

    /* 0x00 */ CfObjectMove* field_00; // owning object
    /* 0x04 */ f32 field_04;
    /* 0x08 */ u16 field_08; // state (PMTF dispatch index)
    /* 0x0A */ s16 field_0A; // state (-1 = invalid)
    /* 0x0C */ u16 field_0C;
    /* 0x0E */ s16 field_0E; // state (-1 = invalid)

    virtual ~CfResImpl() {}                                     // 0x08
    virtual void ResObj_DispatchState_CCE0() = 0;               // 0x0C
    virtual void CfResObj_noop10() {}                           // 0x10
    virtual int ResObj_IsInUse_C860() const = 0;                // 0x14
    virtual int CfObjectMove_relaySubB0Slot14() const { return ResObj_IsInUse_C860(); } // 0x18
    virtual void ResObj_Noop_CD64() {}                          // 0x1C
    virtual int ResObj_DefaultParam_C880() = 0;                 // 0x20
    virtual void CfResObj_noop24() {}                           // 0x24
    virtual void CfResObj_noop28() {}                           // 0x28
    virtual void CfResObj_noop2C() {}                           // 0x2C
    virtual void ResObj_SetWork_CD68(int index, u32 value) = 0; // 0x30
    virtual u32 ResObj_GetWork_CCBC(int index) = 0;             // 0x34
    virtual int CfResObj_false38() { return 0; }                // 0x38
    virtual int CfResObj_unk3C(u32 id, u32 flag) { return 0; }  // 0x3C
    virtual void CfResObj_noop40(int arg) {}                    // 0x40
    virtual void CfResObj_noop44() {}                           // 0x44
    virtual int CfResObj_unk48(u32 arg) { return 0; }           // 0x48
    virtual int CfResObj_unk4C(int arg) { return 0; }           // 0x4C
    virtual int ResObj_ZeroStubB_CD5C(int arg) { return 0; }    // 0x50
    virtual void ResObj_NotifySound_C888(int arg2, int arg3, int arg4, f32 f1, f32 f2) = 0; // 0x54
    virtual void CfResObj_noop58(int arg2, int arg3) {}         // 0x58
    virtual void CfResObj_unk5C(int arg2, bool arg3, int arg4) {} // 0x5C
    virtual int ResObj_PollActive_C950() const = 0;             // 0x60
    virtual int ResObj_ZeroStubA_CD54() { return 0; }           // 0x64
    virtual int CfResObj_true68() { return 1; }                 // 0x68
};

} // namespace cf
