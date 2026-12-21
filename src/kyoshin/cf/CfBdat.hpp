#pragma once

#include "monolib/work.hpp"
#include "monolib/device.hpp"
#include "monolib/util.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

// Opaque bdat file-data table type (actual layout handled by ocBdat helpers).
struct BdatFileData;

// Tok_ParseFile (code_800AA008.cpp; unmangled retail symbol), re-exported for
// the CfBdat.hpp users that read bdat "resource" tokens.
extern "C" u32 Tok_ParseFile(const char* path);
// Index of an EXwp attach tag in sBdatExwpTags (0 = none or unknown).
extern "C" int lookupExwpTag(const char* tag);
// the CBdat static-member forms in ocBdat.hpp mangle the reloc name, so the
// free-function forms are used here where reloc-name-exact codegen is needed.



// Retail sbss bdat file-pointer globals (anonymous lbl_eu_* labels in retail).
// The CfBdat static members are kept for the file-data assignment functions.
extern u32 gCurFldMapRow;        // current fld-map BDAT row index (CfBdat.cpp)
extern u32 gCachedFldMapRow;     // cached fld-map row (mirror of 80664184)
extern BdatFileData* gQuestBdatTables[0x1C];  // per-table quest BDAT pointers (CfBdat.cpp)
extern float gFldMapRowTimer;   // fld-map cache float
extern void* gpBdatFetchCache;  // fetched bdat buffer (CfBdat.cpp)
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
        static const char* bdatGetItemName(u16 index);
        static u32 resolveWpnTok(u32 param1);
        static const char* getBdatStringEntry(u16 index);

        //Pointers to file data for bdat files
        static BdatFileData* spBtlPcListFileData;
        static BdatFileData* spBtlEneListFileData;
        static BdatFileData* spFldNpcListFileData;
        static BdatFileData* lbl_8066698C;
        static BdatFileData* spLandmarkListFileData;

        static BdatFileData* spCurRouteListFileData;
        static BdatFileData* spFldMapListFileData;
        static BdatFileData* spCurMapEffListFileData;
        static BdatFileData* spCurMapObjListFileData;
        static BdatFileData* spCurMapLodListFileData;
        static BdatFileData* spCurMapSeListFileData;
        static BdatFileData* spCurFldGimCamListFileData;
        static BdatFileData* spCurLItemListFileData;
        static BdatFileData* spCurExTalkListFileData;
        static BdatFileData* spCurMineListFileData;
        static BdatFileData* spCurBtlEneListFileData;

        static BdatFileData* spFldValPopListFileData;
        static BdatFileData* spFldDmObjListFileData;
        static BdatFileData* spBtlSkillListFileData;
        static BdatFileData* spBtlGrowListFileData;
        static BdatFileData* spBtlBuffListFileData;
        static BdatFileData* spFldPointListFileData;
        static BdatFileData* spFldTboxListFileData;
        static BdatFileData* spItmItemListFileData;
        static BdatFileData* spItmNullListFileData;

        //Item bdat files
        static BdatFileData* spItmWpnListFileData;
        static BdatFileData* spItmEquipListFileData;
        static BdatFileData* spItmCrystalListFileData;
        static BdatFileData* spItmDropCrystalListFileData;
        static BdatFileData* spItmCollectListFileData;
        static BdatFileData* spItmMaterialListFileData;
        static BdatFileData* spItmValuableListFileData;
        static BdatFileData* spItmArtsListFileData;
        static BdatFileData* spItmHeadListFileData;
        static BdatFileData* spItmBodyListFileData;
        static BdatFileData* spItmArmListFileData;
        static BdatFileData* spItmWaistListFileData;
        static BdatFileData* spItmLeggListFileData;

        static BdatFileData* spCurGimListFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatFileData* spCurFieldLockFileData;
        static BdatFileData* spCurElvGmFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatFileData* spCurWarpGmFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatFileData* spCurJumpGmFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatFileData* spCurItemGmFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatFileData* spCurGimSvOffFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatFileData* spCurGimEneFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatFileData* spCurGimMessFileData;
        static BdatFileData* spCurDropNmlListFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatFileData* spCurDropRarListFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatFileData* spCurDropSprListFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name

        static BdatFileData* spBtlPsvSkillFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatFileData* spBtlPsvLinkFileData;
        static BdatFileData* spBtlPssListFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatFileData* spBtlCamListFileData;
        static BdatFileData* spBtlCamDataListFileData;
        static BdatFileData* spBtlCrystalNameListFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name

        static BdatFileData* spMnuItemFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatFileData* spMnuEveStartFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name
        static BdatFileData* spMnuEveTableFileData;  // name-guess: file-data pointer loaded from the matching BDAT table name

        static CFileHandle* spEveBdatHandle;
        static CfBdat* spInstance;
        static CfBdat sInstance;

        static void* lbl_80577510[];
        static const char* lbl_80531EC0[];
    };

} //namespace cf

// Splits a landmark/map row's resource token into its map and area ids (true
// when the token is valid). Defined in CfBdat.cpp.
bool bdatUnpackRes(u16* mapId, u16* areaId, int row);
void bdatFetchCache(const char* name);
u32 bdatTotalRows();
int bdatLookupRes(u32 a, u32 b);
void bdatSetResRow(u32 a, u32 b);
void bdatGetPosXYZ(Vec* out, int row);
u32 bdatPcPartsRes(u32 owner, s16 index, u32 slot, u32 flags);
u32 bdatResByIndex(int row);
u8 bdatMountValue(int row, int which);
u32 bdatBitFromCol(u32 row, const char* column, u32 flag);
