#ifndef CF_OBJECT_ENE_HPP
#define CF_OBJECT_ENE_HPP

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CArtsParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

// CfResReloadImpl is only referenced as a pointer member (field_0x3f4c) below,
// so a forward declaration suffices. Including CfResReloadImpl.hpp here would
// duplicate the extern "C" func_800BB618 declaration (CfObjectMove.hpp already
// declares it with a different parameter type) and break every TU that pulls
// both headers (MWCC: illegal function overloading).
namespace cf {
class CfResReloadImpl;
struct CfResReloadParent;
}

namespace cf {

// size: 0x45D0
//
// Retail __vt__Q22cf11CfObjectEne (0x5E4 bytes, four groups like
// CfObjectActor's). Overrides of CfObjectMove-chain slots get an @16028@
// thunk in the +0x3E9C group plus a direct slot appended at the tail
// (0x5D4..0x5DC, in declaration order); the destructor reuses the
// CfObjectActor tail slot 0x5A0, and the two CActorParam overrides reuse
// their offset-0 slots.
class CfObjectEne : public CfObjectActor {
public:
    CfObjectEne();
    virtual ~CfObjectEne();                       //0x5A0 (CfObject slot 0x54)
    virtual int CfObject_initialize(CfObjectImpl* impl);       //0x5D4 (CfObject slot 0x58: initialise)
    virtual void CfObject_UnkVirtualFunc4();      //0x5D8 (CfObject slot 0x60: per-frame update)
    virtual void CObjectParam_UnkVirtualFunc4();  //0x5DC (CObjectParam slot 0x48: load parameters)
    virtual void initEnemyBdatParams();           //0x5E0
    virtual void CActorParam_UnkVirtualFunc166(); //0x32C (arts-set loader)
    virtual void CActorParam_UnkVirtualFunc167(); //0x330 (attack-set loader)

    void applyEnemyReward();
    u32 getEneBdatColumn(const char* column);
    u32 getEneBdatByIndex(const char* col, u32 index);
    u16 get_u16_45C0();
    void SetField45C4(u16 val);
    void SetField45C8(u16 val);
    u16 GetField45C6();

    //0x0000-0x45C0: CfObjectActor
    u16 field_0x45c0;
    u16 field_0x45c2;
    u16 field_0x45c4;
    u16 field_0x45c6;
    u16 field_0x45c8;
    u16 field_0x45ca;
    f32 field_0x45cc;

    // Const flag test on +0x45CA: a const-path load is not CSE-merged with a
    // later non-const read-modify-write (retail reloads the halfword).
    u16 testFlags45CA(u16 mask) const { return field_0x45ca & mask; }
};

// 0xC0-byte block copied by CActorParam_UnkVirtualFunc146: retail copies
// [src+0x0, +0xC0) -> [this+0x1928, +0x19E8), i.e. the 8-entry
// CActorParam_UnkStruct5 array (stride 0x18; 8 * 0x18 = 0xC0). The retail
// `addi r5, r3, 0x1924` + 4/8 displacements are the off-4 canonical form.
struct CActorParamUnk1928Block {
    u8 data[0xC0];
};

    // Addressable raw-column holder for initEnemyBdatParams: full-word store of the
    // getBdatStringColumnValue result, punned u16 read on reload (retail's
    // stw-then-lhz pair around the slot +0xF0 vcall).
    union CfEneColNarrow {
        u32 w;
        u16 h;
        u8 b;
    };


    // 0x34-byte stack buffer built by loadEnemyParams and passed to the +0x8
    // CBattleState subobject vtable slot +0x18 (same shape as CfActor179Buf;
    // the retail writes the +0x08 word with a full 32-bit store).
    struct CfEneSetupBuf {
        u32 field_0x0;   // 0x00 (this->3F10)
        u32 field_0x4;   // 0x04 (= 0)
        u32 field_0x8;   // 0x08 (0x2000 first build / 0 second build)
        u16 field_0xC;   // 0x0C (this->1634 / 0xC3)
        u32 field_0x10;  // 0x10 (this->163C / kind count)
        u16 field_0x14;  // 0x14 (this->1638)
        u16 field_0x16;  // 0x16 (this->1640)
        u16 field_0x18;  // 0x18 (this->1644)
        u8 _pad1A[0x20 - 0x1A];
        f32 field_0x20;  // 0x20 (= 0.0f)
        u8 _pad24[0x30 - 0x24];
        u32 field_0x30;  // 0x30 (= 1)
    };

} // namespace cf

#endif
