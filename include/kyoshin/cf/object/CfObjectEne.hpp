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

    //0x0000-0x45C0: CfObjectActor
    u16 field_0x45c0;
    u16 field_0x45c2;
    u16 field_0x45c4;
    u16 field_0x45c6;
    u16 field_0x45c8;
    u16 field_0x45ca;
    f32 field_0x45cc;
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


    // --- CActorParam copyArtsSetBlock/copyAtkSetBlock record structs ---
    // The 0x84 field block copied verbatim per record by both loaders
    // (strcpy 'name' + strlen stored at +0x20, then the typed fields; the
    // +0x84 vtable word is skipped). Stride 0x88 for the 6 attack records
    // at +0x2750, stride 0x8C for the 24 arts records at +0x1A20 (the arts
    // loader additionally copies the u32 at +0x88).
    struct CfEneAttackEntry {
        char name[0x20]; // 0x00 (strcpy/strlen target)
        u32 field_0x20;  // 0x20 strlen result
        u32 field_0x24;  // 0x24
        u16 field_0x28;  // 0x28
        u8  field_0x2A;  // 0x2A
        u8  field_0x2B;  // 0x2B
        f32 field_0x2C;  // 0x2C
        f32 field_0x30;  // 0x30
        s16 field_0x34;  // 0x34
        s16 field_0x36;  // 0x36
        u32 field_0x38;  // 0x38
        u16 field_0x3C;  // 0x3C
        u8  field_0x3E;  // 0x3E
        u16 field_0x40;  // 0x40
        u8  field_0x42;  // 0x42
        u8  field_0x43;  // 0x43
        u8  field_0x44;  // 0x44
        u16 field_0x46;  // 0x46
        u16 field_0x48;  // 0x48
        s16 field_0x4A;  // 0x4A
        s16 field_0x4C;  // 0x4C
        f32 field_0x50;  // 0x50
        f32 field_0x54;  // 0x54
        u16 field_0x58;  // 0x58
        u16 field_0x5A;  // 0x5A
        u16 field_0x5C;  // 0x5C
        u16 field_0x5E;  // 0x5E
        f32 field_0x60;  // 0x60
        u16 field_0x64;  // 0x64
        u8  field_0x66;  // 0x66
        u8  field_0x67;  // 0x67
        s16 field_0x68;  // 0x68
        s16 field_0x6A;  // 0x6A
        u32 field_0x6C;  // 0x6C
        u8  field_0x70;  // 0x70
        u16 field_0x72;  // 0x72
        u16 field_0x74;  // 0x74
        u8  field_0x76;  // 0x76
        u8  field_0x77;  // 0x77
        u32 field_0x78;  // 0x78
        f32 field_0x7C;  // 0x7C
        f32 field_0x80;  // 0x80
        u32 field_0x84;  // 0x84 (skipped by the loader copy)
    };

    // Arts record (stride 0x8C): the +0x88 word is copied by Func120.
    struct CfEneArtsEntry {
        char name[0x20]; // 0x00 (strcpy/strlen target)
        u32 field_0x20;  // 0x20 strlen result
        u32 field_0x24;  // 0x24
        u16 field_0x28;  // 0x28
        u8  field_0x2A;  // 0x2A
        u8  field_0x2B;  // 0x2B
        f32 field_0x2C;  // 0x2C
        f32 field_0x30;  // 0x30
        s16 field_0x34;  // 0x34
        s16 field_0x36;  // 0x36
        u32 field_0x38;  // 0x38
        u16 field_0x3C;  // 0x3C
        u8  field_0x3E;  // 0x3E
        u16 field_0x40;  // 0x40
        u8  field_0x42;  // 0x42
        u8  field_0x43;  // 0x43
        u8  field_0x44;  // 0x44
        u16 field_0x46;  // 0x46
        u16 field_0x48;  // 0x48
        s16 field_0x4A;  // 0x4A
        s16 field_0x4C;  // 0x4C
        f32 field_0x50;  // 0x50
        f32 field_0x54;  // 0x54
        u16 field_0x58;  // 0x58
        u16 field_0x5A;  // 0x5A
        u16 field_0x5C;  // 0x5C
        u16 field_0x5E;  // 0x5E
        f32 field_0x60;  // 0x60
        u16 field_0x64;  // 0x64
        u8  field_0x66;  // 0x66
        u8  field_0x67;  // 0x67
        s16 field_0x68;  // 0x68
        s16 field_0x6A;  // 0x6A
        u32 field_0x6C;  // 0x6C
        u8  field_0x70;  // 0x70
        u16 field_0x72;  // 0x72
        u16 field_0x74;  // 0x74
        u8  field_0x76;  // 0x76
        u8  field_0x77;  // 0x77
        u32 field_0x78;  // 0x78
        f32 field_0x7C;  // 0x7C
        f32 field_0x80;  // 0x80
        u32 field_0x84;  // 0x84 (skipped by the loader copy)
        u32 field_0x88;  // 0x88 (copied by Func120)
    };

    // 12-byte attack-set header copied as a POD block by Func123.
    struct CfEneAttackHdr {
        u32 h0; // +0x00 / 0x2740
        u32 h4; // +0x04 / 0x2744
        u32 h8; // +0x08 / 0x2748
    };

    // Func123 destination: the 12-byte header at +0x2740 (a u64 pair + u32,
    // reproducing the retail lwz,lwz,stw,stw reversed store pair) and the
    // 6-record attack-param array at +0x2750 (matches CAttackSet layout).
    struct CfEneAttackArea {
        u8 _pad[0x2740];
        CfEneAttackHdr header;        // 0x2740
        u8 _pad274C[0x2750 - 0x274C]; // 0x274C (set vtable region)
        CfEneAttackEntry records[6];  // 0x2750
    };
    // Func123 source: same 12-byte header, records at +0x10.
    struct CfEneAttackData {
        CfEneAttackHdr header;       // 0x00
        u8 _padC[0x10 - 0xC];        // 0x0C
        CfEneAttackEntry records[6]; // 0x10
    };

    // Func120 destination: 0x34-byte arts-set header at +0x19E8 and the
    // 24-record arts-param array at +0x1A20 (matches CArtsSet layout).
    struct CfEneArtsHdr34 {
        u16 field_0;  // 0x0
        u16 field_2;  // 0x2
        u32 field_4;  // 0x4
        u32 field_8;  // 0x8
        u32 field_C;  // 0xC
        u32 field_10; // 0x10
        u32 field_14; // 0x14
        u32 field_18; // 0x18
        u32 field_1C; // 0x1C
        u32 field_20; // 0x20
        u32 field_24; // 0x24
        u32 field_28; // 0x28
        u32 field_2C; // 0x2C
        u32 field_30; // 0x30
    };
    struct CfEneArtsArea {
        u8 _pad[0x19E8];
        CfEneArtsHdr34 header;          // 0x19E8
        u8 _pad1A1C[0x1A20 - 0x1A1C];   // 0x1A1C
        CfEneArtsEntry records[24];     // 0x1A20
    };
    // Common access-type wrappers so the Func120 header copy reads/writes
    // share one TBAA parent type (retail schedules them conservatively
    // serialized, as if src and dst may alias).
    struct CfEneArtsHdrBlock {
        CfEneArtsHdr34 header;
    };
    struct CfEneArtsSrcHdrBlock {
        CfEneArtsHdr34 header;
    };
    // Func120 source: header at +0x0, records at +0x38.
    struct CfEneArtsData {
        CfEneArtsHdr34 header;          // 0x00
        u8 _pad34[0x38 - 0x34];         // 0x34
        CfEneArtsEntry records[24];     // 0x38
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
