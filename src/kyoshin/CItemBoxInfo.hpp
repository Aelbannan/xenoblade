#pragma once

#include <types.h>
#include <revolution/SC.h>
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include <nw4r/math/math_types.h>
#include "kyoshin/MenuUtil.hpp"

class CEventFile;
class CFileHandle;
struct CItemData;

namespace nw4r { namespace lyt { class DrawInfo; class AnimTransform; class ArcResourceAccessor; class Layout; class Pane; } }

// French and German put a space before the percent sign. Shared by the item text
// expanders (item
// info, item grid, get-item box).
inline bool IsPercentSpacedLanguage() {
    bool spaced = true;
    if (CDeviceSC::getLanguage() != SC_LANG_FR && CDeviceSC::getLanguage() != SC_LANG_DE) spaced = false;
    return spaced;
}

// Texts of a page: the text GetSkillText builds, the twelve values the item list
// fills in and a flag. Packed: the values start at an odd offset.
#pragma pack(push, 1)
struct CItemBoxPageText {
    char mSkillText[0x67]; // 0x00 what GetSkillText builds
    s16 mValues2[12];   // 0x67
    u8 mFlag;           // 0x7F
};
#pragma pack(pop)

// The skills an item window shows, up to twelve, with the place of each on the screen for the
// cursor that asks for their texts. Shared by the item windows and the item lists.
class CItemBoxPage {
public:
    ~CItemBoxPage() {}

    void Reset();
    char* GetSkillText(u8 index);
    // Empties every slot.
    void Clear() {
        for (u8 i = 0; i < 12; i++) {
            mSkillIds[i] = 0;
            static_cast<nw4r::math::VEC3&>(mPos[i]) = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        }
    }
    void SetValue(u8 index, s16 value);
    // name-guess: bounds-checked slot getters and setters.
    u16 GetSkillId(u8 index) {
        if (index < 12) {
            return mSkillIds[index];
        }
        return 0;
    }
    u8 getSelSlot() { return mSelSlot; } // name-guess
    // name-guess: selects the first filled slot (slot 8 wins when it is
    // filled); false when the page is empty.
    bool SelectFirstSlot() {
        for (u8 i = 0; i < 12; i++) {
            if (mSkillIds[i] != 0) {
                mSelSlot = i;
                if (mSkillIds[8] != 0) {
                    mSelSlot = 8;
                }
                return true;
            }
        }
        return false;
    }
    u8 GetKind(u8 index) {
        if (index < 12) {
            return mKinds[index];
        }
        return 0;
    }
    u8 GetRank(u8 index) {
        return index < 12 ? mRanks[index] : 0;
    }
    s16 GetValue(u8 index) {
        return index < 12 ? mValues[index] : 0;
    }
    nw4r::math::VEC3 GetPos(u8 index) {
        if (index < 12) {
            return static_cast<const nw4r::math::VEC3&>(mPos[index]);
        }
        return nw4r::math::VEC3();
    }
    // name-guess: write one field of a slot, bounds-checked.
    void SetSkillId(u8 index, u16 id) {
        if (index < 12) {
            mSkillIds[index] = id;
        }
    }
    void SetKind(u8 index, u8 kind) {
        if (index < 12) {
            mKinds[index] = kind;
        }
    }
    void SetRank(u8 index, u8 rank) {
        if (index < 12) {
            mRanks[index] = rank;
        }
    }
    void SetPos(u8 index, nw4r::math::VEC3 pos) {
        if (index < 12) {
            static_cast<nw4r::math::VEC3&>(mPos[index]) = pos;
        }
    }

    // name-guess: copies one slot of another page when it holds a skill.
    void CopySlot(u8 index, CItemBoxPage& other) {
        u16 id = other.GetSkillId(index);
        if (id != 0) {
            mSkillIds[index] = id;
            mKinds[index] = other.GetKind(index);
            mRanks[index] = other.GetRank(index);
            mValues[index] = other.GetValue(index);
            nw4r::math::VEC3 pos = other.GetPos(index);
            static_cast<nw4r::math::VEC3&>(mPos[index]) = pos;
        }
    }

    u16 mSkillIds[12];         // 0x000 rows of BTL_skilllist, 0 for an empty slot
    // A plain struct: a VEC3 would give the page a constructor, and the owners
    // only call Reset.
    nw4r::math::_VEC3 mPos[12]; // 0x018
    u8 mKinds[12];             // 0x0A8 what has the skill: ITEM_KIND_GEM or ITEM_KIND_CRYSTAL
    u8 mRanks[12];             // 0x0B4 rank, selects the percent column (name-guess)
    s16 mValues[12];           // 0x0C0
    u8 mSelSlot;               // +0x0D8 slot of the cursor
    CItemBoxPageText mText;    // 0x0D9 (0x80 bytes; the page ends at +0x159)
};

// Rows of BTL_skilllist, the skills of the gems, whose value the popups add to a value of the member.
// Named by that value. name-guess
enum GemSkill {
    GEM_SKILL_STRENGTH = 0x01,
    GEM_SKILL_MAX_HP = 0x11, // percent of the member's own
    GEM_SKILL_ETHER = 0x21,
    GEM_SKILL_ETHER_DEFENSE = 0x31,
    GEM_SKILL_AGILITY = 0x41,
    GEM_SKILL_DEFENSE = 0x51,
    GEM_SKILL_DAMAGE_LOW = 0x52, // percent of the weapon's lower damage
    GEM_SKILL_DAMAGE_HIGH = 0x53, // percent of the weapon's higher damage
    GEM_SKILL_CRIT_RATE = 0x54
};

// Item detail popup.
class CItemBoxInfo : public IWorkEvent {
public:
    CItemBoxInfo(u8 kind, u16 npcId);
    virtual ~CItemBoxInfo();
    virtual bool OnFileEvent(CEventFile* file);

    void LoadFiles();
    void UpdateAnims();
    void DrawLayout(nw4r::lyt::DrawInfo* drawInfo);
    void UnloadFiles();
    u32 IsReady();
    // name-guess: copies the filled slots of another page.
    void SetPage(CItemBoxPage& page) {
        for (u32 i = 0; i < 12; i++) {
            CItemBoxPage* own = &mPage;
            own->CopySlot(i, page);
        }
    }
    void Open();
    void Close();
    void ShowPanes(u16 category);
    void SetItem(u16 itemOrTarget, CItemData* data, u32 canEquip);
    void SetNamedText(int index, char* text);
    nw4r::math::VEC3 GetMemberPos(u8 index);
    void SetCounts(u8 count, u8 total);
    void ShowCounts(bool visible);
    void StepOpening();
    void StepOpeningInfo();
    void StepClosingInfo();
    void StepClosing();
    struct CItemBoxWeaponRec BuildWeaponRec(u16 itemId);
    struct CItemBoxArmourRec BuildArmourRec(u16 item);
    struct CItemBoxGemRec BuildGemRec(u16 itemId, CItemData* item);
    struct CItemBoxCollectRec BuildCollectRec(u16 item);
    struct CItemBoxArtsBookRec BuildArtsBookRec(u16 item);
    struct CItemBoxCrystalRec1 BuildCrystalRec(u16 itemId, CItemData* item);
    void ShowWeapon(u16 itemId, CItemData* data, u32 equipTarget);
    void ShowArmour(u16 itemId, CItemData* record, u32 equipTarget);
    void ShowGemSlots(u16 itemId, CItemData* record);
    void ShowArtsBook(u16 itemId);
    void ShowGem(u16 itemId, CItemData* data, u32 equipTarget);
    void ShowCollectable(u16 itemId);
    void ShowCrystal(u16 itemId, CItemData* data);
    void ClearWeapon();
    void ClearArmour();
    void ClearGemSlots();
    void ClearArtsBook();
    void ClearGem();
    void ClearCollectable();
    void ClearCrystal();
    void ShowMembers();
    void OnFileLoaded();
    void ShowMemberStats(u16 equipTarget, CItemData* newItem, u32 canEquip);
    s32 CalcDamageLow(u16 member, s32 damage, CItemData* data);
    s32 CalcDamageHigh(u16 member, s32 damage, CItemData* data);
    s32 GetGemEffect(u16 member, u32 skillId, CItemData* data);
    s32 SumGemBonus(u16 member, u32 skillId, CItemData* candidate, s32 slot);
    s32 GetSkillBonus(u16 member, u32 skillId);
    u32 CanWearArmour(u32 member, CItemData* data);
    u32 SumArmorWeight(u16 member, u16 itemId); // name-guess
    u32 HasNoGem(u16 member, CItemData* data);

    CLayoutRegion mMemRegion;                  // 0x04
    CLayoutRegion mIconMemRegion;              // 0x14
    CFileHandle* mArcFile;                         // 0x24
    CFileHandle* mIconFile;                        // 0x28
    nw4r::lyt::ArcResourceAccessor* mArcResAcc;    // 0x2C
    nw4r::lyt::ArcResourceAccessor* mTexArcResAcc; // 0x30
    nw4r::lyt::Layout* mpLayout;                   // 0x34
    nw4r::lyt::AnimTransform* mAnimIn;             // 0x38
    nw4r::lyt::AnimTransform* mAnimInfoIn;         // 0x3C
    /* 0x40 */ nw4r::lyt::Pane* mHpValue;
    /* 0x44 */ nw4r::lyt::Pane* mHpLabel;
    /* 0x48 */ nw4r::lyt::Pane* mMaxHpValue;
    /* 0x4C */ nw4r::lyt::Pane* mHpSeparator;
    /* 0x50 */ nw4r::lyt::Pane* mStrengthValue;
    /* 0x54 */ nw4r::lyt::Pane* mStrengthLabel;
    /* 0x58 */ nw4r::lyt::Pane* mAgilityValue;
    /* 0x5C */ nw4r::lyt::Pane* mAgilityLabel;
    /* 0x60 */ nw4r::lyt::Pane* mEtherValue;
    /* 0x64 */ nw4r::lyt::Pane* mEtherLabel;
    /* 0x68 */ nw4r::lyt::Pane* mAttackValue;
    /* 0x6C */ nw4r::lyt::Pane* mAttackLabel;
    /* 0x70 */ nw4r::lyt::Pane* mDefenseValue;
    /* 0x74 */ nw4r::lyt::Pane* mDefenseLabel;
    /* 0x78 */ nw4r::lyt::Pane* mEtherDefenseValue;
    /* 0x7C */ nw4r::lyt::Pane* mEtherDefenseLabel;
    /* 0x80 */ nw4r::lyt::Pane* mCritRateValue;
    /* 0x84 */ nw4r::lyt::Pane* mCritRateLabel;
    /* 0x88 */ nw4r::lyt::Pane* mGuardRateValue;
    /* 0x8C */ nw4r::lyt::Pane* mGuardRateLabel;
    u8 mActive;                                    // 0x90
    // Which menu the popup belongs to, also of CItemBoxInfo2 (name-guess)
    enum Kind {
        KIND_BOX = 0,
        KIND_SELL = 1,
        KIND_BUY = 2,
        KIND_EXCHANGE = 3,
        KIND_EQUIP = 4
    };
    // mState, also of CItemBoxInfo2 (name-guess)
    enum State {
        STATE_CLOSED = 0,
        STATE_OPENING = 1,
        STATE_OPENING_INFO = 2,
        STATE_OPEN = 3,
        STATE_CLOSING_INFO = 4,
        STATE_CLOSING = 5
    };

    s32 mState;                                    // 0x94
    u8 mReady;                                     // 0x98
    u8 mIdle;                                      // 0x99 no opening or closing animation runs
    u8 mKind;                                      // 0x9A a Kind
    GXColorS10 mHighlightBlack;                    // 0x9C name-guess
    GXColorS10 mHighlightWhite;                    // 0xA4 name-guess
    u16 mNpcId;                                    // 0xAC row of FLD_NpcList, for the exchange
    u8 mShowItem;                                  // 0xAE equipment menu: the values of the item, not of the member; never set. name-guess
    CItemBoxPage mPage;                            // 0xB0
    CItemBoxPage* getPage() { return &mPage; } // name-guess
};

// Item detail popup of shops and the exchange window; the item is given by id.
class CItemBoxInfo2 : public IWorkEvent {
public:
    CItemBoxInfo2(u8 kind, u16 npcId);
    virtual ~CItemBoxInfo2();
    virtual bool OnFileEvent(CEventFile* file);

    void LoadFiles();
    void UpdateAnims();
    void DrawLayout(nw4r::lyt::DrawInfo* drawInfo);
    void UnloadFiles();
    u32 IsReady();
    // name-guess: copies the filled slots of another page.
    void SetPage(CItemBoxPage& page) {
        for (u32 i = 0; i < 12; i++) {
            CItemBoxPage* own = &mPage;
            own->CopySlot(i, page);
        }
    }
    void Open();
    void Close();
    void SetItem(u16 itemId, CItemData* data, u8 partyIndex, u32 canEquip);
    void SetNamedText(int index, char* text);
    nw4r::math::VEC3 GetMemberPos(u8 index);
    void StepOpening();
    void StepOpeningInfo();
    void StepClosingInfo();
    void StepClosing();
    struct CItemBoxWeaponRec BuildWeaponRec(u16 itemId);
    struct CItemBoxArmourRec BuildArmourRec(u16 item);
    struct CItemBoxGemRec BuildGemRec(u16 itemId, CItemData* item);
    struct CItemBoxCollectRec BuildCollectRec(u16 item);
    struct CItemBoxArtsBookRec BuildArtsBookRec(u16 item);
    struct CItemBoxCrystalRec BuildCrystalRec(u16 itemId, CItemData* item);
    void ShowWeapon(u16 itemId, CItemData* data, u8 partyIndex);
    void ShowArmour(u16 itemId, CItemData* data, u8 partyIndex);
    void ShowArtsBook(u16 itemId);
    void ShowGem(u16 itemId, CItemData* data, u8 partyIndex);
    void ShowCollectable(u16 itemId);
    void ShowCrystal(u16 itemId, CItemData* item);
    void ClearWeapon();
    void ClearArmour();
    void ClearGemSlots();
    void ClearArtsBook();
    void ClearGem();
    void ClearCollectable();
    void ClearCrystal();
    void ShowMembers();
    void OnFileLoaded();
    void ShowMemberStats(u16 itemId, CItemData* data, u8 partyIndex, u32 canEquip);
    s32 CalcDamageLow(u16 member, s32 damage, u16 itemId);
    s32 CalcDamageHigh(u16 member, s32 damage, u16 itemId);
    u32 GetWeaponDamageBonus(u32 member);
    s32 GetGemEffect(u16 pcId, u32 skillId, u16 itemId);
    u32 GetSkillBonus(u16 member, u32 skillId);
    u32 CanWearArmour(u32 member, u16 itemId);
    u32 SumArmorWeight(u16 member, u16 itemId); // name-guess
    bool HasNoGem(u16 pcId, u16 itemId);

    CLayoutRegion mMemRegion;                  // 0x04
    CLayoutRegion mIconMemRegion;              // 0x14
    CFileHandle* mArcFile;                         // 0x24
    CFileHandle* mIconFile;                        // 0x28
    nw4r::lyt::ArcResourceAccessor* mArcResAcc;    // 0x2C
    nw4r::lyt::ArcResourceAccessor* mTexArcResAcc; // 0x30
    nw4r::lyt::Layout* mpLayout;                   // 0x34
    nw4r::lyt::AnimTransform* mAnimIn;             // 0x38
    nw4r::lyt::AnimTransform* mAnimInfoIn;         // 0x3C
    /* 0x40 */ nw4r::lyt::Pane* mHpValue;
    /* 0x44 */ nw4r::lyt::Pane* mHpLabel;
    /* 0x48 */ nw4r::lyt::Pane* mMaxHpValue;
    /* 0x4C */ nw4r::lyt::Pane* mHpSeparator;
    /* 0x50 */ nw4r::lyt::Pane* mStrengthValue;
    /* 0x54 */ nw4r::lyt::Pane* mStrengthLabel;
    /* 0x58 */ nw4r::lyt::Pane* mAgilityValue;
    /* 0x5C */ nw4r::lyt::Pane* mAgilityLabel;
    /* 0x60 */ nw4r::lyt::Pane* mEtherValue;
    /* 0x64 */ nw4r::lyt::Pane* mEtherLabel;
    /* 0x68 */ nw4r::lyt::Pane* mAttackValue;
    /* 0x6C */ nw4r::lyt::Pane* mAttackLabel;
    /* 0x70 */ nw4r::lyt::Pane* mDefenseValue;
    /* 0x74 */ nw4r::lyt::Pane* mDefenseLabel;
    /* 0x78 */ nw4r::lyt::Pane* mEtherDefenseValue;
    /* 0x7C */ nw4r::lyt::Pane* mEtherDefenseLabel;
    /* 0x80 */ nw4r::lyt::Pane* mCritRateValue;
    /* 0x84 */ nw4r::lyt::Pane* mCritRateLabel;
    /* 0x88 */ nw4r::lyt::Pane* mGuardRateValue;
    /* 0x8C */ nw4r::lyt::Pane* mGuardRateLabel;
    u8 mActive;                                    // 0x90
    s32 mState;                                    // 0x94
    u8 mReady;                                     // 0x98
    u8 mIdle;                                      // 0x99 no opening or closing animation runs
    u8 mKind;                                      // 0x9A a Kind
    GXColorS10 mHighlightBlack;                    // 0x9C name-guess
    GXColorS10 mHighlightWhite;                    // 0xA4 name-guess
    u16 mNpcId;                                    // 0xAC row of FLD_NpcList, for the exchange
    CItemBoxPage mPage;                            // 0xB0
    CItemBoxPage* getPage() { return &mPage; } // name-guess
};

// A skill of a weapon or gem on the page. name-guess
struct CItemBoxInfoEntry {
    CItemBoxInfoEntry(u16 id = 0, u32 v = 0, u8 skillRank = 0);

    u16 skillId;
    u32 value;
    u8 rank;
};

// Armour for the comparison rows: defence, ether defence and weight, and per member whether he can
// wear it and whether its two defences beat what he wears (1 better, 2 worse, 0 equal).
struct CItemBoxArmourRec {
    s16 defense;      // 0x00
    s16 etherDefense; // 0x02
    s16 weight;       // 0x04 "eva_rate", taken off the agility
    u8 equipable[7]; // 0x06
    u8 defenseChange[7]; // 0x0D
    u8 etherDefenseChange[7]; // 0x14
    u8 pad_1B;       // 0x1B
};

// Weapon for the comparison rows.
struct CItemBoxWeaponRec {
    f32 damageRate;   // 0x00 damage per second (calcDamageRate)
    s16 damageLow;    // 0x04
    s16 damageHigh;   // 0x06
    s16 defense;      // 0x08
    s16 etherDefense; // 0x0A
    s16 critRate;     // 0x0C "att_lev"
    f32 interval;     // 0x10 seconds between attacks
    s16 guardRate;    // 0x14
    // Per member, as in CItemBoxArmourRec.
    u8 equipable[7];
    u8 damageChange[7]; // of the damage rate
    u8 defenseChange[7];
    u8 etherDefenseChange[7];
};

// A crystal or gem: its rank, the text of its skill and how to show the value.
struct CItemBoxGemRec {
    u8 rank;         // 0x00
    char* rankName;  // 0x04
    char value[0x10]; // 0x08
    u8 valueType;    // 0x18 ValueType
    u8 element;      // 0x19 cf::Element
    u32 color;       // 0x1C
    char text[0x80]; // 0x20 caption with the value filled in

    enum ValueType {
        VALUE_NONE = 0,
        VALUE_NUMBER = 1,
        VALUE_NUMBER_2 = 2,
        VALUE_PERCENT = 3,
        VALUE_PERCENT_2 = 4
    };
};

// The gem slots of a party member: three of the weapon and one of each piece of armour. name-guess
enum GemSlot {
    GEM_SLOT_NONE = 0,
    GEM_SLOT_WEAPON_1 = 1,
    GEM_SLOT_WEAPON_2 = 2,
    GEM_SLOT_WEAPON_3 = 3,
    GEM_SLOT_HEAD = 4,
    GEM_SLOT_BODY = 5,
    GEM_SLOT_ARM = 6,
    GEM_SLOT_WAIST = 7,
    GEM_SLOT_LEGG = 8
};

// An art book: its kind, who can use it, and whether that member knows the art already.
struct CItemBoxArtsBookRec {
    u8 category;       // 0x00
    bool selected[7];  // 0x01 per member
    bool learned;      // 0x08

    // Column "memory_type" of the arts books. name-guess
    enum Category {
        BOOK_LEARN = 1, // teaches the art
        BOOK_LEVEL_LIMIT = 2, // raises the limit of its level
        BOOK_LEVEL_LIMIT_HIGH = 3 // raises it once more
    };
};

// A collectable: its kind and the area it is found in.
struct CItemBoxCollectRec {
    u8 type;
    char* typeName;
    u8 mapId;
    char* mapName;
};

// A crystal: its rank and up to four skills with their values.
struct CItemBoxCrystalRec {
    u8 rank;         // 0x00
    char* rankName;  // 0x04
    char* names[4];  // 0x08
    u8 pad_18[4];    // 0x18
    u8 values[4];    // 0x1C
    u8 pad_20;       // 0x20
    u8 count;        // 0x21 number of skills
};

// The same with the ids of the skills, as CItemBoxInfo keeps it.
struct CItemBoxCrystalRec1 {
    u8 rank;         // 0x00
    char* rankName;  // 0x04
    char* names[4];  // 0x08
    u8 pad_18[4];    // 0x18
    u8 values[4];    // 0x1C
    u8 pad_20;       // 0x20
    u8 count;        // 0x21 number of skills
    u16 skillIds[4]; // 0x22
};
