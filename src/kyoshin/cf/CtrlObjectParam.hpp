#pragma once

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CArtsParam.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"

#include <types.h>
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/CEventDataTable.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/plugin/ocBdat.hpp"  // getBdatStringColumnValue (defining TU: ocBdat.cpp)
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

struct CItemData;


// C-ABI imports used by CtrlObjectParam_ClaimArtsSlotRow (bdat file lookup / bdat init hook).

// Global data imports (MWCC does not mangle global-scope variable names).
namespace cf { struct CtrlObjectParamWork; }
extern cf::CtrlObjectParamWork* spCtrlObjectParamWork;    // work-buffer pointer (.sbss, sda21)

// Work-buffer (re)initializer (retail flat name).
extern "C" void __ct__8009D604();

extern f32 sReslistGaugeA;    // (.sdata2, CtrlObjectParam_RefreshCharEntry arts-set float)
extern const char* sCtrlObjParamStatNames[4];  // arts stat column-name pointer table (.data, CtrlObjectParamEntry::rampArtsStatStep)

// C-ABI imports for the func_* stubs in CtrlObjectParam.cpp (defining TUs:
// CfBdat.cpp / CActorParam.cpp / CItemBoxInfo.cpp). extern "C" keeps the
// call-site relocs at the plain retail names (same convention as the
// CfResPcImpl.hpp / CAIAction.hpp import blocks).
u32 bdatResolveItem(u32 arg1, u16 arg2, u32 arg3);                     // CfBdat.cpp







u16 CItem_getNameIdFromFam(u16 value);                                        // CItem.cpp (arts level lookup)

// NOTE: CItem_initItemImplInstancesis declared by
// kyoshin/cf/CItem.hpp and kyoshin/cf/CfGameManager.hpp; do not redeclare it.



#include "kyoshin/cf/CtrlRemoteApi.hpp"                                // CfGameManager.cpp (resource lookup)


// CtrlObjectParam_ReapplyArtsSet helpers (code_8025F2E8.cpp / code_80280F44.cpp).


namespace cf { struct CActorParamStatusTable; }  // defined in src/kyoshin/CPcKizunagram.hpp (only used through a pointer here)


struct CItemData;  // cf::CtrlObjectParamEquipStats::getItem (owner: kyoshin/cf/CItem.hpp)

namespace cf {


    // -- Opaque work-buffer type for the global destructor's typed delete ----
    // The empty inline dtor is elided by MWCC, but `delete` still emits its
    // null-guard, which merges with the outer if into the retail double-beq
    // (same shape as CfObjectSelectorObj::destroy).
    struct CtrlObjectParamWorkBuffer {
        u8 data[0x10];
        ~CtrlObjectParamWorkBuffer() {}
    };

    // -- arts column-name buffer (two prefix words); the third byte of the first
    //    word is overwritten with the digit char. Kept byte-exact: a real char[8]
    //    changes both unmatched callers' instruction selection and size.
    union CtrlObjectParamColName {
        u32 words[2];
        u8  bytes[8];
    };

    // -- CtrlObjectParam_SyncParamFromActor dispatch: vtable slot 0x28C -------------------------
    // -- func_8009EB2C block: id pair + name string ------------------------
    // func_8009EB2C saves the current block to work+0x24, then writes the
    // two s16 ids and strncpy's a 31-char name. The id pair is its own
    // 4-byte struct, so the block assignment copies it as one word.
    struct CtrlObjectParamIdPair {
        u16  field_00;     // +0x00
        u16  field_02;     // +0x02
    };
    struct CtrlObjectParamCopyBlock {
        CtrlObjectParamIdPair ids;  // +0x00..0x03
        char str[0x20];             // +0x04..0x23
    };

    // -- Party slot block (work+0x1F98, CtrlObjectParam_GetSlotTableBase) ----------------
    // Character row ids, in three groups that retail also walks as one run of twelve
    // (validate, NandSaveBuild). The groups are arrays of their own: retail tests
    // `i < 3` before loading the same address from either one (updatePartyList),
    // which a single array would fold. Menus copy the whole 0x30 block by value.
    union CtrlObjectParamPartyIds {
        // Row id `index`, counted through the groups. The index is unsigned: retail loops
        // add a separate byte offset to the base instead of walking a pointer.
        int getId(u32 index) const { return all[index]; } // name-guess

        struct {
            int arr1[3];  // +0x00..0x0B: the battle members (slot type 1)
            int arr2[6];  // +0x0C..0x23: the reserve members (slot type 2)
            int arr3[3];  // +0x24..0x2F: trailing ids (updatePartyList listC)
        };
        int all[12];
    };  // 0x30

    struct CtrlObjectParamSlots {
        CtrlObjectParamSlots() {
            field_00 = 0;
            clear();
        }
        int clear();
        int hasValue(int value);
        bool findTypeIndex(int value, int* type, int* index);
        int validate();
        int swapValues(u8 a, u8 b);
        int swapEntries(int firstType, int firstIndex, int secondType, int secondIndex);
        int moveToHead(unsigned int value);
        int insertEntry(int value, int type, int index);
        int insertValue(int value, int type);
        int clearValue(int value);
        void compact();
        // The party row ids; callers walk them as one array. name-guess
        int* getIds() { return ids.all; }

        u8  field_00;                // +0x00 (cleared by CtrlObjectParam_Init)
        CtrlObjectParamPartyIds ids; // +0x04..0x33
        u32 field_34[12];            // +0x34..0x63 (zeroed by clear)
    };  // 0x64

    // -- Work-buffer entry (stride 0x3DD4; 14 entries at work+0x41F0) -------
    // One real member per offset. The unk_* arrays are untouched bytes whose
    // layout is not yet recovered; they are not aliases of neighbouring fields.

    // -- Per-equip-slot stats block (CtrlObjectParamEquipStats::stats, filled by
    // CtrlObjectParam_RefreshEquipSlotBlock, returned by GetArtsStatsRow). f32
    // fields come from the u32->f64->f32 conversions, s16/u16 from column
    // lookups, bytes from byte columns.
    struct CtrlObjectParamArtsBlock {
        f32  field_00;   // +0x00
        f32  field_04;   // +0x04
        f32  field_08;   // +0x08
        s16  field_0C;   // +0x0C
        s16  field_0E;   // +0x0E
        u16  field_10;   // +0x10
        s16  field_12;   // +0x12 (lha in CActorParam_applyArtsStats)
        u16  field_14;   // +0x14
        s16  field_16;   // +0x16 (lha; lhz where scaled as u16)
        s16  field_18;   // +0x18
        u16  field_1A;   // +0x1A
        u8   field_1C;   // +0x1C (stb)
        u8   field_1D;   // +0x1D (stb)
        u16  field_1E;   // +0x1E (sth; item flags on the arts slot [5])
    };  // 0x20

    // Equipped item indices (-1 = empty; [5] = arts item) and their stats
    // blocks (CtrlObjectParamEntry::equip at +0x1C).
    struct CtrlObjectParamEquipStats {
        // Is an item equipped in slot `idx`?
        bool hasItem(int idx) const { return items[idx] > -1; } // name-guess
        // Item instance of slot `idx` (category idx+4, or 2 for the weapon slot 5);
        // NULL when the slot is empty.
        CItemData* getItem(int idx);
        // Stats block of slot `index`.
        CtrlObjectParamArtsBlock* getStats(u32 index);
        // Re-derive stats[index] from the slot's item (or the entry's row ids).
        void refresh(int index, CtrlObjectParamEntry* entry);
        // Empty every slot (items -1) and zero the stats blocks.
        void init();

        s16 items[6];                        // +0x00 (entry +0x1C)
        CtrlObjectParamArtsBlock stats[6];   // +0x0C (entry +0x28)
    };

    // Packed: the row's stride is odd (0x49), yet retail copies a state pair
    // as one halfword (writeEquipSlot).
#pragma pack(push, 1)
    // Learn state of one art: level byte (non-zero once learned) and a flag
    // byte whose top bits gate the arts-book sources.
    struct CtrlObjectParamArtsState {
        union {
            struct {
                u8 mLevel;  // +0x00 // name-guess
                u8 mFlags;  // +0x01 // name-guess
            };
            u16 mPair;      // +0x00: both bytes, the unit of a state copy // name-guess
        };
    };

    // One 0x49-byte arts row: per-art learn state indexed by pc_arts idx, a
    // dirty byte, and the art palette slots CtrlObjectParam_ClaimArtsSlotRow
    // stamps (eight per palette; type 1 uses the second palette for cols > 7).
    struct CtrlObjectParamArtsRow {
        // name-guess. Retail numbers it like a call result (learnArtsSlots).
        CtrlObjectParamArtsState* getArts(u32 index) { return &arts[index]; }

        CtrlObjectParamArtsState arts[24];  // +0x00 // name-guess
        u8 dirty;                           // +0x30 // name-guess
        u8 palette[3][8];                   // +0x31 // name-guess
    };

    // The two arts rows of a character, picked by the weapon type's row key
    // (CtrlObjectParamEntry::getCurrentRowKey). One struct: the save code copies
    // both rows at once, and the functions below take it as their object.
    // name-guess (class and members)
    struct CtrlObjectParamArtsTable {
        bool isLearned(int row, int art);
        // Mark an art of a page of eight (flag 0x80, 0x40).
        void setFlag80(int row, int page, int art);
        void setFlag40(int row, int page, int art);
        // name-guess. Retail numbers it like a call result (rebuildArtsSet).
        u8 getPaletteArt(int row, int palette, int slot) { return rows[row].palette[palette][slot]; }
        // Puts an art into a palette slot and marks the row dirty.
        void setPaletteArt(s32 art, u32 row, u32 palette, u32 slot);
        // Raises the award events for the arts levels.
        void checkLevelAwards();

        CtrlObjectParamArtsRow rows[2];
    };
#pragma pack(pop)

    // Entry header (0x00..0x17B): row ids, equip slots and arts rows. Its
    // constructor empties the equip slots and zeroes the stats and arts rows
    // ahead of the entry's object members.
    struct CtrlObjectParamEntryHead {
        CtrlObjectParamEntryHead() {
            equip.items[0] = -1;
            equip.items[1] = -1;
            equip.items[2] = -1;
            equip.items[3] = -1;
            equip.items[4] = -1;
            equip.items[5] = -1;
            memset(equip.stats, 0, sizeof(equip.stats));
            memset(&artsTable, 0, sizeof(artsTable));
        }

        u16  field_00;           // 0x00 row type id (character id)
        u16  field_02[6];        // 0x02..0x0D per-equip-slot bdat row ids (indexed by slot)
        u16  field_0E[6];        // 0x0E..0x19 (equip slot ids)
        u8   unk_1A[2];          // 0x1A..0x1B
        // Equipped item indices and one stats block per slot; slot 5 (arts
        // item) carries the display values (+0x0C/+0x0E), the current arts row
        // key (+0x1C, GetCurrentRowKey) and the item flags (+0x1E).
        CtrlObjectParamEquipStats equip;     // 0x1C..0xE7
        // Two 0x49-byte arts rows (selected by the wpn_list row key, see
        // CtrlObjectParam_GetCurrentRowKey).
        CtrlObjectParamArtsTable artsTable;  // 0xE8..0x179
        u8   unk_17A[2];         // 0x17A..0x17B
    };

    struct CtrlObjectParamEntry : CtrlObjectParamEntryHead {
        CtrlObjectParamEntry() : mParam(&mObjParam, &mStatusTable) {}

        CActorParam mParam;      // 0x17C..0x34FB (vtable at 0x17C)
        CObjectParam mObjParam;  // 0x34FC..0x3533 (character name/param object; CActorParam state data)
        // Skill/affinity chart (field_0x86C = character row key written by
        // RefreshCharEntry, data888 = per-row SP, field_0x89C = selected row).
        CActorParamStatusTable mStatusTable;  // 0x3534..0x3DD3

        // name-guess: item instance of an equip slot. Retail numbers the result like that of a call inside an
        // inlined function (CItem_rebuildBoxTables, equipItem).
        CItemData* getEquipItem(int slot) { return equip.getItem(slot); }
        // name-guess. Retail numbers it like a call result (SArts3042C::getAvailFlag).
        CtrlObjectParamArtsTable* getArtsTable() { return &artsTable; }
        // name-guess (as in CActorParam). Retail numbers it like a call result (CPassiveSkillLine::updateSkillTabs).
        CActorParamStatusTable* getStatusTable() { return &mStatusTable; }

        // Resolved bdat resource for an equip slot (equipped row, else the
        // base part row; 0xFFFF = empty).
        u32 getSlotRes(u16 slot);
        // Bdat row id of an equip slot.
        u32 getSlotRowId(u16 slot) const { return field_02[slot]; }
        // Per-slot forms. Retail's copies stand in the CfGameManager TU, in the order in which
        // fillPcSpawnRecord uses them (getBaseRow5: after syncBdatDataCache).
        u32 getSlotRes0() { return getSlotRes(0); }
        u32 getSlotRes1() { return getSlotRes(1); }
        u32 getSlotRes2() { return getSlotRes(2); }
        u32 getSlotRes3() { return getSlotRes(3); }
        u32 getSlotRes4() { return getSlotRes(4); }
        u16 getBaseRow0() { return field_0E[0]; }
        u16 getBaseRow1() { return field_0E[1]; }
        u16 getBaseRow2() { return field_0E[2]; }
        u16 getBaseRow3() { return field_0E[3]; }
        u16 getBaseRow4() { return field_0E[4]; }
        u32 getSlotRes5() { return getSlotRes(5); }
        u32 getBaseRow5() { return field_0E[5]; }
        u16 getSlotRow5() { return field_02[5]; }
        void adjustPartyArtsLevel(int* v1, int* v2, int* v3, int arg5, int arg6, int arg7);
        // Character row refresh from the pc bdat (level, gauges, arts block).
        void refreshCharEntry(u32 arg2);
        // Arts slot set from the character's pc bdat columns.
        void initArtsSlotSet();
        // Rebuild the arts set from the weapon type's arts row and pc_arts.
        void rebuildArtsSet(); // name-guess
        // Arts-level raise by `amount` steps (weapon stats rescale).
        void raiseArtsLevelBy(int amount);
        // Copy the live actor's param back into mParam (arg2: reset arts status).
        void syncParamFromActorEx(u32 arg2);
        // Learn every arts slot whose level requirement is met; non-zero when any was learned.
        int learnArtsSlots();
        // Claim one arts slot row (pc_arts id `arg2`).
        void claimArtsSlotRow(int arg2);
        // Add `arg4` to the arts counter (status table +0x884, clamped).
        void bumpArtsCounter(int arg4);
        // Re-apply the arts set after learning; non-zero when anything changed.
        int reapplyArtsSet();
        // Copy the skill chart into character `type`'s entry.
        void mirrorChart(int type); // name-guess
        // Run the actor/param init chain for the character row.
        void activateCharRow();
        // Low halfword of the arts data block's first word (arts level).
        u32 getArtsDataWord();
        // Ramp the arts stats up to level `val`.
        void rampArtsLevel(u16 val);
        void rampArtsStatStep(u16 value);
        // Copy the live actor's param back into mParam.
        void syncParamFromActor();
        void applyArtsRankUp(u32 value, u32 a, u32 b);
        void writeArtsCounter(u32 arg2);
        // Current arts row key (equip.stats[5] +0x1C; selects a row of artsTable).
        u32 getCurrentRowKey();
        // Equip-slot writes: item index `value` into slot `index` (-1 clears
        // it), with the arts-row and stats refresh; setEquipSlotN forward a
        // fixed slot (setEquipSlot4 also learns arts for character 8).
        void removeEquipSlot(int index);
        void writeEquipSlot(int index, int value);
        // Copy the common arts to the row of another weapon type.
        void carryArtsOver(int newType, int oldType); // name-guess
        void setEquipSlot0(s32 item);
        void setEquipSlot1(s32 item);
        void setEquipSlot4(s32 item);
        void setEquipSlot5(s32 item);
        // Equip-slot bdat row id write (field_02[index]).
        void setSlotRowId(u16 index, u16 value);
        // Rebuild the arts rows from the equipped items (recollectArtsRows)
        // and reset/commit the param's arts status.
        void refreshArtsStatus();
        void recollectArtsRows();
        // Party-member arts/level flow (rank/level output block).
        void runPartyArtsFlow(int arg4, int arg5, int arg6, int arg7, int arg8, int arg9);
        // Arts row selector of the arts item (wpn_list column, byte).
        int getRowColumnByte();
        // Equip-slot setters for slots 2/3 and the equip-id getter.
        void setEquipSlot2(s32 arg);
        void setEquipSlot3(s32 arg);
        s16 getShortAt1C(unsigned long index);
    };  // total 0x3DD4

    // One 8-byte item slot of the work buffer, zeroed on construction.
    struct CtrlObjectParamItemSlot {
        CtrlObjectParamItemSlot() { memset(mBytes, 0, sizeof(mBytes)); }
        QuestRouteCells mBytes[2]; // the quest's routes A and B
    };

    // -- Full work-buffer layout (0x3A38C bytes, allocated by __ct__8009D604) --
    struct CtrlObjectParamWork {
        CtrlObjectParamWork() { resetWorkBuffer(); }
        // name-guess. Retail numbers it like a call result (FindCharByItemInst).
        CtrlObjectParamPartyIds* getPartyIds() { return &party.ids; }
        void resetWorkBuffer();
        CtrlObjectParamCopyBlock copy;       // 0x0000..0x0023 (func_8009EB2C source block)
        CtrlObjectParamCopyBlock copyDst;    // 0x0024..0x0047 (func_8009EB2C destination block)
        u32  field_48;                       // 0x0048..0x004B
        u8   pad_4C[4];                      // 0x004C..0x004F
        u16  field_50;                       // 0x0050
        s16  field_52;                       // 0x0052
        s16  field_54;                       // 0x0054
        s16  field_56;                       // 0x0056
        CtrlObjectParamItemSlot slots_58[0x3E8];  // 0x0058..0x1F97 (1000 x 8-byte item slots)
        CtrlObjectParamSlots party;          // 0x1F98..0x1FFB (party row ids, CtrlObjectParam_GetSlotTableBase)
        u8   bitmap_1FFC[0x186A];            // 0x1FFC..0x3865 (50000-bit bitmap)
        u8   bitmap_3866[0x28];              // 0x3866..0x388D (320-bit bitmap)
        u8   pad_388E[2];                    // 0x388E..0x388F
        CEventDataTable eventTable;          // 0x3890..0x41EF
        CtrlObjectParamEntry entries[14];    // 0x41F0..0x3A387
        u32  field_3A388;                    // 0x3A388..0x3A38B (CtrlObjectParam_SetWorkTailValue / CtrlObjectParam_GetWorkTailValue)
    };  // total 0x3A38C

    // -- CtrlObjectParam_ClaimArtsSlotRow view: arts-slot owner --------------------------------
    // u16 type id at +0 (fed to findObjB28ById), u16 bdat row key at +0xC, a
    // 0x49-stride byte-row table at +0xE8 (indexed by the +0x58 column
    // value), and the embedded CActorParam at +0x17C (vtable slots 0xA4 /
    // 0x28C / 0x32C).

    // -- __ct__8009ED08 stack-snapshot blocks (entryB param sub-region) -----
    // The constructor snapshots three blocks of entryB's param area to stack
    // locals across the CActorParam_copyAll call, then restores them. The field
    // types drive the retail copy shapes: block1 = 2 u16s + a word-pair
    // counted loop; block2 = u32 + 8 u16s + a u16[0x38] loop (save) / word
    // pairs (restore); block3 = 12 words.
    struct CtrlObjectParamCopyBlock1 {   // 0x1524 bytes
        u16 field_00;
        u16 field_02;
        u8  field_04[0x1520];
    };
    struct CtrlObjectParamCopyBlock2 {   // 0x84 bytes
        u32 field_00;
        u16 field_04;
        u16 field_06;
        u16 field_08;
        u16 field_0A;
        s16 field_0C;
        s16 field_0E;
        u16 field_10;
        u16 field_12;
        u16 field_14[0x38];
    };
    struct CtrlObjectParamCopyBlock3 {   // 0x30 bytes
        u32 field_00[0xC];
    };

} // namespace cf

