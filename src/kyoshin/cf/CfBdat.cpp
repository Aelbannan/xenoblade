#include "decomp.h"
#include "kyoshin/cf/CfBdat.hpp"
#include "types.h"

// .data (retail 0xC0): quest name table, then the compiler-emitted CfBdat vtable + RTTI base list.
// Typed .rodata (retail 0x420): type name + bdat table-name pool + face names.
// Sizes are retail gaps so the section packs exactly.


// ITM_equiplist column name "pc<owner>", rewritten by bdatPcPartsRes.
char gBdatPcColumn[8] = "pc1";

#include "monolib/util/FixStr.hpp"
#include <revolution/OS.h>
#include "kyoshin/cf/CfGameManager.hpp"
#include <cstring>
#include "kyoshin/cf/CItemBlockApi.hpp"
#include "kyoshin/code_800AA008.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

cf::CfBdat::~CfBdat() {}

void cf::CfBdat::loadBdatFileTable() {
    Bdat_GetTable_AA34();
    spBtlPcListFileData = getFP("BTL_pclist");
    spBtlEneListFileData = getFP("BTL_enelist");
    spBtlSkillListFileData = getFP("BTL_skilllist");
    spBtlGrowListFileData = getFP("BTL_growlist");
    spBtlBuffListFileData = getFP("BTL_bufflist");
    spFldPointListFileData = getFP("FLD_pointlist");
    spFldTboxListFileData = getFP("FLD_tboxlist");
    spBtlCamListFileData = getFP("BTL_camlist");
    spBtlCamDataListFileData = getFP("BTL_camdatalist");
    spBtlCrystalNameListFileData = getFP("BTL_crystalnamelist");
    spMnuItemFileData = getFP("MNU_item");
    spFldNpcListFileData = getFP("FLD_npclist");
    spFldMapListFileData = getFP("FLD_maplist");
    spLandmarkListFileData = getFP("landmarklist");
    spFldValPopListFileData = getFP("FLD_valpoplist");
    spFldDmObjListFileData = getFP("FLD_dmobjlist");
    spItmItemListFileData = getFP("ITM_itemlist");
    spItmWpnListFileData = getFP("ITM_wpnlist");
    spItmEquipListFileData = getFP("ITM_equiplist");
    spItmCrystalListFileData = getFP("ITM_crystallist");
    spItmDropCrystalListFileData = getFP("ITM_dropcrystallist");
    spItmCollectListFileData = getFP("ITM_collectlist");
    spItmMaterialListFileData = getFP("ITM_materiallist");
    spItmValuableListFileData = getFP("ITM_valuablelist");
    spItmArtsListFileData = getFP("ITM_artslist");
    spItmHeadListFileData = getFP("ITM_headlist");
    spItmBodyListFileData = getFP("ITM_bodylist");
    spItmArmListFileData = getFP("ITM_armlist");
    spItmWaistListFileData = getFP("ITM_waistlist");
    spItmLeggListFileData = getFP("ITM_legglist");
    gCurFldMapRow = 0;
    gCachedFldMapRow = 0;
    gFldMapRowTimer = 0.0f;
    gpBdatFetchCache = NULL;
    spBtlPsvSkillFileData = getFP("BTL_PSVskill");
    spBtlPsvLinkFileData = getFP("BTL_PSVlink");
    spBtlPssListFileData = getFP("BTL_PSSlist");
    const char* names[28] = {
        "JNL_quest0000", "JNL_quest0101", "JNL_quest0201", "JNL_quest0301",
        "JNL_quest0401", "JNL_quest0402", "JNL_quest0501", "JNL_quest0601",
        "JNL_quest0701", "JNL_quest0801", "JNL_quest0901", "JNL_quest1001",
        "JNL_quest1101", "JNL_quest1201", "JNL_quest1202", "JNL_quest1301",
        "JNL_quest1401", "JNL_quest1501", "JNL_quest1601", "JNL_quest1601",
        "JNL_quest1701", "JNL_quest1801", "JNL_quest1901", "JNL_quest2001",
        "JNL_quest2101", "JNL_quest2201", "JNL_quest2301", "JNL_quest2401",
    };
    for (int i = 0; i < 28; i++) {
        gQuestBdatTables[i] = getFP(names[i]);
    }
    resetMapBdatFileDataPointers();
    if (spEveBdatHandle != NULL) {
        CDeviceFile::cancel(spEveBdatHandle);
        spEveBdatHandle = NULL;
    }
    if (gEveBdatData != NULL) {
        CBdat::getEntry(3);
        if (gEveBdatData != NULL) {
            mtl::MemManager::deallocate(gEveBdatData);
        }
    }
    gEveBdatData = NULL;
    spEveBdatHandle = NULL;
}

// [.bss] 0x80573D18 (0x70): the 28 per-quest BDAT table pointers filled by
// this TU (JP map: a CfBdat static, lbl_80577510__Q22cf6CfBdat). Kept under
// its US label; CFloorMap.hpp and the quest/menu views declare it.
BdatHeader* gQuestBdatTables[0x1C];

// name-guess: no retail/JP map name for this .data table (us lbl_eu_8052E6F0).
const char* sBdatExwpTags[10] = {
    "", "EXwp_L", "EXwp_R", "EXwp_R", "EXwp_S", "EXwp_H",
    "EXwp_HL", "EXwp_HR", "EXwp_HR", 0,
};

void cf::CfBdat::resetMapBdatFileDataPointers() {
    spCurRouteListFileData = NULL;
    spCurMapEffListFileData = NULL;
    spCurMapObjListFileData = NULL;
    spCurMapLodListFileData = NULL;
    spCurMapSeListFileData = NULL;
    spCurFldGimCamListFileData = NULL;
    spCurLItemListFileData = NULL;
    spCurExTalkListFileData = NULL;
    spCurMineListFileData = NULL;
    spCurBtlEneListFileData = NULL;
    spCurGimListFileData = NULL;
    spCurFieldLockFileData = NULL;
    spCurElvGmFileData = NULL;
    spCurWarpGmFileData = NULL;
    spCurJumpGmFileData = NULL;
    spCurItemGmFileData = NULL;
    spCurGimSvOffFileData = NULL;
    spCurGimEneFileData = NULL;
    spCurGimMessFileData = NULL;
    spCurDropNmlListFileData = NULL;
    spCurDropRarListFileData = NULL;
    spCurDropSprListFileData = NULL;
}

void cf::CfBdat::loadMapBdatFileDataPointers(int mapId, int areaId) {
    ml::FixStr<64> name(true);
    name.format("routelist%02d%02d", mapId, areaId);
    spCurRouteListFileData = getFP(name.c_str());
    name.format("mapefflist%02d%02d", mapId, areaId);
    spCurMapEffListFileData = getFP(name.c_str());
    name.format("mapobjlist%02d%02d", mapId, areaId);
    spCurMapObjListFileData = getFP(name.c_str());
    name.format("maplodlist%02d%02d", mapId, areaId);
    spCurMapLodListFileData = getFP(name.c_str());
    name.format("mapselist%02d%02d", mapId, areaId);
    spCurMapSeListFileData = getFP(name.c_str());
    name.format("FLD_GimCamList%02d%02d", mapId, areaId);
    spCurFldGimCamListFileData = getFP(name.c_str());
    name.format("Litemlist%02d%02d", mapId, areaId);
    spCurLItemListFileData = getFP(name.c_str());
    name.format("extalklist%02d%02d", mapId, areaId);
    spCurExTalkListFileData = getFP(name.c_str());
    name.format("minelist%02d%02d", mapId, areaId);
    spCurMineListFileData = getFP(name.c_str());
    name.format("BTL_enelist%02d%02d", mapId, areaId);
    spCurBtlEneListFileData = getFP(name.c_str());
    name.format("Gimlist%02d%02d", mapId, areaId);
    spCurGimListFileData = getFP(name.c_str());
    name.format("FieldLock%02d%02d", mapId, areaId);
    spCurFieldLockFileData = getFP(name.c_str());
    name.format("ElvGm%02d%02d", mapId, areaId);
    spCurElvGmFileData = getFP(name.c_str());
    name.format("WarpGm%02d%02d", mapId, areaId);
    spCurWarpGmFileData = getFP(name.c_str());
    name.format("JumpGm%02d%02d", mapId, areaId);
    spCurJumpGmFileData = getFP(name.c_str());
    name.format("ItemGm%02d%02d", mapId, areaId);
    spCurItemGmFileData = getFP(name.c_str());
    name.format("GimSVoff%02d%02d", mapId, areaId);
    spCurGimSvOffFileData = getFP(name.c_str());
    name.format("GimEne%02d%02d", mapId, areaId);
    spCurGimEneFileData = getFP(name.c_str());
    name.format("GimMess%02d%02d", mapId, areaId);
    spCurGimMessFileData = getFP(name.c_str());
    name.format("drop_nmllist%02d%02d", mapId, areaId);
    spCurDropNmlListFileData = getFP(name.c_str());
    name.format("drop_rarlist%02d%02d", mapId, areaId);
    spCurDropRarListFileData = getFP(name.c_str());
    name.format("drop_sprlist%02d%02d", mapId, areaId);
    spCurDropSprListFileData = getFP(name.c_str());
}

// Typed .sbss
// Zero-fill section: only size (0x98) and align (8) are compared.
BdatHeader* cf::CfBdat::spBtlPcListFileData;
BdatHeader* cf::CfBdat::spBtlEneListFileData;
BdatHeader* cf::CfBdat::spFldNpcListFileData;
void* gpBdatFetchCache;
BdatHeader* cf::CfBdat::spLandmarkListFileData;
BdatHeader* cf::CfBdat::spCurRouteListFileData;
BdatHeader* cf::CfBdat::spFldMapListFileData;
BdatHeader* cf::CfBdat::spCurMapEffListFileData;
BdatHeader* cf::CfBdat::spCurMapObjListFileData;
BdatHeader* cf::CfBdat::spCurMapLodListFileData;
BdatHeader* cf::CfBdat::spCurMapSeListFileData;
BdatHeader* cf::CfBdat::spCurFldGimCamListFileData;
BdatHeader* cf::CfBdat::spCurLItemListFileData;
BdatHeader* cf::CfBdat::spCurExTalkListFileData;
BdatHeader* cf::CfBdat::spCurMineListFileData;
BdatHeader* cf::CfBdat::spCurBtlEneListFileData;
BdatHeader* cf::CfBdat::spFldValPopListFileData;
BdatHeader* cf::CfBdat::spFldDmObjListFileData;
BdatHeader* cf::CfBdat::spBtlSkillListFileData;
BdatHeader* cf::CfBdat::spBtlGrowListFileData;
BdatHeader* cf::CfBdat::spBtlBuffListFileData;
BdatHeader* cf::CfBdat::spFldPointListFileData;
BdatHeader* cf::CfBdat::spFldTboxListFileData;
BdatHeader* cf::CfBdat::spItmItemListFileData;
BdatHeader* cf::CfBdat::spItmNullListFileData;
BdatHeader* cf::CfBdat::spItmWpnListFileData;
BdatHeader* cf::CfBdat::spItmEquipListFileData;
BdatHeader* cf::CfBdat::spItmCrystalListFileData;
BdatHeader* cf::CfBdat::spItmDropCrystalListFileData;
BdatHeader* cf::CfBdat::spItmCollectListFileData;
BdatHeader* cf::CfBdat::spItmMaterialListFileData;
BdatHeader* cf::CfBdat::spItmValuableListFileData;
BdatHeader* cf::CfBdat::spItmArtsListFileData;
BdatHeader* cf::CfBdat::spItmHeadListFileData;
BdatHeader* cf::CfBdat::spItmBodyListFileData;
BdatHeader* cf::CfBdat::spItmArmListFileData;
BdatHeader* cf::CfBdat::spItmWaistListFileData;
BdatHeader* cf::CfBdat::spItmLeggListFileData;
BdatHeader* cf::CfBdat::spCurGimListFileData;
BdatHeader* cf::CfBdat::spCurFieldLockFileData;
BdatHeader* cf::CfBdat::spCurElvGmFileData;
BdatHeader* cf::CfBdat::spCurWarpGmFileData;
BdatHeader* cf::CfBdat::spCurJumpGmFileData;
BdatHeader* cf::CfBdat::spCurItemGmFileData;
BdatHeader* cf::CfBdat::spCurGimSvOffFileData;
BdatHeader* cf::CfBdat::spCurGimEneFileData;
BdatHeader* cf::CfBdat::spCurGimMessFileData;
BdatHeader* cf::CfBdat::spCurDropNmlListFileData;
BdatHeader* cf::CfBdat::spCurDropRarListFileData;
BdatHeader* cf::CfBdat::spCurDropSprListFileData;
BdatHeader* cf::CfBdat::spBtlPsvSkillFileData;
BdatHeader* cf::CfBdat::spBtlPsvLinkFileData;
BdatHeader* cf::CfBdat::spBtlPssListFileData;
BdatHeader* cf::CfBdat::spBtlCamListFileData;
BdatHeader* cf::CfBdat::spBtlCamDataListFileData;
BdatHeader* cf::CfBdat::spBtlCrystalNameListFileData;
BdatHeader* cf::CfBdat::spMnuItemFileData;
BdatHeader* cf::CfBdat::spMnuEveStartFileData;
BdatHeader* cf::CfBdat::spMnuEveTableFileData;
CFileHandle* cf::CfBdat::spEveBdatHandle;
void* gEveBdatData;
u32 gCurFldMapRow;
u32 gCachedFldMapRow;
float gFldMapRowTimer;
cf::CfBdat* cf::CfBdat::spInstance;
// The singleton the event BDAT read reports to. Built by the static
// initializer: the inline ctor records it in spInstance (no registered dtor).
cf::CfBdat cf::CfBdat::sInstance;

// us-80142524: drop the cached route table, then fetch name's file pointer.
void bdatFetchCache(const char* name) {
    void* fp;
    if (name != NULL) {
        fp = getFP(name);
    } else {
        fp = NULL;
    }
    gpBdatFetchCache = fp;
}

// us-80142558: one past the last row id of the current map's route table.
u32 bdatTotalRows() {
    Bdat_GetTable_AA34();
    BdatHeader* table = ::cf::CfBdat::spCurRouteListFileData;
    return Bdat_GetRowBase_B41C(table) + Bdat_GetMaxRow_B1EC(table);
}

// name-guess: the FLD_maplist table, as the opaque handle the Bdat calls take.
static inline void* getFldMapList() {
    return ::cf::CfBdat::spFldMapListFileData;
}

// us-801425a4: find the FLD_maplist row whose resource name is the token
// packed from (a, b); 0 when the table is missing or no row matches.
int bdatLookupRes(u32 a, u32 b) {
    void* table = getFldMapList();
    ml::FixStr<64> name(true);
    Tok_FormatStr(name, Tok_Pack08(a, b), 0, 0);
    if (table != NULL) {
        int base = Bdat_GetRowBase_B41C(table);
        int end = base + Bdat_GetMaxRow_B1EC(table);
        for (int row = base; row < end; row++) {
            if (strcmp(name.c_str(), (const char*)getBdatStringColumnValue(table, "resource", row)) == 0) {
                return row;
            }
        }
    }
    return 0;
}

// us-80142670: remember the previous FLD_maplist row, reset the blend, and
// select the row for (a, b).
void bdatSetResRow(u32 a, u32 b) {
    gFldMapRowTimer = 0.0f;
    gCachedFldMapRow = gCurFldMapRow;
    gCurFldMapRow = bdatLookupRes(a, b);
}

// us-8014274c: split a FLD_maplist row's resource token into its map and
// area ids; true when the token is valid.
bool bdatUnpackRes(u16* mapId, u16* areaId, int row) {
    Bdat_GetTable_AA34();
    u32 tok = Tok_ParseFile((const char*)getBdatStringColumnValue(
        getFldMapList(), "resource", row));
    *mapId = (tok >> 20) & 0x7F;
    *areaId = (tok >> 10) & 0x3FF;
    return tok != 0;
}

// us-801427c8: a landmark row's position (posX/posY/posZ are s16 columns).
void bdatGetPosXYZ(Vec* out, int row) {
    Bdat_GetTable_AA34();
    BdatHeader* table = ::cf::CfBdat::spLandmarkListFileData;
    BdatValue vx;
    vx.w = getBdatStringColumnValue(table, "posX", row);
    s16 x = vx.s;
    BdatValue vy;
    vy.w = getBdatStringColumnValue(table, "posY", row);
    s16 y = vy.s;
    BdatValue vz;
    vz.w = getBdatStringColumnValue(table, "posZ", row);
    s16 z = vz.s;
    OSs16tof32(&x, &out->x);
    OSs16tof32(&y, &out->y);
    OSs16tof32(&z, &out->z);
}

// us-80142894: resource token of a party member's equipment model. Default
// parts (no index) pack a fixed token; otherwise ITM_equiplist gives the
// part-table row (column "pc<owner>") and the slot when none is given.
u32 bdatPcPartsRes(u32 owner, s16 index, u32 slot, u32 flags) {
    BdatHeader* equip;
    u32 result = 0;
    if (slot != 0 && index <= 0 && slot < 6) {
        if (owner == 8) {
            return Tok_Pack10(owner, 4, slot);
        }
        return Tok_Pack10(owner, 1, slot);
    }
    if (index != 0) {
        snprintf(gBdatPcColumn, sizeof(gBdatPcColumn), "pc%d", owner);
        equip = ::cf::CfBdat::spItmEquipListFileData;
        BdatValue vrow;
        vrow.w = getBdatStringColumnValue(equip, gBdatPcColumn, index);
        int row = vrow.b;
        BdatValue vparts;
        vparts.w = getBdatStringColumnValue(equip, "parts", index);
        u32 parts = vparts.b;
        if (slot == 0) {
            slot = parts;
        }
        BdatHeader* table;
        u16 kind = slot;
        if (kind == 1) {
            table = ::cf::CfBdat::spItmHeadListFileData;
        } else if (kind == 2) {
            table = ::cf::CfBdat::spItmBodyListFileData;
        } else if (kind == 3) {
            table = ::cf::CfBdat::spItmArmListFileData;
        } else if (kind == 4) {
            table = ::cf::CfBdat::spItmWaistListFileData;
        } else if (kind == 5) {
            table = ::cf::CfBdat::spItmLeggListFileData;
        } else {
            table = NULL;
        }
        if (row != 0) {
            result = Tok_ParseFile((const char*)getBdatStringColumnValue(table, "resource", row));
        }
    }
    return result;
}

// us-801429e4: resource token of an ITM_wpnlist row (0 when out of range).
u32 bdatResByIndex(int row) {
    u32 result = 0;
    if (row != 0) {
        BdatHeader* table = ::cf::CfBdat::spItmWpnListFileData;
        int base = Bdat_GetRowBase_B41C(table);
        if (row < (int)(base + Bdat_GetMaxRow_B1EC(table))) {
            result = Tok_ParseFile((const char*)getBdatStringColumnValue(table, "resource", row));
        }
    }
    return result;
}

// us-80142a78 - resolve a family/item id into an equip/resource handle.
// Category 2 reads the ITM_wpnlist name column; 4..8 map onto bdatPcPartsRes slots.
u32 bdatResolveItem(u32 owner, u16 itemId, u32 flags) {
    if (itemId == 0) {
        return 0;
    }
    u16 category;
    u16 index;
    CItem_resolveFamilyBdat(itemId, &category, &index);
    if (category == 2) {
        return Tok_ParseFile((const char*)getBdatStringColumnValue(
            ::cf::CfBdat::spItmWpnListFileData, "resource", (s32)index));
    }
    u32 slot = 0;
    if (category == 4) {
        slot = 1;
    } else if (category == 5) {
        slot = 2;
    } else if (category == 6) {
        slot = 3;
    } else if (category == 7) {
        slot = 4;
    } else if (category == 8) {
        slot = 5;
    }
    return bdatPcPartsRes(owner, (s16)index, slot, flags);
}

// us-80142b58: a byte column of the current weapon table; `which` picks the
// battle or default mount column.
u16 bdatMountValue(int row, int which) {
    u16 result = 0;
    if (row != 0) {
        Bdat_GetTable_AA34();
        void* table = (void*)cf::CfGameManager::getGlobalWord640F4();
        BdatValue v;
        v.w = getBdatStringColumnValue(table, which ? "bat_mount" : "def_mount", row);
        result = v.b;
    }
    return result;
}

// Name column of an item-family table row. Every caller inlines it, so mwld
// dead-strips the out-of-line copy; its "name" literal stays in the pool.
const char* bdatNameColumn(BdatHeader* table, int row) {
    return (const char*)getBdatStringColumnValue(table, "name", row);
}

const char* bdatGetItemName(u16 index) {
    BdatValue vtype;
    vtype.w = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "itemType", index);
    u32 type = vtype.h;
    BdatValue vid;
    vid.w = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "itemID", index);
    u32 id = vid.h;
    if (index == 0) {
        return "\x96\xA2\x92\xE8\x8B\x60\x83\x41\x83\x43\x83\x65\x83\x80";
    }
    BdatHeader* tables[14] = {
        NULL,
        ::cf::CfBdat::spItmNullListFileData,
        ::cf::CfBdat::spItmWpnListFileData,
        ::cf::CfBdat::spBtlSkillListFileData,
        ::cf::CfBdat::spItmEquipListFileData,
        ::cf::CfBdat::spItmEquipListFileData,
        ::cf::CfBdat::spItmEquipListFileData,
        ::cf::CfBdat::spItmEquipListFileData,
        ::cf::CfBdat::spItmEquipListFileData,
        ::cf::CfBdat::spItmCrystalListFileData,
        ::cf::CfBdat::spItmCollectListFileData,
        ::cf::CfBdat::spItmMaterialListFileData,
        ::cf::CfBdat::spItmValuableListFileData,
        ::cf::CfBdat::spItmArtsListFileData,
    };
    return bdatNameColumn(tables[type], id);
}
// Weapon-id translator: ids with top-5-bit tag 5 pass through; other
// nonzero ids index the ITM_wpnlist table via its name column.
u32 cf::CfBdat::resolveWpnTok(u32 param1) {
    if (param1 != 0) {
        if ((param1 >> 27) == 5) {
            return param1;
        }
        return bdatResByIndex((u16)param1);
    }
    return 0;
}

// us-80142d60: the weapon-table kind byte in `column` for row, remapped by
// the two-handed flag (kinds 3/8 shift by one when flag is clear; kinds 1/6
// read as 0 when flag is clear).
u32 bdatBitFromCol(u32 row, const char* column, u32 flag) {
    u8 kind = 0;
    if (row != 0) {
        Bdat_GetTable_AA34();
        void* table = (void*)cf::CfGameManager::getGlobalWord640F4();
        u32 base = Bdat_GetRowBase_B41C(table);
        if (row < base + Bdat_GetMaxRow_B1EC(table)) {
            BdatValue v;
            v.w = getBdatStringColumnValue(table, column, row);
            kind = v.b;
            if (kind == 3) {
                return (flag == 0) + 1;
            }
            if (kind == 8) {
                return (flag == 0) + 6;
            }
            if ((kind == 1 || kind == 6) && flag == 0) {
                kind = 0;
            }
        }
    }
    return kind;
}

// us-80142e2c: index of an EXwp attach tag in sBdatExwpTags (0 = none).
extern "C" int lookupExwpTag(const char* tag) {
    if (tag != NULL) {
        for (u32 i = 1; i < 9; i++) {
            if (strcmp(tag, sBdatExwpTags[i]) == 0) {
                return i;
            }
        }
    }
    return 0;
}

const char* cf::CfBdat::getBdatStringEntry(u16 index) {
    return sBdatExwpTags[index];
}

// Queues the async read of the event BDAT; OnFileEvent registers the loaded
// table as entry 3. Nothing in the shipped link calls it, so mwld dead-strips
// the body and only its path literal remains in the pool.
void cf::CfBdat::requestEventBdat() {
    spEveBdatHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
        "common/jp/bdat_eve.bin", &sInstance, 0, 0);
}

bool cf::CfBdat::OnFileEvent(CEventFile* pEventFile) {
    bool handled = false;
    if (spEveBdatHandle == pEventFile->mFileHandle) {
        if (pEventFile->unk0 == 1 && pEventFile->field_14 != 0) {
            CBdat::setBdatEntry(3, gEveBdatData);
            spMnuEveStartFileData = getFP("MNU_eve_start");
            spMnuEveTableFileData = getFP("MNU_eve_table");
        }
        spEveBdatHandle = NULL;
        handled = true;
    }
    return handled;
}
