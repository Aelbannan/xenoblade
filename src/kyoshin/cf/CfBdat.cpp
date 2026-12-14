#define IWORK_EVENT_INLINE_DTOR
#include "decomp.h"
#include "kyoshin/cf/CfBdat.hpp"
#include "types.h"

// .data (retail 0xC0): quest name table, then the compiler-emitted CfBdat vtable + RTTI base list.
// Typed .rodata (retail 0x420): type name + bdat table-name pool + face names.
// Sizes are retail gaps so the section packs exactly.


// Typed .sdata (retail 0x8): "pc1" + pad to section size.
__declspec(section ".sdata") __attribute__((used, aligned(8))) char gBdatPcColumn[8] = "pc1";

#include "monolib/util/FixStr.hpp"
#include <revolution/OS.h>
#include "kyoshin/cf/CfGameManager.hpp"
#include <cstring>

extern "C" void Bdat_GetTable_AA34();
extern "C" u32 Bdat_GetMaxRow_B1EC(void* bdat);
u32 Bdat_GetRowBase_B41C(void* bdat);
extern "C" u32 Tok_ParseFile(const char* path);
extern "C" u32 getBdatStringColumnValue(void* bdat, const char* col, s32 index);
extern "C" void* CItem_resolveFamilyBdat(u32 v, void* outA, void* outB);
extern "C" int Tok_FormatStr(ml::FixStr<64>& buf, u32 packed, int prefixFlag, int suffixFlag);
u32 Tok_Pack08(u32 a, u32 b);
u32 Tok_Pack10(u32 a, u32 b, u32 c);
extern "C" u32 bdatPcPartsRes(u32 owner, s16 index, u32 slot, u32 flags);
extern u32 gCurFldMapRow;
extern void* gEveBdatData;
extern void* gpBdatFetchCache;
extern void* gQuestBdatTables[0x1C];

// The 28 quest-journal BDAT table names (gQuestTableNameList). The split assigns
// this .rodata block to the preceding unit, so it is referenced here and
// copied into a local on every load.
struct QuestTableNames {
    const char* mNames[28];
};
extern const QuestTableNames gQuestTableNameList;

cf::CfBdat::~CfBdat() {}

void cf::CfBdat::loadBdatFileTable() {
    Bdat_GetTable_AA34();
    spBtlPcListFileData = static_cast<BdatFileData*>(getFP("BTL_pclist"));
    spBtlEneListFileData = static_cast<BdatFileData*>(getFP("BTL_enelist"));
    spBtlSkillListFileData = static_cast<BdatFileData*>(getFP("BTL_skilllist"));
    spBtlGrowListFileData = static_cast<BdatFileData*>(getFP("BTL_growlist"));
    spBtlBuffListFileData = static_cast<BdatFileData*>(getFP("BTL_bufflist"));
    spFldPointListFileData = static_cast<BdatFileData*>(getFP("FLD_pointlist"));
    spFldTboxListFileData = static_cast<BdatFileData*>(getFP("FLD_tboxlist"));
    spBtlCamListFileData = static_cast<BdatFileData*>(getFP("BTL_camlist"));
    spBtlCamDataListFileData = static_cast<BdatFileData*>(getFP("BTL_camdatalist"));
    spBtlCrystalNameListFileData = static_cast<BdatFileData*>(getFP("BTL_crystalnamelist"));
    spMnuItemFileData = static_cast<BdatFileData*>(getFP("MNU_item"));
    spFldNpcListFileData = static_cast<BdatFileData*>(getFP("FLD_npclist"));
    spFldMapListFileData = getFP("FLD_maplist");
    spLandmarkListFileData = static_cast<BdatFileData*>(getFP("landmarklist"));
    spFldValPopListFileData = static_cast<BdatFileData*>(getFP("FLD_valpoplist"));
    spFldDmObjListFileData = static_cast<BdatFileData*>(getFP("FLD_dmobjlist"));
    spItmItemListFileData = static_cast<BdatFileData*>(getFP("ITM_itemlist"));
    spItmWpnListFileData = getFP("ITM_wpnlist");
    spItmEquipListFileData = static_cast<BdatFileData*>(getFP("ITM_equiplist"));
    spItmCrystalListFileData = static_cast<BdatFileData*>(getFP("ITM_crystallist"));
    spItmDropCrystalListFileData = static_cast<BdatFileData*>(getFP("ITM_dropcrystallist"));
    spItmCollectListFileData = static_cast<BdatFileData*>(getFP("ITM_collectlist"));
    spItmMaterialListFileData = static_cast<BdatFileData*>(getFP("ITM_materiallist"));
    spItmValuableListFileData = static_cast<BdatFileData*>(getFP("ITM_valuablelist"));
    spItmArtsListFileData = static_cast<BdatFileData*>(getFP("ITM_artslist"));
    spItmHeadListFileData = static_cast<BdatFileData*>(getFP("ITM_headlist"));
    spItmBodyListFileData = static_cast<BdatFileData*>(getFP("ITM_bodylist"));
    spItmArmListFileData = static_cast<BdatFileData*>(getFP("ITM_armlist"));
    spItmWaistListFileData = static_cast<BdatFileData*>(getFP("ITM_waistlist"));
    spItmLeggListFileData = static_cast<BdatFileData*>(getFP("ITM_legglist"));
    gCurFldMapRow = 0;
    gCachedFldMapRow = 0;
    gFldMapRowTimer = 0.0f;
    gpBdatFetchCache = NULL;
    spBtlPsvSkillFileData = static_cast<BdatFileData*>(getFP("BTL_PSVskill"));
    spBtlPsvLinkFileData = static_cast<BdatFileData*>(getFP("BTL_PSVlink"));
    spBtlPssListFileData = static_cast<BdatFileData*>(getFP("BTL_PSSlist"));
    QuestTableNames names = gQuestTableNameList;
    for (int i = 0; i < 28; i++) {
        gQuestBdatTables[i] = getFP(names.mNames[i]);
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
void* gQuestBdatTables[0x1C];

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
    spCurRouteListFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("mapefflist%02d%02d", mapId, areaId);
    spCurMapEffListFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("mapobjlist%02d%02d", mapId, areaId);
    spCurMapObjListFileData = getFP(name.c_str());
    name.format("maplodlist%02d%02d", mapId, areaId);
    spCurMapLodListFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("mapselist%02d%02d", mapId, areaId);
    spCurMapSeListFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("FLD_GimCamList%02d%02d", mapId, areaId);
    spCurFldGimCamListFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("Litemlist%02d%02d", mapId, areaId);
    spCurLItemListFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("extalklist%02d%02d", mapId, areaId);
    spCurExTalkListFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("minelist%02d%02d", mapId, areaId);
    spCurMineListFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("BTL_enelist%02d%02d", mapId, areaId);
    spCurBtlEneListFileData = getFP(name.c_str());
    name.format("Gimlist%02d%02d", mapId, areaId);
    spCurGimListFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("FieldLock%02d%02d", mapId, areaId);
    spCurFieldLockFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("ElvGm%02d%02d", mapId, areaId);
    spCurElvGmFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("WarpGm%02d%02d", mapId, areaId);
    spCurWarpGmFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("JumpGm%02d%02d", mapId, areaId);
    spCurJumpGmFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("ItemGm%02d%02d", mapId, areaId);
    spCurItemGmFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("GimSVoff%02d%02d", mapId, areaId);
    spCurGimSvOffFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("GimEne%02d%02d", mapId, areaId);
    spCurGimEneFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("GimMess%02d%02d", mapId, areaId);
    spCurGimMessFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("drop_nmllist%02d%02d", mapId, areaId);
    spCurDropNmlListFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("drop_rarlist%02d%02d", mapId, areaId);
    spCurDropRarListFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
    name.format("drop_sprlist%02d%02d", mapId, areaId);
    spCurDropSprListFileData = static_cast<BdatFileData*>(getFP(name.c_str()));
}

// Typed .sbss
// Zero-fill section: only size (0x98) and align (8) are compared.
// First object carries aligned(8) so the section keeps retail align 8.
BdatFileData* cf::CfBdat::spBtlPcListFileData __attribute__((aligned(8)));
BdatFileData* cf::CfBdat::spBtlEneListFileData;
BdatFileData* cf::CfBdat::spFldNpcListFileData;
void* gpBdatFetchCache;
BdatFileData* cf::CfBdat::spLandmarkListFileData;
BdatFileData* cf::CfBdat::spCurRouteListFileData;
void* cf::CfBdat::spFldMapListFileData;
BdatFileData* cf::CfBdat::spCurMapEffListFileData;
void* cf::CfBdat::spCurMapObjListFileData;
BdatFileData* cf::CfBdat::spCurMapLodListFileData;
BdatFileData* cf::CfBdat::spCurMapSeListFileData;
BdatFileData* cf::CfBdat::spCurFldGimCamListFileData;
BdatFileData* cf::CfBdat::spCurLItemListFileData;
BdatFileData* cf::CfBdat::spCurExTalkListFileData;
BdatFileData* cf::CfBdat::spCurMineListFileData;
void* cf::CfBdat::spCurBtlEneListFileData;
BdatFileData* cf::CfBdat::spFldValPopListFileData;
BdatFileData* cf::CfBdat::spFldDmObjListFileData;
BdatFileData* cf::CfBdat::spBtlSkillListFileData;
BdatFileData* cf::CfBdat::spBtlGrowListFileData;
BdatFileData* cf::CfBdat::spBtlBuffListFileData;
BdatFileData* cf::CfBdat::spFldPointListFileData;
BdatFileData* cf::CfBdat::spFldTboxListFileData;
BdatFileData* cf::CfBdat::spItmItemListFileData;
BdatFileData* cf::CfBdat::spItmNullListFileData;
void* cf::CfBdat::spItmWpnListFileData;
BdatFileData* cf::CfBdat::spItmEquipListFileData;
BdatFileData* cf::CfBdat::spItmCrystalListFileData;
BdatFileData* cf::CfBdat::spItmDropCrystalListFileData;
BdatFileData* cf::CfBdat::spItmCollectListFileData;
BdatFileData* cf::CfBdat::spItmMaterialListFileData;
BdatFileData* cf::CfBdat::spItmValuableListFileData;
BdatFileData* cf::CfBdat::spItmArtsListFileData;
BdatFileData* cf::CfBdat::spItmHeadListFileData;
BdatFileData* cf::CfBdat::spItmBodyListFileData;
BdatFileData* cf::CfBdat::spItmArmListFileData;
BdatFileData* cf::CfBdat::spItmWaistListFileData;
BdatFileData* cf::CfBdat::spItmLeggListFileData;
BdatFileData* cf::CfBdat::spCurGimListFileData;
BdatFileData* cf::CfBdat::spCurFieldLockFileData;
BdatFileData* cf::CfBdat::spCurElvGmFileData;
BdatFileData* cf::CfBdat::spCurWarpGmFileData;
BdatFileData* cf::CfBdat::spCurJumpGmFileData;
BdatFileData* cf::CfBdat::spCurItemGmFileData;
BdatFileData* cf::CfBdat::spCurGimSvOffFileData;
BdatFileData* cf::CfBdat::spCurGimEneFileData;
BdatFileData* cf::CfBdat::spCurGimMessFileData;
BdatFileData* cf::CfBdat::spCurDropNmlListFileData;
BdatFileData* cf::CfBdat::spCurDropRarListFileData;
BdatFileData* cf::CfBdat::spCurDropSprListFileData;
BdatFileData* cf::CfBdat::spBtlPsvSkillFileData;
BdatFileData* cf::CfBdat::spBtlPsvLinkFileData;
BdatFileData* cf::CfBdat::spBtlPssListFileData;
BdatFileData* cf::CfBdat::spBtlCamListFileData;
BdatFileData* cf::CfBdat::spBtlCamDataListFileData;
BdatFileData* cf::CfBdat::spBtlCrystalNameListFileData;
BdatFileData* cf::CfBdat::spMnuItemFileData;
BdatFileData* cf::CfBdat::spMnuEveStartFileData;
BdatFileData* cf::CfBdat::spMnuEveTableFileData;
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
extern "C" void bdatFetchCache(const char* name) {
    void* fp;
    if (name != NULL) {
        fp = getFP(name);
    } else {
        fp = NULL;
    }
    gpBdatFetchCache = fp;
}

// us-80142558: one past the last row id of the current map's route table.
extern "C" u32 bdatTotalRows() {
    Bdat_GetTable_AA34();
    void* table = ::cf::CfBdat::spCurRouteListFileData;
    return Bdat_GetRowBase_B41C(table) + Bdat_GetMaxRow_B1EC(table);
}

// us-801425a4: find the FLD_maplist row whose resource name is the token
// packed from (a, b); 0 when the table is missing or no row matches.
extern "C" int bdatLookupRes(u32 a, u32 b) {
    void* table = ::cf::CfBdat::spFldMapListFileData;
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
extern "C" void bdatSetResRow(u32 a, u32 b) {
    gFldMapRowTimer = 0.0f;
    gCachedFldMapRow = gCurFldMapRow;
    gCurFldMapRow = bdatLookupRes(a, b);
}

// us-8014274c: split a FLD_maplist row's resource token into its map and
// area ids; true when the token is valid.
bool bdatUnpackRes(u16* mapId, u16* areaId, int row) {
    Bdat_GetTable_AA34();
    u32 tok = Tok_ParseFile((const char*)getBdatStringColumnValue(
        ::cf::CfBdat::spFldMapListFileData, "resource", row));
    *mapId = (tok >> 20) & 0x7F;
    *areaId = (tok >> 10) & 0x3FF;
    return tok != 0;
}

// us-801427c8: a landmark row's position (posX/posY/posZ are s16 columns).
extern "C" void bdatGetPosXYZ(nw4r::math::VEC3* out, int row) {
    Bdat_GetTable_AA34();
    void* table = ::cf::CfBdat::spLandmarkListFileData;
    u32 vx = getBdatStringColumnValue(table, "posX", row);
    s16 x = *(s16*)&vx;
    u32 vy = getBdatStringColumnValue(table, "posY", row);
    s16 y = *(s16*)&vy;
    u32 vz = getBdatStringColumnValue(table, "posZ", row);
    s16 z = *(s16*)&vz;
    OSs16tof32(&x, &out->x);
    OSs16tof32(&y, &out->y);
    OSs16tof32(&z, &out->z);
}

// us-80142894: resource token of a party member's equipment model. Default
// parts (no index) pack a fixed token; otherwise ITM_equiplist gives the
// part-table row (column "pc<owner>") and the slot when none is given.
extern "C" u32 bdatPcPartsRes(u32 owner, s16 index, u32 slot, u32 flags) {
    void* equip;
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
        u32 vrow = getBdatStringColumnValue(equip, gBdatPcColumn, index);
        u8 row = *(u8*)&vrow;
        u32 vparts = getBdatStringColumnValue(equip, "parts", index);
        u8 parts = *(u8*)&vparts;
        if (slot == 0) {
            slot = parts;
        }
        void* table;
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
extern "C" u32 bdatResByIndex(int row) {
    u32 result = 0;
    if (row != 0) {
        void* table = ::cf::CfBdat::spItmWpnListFileData;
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
            static_cast<BdatFileData*>(::cf::CfBdat::spItmWpnListFileData), "resource", (s32)index));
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
extern "C" u8 bdatMountValue(int row, int which) {
    u8 result = 0;
    if (row != 0) {
        Bdat_GetTable_AA34();
        void* table = (void*)cf::CfGameManager::getGlobalWord640F4();
        u32 v = getBdatStringColumnValue(table, which ? "bat_mount" : "def_mount", row);
        result = *(u8*)&v;
    }
    return result;
}

// Name column of an item-family table row. Every caller inlines it, so mwld
// dead-strips the out-of-line copy; its "name" literal stays in the pool.
const char* bdatNameColumn(void* table, int row) {
    return (const char*)getBdatStringColumnValue(table, "name", row);
}

const char* bdatGetItemName(u16 index) {
    u32 vtype = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "itemType", index);
    u32 type = *(u16*)&vtype;
    u32 vid = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "itemID", index);
    u16 id = *(u16*)&vid;
    if (index == 0) {
        return "\x96\xA2\x92\xE8\x8B\x60\x83\x41\x83\x43\x83\x65\x83\x80";
    }
    BdatFileData* tables[14] = {
        NULL,
        ::cf::CfBdat::spItmNullListFileData,
        static_cast<BdatFileData*>(::cf::CfBdat::spItmWpnListFileData),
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
extern "C" u32 bdatBitFromCol(u32 row, const char* column, u32 flag) {
    u8 kind = 0;
    if (row != 0) {
        Bdat_GetTable_AA34();
        void* table = (void*)cf::CfGameManager::getGlobalWord640F4();
        u32 base = Bdat_GetRowBase_B41C(table);
        if (row < base + Bdat_GetMaxRow_B1EC(table)) {
            u32 v = getBdatStringColumnValue(table, column, row);
            kind = *(u8*)&v;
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
extern "C" u32 lookupExwpTag(const char* tag) {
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
            spMnuEveStartFileData = static_cast<BdatFileData*>(getFP("MNU_eve_start"));
            spMnuEveTableFileData = static_cast<BdatFileData*>(getFP("MNU_eve_table"));
        }
        spEveBdatHandle = NULL;
        handled = true;
    }
    return handled;
}
