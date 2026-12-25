#pragma once

// cf::ItemImpl (retail RTTI __RTTI__Q22cf8ItemImpl) and its eight concrete
// item kinds (retail vtables __vt__Q22cf21ItemPurifyKessyouImpl ..
// __vt__Q22cf13ItemDummyImpl, 0xA0 bytes = RTTI + 0 + 38 virtuals, base lists
// from the retail hierarchy objects). Shared by the item owner
// (kyoshin/cf/CItem.hpp) and its UI callers. Every virtual takes the item
// record it operates on; the impl objects themselves are stateless
// (vptr-only singletons handed out by CItem_initItemImplInstances).
//
// Slot ownership comes from the retail vtables: a body shared by unrelated
// kinds is the ItemImpl default, a body shared by a kind and its subclass
// belongs to the kind. Slots 0x10/0x14/0x18/0x20/0x24 have no shared body
// (every kind overrides them), so they are pure.
#include <types.h>

struct CItemData;
struct CItemRec;

namespace cf {

class ItemImpl {
public:
    virtual u32 getRank(CItemData* item);                          // 0x08
    virtual void setRank(CItemData* item, u32 rank);               // 0x0C
    virtual void clear(CItemData* item) = 0;                       // 0x10 (zero a getSize()-byte record)
    virtual u32 getSize() = 0;                                     // 0x14 (record size of the kind)
    virtual u32 getAddableNum(CItemData* item) = 0;                // 0x18 (stack limit minus count)
    virtual void setup(CItemData* item);                           // 0x1C (fill a fresh record from BDAT)
    virtual const char* getName(CItemData* item) = 0;              // 0x20 ("name" column)
    virtual const char* getQuestName(CItemData* item) = 0;         // 0x24 ("qst_name" column)
    virtual u32 getBdatValue(CItemData* item, const char* col);    // 0x28 (defined in CtrlObjectParam.cpp)
    // Not const: CtrlObjectParam_WriteArtsSlotIn reads the record it gets from here as a non-const one.
    virtual CItemRec* getSlotGem(CItemData* item, u32 idx) { return nullptr; } // 0x2C (8-byte gem sub-record)
    virtual u16 getSlotNum(const CItemData* item) { return 0; }    // 0x30 (gem slot count)
    virtual void setSlotNum(CItemData* item, u32 num) {}           // 0x34
    virtual u8 getEquipPart(CItemData* item);                      // 0x38 (1..5 armour part, 6 weapon)
    virtual void setEquipPart(CItemData* item, u32 part);          // 0x3C
    virtual u32 getSlotGemId(const CItemData* item, int idx) { return 0; } // 0x40
    virtual void setSlotGemId(CItemData* item, int idx, s16 id) {} // 0x44
    virtual void clearSlotGems(CItemData* item) {} // 0x48
    virtual u32 getSlotSkillId(CItemData* item, u32 idx);          // 0x4C
    virtual void setSlotSkill(CItemData* item, int idx, u16 id);   // 0x50 (skill id + its rank)
    virtual u16 getSkillId(CItemData* item);                       // 0x54
    virtual void setSkillId(CItemData* item, u16 id);              // 0x58
    virtual u32 getSlotSkillRank(CItemData* item, u32 idx);        // 0x5C
    virtual u32 getSkillRank(CItemData* item);                     // 0x60
    virtual u32 getSlotSkillValue(CItemData* item, u32 idx);       // 0x64
    virtual void setSlotSkillValue(CItemData* item, u32 idx, u16 value); // 0x68
    virtual u8 getCrystalType(CItemData* item);                    // 0x6C ("crs_type")
    virtual u32 getState(CItemData* item);                         // 0x70 (byte-7 state bits)
    virtual void setState(CItemData* item, u32 state);             // 0x74
    virtual u32 getEnemyId(CItemData* item);                       // 0x78 (dropping enemy)
    virtual void setEnemyId(CItemData* item, u16 id);              // 0x7C
    virtual u32 isCylinder(CItemData* item);                       // 0x80 ("cylinder")
    virtual void setCylinder(CItemData* item, u32 cylinder);       // 0x84
    virtual u32 getDropRow(CItemData* item);                       // 0x88 (drop-list row)
    virtual void setDropRow(CItemData* item, u32 row);             // 0x8C
    virtual int getSkillValue(CItemData* item);                    // 0x90
    virtual void setSkillValue(CItemData* item, u32 value);        // 0x94
    virtual u32 getSkillRate(CItemData* item);                     // 0x98
    virtual void setSkillRate(CItemData* item, u32 rate);          // 0x9C
};

class ItemDummyImpl : public ItemImpl {
public:
    virtual void clear(CItemData* item);
    virtual u32 getSize();
    virtual u32 getAddableNum(CItemData* item);
    virtual const char* getName(CItemData* item);
    virtual const char* getQuestName(CItemData* item);
};

class ItemConsImpl : public ItemImpl {
public:
    virtual void clear(CItemData* item);
    virtual u32 getSize();
    virtual u32 getAddableNum(CItemData* item);
    virtual const char* getName(CItemData* item);
    virtual const char* getQuestName(CItemData* item);
};

class ItemEquipImpl : public ItemImpl {
public:
    virtual void clear(CItemData* item);
    virtual u32 getSize();
    virtual u32 getAddableNum(CItemData* item);
    virtual void setup(CItemData* item);
    virtual const char* getName(CItemData* item);
    virtual const char* getQuestName(CItemData* item);
    virtual CItemRec* getSlotGem(CItemData* item, u32 idx);
    virtual u16 getSlotNum(const CItemData* item);
    virtual void setSlotNum(CItemData* item, u32 num);
    virtual u8 getEquipPart(CItemData* item);
    virtual void setEquipPart(CItemData* item, u32 part);
    virtual u32 getSlotGemId(const CItemData* item, int idx);
    virtual void setSlotGemId(CItemData* item, int idx, s16 id);
    virtual void clearSlotGems(CItemData* item);
    virtual u32 getSlotSkillId(CItemData* item, u32 idx);
};

class ItemCrystalImpl : public ItemImpl {
public:
    virtual void clear(CItemData* item);
    virtual u32 getSize();
    virtual u32 getAddableNum(CItemData* item);
    virtual void setup(CItemData* item);
    virtual const char* getName(CItemData* item);
    virtual const char* getQuestName(CItemData* item);
    virtual u32 getSlotSkillId(CItemData* item, u32 idx);
    virtual void setSlotSkill(CItemData* item, int idx, u16 id);
    virtual u32 getSlotSkillRank(CItemData* item, u32 idx);
    virtual u32 getSlotSkillValue(CItemData* item, u32 idx);
    virtual void setSlotSkillValue(CItemData* item, u32 idx, u16 value);
    virtual u8 getCrystalType(CItemData* item);
    virtual u32 getState(CItemData* item);
    virtual void setState(CItemData* item, u32 state);
    virtual u32 getEnemyId(CItemData* item);
    virtual void setEnemyId(CItemData* item, u16 id);
    virtual u32 isCylinder(CItemData* item);
    virtual void setCylinder(CItemData* item, u32 cylinder);
    virtual u32 getDropRow(CItemData* item);
    virtual void setDropRow(CItemData* item, u32 row);
};

class ItemDropCrystalImpl : public ItemCrystalImpl {
public:
    virtual void setup(CItemData* item);
    virtual const char* getName(CItemData* item);
    virtual u8 getCrystalType(CItemData* item);
};

class ItemPurifyCrystalImpl : public ItemCrystalImpl {
public:
    virtual void setup(CItemData* item);
    virtual const char* getName(CItemData* item);
    virtual void setSlotSkill(CItemData* item, int idx, u16 id);
    virtual u8 getCrystalType(CItemData* item);
};

class ItemKessyouImpl : public ItemImpl {
public:
    virtual u32 getRank(CItemData* item);
    virtual void clear(CItemData* item);
    virtual u32 getSize();
    virtual u32 getAddableNum(CItemData* item);
    virtual void setup(CItemData* item);
    virtual const char* getName(CItemData* item);
    virtual const char* getQuestName(CItemData* item);
    virtual CItemRec* getSlotGem(CItemData* item, u32 idx);
    virtual u16 getSkillId(CItemData* item);
    virtual void setSkillId(CItemData* item, u16 id);
    virtual u32 getSkillRank(CItemData* item);
    virtual int getSkillValue(CItemData* item);
    virtual void setSkillValue(CItemData* item, u32 value);
    virtual u32 getSkillRate(CItemData* item);
    virtual void setSkillRate(CItemData* item, u32 rate);
};

class ItemPurifyKessyouImpl : public ItemKessyouImpl {
public:
    virtual void setRank(CItemData* item, u32 rank);
    virtual void setup(CItemData* item);
    virtual void setSkillId(CItemData* item, u16 id);
    virtual u32 getState(CItemData* item);
    virtual void setState(CItemData* item, u32 state);
};

} // namespace cf

// Pre-namespace spelling still used by the item UI callers.
typedef cf::ItemImpl CItemImpl;
