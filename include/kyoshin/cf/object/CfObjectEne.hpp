#ifndef CF_OBJECT_ENE_HPP
#define CF_OBJECT_ENE_HPP

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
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
    virtual int initialize(CfObjectImpl* impl);       //0x5D4 (CfObject slot 0x58: initialise)
    virtual void update();      //0x5D8 (CfObject slot 0x60: per-frame update)
    virtual void loadRow();  //0x5DC (CObjectParam slot 0x48: load parameters)
    virtual void initEnemyBdatParams();           //0x5E0
    virtual void loadArtsSet(); //0x32C (arts-set loader)
    virtual void loadAttackSet(); //0x330 (attack-set loader)

    void applyDamageFloor();
    BdatValue getEneBdatColumn(const char* column);
    BdatValue getEneBdatByIndex(const char* col, u32 index);
    u16 getPopSerial() { return mPopSerial; }
    void setFormation(u16 val) { mFormation = val; }
    void setNamedFlag(u16 val) { mNamedFlag = val; }
    u16 getGroupSlot() const { return mGroupSlot; }

    //0x0000-0x45C0: CfObjectActor
    u16 mPopSerial;
    u16 mRouteId;
    u16 mFormation;
    u16 mGroupSlot;
    u16 mNamedFlag;
    u16 mSpawnFlags;
    f32 mDamageTimer; // time on a damage floor since the last damage

    // Const flag test on +0x45CA: a const-path load is not CSE-merged with a
    // later non-const read-modify-write (retail reloads the halfword).
    u16 testSpawnFlags(u16 mask) const { return mSpawnFlags & mask; }
};

} // namespace cf

#endif
