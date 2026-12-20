#pragma once

#include "kyoshin/cf/CfBdat.hpp"

#include <types.h>
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include <cstring>
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/util/FixStr.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CQuestWindow_Pane.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

struct CTagProcessor;

class CFileHandle;

namespace nw4r { namespace math { struct VEC3; } }
namespace nw4r { namespace lyt {
class AnimTransform;
class ArcResourceAccessor;
class Layout;
class Pane;
} }

/* FixStr-shaped name buffers of CMCItemBoxSub (same layout and same
   strlen/strcpy copy as ml::FixStr, but no constructor: the index table is
   initialised by initMCItemSub, and retail's default temporary is not
   constructed, so a constructor here would add calls retail does not have). */
struct CMCSubFixStr64 {
    char mString[64];
    int mLength;
    void operator=(const CMCSubFixStr64& str) {
        mLength = std::strlen(str.mString);
        std::strcpy(mString, str.mString);
    }
};
struct CMCSubFixStr128 {
    char mString[128];
    int mLength;
    void operator=(const CMCSubFixStr128& str) {
        mLength = std::strlen(str.mString);
        std::strcpy(mString, str.mString);
    }
};

/* Item-box index structure at +0x314 of CMCGetItemBox.
   An s16 offset table, count, counter and backing entry array.
   The FixStr<64> at +0x108 and FixStr<128> at +0x14C are the short/long
   item-name buffers (mLength at +0x148 / +0x1CC). */
struct CMCItemBoxSub {
    ~CMCItemBoxSub() {}

    void initMCItemSub();
    void refillMCItemSubTable(u16 type, CItemExt* list, u8 num);
    void nextMCItemSubPage();
    void prevMCItemSubPage();
    u16 getMCItemSubItemId(u32 index);
    CItemExt* getMCItemSubEntry(u32 index);
    s8 getMCItemSubKind(u32 index);
    char* getMCItemSubName(u16 index);
    char* getMCItemSubText(u16 index);

    s16 table[0x80];                // 0x000-0x0FF: offset table
    u16 count;                      // 0x100: number of entries
    u8  pad_102;                    // 0x102 (also read as an index source)
    u8  limit;                      // 0x103
    u8  counter;                    // 0x104
    CMCSubFixStr64 shortName;       // 0x108-0x14B: short item-name buffer (mLength at 0x148)
    CMCSubFixStr128 name;           // 0x14C-0x1CF: item-text buffer (mLength at 0x1CC)
    CItemExt* listBase;      // 0x1D0: 52-byte Entry array base
    u8  field_1D4;                  // 0x1D4
};

// Item-impl virtual interface returned by CItem_initItemImplInstances (owner).
#include "kyoshin/cf/CItemImpl.hpp"

/* Item-box widget of the crystal-crafting menu (RTTI "CMCGetItemBox", base
   list IWorkEvent: retail vtable __vt__13CMCGetItemBox, dtor @+0x08,
   OnFileEvent @+0x10, the rest of the IWorkEvent tree from the base). */
class CMCGetItemBox : public IWorkEvent {
public:
    CMCGetItemBox();
    virtual ~CMCGetItemBox();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    int isMCGetItemBoxReady();
    int isMCGetItemBoxGridMode();
    void loadMCGetItemBoxFiles();
    void updateMCGetItemBox();
    void drawMCGetItemBox(nw4r::lyt::DrawInfo* di);
    void teardownMCGetItemBox();
    int isMCGetItemBoxActive();
    void openMCGetItemBox(u16 arg, CItemExt* entries, u8 count);
    void confirmMCGetItemBox();
    void moveMCGetItemBoxLeft();
    void moveMCGetItemBoxRight();
    void moveMCGetItemBoxUp();
    void moveMCGetItemBoxDown();
    void nextMCGetItemBoxPage();
    void prevMCGetItemBoxPage();
    void toggleMCGetItemBoxSysWin();
    void openMCGetItemBoxSysWin();
    u32 getMCGetItemBoxPageState();
    void cacheMCGetItemBoxEntries();
    void forwardMCSubObj88(u8 visible);
    void advanceMCGetItemBox();
    u32 getMCGetItemBoxKeyCode();
    void openMCGetItemBoxPhase2();
    void openMCGetItemBoxPhase1();
    void closeMCGetItemBoxPhase1();
    void closeMCGetItemBoxPhase2();
    void activateMCGetItemBox();
    void setMCSlotIconTex(u32 idx, CItemExt* entry, u8 n);
    void setMCSlotNameTex(u32 idx, CItemExt* entry, u8 n);
    void setMCGetItemBoxLabelText(int kind, u32 idx);
    void initMCGetItemBoxList(u16 arg, CItemExt* entries, u8 count);
    void refreshMCGetItemBoxSlots();
    void refreshMCGetItemBoxTexts();
    void moveMCGetItemBoxCursor();

    UnkClass_8045F564 memRegion1;    // 0x04-0x13
    UnkClass_8045F564 memRegion2;    // 0x14-0x23
    CFileHandle* fileHandle1;               // 0x24
    CFileHandle* fileHandle2;               // 0x28
    CFileHandle* fileHandle3;               // 0x2C
    CFileHandle* fileHandle4;               // 0x30
    u8* memManagerPtr;             // 0x34 (deallocated via mtl::MemManager)
    nw4r::lyt::ArcResourceAccessor* arcAcc1;                   // 0x38
    nw4r::lyt::ArcResourceAccessor* arcAcc2;                   // 0x3C
    nw4r::lyt::Layout* layout40;     // 0x40 (root pane at +0x10)
    nw4r::lyt::AnimTransform* animTrans1;                // 0x44
    nw4r::lyt::AnimTransform* animTrans2;                // 0x48
    u8 field_4C;                     // 0x4C
    u8 field_4D;                     // 0x4D (0x4E-0x4F is natural padding)
    CTagProcessor* objAt50;        // 0x50 text tag processor
    u8 field_54;                     // 0x54
    u8 mField55;                     // 0x55 (0x56-0x57 is natural padding)
    CCur07 subObj_58;                // 0x58-0x6F
    CCur09 subObj_70;                // 0x70-0x87
    CCur16 subObj_88;                // 0x88-0x9F
    CCur18 subObj_A0;                // 0xA0-0xB7
    CSysWin sysWin_B8;               // 0xB8-0xF3
    CItemBoxInfo itemBox;            // 0xF4-0x2FF (includes its CItemBoxPage at 0x1A4)
    u8 field_300;                    // 0x300
    u8 field_301;                    // 0x301 (also sort/index)
    u8 field_302;                    // 0x302
    u8 mField303;                    // 0x303
    u8 field_304;                    // 0x304 (row)
    u8 field_305;                    // 0x305 (column; 0x306-0x307 is natural padding)
    nw4r::math::VEC3 mPageCursorPos; // 0x308 pic_pghole_on base translate (page 1)
    CMCItemBoxSub sub_314;           // 0x314

    enum State {
        ITEM_BOX_STATE_CLOSED = 0,
        ITEM_BOX_STATE_OPEN_PHASE1 = 1,
        ITEM_BOX_STATE_OPEN_PHASE2 = 2,
        ITEM_BOX_STATE_OPENED = 3,
        ITEM_BOX_STATE_CLOSE_PHASE1 = 4,
        ITEM_BOX_STATE_CLOSE_PHASE2 = 5
    };
};

// ---------------------------------------------------------------------------
// C-linkage imports
// ---------------------------------------------------------------------------

// CItem_initItemImplInstances: canonical decl from CfGameManager.hpp.
int   IsSkillItem(void*);
extern "C" void CItemData_lookupOrAlloc(CItemExt*, int);
#include "kyoshin/CItemBoxGridApi.hpp"
// Retail mangled names kept as source names so the reloc matches exactly.
extern "C" void* sCrystalItemTable;  // unused address anchor - kept void*
extern "C" void* sCrystalMesTable;  // unused address anchor - kept void*
extern "C" void* sItemMesTable;  // unused address anchor - kept void*

// ---------------------------------------------------------------------------
// OnFileEvent / getMCItemSubText imports (retail symbol names verbatim)
// ---------------------------------------------------------------------------
extern "C" void copyVEC3(void*, const void*);  // canonical decl: CMCCrystalBox.hpp

extern "C" void* Bdat_GetTable_AA34();  // canonical decl: CMCCrystalBox.hpp


