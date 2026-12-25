#pragma once

#include "kyoshin/code_800AA008.hpp"
#include "monolib/work.hpp"
#include "monolib/device.hpp"
#include "monolib/util.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

// parseTokenFile (code_800AA008.cpp; unmangled retail symbol), re-exported for
// the CfBdat.hpp users that read bdat "resource" tokens.
// Index of an EXwp attach tag in sBdatExwpTags (0 = none or unknown).
int lookupExwpTag(const char* tag);
// the CBdat static-member forms in ocBdat.hpp mangle the reloc name, so the
// free-function forms are used here where reloc-name-exact codegen is needed.



// Retail sbss bdat file-pointer globals (anonymous lbl_eu_* labels in retail).
// The CfBdat static members are kept for the file-data assignment functions.
extern int gCurFldMapRow;        // current fld-map BDAT row index (CfBdat.cpp)
extern int gCachedFldMapRow;     // cached fld-map row (mirror of 80664184)
extern BdatHeader* gQuestBdatTables[0x1C];  // per-table quest BDAT pointers (CfBdat.cpp)
extern float gFldMapRowTimer;   // fld-map cache float
extern BdatHeader* gpBdatFetchCache;  // fetched bdat buffer (CfBdat.cpp)
extern void* gEveBdatData;      // event BDAT image (CfBdat.cpp), registered as entry 3

namespace cf{

    class CfBdat : public IWorkEvent {
    public:
        CfBdat() { spInstance = this; }
        virtual ~CfBdat();
        virtual bool OnFileEvent(CEventFile* pEventFile);

        static void loadBdatFileTable();
        static void requestEventBdat();
        static void resetMapBdatFileDataPointers();
        static void loadMapBdatFileDataPointers(int mapId, int areaId);
        static u32 resolveWpnTok(u32 param1);
        static const char* getBdatStringEntry(u16 index);

        //Pointers to file data for bdat files
        static BdatHeader* spBtlPcListFileData;
        static BdatHeader* spBtlEneListFileData;
        static BdatHeader* spFldNpcListFileData;
        static BdatHeader* lbl_8066698C;
        static BdatHeader* spLandmarkListFileData;

        static BdatHeader* spCurRouteListFileData;
        static BdatHeader* spFldMapListFileData;
        static BdatHeader* spCurMapEffListFileData;
        static BdatHeader* spCurMapObjListFileData;
        static BdatHeader* spCurMapLodListFileData;
        static BdatHeader* spCurMapSeListFileData;
        static BdatHeader* spCurFldGimCamListFileData;
        static BdatHeader* spCurLItemListFileData;
        static BdatHeader* spCurExTalkListFileData;
        static BdatHeader* spCurMineListFileData;
        static BdatHeader* spCurBtlEneListFileData;

        static BdatHeader* spFldValPopListFileData;
        static BdatHeader* spFldDmObjListFileData;
        static BdatHeader* spBtlSkillListFileData;
        static BdatHeader* spBtlGrowListFileData;
        static BdatHeader* spBtlBuffListFileData;
        static BdatHeader* spFldPointListFileData;
        static BdatHeader* spFldTboxListFileData;
        static BdatHeader* spItmItemListFileData;
        static BdatHeader* spItmNullListFileData;

        //Item bdat files
        static BdatHeader* spItmWpnListFileData;
        static BdatHeader* spItmEquipListFileData;
        static BdatHeader* spItmCrystalListFileData;
        static BdatHeader* spItmDropCrystalListFileData;
        static BdatHeader* spItmCollectListFileData;
        static BdatHeader* spItmMaterialListFileData;
        static BdatHeader* spItmValuableListFileData;
        static BdatHeader* spItmArtsListFileData;
        static BdatHeader* spItmHeadListFileData;
        static BdatHeader* spItmBodyListFileData;
        static BdatHeader* spItmArmListFileData;
        static BdatHeader* spItmWaistListFileData;
        static BdatHeader* spItmLeggListFileData;

        // name-guess. Retail numbers these table pointers like results of an inlined call: syncSlots,
        // buildTabEntries, buildKizLineLayout, DropItem, writeEquipSlot (docs/wii13_capture.md).
        static BdatHeader* getFldNpcList() { return spFldNpcListFileData; }
        static BdatHeader* getFldMapList() { return spFldMapListFileData; }
        static BdatHeader* getCurMineList() { return spCurMineListFileData; }
        static BdatHeader* getBtlSkillList() { return spBtlSkillListFileData; }
        static BdatHeader* getItmItemList() { return spItmItemListFileData; }
        static BdatHeader* getItmWpnList() { return spItmWpnListFileData; }
        static BdatHeader* getItmEquipList() { return spItmEquipListFileData; }
        static BdatHeader* getItmCollectList() { return spItmCollectListFileData; }
        static BdatHeader* getItmArtsList() { return spItmArtsListFileData; }
        static BdatHeader* getBtlEneList() { return spBtlEneListFileData; }
        static BdatHeader* getFetchCache() { return gpBdatFetchCache; } // name-guess

        static void fetchCache(const char* name);
        static u32 getTotalRows();
        static int lookupRes(u32 a, u32 b);
        static void setResRow(u32 a, u32 b);
        static bool unpackRes(u16* mapId, u16* areaId, int row);
        static void getPosXYZ(Vec* out, int row);
        static u32 getPcPartsRes(u32 owner, s16 index, u32 slot, u32 flags);
        static u32 getResByIndex(int row);
        static u32 resolveItem(u32 owner, u16 itemId, u32 flags);
        static u16 getMountValue(int row, int which);
        static const char* getItemName(u16 index);

        static BdatHeader* spCurGimListFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatHeader* spCurFieldLockFileData;
        static BdatHeader* spCurElvGmFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatHeader* spCurWarpGmFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatHeader* spCurJumpGmFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatHeader* spCurItemGmFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatHeader* spCurGimSvOffFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatHeader* spCurGimEneFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatHeader* spCurGimMessFileData;
        static BdatHeader* spCurDropNmlListFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatHeader* spCurDropRarListFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatHeader* spCurDropSprListFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name

        static BdatHeader* spBtlPsvSkillFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatHeader* spBtlPsvLinkFileData;
        static BdatHeader* spBtlPssListFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatHeader* spBtlCamListFileData;
        static BdatHeader* spBtlCamDataListFileData;
        static BdatHeader* spBtlCrystalNameListFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name

        static BdatHeader* spMnuItemFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatHeader* spMnuEveStartFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatHeader* spMnuEveTableFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name

        static CFileHandle* spEveBdatHandle;
        static CfBdat* spInstance;
        static CfBdat sInstance;

        static void* lbl_80577510[];
        static const char* lbl_80531EC0[];
    };

} //namespace cf

// Splits a landmark/map row's resource token into its map and area ids (true
// when the token is valid). Defined in CfBdat.cpp.
u32 bdatBitFromCol(u32 row, const char* column, u32 flag);
