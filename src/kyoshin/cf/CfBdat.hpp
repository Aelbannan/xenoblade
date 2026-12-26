#pragma once

#include "kyoshin/ResToken.hpp"
#include "monolib/work.hpp"
#include "monolib/device.hpp"
#include "monolib/util.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

// Index of an EXwp tag in sBdatExwpTags, 0 for none or an unknown one.
int lookupExwpTag(const char* tag);



extern int gCurFldMapRow;        // current fld-map BDAT row index (CfBdat.cpp)
extern int gCachedFldMapRow;     // row of the map that was current before a pause
extern BdatHeader* gQuestBdatTables[0x1C];  // per-table quest BDAT pointers (CfBdat.cpp)
extern float gFldMapRowTimer;   // fld-map cache float
extern BdatHeader* gpCurPopList;  // the pop list of the map, see CfBdat::setPopList (CfBdat.cpp)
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
        static u32 toWeaponRes(u32 token);
        static const char* getExwpTag(u16 index);

        //Pointers to file data for bdat files
        static BdatHeader* spBtlPcListFileData;
        static BdatHeader* spBtlEneListFileData;
        static BdatHeader* spFldNpcListFileData;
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

        // name-guess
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
        static BdatHeader* getCurPopList() { return gpCurPopList; } // name-guess

        static void setPopList(const char* name);
        static u32 getCurRouteEndRow();
        static int findMapRow(u32 mapId, u32 areaId);
        static void setCurMapRow(u32 mapId, u32 areaId);
        static bool getMapAndAreaOfRow(u16* mapId, u16* areaId, int row);
        static void readLandmarkPos(Vec* out, int row);
        static u32 getPcPartsRes(u32 owner, s16 index, u32 slot, u32 flags);
        static u32 getWeaponRes(int row);
        static u32 getItemRes(u32 owner, u16 itemId, u32 flags);
        static u16 getWeaponMountColumn(int row, int which);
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
    };

} //namespace cf

// name-guess: where a weapon hangs (see lookupExwpTag), from its column def_mount or bat_mount. `hand` is 0 for the first weapon, 1 for the second.
u32 getWeaponMount(u32 row, const char* column, u32 hand);
