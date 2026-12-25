#include "decomp.h"
#include "kyoshin/cf/CfBdat.hpp"
#include "types.h"

// .data (retail 0xC0): quest name table, then the compiler-emitted CfBdat vtable + RTTI base list.
// Typed .rodata (retail 0x420): type name + bdat table-name pool + face names.
// Sizes are retail gaps so the section packs exactly.


// ITM_equiplist column name "pc<owner>", rewritten by CfBdat::getPcPartsRes.
char gBdatPcColumn[8] = "pc1";

#include "monolib/util/FixStr.hpp"
#include <revolution/OS.h>
#include "kyoshin/cf/CfGameManager.hpp"
#include <cstring>
#include "kyoshin/cf/CItemBlockApi.hpp"
#include "kyoshin/code_800AA008.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/code_800AA008_Tok.hpp"

cf::CfBdat::~CfBdat() {}

void cf::CfBdat::loadBdatFileTable() {
    spBtlPcListFileData = CBdat::getInstance()->getFP("BTL_pclist");
    spBtlEneListFileData = CBdat::getFP("BTL_enelist");
    spBtlSkillListFileData = CBdat::getFP("BTL_skilllist");
    spBtlGrowListFileData = CBdat::getFP("BTL_growlist");
    spBtlBuffListFileData = CBdat::getFP("BTL_bufflist");
    spFldPointListFileData = CBdat::getFP("FLD_pointlist");
    spFldTboxListFileData = CBdat::getFP("FLD_tboxlist");
    spBtlCamListFileData = CBdat::getFP("BTL_camlist");
    spBtlCamDataListFileData = CBdat::getFP("BTL_camdatalist");
    spBtlCrystalNameListFileData = CBdat::getFP("BTL_crystalnamelist");
    spMnuItemFileData = CBdat::getFP("MNU_item");
    spFldNpcListFileData = CBdat::getFP("FLD_npclist");
    spFldMapListFileData = CBdat::getFP("FLD_maplist");
    spLandmarkListFileData = CBdat::getFP("landmarklist");
    spFldValPopListFileData = CBdat::getFP("FLD_valpoplist");
    spFldDmObjListFileData = CBdat::getFP("FLD_dmobjlist");
    spItmItemListFileData = CBdat::getFP("ITM_itemlist");
    spItmWpnListFileData = CBdat::getFP("ITM_wpnlist");
    spItmEquipListFileData = CBdat::getFP("ITM_equiplist");
    spItmCrystalListFileData = CBdat::getFP("ITM_crystallist");
    spItmDropCrystalListFileData = CBdat::getFP("ITM_dropcrystallist");
    spItmCollectListFileData = CBdat::getFP("ITM_collectlist");
    spItmMaterialListFileData = CBdat::getFP("ITM_materiallist");
    spItmValuableListFileData = CBdat::getFP("ITM_valuablelist");
    spItmArtsListFileData = CBdat::getFP("ITM_artslist");
    spItmHeadListFileData = CBdat::getFP("ITM_headlist");
    spItmBodyListFileData = CBdat::getFP("ITM_bodylist");
    spItmArmListFileData = CBdat::getFP("ITM_armlist");
    spItmWaistListFileData = CBdat::getFP("ITM_waistlist");
    spItmLeggListFileData = CBdat::getFP("ITM_legglist");
    gCurFldMapRow = 0;
    gCachedFldMapRow = 0;
    gFldMapRowTimer = 0.0f;
    gpBdatFetchCache = NULL;
    spBtlPsvSkillFileData = CBdat::getFP("BTL_PSVskill");
    spBtlPsvLinkFileData = CBdat::getFP("BTL_PSVlink");
    spBtlPssListFileData = CBdat::getFP("BTL_PSSlist");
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
        gQuestBdatTables[i] = CBdat::getFP(names[i]);
    }
    resetMapBdatFileDataPointers();
    if (spEveBdatHandle != NULL) {
        CDeviceFile::cancel(spEveBdatHandle);
        spEveBdatHandle = NULL;
    }
    if (gEveBdatData != NULL) {
        CBdat::clearEntry(3);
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
    spCurRouteListFileData = CBdat::getFP(name.c_str());
    name.format("mapefflist%02d%02d", mapId, areaId);
    spCurMapEffListFileData = CBdat::getFP(name.c_str());
    name.format("mapobjlist%02d%02d", mapId, areaId);
    spCurMapObjListFileData = CBdat::getFP(name.c_str());
    name.format("maplodlist%02d%02d", mapId, areaId);
    spCurMapLodListFileData = CBdat::getFP(name.c_str());
    name.format("mapselist%02d%02d", mapId, areaId);
    spCurMapSeListFileData = CBdat::getFP(name.c_str());
    name.format("FLD_GimCamList%02d%02d", mapId, areaId);
    spCurFldGimCamListFileData = CBdat::getFP(name.c_str());
    name.format("Litemlist%02d%02d", mapId, areaId);
    spCurLItemListFileData = CBdat::getFP(name.c_str());
    name.format("extalklist%02d%02d", mapId, areaId);
    spCurExTalkListFileData = CBdat::getFP(name.c_str());
    name.format("minelist%02d%02d", mapId, areaId);
    spCurMineListFileData = CBdat::getFP(name.c_str());
    name.format("BTL_enelist%02d%02d", mapId, areaId);
    spCurBtlEneListFileData = CBdat::getFP(name.c_str());
    name.format("Gimlist%02d%02d", mapId, areaId);
    spCurGimListFileData = CBdat::getFP(name.c_str());
    name.format("FieldLock%02d%02d", mapId, areaId);
    spCurFieldLockFileData = CBdat::getFP(name.c_str());
    name.format("ElvGm%02d%02d", mapId, areaId);
    spCurElvGmFileData = CBdat::getFP(name.c_str());
    name.format("WarpGm%02d%02d", mapId, areaId);
    spCurWarpGmFileData = CBdat::getFP(name.c_str());
    name.format("JumpGm%02d%02d", mapId, areaId);
    spCurJumpGmFileData = CBdat::getFP(name.c_str());
    name.format("ItemGm%02d%02d", mapId, areaId);
    spCurItemGmFileData = CBdat::getFP(name.c_str());
    name.format("GimSVoff%02d%02d", mapId, areaId);
    spCurGimSvOffFileData = CBdat::getFP(name.c_str());
    name.format("GimEne%02d%02d", mapId, areaId);
    spCurGimEneFileData = CBdat::getFP(name.c_str());
    name.format("GimMess%02d%02d", mapId, areaId);
    spCurGimMessFileData = CBdat::getFP(name.c_str());
    name.format("drop_nmllist%02d%02d", mapId, areaId);
    spCurDropNmlListFileData = CBdat::getFP(name.c_str());
    name.format("drop_rarlist%02d%02d", mapId, areaId);
    spCurDropRarListFileData = CBdat::getFP(name.c_str());
    name.format("drop_sprlist%02d%02d", mapId, areaId);
    spCurDropSprListFileData = CBdat::getFP(name.c_str());
}

// Typed .sbss
// Zero-fill section: only size (0x98) and align (8) are compared.
BdatHeader* cf::CfBdat::spBtlPcListFileData;
BdatHeader* cf::CfBdat::spBtlEneListFileData;
BdatHeader* cf::CfBdat::spFldNpcListFileData;
BdatHeader* gpBdatFetchCache;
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
int gCurFldMapRow;
int gCachedFldMapRow;
float gFldMapRowTimer;
cf::CfBdat* cf::CfBdat::spInstance;
// The singleton the event BDAT read reports to. Built by the static
// initializer: the inline ctor records it in spInstance (no registered dtor).
cf::CfBdat cf::CfBdat::sInstance;

// Drop the cached route table, then fetch name's file pointer.
void cf::CfBdat::fetchCache(const char* name) {
    BdatHeader* fp;
    if (name != NULL) {
        fp = CBdat::getFP(name);
    } else {
        fp = NULL;
    }
    gpBdatFetchCache = fp;
}

// One past the last row id of the current map's route table.
u32 cf::CfBdat::getTotalRows() {
    CBdat::getInstance();
    BdatHeader* table = ::cf::CfBdat::spCurRouteListFileData;
    return CBdat::getRowBase(table) + CBdat::getMaxRow(table);
}

// Find the FLD_maplist row whose resource name is the token
// packed from (a, b); 0 when the table is missing or no row matches.
int cf::CfBdat::lookupRes(u32 a, u32 b) {
    BdatHeader* table = ::cf::CfBdat::getFldMapList();
    ml::FixStr<64> name(true);
    formatToken(name, packToken08(a, b), 0, 0);
    if (table != NULL) {
        int base = CBdat::getRowBase(table);
        int end = base + CBdat::getMaxRow(table);
        for (int row = base; row < end; row++) {
            if (strcmp(name.c_str(), getBdatStringColumnValue(table, "resource", row).str) == 0) {
                return row;
            }
        }
    }
    return 0;
}

// Remember the previous FLD_maplist row, reset the blend, and
// select the row for (a, b).
void cf::CfBdat::setResRow(u32 a, u32 b) {
    gFldMapRowTimer = 0.0f;
    gCachedFldMapRow = gCurFldMapRow;
    gCurFldMapRow = lookupRes(a, b);
}

bool cf::CfBdat::unpackRes(u16* mapId, u16* areaId, int row) {
    CBdat::getInstance();
    u32 tok = parseTokenFile(getBdatStringColumnValue(
        ::cf::CfBdat::getFldMapList(), "resource", row).str);
    *mapId = Tok_GetParam1(tok);
    *areaId = Tok_GetParam2(tok);
    return tok != 0;
}

// A landmark row's position (posX/posY/posZ are s16 columns).
void cf::CfBdat::getPosXYZ(Vec* out, int row) {
    CBdat::getInstance();
    BdatHeader* table = ::cf::CfBdat::spLandmarkListFileData;
    BdatValue vx = getBdatStringColumnValue(table, "posX", row);
    s16 x = vx.s;
    BdatValue vy = getBdatStringColumnValue(table, "posY", row);
    s16 y = vy.s;
    BdatValue vz = getBdatStringColumnValue(table, "posZ", row);
    s16 z = vz.s;
    OSs16tof32(&x, &out->x);
    OSs16tof32(&y, &out->y);
    OSs16tof32(&z, &out->z);
}

// Resource token of a party member's equipment model. Default
// parts (no index) pack a fixed token; otherwise ITM_equiplist gives the
// part-table row (column "pc<owner>") and the slot when none is given.
u32 cf::CfBdat::getPcPartsRes(u32 owner, s16 index, u32 slot, u32 flags) {
    BdatHeader* equip;
    u32 result = 0;
    if (slot != 0 && index <= 0 && slot < 6) {
        if (owner == 8) {
            return packToken10(owner, 4, slot);
        }
        return packToken10(owner, 1, slot);
    }
    if (index != 0) {
        snprintf(gBdatPcColumn, sizeof(gBdatPcColumn), "pc%d", owner);
        equip = ::cf::CfBdat::spItmEquipListFileData;
        BdatValue vrow = getBdatStringColumnValue(equip, gBdatPcColumn, index);
        int row = vrow.b;
        BdatValue vparts = getBdatStringColumnValue(equip, "parts", index);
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
            result = parseTokenFile(getBdatStringColumnValue(table, "resource", row).str);
        }
    }
    return result;
}

// Resource token of an ITM_wpnlist row (0 when out of range).
u32 cf::CfBdat::getResByIndex(int row) {
    u32 result = 0;
    if (row != 0) {
        BdatHeader* table = ::cf::CfBdat::spItmWpnListFileData;
        int base = CBdat::getRowBase(table);
        if (row < (int)(base + CBdat::getMaxRow(table))) {
            result = parseTokenFile(getBdatStringColumnValue(table, "resource", row).str);
        }
    }
    return result;
}

// Resolve a family/item id into an equip/resource handle.
// Category 2 reads the ITM_wpnlist name column; 4..8 map onto CfBdat::getPcPartsRes slots.
u32 cf::CfBdat::resolveItem(u32 owner, u16 itemId, u32 flags) {
    if (itemId == 0) {
        return 0;
    }
    u16 category;
    u16 index;
    getItemFamilyBdat(itemId, &category, &index);
    if (category == 2) {
        return parseTokenFile(getBdatStringColumnValue(
            ::cf::CfBdat::spItmWpnListFileData, "resource", (s32)index).str);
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
    return getPcPartsRes(owner, (s16)index, slot, flags);
}

// A byte column of the current weapon table; `which` picks the
// battle or default mount column.
u16 cf::CfBdat::getMountValue(int row, int which) {
    u16 result = 0;
    if (row != 0) {
        CBdat::getInstance();
        BdatHeader* table = cf::CfGameManager::getWeaponList();
        BdatValue v = getBdatStringColumnValue(table, which ? "bat_mount" : "def_mount", row);
        result = v.b;
    }
    return result;
}

// Name column of an item-family table row. Every caller inlines it, so mwld
// dead-strips the out-of-line copy; its "name" literal stays in the pool.
const char* bdatNameColumn(BdatHeader* table, int row) {
    return getBdatStringColumnValue(table, "name", row).str;
}

const char* cf::CfBdat::getItemName(u16 index) {
    BdatValue vtype = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "itemType", index);
    u32 type = vtype.h;
    BdatValue vid = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "itemID", index);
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
        return getResByIndex((u16)param1);
    }
    return 0;
}

// The weapon-table kind byte in `column` for row, remapped by
// the two-handed flag (kinds 3/8 shift by one when flag is clear; kinds 1/6
// read as 0 when flag is clear).
u32 bdatBitFromCol(u32 row, const char* column, u32 flag) {
    u8 kind = 0;
    if (row != 0) {
        CBdat::getInstance();
        BdatHeader* table = cf::CfGameManager::getWeaponList();
        u32 base = CBdat::getRowBase(table);
        if (row < base + CBdat::getMaxRow(table)) {
            BdatValue v = getBdatStringColumnValue(table, column, row);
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

// Index of an EXwp attach tag in sBdatExwpTags (0 = none).
int lookupExwpTag(const char* tag) {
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
        if (pEventFile->mResult == CBM_DONE && pEventFile->mLength != 0) {
            CBdat::setBdatEntry(3, gEveBdatData);
            spMnuEveStartFileData = CBdat::getFP("MNU_eve_start");
            spMnuEveTableFileData = CBdat::getFP("MNU_eve_table");
        }
        spEveBdatHandle = NULL;
        handled = true;
    }
    return handled;
}
