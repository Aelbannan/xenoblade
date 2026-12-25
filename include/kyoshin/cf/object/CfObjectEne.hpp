#ifndef CF_OBJECT_ENE_HPP
#define CF_OBJECT_ENE_HPP

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CArtsParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

namespace cf {

// An enemy. Size 0x45D0.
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

    // name-guess: bits of mSpawnFlags.
    enum SpawnFlag {
        SPAWN_HELD = 0x1, // stands still until it is on the ground
        SPAWN_APPEARS = 0x2, // CfPopPoint::POP_APPEAR
        SPAWN_ACT_1 = 0x4,
        SPAWN_ACT_1_LOOP = 0x8
    };

    //0x0000-0x45C0: CfObjectActor
    u16 mPopSerial;
    u16 mRouteId;
    u16 mFormation;
    u16 mGroupSlot;
    u16 mNamedFlag;
    u16 mSpawnFlags; // SpawnFlag
    f32 mDamageTimer; // time on a damage floor since the last damage

    // A const function: the flags are read again when they are changed afterwards.
    u16 testSpawnFlags(u16 mask) const { return mSpawnFlags & mask; }
};


} // namespace cf

#endif
