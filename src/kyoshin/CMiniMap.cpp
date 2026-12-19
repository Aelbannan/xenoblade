// Auto-scaffolded catalog TU for kyoshin/CMiniMap
// Replace stubs with high-level C/C++ during decomp.
#define IWORK_EVENT_INLINE_DTOR
#define CTTASK_INLINE_DTOR
#include "kyoshin/cf/CtrlRemoteApi.hpp"


#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CMiniMap.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/FixStr.hpp"
#include <nw4r/lyt.h>
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/CfObjectNpc.hpp"
#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "kyoshin/cf/CfCamBase.hpp"

// Retail minimap row-id table (owned by this TU in retail .data at 0x8052C740).
u16 sMiniMapRowIds[0x24] = {
    0x0000, 0x0065, 0x00C9, 0x012D, 0x0191, 0x0192, 0x01F5, 0x0259,
    0x02BD, 0x0321, 0x0385, 0x03E9, 0x044D, 0x04B1, 0x04B2, 0x0515,
    0x0579, 0x05DD, 0x0641, 0x0641, 0x06A5, 0x0709, 0x076D, 0x07D1,
    0x0835, 0x0899, 0x08FD, 0x0961, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000,
};

// Retail pane-name tables.  The strings are emitted in this order by MWCC,
// ahead of the RTTI name strings and the ordinary code string pool.
extern "C" char lbl_eu_80667088[];  // retail "txt_obj" sentinel in .sdata2
const char* sMiniMapClockPaneNames[12] = {
    lbl_eu_80667088, "txt_land", "txt_map_jump", "txt_crystal", "txt_commu",
    "txt_shop", "txt_qst1", "txt_qst2", "txt_navi", "txt_qst3", "txt_scene", 0,
};
const char* sMiniMapCleanupPaneNames[12] = {
    lbl_eu_80667088, "txt_map_jump", "txt_crystal", "txt_commu", "txt_shop",
    "txt_qst1", "txt_qst2", "txt_navi", "txt_qst3", "txt_scene", 0, 0,
};
const char* sMiniMapLayoutNames[28] = {
    "markerlist0000", "markerlist0101", "markerlist0201", "markerlist0301",
    "markerlist0401", "markerlist0402", "markerlist0501", "markerlist0601",
    "markerlist0701", "markerlist0801", "markerlist0901", "markerlist1001",
    "markerlist1101", "markerlist1201", "markerlist1202", "markerlist1301",
    "markerlist1401", "markerlist1501", "markerlist1601", "markerlist1601",
    "markerlist1701", "markerlist1801", "markerlist1901", "markerlist2001",
    "markerlist2101", "markerlist2201", "markerlist2301", "markerlist2401",
};

// Resolve ml::FixStr<128>::format to the explicit specialization defined in
// CfScript.cpp (retail symbol format__Q22ml10FixStr<128>FPCce).
template <> void ml::FixStr<128>::format(const char* fmt, ...);
#include <revolution/gx/GXPixel.h>
#include "kyoshin/CfEnumListHolder.hpp"


// Named .sdata2 conversion magics (defined in another TU; see CMiniMap.hpp).
// Declared extern only: a local const definition lets MWCC const-fold reads
// into anonymous @N pool labels instead of emitting retail-symbol relocs.
// 80667098 = signed int->float magic (2^52 + 2^31), 806670A8 unsigned (2^52).

CMMTex::~CMMTex() {}

bool CMMTex::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        mData = (u8*)mFileHandle->getData();
        mReady = 1;
        mFileHandle = 0;
        return true;
    }
    return false;
}
// (constructor defined below, after the retail data/helper declarations)

// mScratchHeap is auto-destroyed; MWCC emits the null-this guard and the
// deleting-flag tail (cmpwi flag / ble / operator delete) for the virtual dtor.
CMMClock::~CMMClock() {}

CMMClock::CMMClock()
    : mFileHandle(0), mAccessor(0), mLayout(0), mAnimTrans0(0),
      mAnimTrans1(0), mState(0), mTransDone(1), mReady(0), pad_0x1B(0) {}

// (destructor defined below, after the retail data/helper declarations)

// Real complete-object destructor: the real CMiniMap/CMMClock members and
// IWorkEvent/IScnRender bases are destroyed implicitly in reverse order; the
// IWorkEvent base is inline-empty, and CProcess is reached through IUICf.
CMenuMiniMap2::~CMenuMiniMap2() {}

// MiniMapUpdateSubobject - per-frame minimap subobject update (called from Move with
// &mMiniMap). Body defined below, after MiniMapUpdateMapView.
void MiniMapUpdateSubobject(CMiniMap* map);

#include <nw4r/lyt.h>
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
namespace nw4r { namespace db { void Panic(const char* file, int line, const char* fmt, ...); } }
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/ObjListAccess.hpp"

// ---- retail data symbols (small-data / absolute addressing per retail) ----
u32 spMiniMap2;
f32 sClockFrameBase;
extern "C" float sClockFrameStep = 0.2f;
extern "C" u32 gCurFldMapRow;          // current BDAT row index
void* spMiniMapBdat;        // current BDAT table pointer
s32 sMiniMapFrameCounter;          // frame counter (periodic cleanup gate)
extern "C" void* gQuestBdatTables[];      // per-row BDAT entry table
extern "C" char lbl_eu_804FE1FC[];       // string pool (columns/formats/names)


// ---- cross-TU helpers (retail unmangled symbols) ----
extern "C" {

u32 Bdat_GetMaxRow_B1EC(void*);



void CollObjScaledVecSum(ml::CVec3* out, void* obj);
void bdatGetPosXYZ(ml::CVec3* out, u32 index);

// (memberized: MiniMapFillMarkerEntry -> CMiniMapGimmickData::FillMarkerEntry; declaration moved into class CMiniMapGimmickData)

// (memberized: MiniMapBuildMarkerPanes -> MiniMapTable::BuildMarkerPanes; declaration moved into class MiniMapTable)
// (memberized: MiniMapInitGimmickTables -> CMiniMapGimmickData::InitGimmickTables; declaration moved into class CMiniMapGimmickData)
// nw4r::lyt::Pane::SetName(const char*) is declared in <nw4r/lyt/lyt_pane.h>.
// nw4r::lyt::Pane::RemoveChild(Pane*) is declared in <nw4r/lyt/lyt_pane.h>.
// nw4r::lyt::Pane::AppendChild(Pane*) is declared in <nw4r/lyt/lyt_pane.h>.
// nw4r::lyt::Pane::PrependChild(Pane*) is declared in <nw4r/lyt/lyt_pane.h>.

int sprintf(char*, const char*, ...);
// (memberized: MiniMapRequestMapImage -> CMMMapImg::MiniMapRequestMapImage; declaration moved into class CMMMapImg)
}
void* CPartsChange_GetLandmarkTable();
void MiniMapRebuildGimmickPanes(void* self);
void MiniMapPlaceMarkers(void* self, u32 row);
// C++-mangled retail helper: actor id -> action source object.
void* findObjectById(int id);

// ============================================================================
// MiniMapUpdateMapIcons - CMiniMap marker/map-icon update (retail symbol unmangled).
// Reconstructed from retail ASM; high-level C++ only.
// ============================================================================

// CMiniMap "constructor" (retail unmangled factory-style __ct__CMiniMap).
// Zeroes the load-state block, builds the +0x2C loader subobject, resolves the
// localized map name via sprintf+getFP into the global BDAT cache, then
// initializes the marker/gimmick tables and pulls the per-row pane ids/scale
// from the current BDAT row.
CMiniMap::CMiniMap()
  : mFileHandle(0), mAccessor(0), mLayout0C(0), mAnimTrans0(0),
    mAnimTrans1(0), mState(MINIMAP_STATE_IDLE), mTransDone(1), mReady(0), mFlag1B(0),
    mMinimapX(0), mMinimapY(0), mMarkerScale(0.0f), mMarkerListTable(0), mGimmickTable(0),
    mMarkerTable("minimaplist%04d") {
    CMiniMap* self = this;

    // u32->f32 via the shared 0x4330 double-magic idiom (textual reference
    // keeps MWCC's pool on the retail lbl_eu name instead of an @N label).
    char* bdat = (char*)::cf::CfBdat::spFldMapListFileData;
    u32 row = (u8)gCurFldMapRow;
    self->mMinimapX = BdatGetS16Direct(bdat, "minimap_x", row);
    self->mMinimapY = BdatGetS16Direct(bdat, "minimap_y", row);
    self->mMarkerScale = (f32)BdatGetU8Direct((const void*)bdat, "minimap_rate", row) * 0.1f;
    self->mMarkerListTable = (char*)getFP("scmarkerlist");
    self->mGimmickTable = (u32)getFP(sMiniMapLayoutNames[(u32)gCurFldMapRow - 1u]);
}

// m834 then m824 destroyed in reverse construction order by their real members.
CMiniMap::~CMiniMap() {}

inline CMMTableBlock::CMMTableBlock(const char* fmt) {
    spMiniMapBdat = 0;
    char buf[0x20];
    sprintf(buf, fmt, sMiniMapRowIds[(u32)gCurFldMapRow - 1u]);
    spMiniMapBdat = getFP(buf);
    MiniMapInitTable3x5((MiniMapTable*)this);
}

inline CMMViewBlock::CMMViewBlock() {
    MiniMapResetGimmickTables((CMiniMapGimmickData*)this);
}

// ============================================================================
// CMMClock::OnFileEvent - build the clock layout + animations once the arc
// file (mFileHandle) reports it is loaded. Mirrors CBattery/CFade's OnFileEvent:
// scratch region, accessor attach, layout + anim transforms, then enable.
// ============================================================================
bool CMMClock::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        mScratchHeap.createRegion(mtl::MemManager::getHandleMEM2(), 0x4000,
                            &lbl_eu_804FE1FC[0xE0], 0);
        Class_8045F858 guard(&mScratchHeap);
        u8* data = (u8*)mFileHandle->getData();
        mAccessor = CLibLayout::createArcResourceAccessor();
        mAccessor->Attach(data, &lbl_eu_804FE1FC[0xE9]);
        buildLayout(&mLayout, mAccessor, &lbl_eu_804FE1FC[0xED]);
        bindLayoutAnimTransform(mLayout, &mAnimTrans0, mAccessor, &lbl_eu_804FE1FC[0x105]);
        bindLayoutAnimTransform(mLayout, &mAnimTrans1, mAccessor, &lbl_eu_804FE1FC[0x126]);
        mLayout->SetAnimationEnable(mAnimTrans1, false);
        mLayout->SetAnimationEnable(mAnimTrans0, true);
        mLayout->Animate(0);
        mReady = 1;
        mFileHandle = 0;
        mScratchHeap.validateHeap();
        return true;
    }
    return false;
}

// ---- local SI types for retail virtual calls (fake SI iface pattern) ----
struct MiniMapSelf;

// ============================================================================
// CMiniMap::OnFileEvent - build the minimap layout + animations once the arc
// file (mFileHandle) reports it is loaded, then seed the clock textboxes and
// the shared 'timg' picture onto the layout root and hand the tables to the
// per-frame marker routines (MiniMapBuildMarkerPanes / MiniMapInitGimmickTables).
// ============================================================================
bool CMiniMap::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        if (pEventFile->unk0 == 1) {
        Class_8045F858 guard(&m824);
        // Take the loaded buffer, then clear the handle's data pointer before
        // building the accessor (retail order).
        void* data = mFileHandle->getData();
        mAccessor = CLibLayout::createArcResourceAccessor();
        mAccessor->Attach(data, "arc");

        // Resolve the per-row layout/animation names from the row table.
        s32 rowIdx = (s32)gCurFldMapRow - 1;
        u16 row = sMiniMapRowIds[rowIdx];
        char buf[0x40];
        sprintf(buf, "mf75_minimap00_ma%04d_f01.brlyt", row);
        buildLayout(&mLayout0C, mAccessor, buf);
        sprintf(buf, "mf75_minimap00_ma%04d_f01_in.brlan", row);
        bindLayoutAnimTransform(mLayout0C, &mAnimTrans0, mAccessor, buf);
        sprintf(buf, "mf75_minimap00_ma%04d_f01_fade.brlan", row);
        bindLayoutAnimTransform(mLayout0C, &mAnimTrans1, mAccessor, buf);

        mLayout0C->SetAnimationEnable(mAnimTrans1, false);
        mLayout0C->SetAnimationEnable(mAnimTrans0, true);
        mLayout0C->Animate(0);

        // Clock label textboxes, attached to the 'panemapmark' pane.
        nw4r::lyt::Pane* parent = mLayout0C->GetRootPane()->FindPaneByName(
            "pic_map", true);
        if (parent != 0) {
            for (u8 i = 0; sMiniMapClockPaneNames[i] != 0; i++) {
                nw4r::lyt::Pane* tb = (nw4r::lyt::Pane*)CLibLayout::createTextbox();
                tb->SetName(sMiniMapClockPaneNames[i]);
                tb->SetVisible(true);
                parent->AppendChild(tb);
            }
        }

        // Shared 'timg' picture pinned to the origin.
        nw4r::lyt::Pane* pic;
        if ("pic_cam" == 0) {
            pic = 0;
        } else {
            void* texName = MakeIconTplName(2);
            TPLPalette* tpl = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, (const char*)texName, 0));
            if (tpl == 0) {
                pic = 0;
            } else {
                pic = (nw4r::lyt::Pane*)CLibLayout::createPicture(tpl);
                pic->SetName("pic_cam");
                pic->SetTranslate(nw4r::math::VEC3(0.0f, 0.0f, 0.0f));
                PaneSetVtxColorAll(pic, -1);
                pic->SetVisible(true);
            }
        }

        // Scale the map-name textbox from the shared picture's size; retail
        // reads these fields even when the picture failed to load.
        nw4r::lyt::Size size = pic->GetSize();
        pic->SetTranslate(nw4r::math::VEC3(0.0f, size.height * 0.5f, 0.0f));

        nw4r::lyt::Pane* tb = (nw4r::lyt::Pane*)CLibLayout::createTextbox();
        tb->SetName("txt_rot");
        tb->SetVisible(true);
        parent = mLayout0C->GetRootPane()->FindPaneByName("pic_map", true);
        parent->AppendChild(tb);
        tb->AppendChild(pic);

        // Clock-face 'timg' picture.
        nw4r::lyt::Pane* clockPic;
        if ("pic_pc" == 0) {
            clockPic = 0;
        } else {
            void* texName = MakeIconTplName(1);
            TPLPalette* tpl = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, (const char*)texName, 0));
            if (tpl == 0) {
                clockPic = 0;
            } else {
                clockPic = (nw4r::lyt::Pane*)CLibLayout::createPicture(tpl);
                clockPic->SetName("pic_pc");
                clockPic->SetTranslate(nw4r::math::VEC3(0.0f, 0.0f, 0.0f));
                PaneSetVtxColorAll(clockPic, -1);
                clockPic->SetVisible(true);
            }
        }
        parent = mLayout0C->GetRootPane()->FindPaneByName("nul_all", true);
        parent->AppendChild(clockPic);

        ((MiniMapTable*)(mMarkerTable.mW))->BuildMarkerPanes(spMiniMapBdat, mLayout0C, mMarkerScale);
        ((CMiniMapGimmickData*)mGimmickData.mW)->InitGimmickTables(mGimmickTable, mLayout0C, mMarkerScale);
        mReady = 1;
        (&m824)->validateHeap();
        }
        mFileHandle = 0;
        return true;
    }
    return false;
}

// ---- local SI types for retail virtual calls (fake SI iface pattern): ----
struct MiniMapSelf {
    void* vtable;                    // 0x00
    u8 pad04[0x0C - 0x04];
    nw4r::lyt::Layout* m0C;          // 0x0C
    u8 pad10[0x1B - 0x10];
    u8 m1B;                          // 0x1B (MiniMapUpdateMapView result flag)
    s16 m1C;                         // 0x1C (MiniMapUpdateMapView rotation)
    s16 m1E;                         // 0x1E (MiniMapUpdateMapView rotation)
    f32 m20;                         // 0x20 (marker grid scale)
    u32 m24;                         // 0x24 (BDAT table)
    u8 pad28[0x38 - 0x28];
    u8 m38;                          // 0x38 (MiniMapUpdateMapView gate flag)
    u8 pad39[0x3C - 0x39];
    void* m3C;                       // 0x3C
    u8 pad40[0x17C - 0x40];
    u8 m17C[0x6A8];                  // 0x17C..0x824
    UnkClass_8045F564 m824;          // 0x824..0x834
    UnkClass_8045F564 m834;          // 0x834..0x844
};

// ============================================================================
// MiniMapRequestMapImage - map-image loader request (retail symbol unmangled).
// Cancels any pending load and frees the previous buffer, selects the BDAT row
// whose floor height is above the player's y, resolves the unlock-gated
// resource variant, then requests the formatted image path into MEM2.
// (Body defined below, after the MiniMapSubObj view declaration.)
// ============================================================================

struct MiniMapCase2Elem {
    f32 x;                           // 0x00
    f32 y;                           // 0x04
    f32 z;                           // 0x08
    u8 pad0C[0x1C - 0x0C];
    u16 m1C;                         // 0x1C id
    u8 pad1E[0x4C - 0x1E];           // stride 76
};

// Fixed-stride landmark table: 0x200 elements then the count word.
struct MiniMapCase2Table {
    MiniMapCase2Elem mElems[0x200];
    s32 mCount;
};

// Typed reset views over the marker-table (+0x3C) / gimmick-view (+0x178)
// regions used only by the teardown below (integer/float split matches the
// retail store widths).
struct MiniMapTermTable {
    void* mBdat;     // 0x3C
    u32 mPad40;
    u32 mLive;       // 0x44
    f32 mScale;      // 0x48
};
struct MiniMapTermView {
    void* mBdat;                     // 0x178
    u32 mField04;                    // 0x17C
    u32 mField08;                    // 0x180
    f32 mField0C;                    // 0x184
    u8 mPad188[0x10];
    u32 mField10;                    // 0x188
    u32 mField14;                    // 0x18C
    u32 mField18;                    // 0x190
    u8 mPad194[0x594 - 0x194];
    u32 mField594;                   // 0x70C
};

// Per-row marker-pane teardown (runs when the minimap layout is torn down).
// Clears every registered marker/clock pane, drops the fixed clock labels,
// resets the marker/gimmick tables, releases the layout + accessor + UnkClass
// scratch regions, and frees the cached 'timg' resource.
void MiniMapTeardownMarkerPanes(CMiniMap* self) {
    self->mReady = 0;
    closeFileHandle(&self->mFileHandle);
    if (self->mLayout0C != 0) {
        nw4r::lyt::Pane::PaneList* list;
        nw4r::lyt::Pane::PaneList::Iterator it;
        nw4r::lyt::Layout* lay;
        nw4r::lyt::Pane* pane;
        // Registered marker lists (per-row pane-name table).
        for (u8 i = 0; sMiniMapCleanupPaneNames[i] != 0; i++) {
            list = &self->mLayout0C->GetRootPane()->FindPaneByName(
                (const char*)sMiniMapCleanupPaneNames[i], true)->GetChildList();
            it = list->GetBeginIter();
            lay = self->mLayout0C;
            while (it != list->GetEndIter()) {
                nw4r::lyt::Pane::PaneList::Iterator next = it;
                ++next;
                pane = lay->GetRootPane()->FindPaneByName(it->GetName(), true);
                if (pane && pane->GetParent()) {
                    pane->GetParent()->RemoveChild(
                        pane);
                    pane->~Pane();
                    CLibLayout::deleteTextboxOrPicture(pane);
                }
                it = next;
            }
        }
        // Fixed clock-label textboxes created by OnFileEvent.
        pane = self->mLayout0C->GetRootPane()->FindPaneByName("pic_cam", true);
        if (pane && pane->GetParent()) {
            pane->GetParent()->RemoveChild(
                pane);
            pane->~Pane();
            CLibLayout::deleteTextboxOrPicture(pane);
        }
        pane = self->mLayout0C->GetRootPane()->FindPaneByName("txt_rot", true);
        if (pane && pane->GetParent()) {
            pane->GetParent()->RemoveChild(
                pane);
            pane->~Pane();
            CLibLayout::deleteTextboxOrPicture(pane);
        }
        pane = self->mLayout0C->GetRootPane()->FindPaneByName("pic_pc", true);
        if (pane && pane->GetParent()) {
            pane->GetParent()->RemoveChild(
                pane);
            pane->~Pane();
            CLibLayout::deleteTextboxOrPicture(pane);
        }
        // 'panemapmark' holder list (layout pointer hoisted like retail).
        list = &self->mLayout0C->GetRootPane()->FindPaneByName("pic_map", true)->GetChildList();
        it = list->GetBeginIter();
        lay = self->mLayout0C;
        while (it != list->GetEndIter()) {
            nw4r::lyt::Pane::PaneList::Iterator next = it;
            ++next;
            pane = lay->GetRootPane()->FindPaneByName(it->GetName(), true);
            if (pane && pane->GetParent()) {
                pane->GetParent()->RemoveChild(
                    pane);
                pane->~Pane();
                CLibLayout::deleteTextboxOrPicture(pane);
            }
            it = next;
        }

        // Reset marker-table and gimmick-view working state.
        MiniMapTermTable* table = (MiniMapTermTable*)self->mMarkerTable.mW;
        MiniMapTermView* view = reinterpret_cast<MiniMapTermView*>(&self->mGimmickData);
        table->mBdat = 0;
        view->mBdat = 0;
        table->mLive = 0;
        table->mScale = 0.0f;
        view->mField04 = 0;
        view->mField08 = 0;
        view->mField0C = 0.0f;
        view->mField18 = 0;
        view->mField10 = 0;
        view->mField14 = 0;
        view->mField594 = 0;
        self->mPad820 = 0;

        // Release the layout (delete emits its own null-check, giving the
        // retail dead double-beq shape).
        if (self->mLayout0C != 0) {
            delete self->mLayout0C;
            self->mLayout0C = 0;
        }
    }
    releaseArcResourceAccessor(self->mAccessor);
    (&self->m824)->deleteRegion();
    (&self->m834)->deleteRegion();
    closeFileHandle((CFileHandle**)&self->mSub.mFileHandle);
    if (self->mSub.mData != NULL) {
        mtl::MemManager::deallocate(self->mSub.mData);
        self->mSub.mData = NULL;
    }
}

// Shared marker-placement tail (inlined twice by retail with distinct locals).
// copy #1: diff1 @ sp+636, name1 @ sp+872, pane parent "panemapmark".
// copy #2: diff2 @ sp+624, name2 @ sp+840.
void MiniMapUpdateMapIcons(MiniMapSelf* self) {
    cf::CfObjEnumList* list;
    cf::CfObjectPc* obj;
    f32 clamp;
    u8 type;
    u16 mapId;
    void* gimmickView;
    f32 zero;
    ml::CVec3 diff1;
    ml::CVec3 diff2;
    char name1[32];
    char name2[32];
    char buf3[32];
    char buf4[32];
    char buf5[32];
    char buf6[32];
    char buf7[32];
    char buf8[32];

    if (!self->m0C) return;
    if (!cf::CfGameManager::getPlayer(0)) return;
    obj = getCfObjectPc(cf::CfGameManager::getPlayer(0));
    CfEnumListHolder holder;
    list = holder.get();
    list->startEnumObjects(0xB00, 0);
    {
        ml::CVec3* playerPos = cf::CfGameManager::getPlayer(0)->CfObject_getPosVector();
        holder.get()->filterInRange(playerPos, 0, 36.0f * self->m20);
    }
    if (sMiniMapFrameCounter++ > 30) {
        sMiniMapFrameCounter = 0;
        for (u8 i = 0; sMiniMapCleanupPaneNames[i] != 0; i++) {
            nw4r::lyt::Pane::PaneList& clist =
                self->m0C->GetRootPane()->FindPaneByName((const char*)sMiniMapCleanupPaneNames[i], true)->GetChildList();
            for (nw4r::lyt::Pane::PaneList::Iterator it = clist.GetBeginIter(); it != clist.GetEndIter();) {
                nw4r::lyt::Pane::PaneList::Iterator next = it;
                ++next;
                nw4r::lyt::Pane* pane = self->m0C->GetRootPane()->FindPaneByName(it->GetName(), true);
                if (pane && pane->GetParent()) {
                    pane->GetParent()->RemoveChild(
                        pane);
                    pane->~Pane();
                    CLibLayout::deleteTextboxOrPicture(pane);
                }
                it = next;
            }
        }
        MiniMapRebuildGimmickPanes(self->m17C);
        self->m834.clearFrmHeap();
    }
    {
        Class_8045F858 guard(&self->m834);
        {
            u16 row = (u16)CtrlRemote_TouchBitByArg(32);
            if (row != 0) {
                if ((u8)BdatGetU8Direct((const void*)self->m24, "map", row) ==
                    (u8)gCurFldMapRow) {
                    clamp = 60.0f * self->m20;
                    zero = 0.0f;
                    type = BdatGetU8Direct((const void*)self->m24, "type", row);
                    mapId = BdatGetU16Direct((void*)(u32)self->m24, "marker", row);
                    if (mapId == 0) {
                        diff1.x = 0.0f;
                        name1[0] = 0;
                        diff1.y = 0.0f;
                        diff1.z = 0.0f;
                        if ((int)type == 1) {
                            reslist<cf::CfObject*>* glist = prepareReslistArg(1);
                            for (_reslist_node<cf::CfObject*>* node = glist->mStartNodePtr->mNext;
                                 node != glist->mStartNodePtr; node = node->mNext) {
                                cf::CfObject* g = node->mItem;
                                f32 objY = g->CfObject_getPosVector()->y;
                                u8 rowA = 0;
                                if (cf::CfObjectMove* player =
                                        cf::CfGameManager::getPlayer(0)) {
                                                                        ml::CVec3* pposPtr = player->CfObject_getPosVector();
                                    ml::CVec3 ppos;
                                    ppos.x = pposPtr->x;
                                    ppos.y = pposPtr->y;
                                    ppos.z = pposPtr->z;
                                    f32 playerY = ppos.y;
                                    u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                                    for (u8 i = 1; i <= count; i++) {
                                        s16 v = BdatGetS16Direct(spMiniMapBdat,
                                                              "height", i);
                                        if ((f64)v > playerY) { rowA = i; break; }
                                    }
                                }
                                int found = 0;
                                {
                                    u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                                    for (u8 j = 1; j <= count; j++) {
                                        s16 v = BdatGetS16Direct(spMiniMapBdat,
                                                              "height", j);
                                        if ((f64)v > objY) {
                                            if (j == rowA) found = 1;
                                            break;
                                        }
                                    }
                                }
                                if (found) {
                                    ml::CVec3* otherPos = g->CfObject_getPosVector();
                                    ml::CVec3* selfPos =
                                        obj->CfObject_getPosVector();
                                    ml::CVec3 diff = *selfPos - *otherPos;
                                    f32 dx = diff.x;
                                    f32 dy = diff.y;
                                    f32 dz = diff.z;
                                    diff1 = diff;
                                    sprintf(name1, "pic_attr%d", g->unk8C_3);
                                }
                            }
                        }
                        if (name1[0] != 0) {
                            f32 len2 = nw4r::math::VEC3LenSq(diff1);
                            if (len2 > clamp * clamp) {
                                f32 len = nw4r::math::FSqrt(len2);
                                f32 k = clamp / len;
                                diff1.x *= k;
                                diff1.z *= k;
                            }
                            s32 gx = (s32)(-diff1.x / self->m20);
                            s32 gz = (s32)(diff1.z / self->m20);
                            void* pane = self->m0C->GetRootPane()->FindPaneByName(name1, true);
                            if (pane) {
                                reinterpret_cast<nw4r::lyt::Pane*>(pane)->SetTranslate(nw4r::math::VEC2((f32)gx, (f32)gz));
                            } else {
                                nw4r::lyt::Pane* pic = 0;
                                void* texName = MakeIconTplName(7);
                                TPLPalette* tpl = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, (const char*)texName, 0));
                                if (tpl) {
                                    pic = CLibLayout::createPicture(tpl);
                                    pic->SetName(name1);
                                    pic->SetTranslate(nw4r::math::VEC2((f32)gx, (f32)gz));
                                    PaneSetVtxColorAll(pic, -1);
                                    pic->SetVisible(true);
                                }
                                if (pic) {
                                    nw4r::lyt::Pane* parent = self->m0C->GetRootPane()->FindPaneByName(
                                        "txt_scene", true);
                                    parent->AppendChild(pic);
                                }
                            }
                        }
                        goto mode32;
                    } else {
                        name2[0] = 0;
                        diff2.x = 0.0f;
                        diff2.y = 0.0f;
                        diff2.z = 0.0f;
                        switch (type) {
                        case 2: {
                            MiniMapCase2Elem* arr = (MiniMapCase2Elem*)CPartsChange_GetLandmarkTable();
                            s32 count = ((MiniMapCase2Table*)arr)->mCount;
                            for (MiniMapCase2Elem* el = arr; el < arr + count; el++) {
                                if (el->m1C != mapId) continue;
                                f32 objY = el->y;
                                u8 rowA = 0;
                                if (cf::CfObjectMove* player =
                                        cf::CfGameManager::getPlayer(0)) {
                                                                        ml::CVec3* pposPtr = player->CfObject_getPosVector();
                                    ml::CVec3 ppos;
                                    ppos.x = pposPtr->x;
                                    ppos.y = pposPtr->y;
                                    ppos.z = pposPtr->z;
                                    f32 playerY = ppos.y;
                                    u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                                    for (u8 i = 1; i <= count; i++) {
                                        s16 v = BdatGetS16Direct(spMiniMapBdat,
                                                              "height", i);
                                        if ((f64)v > playerY) { rowA = i; break; }
                                    }
                                }
                                int found = 0;
                                {
                                    u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                                    for (u8 j = 1; j <= count; j++) {
                                        s16 v = BdatGetS16Direct(spMiniMapBdat,
                                                              "height", j);
                                        if ((f64)v > objY) {
                                            if (j == rowA) found = 1;
                                            break;
                                        }
                                    }
                                }
                                if (found) {
                                    ml::CVec3 other = ml::CVec3(el->x, el->y, el->z);
                                    ml::CVec3* selfPos =
                                        obj->CfObject_getPosVector();
                                    ml::CVec3 diff = *selfPos - other;
                                    f32 dx = diff.x;
                                    f32 dy = diff.y;
                                    f32 dz = diff.z;
                                    diff2 = diff;
                                    sprintf(name2, "pic_pop%d", el->m1C);
                                    goto converge;
                                }
                            }
                            break;
                        }
                        case 3: {
                            reslist<cf::CfObject*>* glist = getReslistBC8();
                            for (_reslist_node<cf::CfObject*>* node = glist->mStartNodePtr->mNext;
                                 node != glist->mStartNodePtr; node = node->mNext) {
                                cf::CfObject* g = node->mItem;
                                if ((g->unk64 & 0x4000) == 0 && (g->unk64 & 0x8000) == 0)
                                    continue;
                                if (g->unk8C_3 != mapId) continue;
                                f32 objY = g->CfObject_getPosVector()->y;
                                u8 rowA = 0;
                                if (cf::CfObjectMove* player =
                                        cf::CfGameManager::getPlayer(0)) {
                                                                        ml::CVec3* pposPtr = player->CfObject_getPosVector();
                                    ml::CVec3 ppos;
                                    ppos.x = pposPtr->x;
                                    ppos.y = pposPtr->y;
                                    ppos.z = pposPtr->z;
                                    f32 playerY = ppos.y;
                                    u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                                    for (u8 i = 1; i <= count; i++) {
                                        s16 v = BdatGetS16Direct(spMiniMapBdat,
                                                              "height", i);
                                        if ((f64)v > playerY) { rowA = i; break; }
                                    }
                                }
                                int found = 0;
                                {
                                    u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                                    for (u8 j = 1; j <= count; j++) {
                                        s16 v = BdatGetS16Direct(spMiniMapBdat,
                                                              "height", j);
                                        if ((f64)v > objY) {
                                            if (j == rowA) found = 1;
                                            break;
                                        }
                                    }
                                }
                                if (found) {
                                    ml::CVec3* otherPos = g->CfObject_getPosVector();
                                    ml::CVec3* selfPos =
                                        obj->CfObject_getPosVector();
                                    ml::CVec3 diff = *selfPos - *otherPos;
                                    f32 dx = diff.x;
                                    f32 dy = diff.y;
                                    f32 dz = diff.z;
                                    diff2 = diff;
                                    sprintf(name2, "pic_point%d", g->field_0x74);
                                    goto converge;
                                }
                            }
                            break;
                        }
                        case 4: {
                            reslist<cf::CfObject*>* glist = getReslistB68();
                            for (_reslist_node<cf::CfObject*>* node = glist->mStartNodePtr->mNext;
                                 node != glist->mStartNodePtr; node = node->mNext) {
                                cf::CfObject* g = node->mItem;
                                if (g->unk8C_3 != mapId) continue;
                                f32 objY = g->CfObject_getPosVector()->y;
                                u8 rowA = 0;
                                if (cf::CfObjectMove* player =
                                        cf::CfGameManager::getPlayer(0)) {
                                                                        ml::CVec3* pposPtr = player->CfObject_getPosVector();
                                    ml::CVec3 ppos;
                                    ppos.x = pposPtr->x;
                                    ppos.y = pposPtr->y;
                                    ppos.z = pposPtr->z;
                                    f32 playerY = ppos.y;
                                    u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                                    for (u8 i = 1; i <= count; i++) {
                                        s16 v = BdatGetS16Direct(spMiniMapBdat,
                                                              "height", i);
                                        if ((f64)v > playerY) { rowA = i; break; }
                                    }
                                }
                                int found = 0;
                                {
                                    u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                                    for (u8 j = 1; j <= count; j++) {
                                        s16 v = BdatGetS16Direct(spMiniMapBdat,
                                                              "height", j);
                                        if ((f64)v > objY) {
                                            if (j == rowA) found = 1;
                                            break;
                                        }
                                    }
                                }
                                if (found) {
                                    ml::CVec3* otherPos = g->CfObject_getPosVector();
                                    ml::CVec3* selfPos =
                                        obj->CfObject_getPosVector();
                                    ml::CVec3 diff = *selfPos - *otherPos;
                                    f32 dx = diff.x;
                                    f32 dy = diff.y;
                                    f32 dz = diff.z;
                                    diff2 = diff;
                                    sprintf(name2, "pic_objnpc%d", g->field_0x74);
                                    goto converge;
                                }
                            }
                            break;
                        }
                        case 5: {
                            reslist<cf::CfObject*>* glist = getReslistB68();
                            for (_reslist_node<cf::CfObject*>* node = glist->mStartNodePtr->mNext;
                                 node != glist->mStartNodePtr; node = node->mNext) {
                                cf::CfObject* g = node->mItem;
                                if (g->unk8C_3 != mapId) continue;
                                f32 objY = g->CfObject_getPosVector()->y;
                                u8 rowA = 0;
                                if (cf::CfObjectMove* player =
                                        cf::CfGameManager::getPlayer(0)) {
                                                                        ml::CVec3* pposPtr = player->CfObject_getPosVector();
                                    ml::CVec3 ppos;
                                    ppos.x = pposPtr->x;
                                    ppos.y = pposPtr->y;
                                    ppos.z = pposPtr->z;
                                    f32 playerY = ppos.y;
                                    u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                                    for (u8 i = 1; i <= count; i++) {
                                        s16 v = BdatGetS16Direct(spMiniMapBdat,
                                                              "height", i);
                                        if ((f64)v > playerY) { rowA = i; break; }
                                    }
                                }
                                int found = 0;
                                {
                                    u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                                    for (u8 j = 1; j <= count; j++) {
                                        s16 v = BdatGetS16Direct(spMiniMapBdat,
                                                              "height", j);
                                        if ((f64)v > objY) {
                                            if (j == rowA) found = 1;
                                            break;
                                        }
                                    }
                                }
                                if (found) {
                                    ml::CVec3* otherPos = g->CfObject_getPosVector();
                                    ml::CVec3* selfPos =
                                        obj->CfObject_getPosVector();
                                    ml::CVec3 diff = *selfPos - *otherPos;
                                    f32 dx = diff.x;
                                    f32 dy = diff.y;
                                    f32 dz = diff.z;
                                    diff2 = diff;
                                    sprintf(name2, "pic_objpcnpc%d", g->field_0x74);
                                    goto converge;
                                }
                            }
                            break;
                        }
                        default:
                            break;
                        }
                    converge:
                        if (name2[0] != 0) {
                            f32 len2 = nw4r::math::VEC3LenSq(diff2);
                            if (len2 > clamp * clamp) {
                                f32 len = nw4r::math::FSqrt(len2);
                                f32 k = clamp / len;
                                diff2.x *= k;
                                diff2.z *= k;
                            }
                            s32 gx = (s32)(-diff2.x / self->m20);
                            s32 gz = (s32)(diff2.z / self->m20);
                            void* pane = self->m0C->GetRootPane()->FindPaneByName(name2, true);
                            if (pane) {
                                reinterpret_cast<nw4r::lyt::Pane*>(pane)->SetTranslate(nw4r::math::VEC2((f32)gx, (f32)gz));
                            } else {
                                nw4r::lyt::Pane* pic = 0;
                                void* texName = MakeIconTplName(7);
                                TPLPalette* tpl = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, (const char*)texName, 0));
                                if (tpl) {
                                    pic = CLibLayout::createPicture(tpl);
                                    pic->SetName(name2);
                                    pic->SetTranslate(nw4r::math::VEC2((f32)gx, (f32)gz));
                                    PaneSetVtxColorAll(pic, -1);
                                    pic->SetVisible(true);
                                }
                                if (pic) {
                                    nw4r::lyt::Pane* parent = self->m0C->GetRootPane()->FindPaneByName(
                                        "txt_scene", true);
                                    parent->AppendChild(pic);
                                }
                            }
                        }
                        goto mode32;
                    }
                }
            }
        }

        // ---- mode-32 section ----
    mode32:
        {
            gimmickView = (void*)((CMiniMapGimmickData*)self->m17C)->FillMarkerEntry();
            {
                bool off = CtrlRemote_TouchBitByArg(0x3354) == 0;
                if (off) {
                for (u32 i = 0;
                     i < holder.get()->mObjList.mCount; i++) {
                                        u32 id = holder.get()->getObjectIdAt(i);
                                        cf::CfObject* o = (cf::CfObject*)findObjectById((s32)id);
                    if (!o) continue;
                    if (!o->CfObject_checkSubReady()) continue;
                    if ((o->unk64 & 0x4000) == 0 && (o->unk64 & 0x8000) == 0) continue;
                    f32 objY = o->CfObject_getPosVector()->y;
                    u8 rowA = 0;
                    if (cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0)) {
                                                ml::CVec3* pposPtr = player->CfObject_getPosVector();

                                                ml::CVec3 ppos;

                                                ppos.x = pposPtr->x;

                                                ppos.y = pposPtr->y;

                                                ppos.z = pposPtr->z;

                                                f32 playerY = ppos.y;
                        u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                        for (u8 i = 1; i <= count; i++) {
                            s16 v = BdatGetS16Direct(spMiniMapBdat,
                                                  "height", i);
                            if ((f64)v > playerY) { rowA = i; break; }
                        }
                    }
                    int found = 0;
                    {
                        u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                        for (u8 j = 1; j <= count; j++) {
                            s16 v = BdatGetS16Direct(spMiniMapBdat,
                                                  "height", j);
                            if ((f64)v > objY) {
                                if (j == rowA) found = 1;
                                break;
                            }
                        }
                    }
                    if (!found) continue;
                    {
                        ml::CVec3* otherPos = o->CfObject_getPosVector();
                        ml::CVec3* selfPos =
                            obj->CfObject_getPosVector();
                        ml::CVec3 diff = *selfPos - *otherPos;
                        f32 dx = diff.x;
                        f32 dy = diff.y;
                        f32 dz = diff.z;
                        sprintf(buf3, "pic_point%d", id);
                        s32 gx = (s32)(-dx / self->m20);
                        s32 gz = (s32)(dz / self->m20);
                        void* pane = self->m0C->GetRootPane()->FindPaneByName(buf3, true);
                        if (pane) {
                            reinterpret_cast<nw4r::lyt::Pane*>(pane)->SetTranslate(nw4r::math::VEC2((f32)gx, (f32)gz));
                        } else if (static_cast<cf::CfObjectColl*>(o)->mFlag91 == cf::CfObjectPoint::CF_OBJECT_POINT_KIND_MAP_ICON) {
                            nw4r::lyt::Pane* pic = 0;
                            void* texName = MakeIconTplName(15);
                            TPLPalette* tpl = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, (const char*)texName, 0));
                            if (tpl) {
                                pic = CLibLayout::createPicture(tpl);
                                pic->SetName(buf3);
                                pic->SetTranslate(nw4r::math::VEC2((f32)gx, (f32)gz));
                                PaneSetVtxColorAll(pic, -1);
                                pic->SetVisible(true);
                            }
                            if (pic) {
                                nw4r::lyt::Pane* parent = self->m0C->GetRootPane()->FindPaneByName(
                                    "txt_commu", true);
                                parent->AppendChild(pic);
                            }
                        }
                    }
                }
            }
        }

        // ---- row-table section ----
        {
            u8 rowB = (u8)gCurFldMapRow;
            void* bdat2 = (void*)GetU16PairEntry(rowB);
            void* bdatEntry = gQuestBdatTables[rowB - 1];
            u16 rowCount = (u16)Bdat_GetMaxRow_B1EC(bdatEntry);
            if (gimmickView != 0) {
                for (u32 i = 0;
                     i < holder.get()->mObjList.mCount; i++) {
                                        cf::CfObject* o = (cf::CfObject*)findObjectById(holder.get()->getObjectIdAt(i));
                    if (!o) continue;
                    if ((o->unk64 & 0x8) == 0) continue;
                    f32 objY = o->CfObject_getPosVector()->y;
                    u8 rowA = 0;
                    if (cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0)) {
                                                ml::CVec3* pposPtr = player->CfObject_getPosVector();

                                                ml::CVec3 ppos;

                                                ppos.x = pposPtr->x;

                                                ppos.y = pposPtr->y;

                                                ppos.z = pposPtr->z;

                                                f32 playerY = ppos.y;
                        u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                        for (u8 i = 1; i <= count; i++) {
                            s16 v = BdatGetS16Direct(spMiniMapBdat,
                                                  "height", i);
                            if ((f64)v > playerY) { rowA = i; break; }
                        }
                    }
                    int found = 0;
                    {
                        u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                        for (u8 j = 1; j <= count; j++) {
                            s16 v = BdatGetS16Direct(spMiniMapBdat,
                                                  "height", j);
                            if ((f64)v > objY) {
                                if (j == rowA) found = 1;
                                break;
                            }
                        }
                    }
                    if (!found) continue;
                    for (u16 k = (u16)rowB;
                         (s32)(u16)k < (s32)((u16)rowB + rowCount); k++) {
                        if (BdatGetU16Direct(bdat2, "npc_id", (u16)k) !=
                            o->unk8C_3)
                            continue;
                        if (!CheckEntryConditions((const char*)bdat2, (u32)(u16)k)) continue;
                        {
                            ml::CVec3* otherPos = o->CfObject_getPosVector();
                            ml::CVec3* selfPos =
                                obj->CfObject_getPosVector();
                            ml::CVec3 diff = *selfPos - *otherPos;
                            f32 dx = diff.x;
                            f32 dy = diff.y;
                            f32 dz = diff.z;
                            sprintf(buf4, "pic_obj%d", o->field_0x74);
                            s32 gx = (s32)(-dx / self->m20);
                            s32 gz = (s32)(dz / self->m20);
                            void* pane = self->m0C->GetRootPane()->FindPaneByName(buf4, true);
                            if (pane) {
                                reinterpret_cast<nw4r::lyt::Pane*>(pane)->SetTranslate(nw4r::math::VEC2((f32)gx, (f32)gz));
                            } else {
                                nw4r::lyt::Pane* pic = 0;
                                void* texName = MakeIconTplName(10);
                                TPLPalette* tpl = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, (const char*)texName, 0));
                                if (tpl) {
                                    pic = CLibLayout::createPicture(tpl);
                                    pic->SetName(buf4);
                                    pic->SetTranslate(nw4r::math::VEC2((f32)gx, (f32)gz));
                                    PaneSetVtxColorAll(pic, -1);
                                    pic->SetVisible(true);
                                }
                                if (pic) {
                                    nw4r::lyt::Pane* parent = self->m0C->GetRootPane()->FindPaneByName(
                                        "txt_qst1", true);
                                    parent->AppendChild(pic);
                                }
                            }
                        }
                    }
                }
            }

            // ---- sub-actor section (vt228()==3) ----
            for (u32 i = 0;
                 i < holder.get()->mObjList.mCount; i++) {
                                    u32 id = holder.get()->getObjectIdAt(i);
                                    cf::CfObject* o = (cf::CfObject*)findObjectById((s32)id);
                if (!o) continue;
                if (!o->CfObject_checkSubReady()) continue;
                if ((o->unk64 & 0x8) == 0) continue;
                if (static_cast<cf::CfObjectNpc*>(static_cast<cf::CfObjectMove*>(o)->getSelfIfActive())->getIconType() != 3) continue;
                f32 objY = o->CfObject_getPosVector()->y;
                u8 rowA = 0;
                if (cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0)) {
                                        ml::CVec3* pposPtr = player->CfObject_getPosVector();

                                        ml::CVec3 ppos;

                                        ppos.x = pposPtr->x;

                                        ppos.y = pposPtr->y;

                                        ppos.z = pposPtr->z;

                                        f32 playerY = ppos.y;
                    u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                    for (u8 i = 1; i <= count; i++) {
                        s16 v = BdatGetS16Direct(spMiniMapBdat,
                                              "height", i);
                        if ((f64)v > playerY) { rowA = i; break; }
                    }
                }
                int found = 0;
                {
                    u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                    for (u8 j = 1; j <= count; j++) {
                        s16 v = BdatGetS16Direct(spMiniMapBdat,
                                              "height", j);
                        if ((f64)v > objY) {
                            if (j == rowA) found = 1;
                            break;
                        }
                    }
                }
                if (!found) continue;
                {
                    ml::CVec3* otherPos = o->CfObject_getPosVector();
                    ml::CVec3* selfPos =
                        obj->CfObject_getPosVector();
                    ml::CVec3 diff = *selfPos - *otherPos;
                    f32 dx = diff.x;
                    f32 dy = diff.y;
                    f32 dz = diff.z;
                    sprintf(buf5, "pic_obj%d", id);
                    s32 gx = (s32)(-dx / self->m20);
                    s32 gz = (s32)(dz / self->m20);
                    void* pane = self->m0C->GetRootPane()->FindPaneByName(buf5, true);
                    if (pane) {
                        reinterpret_cast<nw4r::lyt::Pane*>(pane)->SetTranslate(nw4r::math::VEC2((f32)gx, (f32)gz));
                    } else {
                        nw4r::lyt::Pane* pic = 0;
                        void* texName = MakeIconTplName(12);
                        TPLPalette* tpl = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, (const char*)texName, 0));
                        if (tpl) {
                            pic = CLibLayout::createPicture(tpl);
                            pic->SetName(buf5);
                            pic->SetTranslate(nw4r::math::VEC2((f32)gx, (f32)gz));
                            PaneSetVtxColorAll(pic, -1);
                            pic->SetVisible(true);
                        }
                        if (pic) {
                            nw4r::lyt::Pane* parent = self->m0C->GetRootPane()->FindPaneByName(
                                "txt_shop", true);
                            parent->AppendChild(pic);
                        }
                    }
                }
            }

            // ---- m91==12 section ----
            for (u32 i = 0;
                 i < holder.get()->mObjList.mCount; i++) {
                                    u32 id = holder.get()->getObjectIdAt(i);
                                    cf::CfObject* o = (cf::CfObject*)findObjectById((s32)id);
                if (!o) continue;
                if (!o->CfObject_checkSubReady()) continue;
                if ((o->unk64 & 0x4000) == 0 && (o->unk64 & 0x8000) == 0) continue;
                if (static_cast<cf::CfObjectColl*>(o)->mFlag91 != cf::CfObjectPoint::CF_OBJECT_POINT_KIND_TARGET) continue;
                f32 objY = o->CfObject_getPosVector()->y;
                u8 rowA = 0;
                if (cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0)) {
                                        ml::CVec3* pposPtr = player->CfObject_getPosVector();

                                        ml::CVec3 ppos;

                                        ppos.x = pposPtr->x;

                                        ppos.y = pposPtr->y;

                                        ppos.z = pposPtr->z;

                                        f32 playerY = ppos.y;
                    u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                    for (u8 i = 1; i <= count; i++) {
                        s16 v = BdatGetS16Direct(spMiniMapBdat,
                                              "height", i);
                        if ((f64)v > playerY) { rowA = i; break; }
                    }
                }
                int found = 0;
                {
                    u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                    for (u8 j = 1; j <= count; j++) {
                        s16 v = BdatGetS16Direct(spMiniMapBdat,
                                              "height", j);
                        if ((f64)v > objY) {
                            if (j == rowA) found = 1;
                            break;
                        }
                    }
                }
                if (!found) continue;
                {
                    ml::CVec3* otherPos = o->CfObject_getPosVector();
                    ml::CVec3* selfPos =
                        obj->CfObject_getPosVector();
                    ml::CVec3 diff = *selfPos - *otherPos;
                    f32 dx = diff.x;
                    f32 dy = diff.y;
                    f32 dz = diff.z;
                    sprintf(buf6, "pic_point%d", id);
                    s32 gx = (s32)(-dx / self->m20);
                    s32 gz = (s32)(dz / self->m20);
                    void* pane = self->m0C->GetRootPane()->FindPaneByName(buf6, true);
                    if (pane) {
                        reinterpret_cast<nw4r::lyt::Pane*>(pane)->SetTranslate(nw4r::math::VEC2((f32)gx, (f32)gz));
                    } else {
                        nw4r::lyt::Pane* pic = 0;
                        void* texName = MakeIconTplName(16);
                        TPLPalette* tpl = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, (const char*)texName, 0));
                        if (tpl) {
                            pic = CLibLayout::createPicture(tpl);
                            pic->SetName(buf6);
                            pic->SetTranslate(nw4r::math::VEC2((f32)gx, (f32)gz));
                            PaneSetVtxColorAll(pic, -1);
                            pic->SetVisible(true);
                        }
                        if (pic) {
                            nw4r::lyt::Pane* parent = self->m0C->GetRootPane()->FindPaneByName(
                                "txt_crystal", true);
                            parent->AppendChild(pic);
                        }
                    }
                }
            }

            // ---- type-dispatch section (17/18/20) ----
            if (gimmickView != 0) {
                for (u32 i = 0;
                     i < holder.get()->mObjList.mCount; i++) {
                                        u32 id = holder.get()->getObjectIdAt(i);
                                        cf::CfObject* o = (cf::CfObject*)findObjectById((s32)id);
                    if (!o) continue;
                    if (!o->CfObject_checkSubReady()) continue;
                    f32 objY = o->CfObject_getPosVector()->y;
                    u8 rowA = 0;
                    if (cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0)) {
                                                ml::CVec3* pposPtr = player->CfObject_getPosVector();

                                                ml::CVec3 ppos;

                                                ppos.x = pposPtr->x;

                                                ppos.y = pposPtr->y;

                                                ppos.z = pposPtr->z;

                                                f32 playerY = ppos.y;
                        u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                        for (u8 i = 1; i <= count; i++) {
                            s16 v = BdatGetS16Direct(spMiniMapBdat,
                                                  "height", i);
                            if ((f64)v > playerY) { rowA = i; break; }
                        }
                    }
                    int found = 0;
                    {
                        u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                        for (u8 j = 1; j <= count; j++) {
                            s16 v = BdatGetS16Direct(spMiniMapBdat,
                                                  "height", j);
                            if ((f64)v > objY) {
                                if (j == rowA) found = 1;
                                break;
                            }
                        }
                    }
                    if (!found) continue;
                    {
                        ml::CVec3* otherPos = o->CfObject_getPosVector();
                        ml::CVec3* selfPos =
                            obj->CfObject_getPosVector();
                        ml::CVec3 diff = *selfPos - *otherPos;
                        f32 dx = diff.x;
                        f32 dy = diff.y;
                        f32 dz = diff.z;
                        sprintf(buf7, "pic_obj%d", id);
                        s32 gx = (s32)(-dx / self->m20);
                        s32 gz = (s32)(dz / self->m20);
                        void* pane = self->m0C->GetRootPane()->FindPaneByName(buf7, true);
                        if (pane) {
                            reinterpret_cast<nw4r::lyt::Pane*>(pane)->SetTranslate(nw4r::math::VEC2((f32)gx, (f32)gz));
                        } else {
                            s32 type2 = 0;
                            u32 arg2 = 0xFFFFFFFF;
                            if ((__cntlzw(o->unk64 & 0x80000000) >> 5) == 0) {
                                type2 = 17;
                                arg2 = 0xFF8C1EFF;
                            } else if ((__cntlzw(o->unk64 & 0x8) >> 5) == 0) {
                                int mode = static_cast<cf::CfObjectNpc*>(o)->getIconType();
                                if (mode == 2) {
                                    type2 = 18;
                                    arg2 = 0x3232C8FF;
                                } else if (mode == 9 || mode == 13) {
                                    type2 = 17;
                                    arg2 = 0xFF8C1EFF;
                                }
                            } else if ((__cntlzw(o->unk64 & 0x10) >> 5) == 0) {
                                type2 = 20;
                                arg2 = 0xEE1100FF;
                            }
                            nw4r::lyt::Pane* pic = 0;
                            if (type2 != 0) {
                                void* texName = MakeIconTplName(type2);
                                TPLPalette* tpl = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, (const char*)texName, 0));
                                if (tpl) {
                                    pic = CLibLayout::createPicture(tpl);
                                    pic->SetName(buf7);
                                    pic->SetTranslate(nw4r::math::VEC2((f32)gx, (f32)gz));
                                    PaneSetVtxColorAll(pic, arg2);
                                    pic->SetVisible(true);
                                }
                            }
                            if (pic) {
                                nw4r::lyt::Pane* parent = self->m0C->GetRootPane()->FindPaneByName(
                                    "txt_obj", true);
                                parent->AppendChild(pic);
                            }
                        }
                    }
                }
            }

            // ---- reslist section ----
            {
                reslist<cf::CfObject*>* rlist = prepareReslistC28();
                for (_reslist_node<cf::CfObject*>* node = rlist->mStartNodePtr->mNext;
                     node != rlist->mStartNodePtr; node = node->mNext) {
                    cf::CfObject* o = node->mItem;
                    f32 objY = o->CfObject_getPosVector()->y;
                    u8 rowA = 0;
                    if (cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0)) {
                                                ml::CVec3* pposPtr = player->CfObject_getPosVector();

                                                ml::CVec3 ppos;

                                                ppos.x = pposPtr->x;

                                                ppos.y = pposPtr->y;

                                                ppos.z = pposPtr->z;

                                                f32 playerY = ppos.y;
                        u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                        for (u8 i = 1; i <= count; i++) {
                            s16 v = BdatGetS16Direct(spMiniMapBdat,
                                                  "height", i);
                            if ((f64)v > playerY) { rowA = i; break; }
                        }
                    }
                    int found = 0;
                    {
                        u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
                        for (u8 j = 1; j <= count; j++) {
                            s16 v = BdatGetS16Direct(spMiniMapBdat,
                                                  "height", j);
                            if ((f64)v > objY) {
                                if (j == rowA) found = 1;
                                break;
                            }
                        }
                    }
                    if (!found) continue;
                    {
                        f32 radius = 36.0f * self->m20;
                        ml::CVec3 pos;
                        CollObjScaledVecSum(&pos, o);
                        ml::CVec3* selfPos =
                            obj->CfObject_getPosVector();
                        ml::CVec3 diff = *selfPos - pos;
                        f32 dx = diff.x;
                        f32 dy = diff.y;
                        f32 dz = diff.z;
                        f32 len2 = nw4r::math::VEC3LenSq(diff);
                        if (len2 > radius * radius) {
                            s32 gx = (s32)(-dx / self->m20);
                            s32 gz = (s32)(dz / self->m20);
                            sprintf(buf8, "pic_map_jump%d", o->field_0x74);
                            void* pane = self->m0C->GetRootPane()->FindPaneByName(buf8, true);
                            if (pane) {
                                reinterpret_cast<nw4r::lyt::Pane*>(pane)->SetTranslate(nw4r::math::VEC2((f32)gx, (f32)gz));
                            } else {
                                void* pic = 0;
                                void* texName = MakeIconTplName(3);
                                TPLPalette* tpl = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, (const char*)texName, 0));
                                if (tpl) {
                                    pic = CLibLayout::createPicture(tpl);
                                    ((nw4r::lyt::Pane*)pic)->SetName(buf8);
                                    reinterpret_cast<nw4r::lyt::Pane*>(pic)->SetTranslate(nw4r::math::VEC2((f32)gx, (f32)gz));
                                    PaneSetVtxColorAll((nw4r::lyt::Pane*)pic, -1);
                                    reinterpret_cast<nw4r::lyt::Pane*>(pic)->SetVisible(true);
                                }
                                if (pic) {
                                    void* parent = self->m0C->GetRootPane()->FindPaneByName(
                                        "txt_map_jump", true);
                                    ((nw4r::lyt::Pane*)parent)->PrependChild(
                                        (nw4r::lyt::Pane*)pic);
                                }
                            }
                        }
                    }
                }
            }
        }

        MiniMapPlaceMarkers(&self->m3C, gCurFldMapRow);
    }
}
}

// ============================================================================
// MiniMapUpdateMapView - per-frame map-view content update: position the map
// material's texture SRT at the player, then orient/scale the clock panes.
// Reconstructed from retail ASM (setup -> SRT math -> pane loops).
// ============================================================================

// Material view: flags word at +0x3C (bits 4-7 and bit 28 are validated with
// Panic before use); the SRT/TexMap arrays are reached via nw4r::lyt types.
struct MiniMapB05CMat {
    u8 pad_00[0x3C];                 // 0x00..0x3C
    u32 field_3C;                    // 0x3C - flags (bits 4-7, bit 28)
};



// +0x3C FindPaneByName(const char*, bool) on the root pane at Layout+0x10
// and +0x68 GetMaterial() on a child pane.)

// Best-effort reconstruction (elided retail loop body).
void MiniMapUpdateMapView(MiniMapSelf* self) {
    // 'panemapmark' holder pane + its material (pane via root-pane
    // FindPaneByName -> GetMaterial at vt+0x68).
    nw4r::lyt::Pane* pane =
        self->m0C->GetRootPane()->FindPaneByName("pic_map", true);
    MiniMapB05CMat* mat = (MiniMapB05CMat*)pane->GetMaterial();
    const nw4r::lyt::Material* matC = (const nw4r::lyt::Material*)mat;

    if (((mat->field_3C >> 24) & 0xF) == 0) {
        nw4r::db::Panic((const char*)sMiniMapFileName, 0x9C, (const char*)sMiniMapPanicFuncName);
    }

    // Snapshot the map material's texture SRT and TexMap into locals; the SRT
    // is written back after the position math below.
    nw4r::lyt::TexSRT srt = *matC->GetTexSRTAry();

    if ((mat->field_3C >> 28) == 0) {
        nw4r::db::Panic((const char*)sMiniMapPanicFileB, 0x79, (const char*)sCMiniMapAssertField3C28Msg);
    }
    nw4r::lyt::TexMap tmap = *matC->GetTexMapAry();
    nw4r::lyt::Size tsize = tmap.GetSize();

    f64 scale = 0.0f;
    ml::CVec3 pos;
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player != NULL) {
        pos = *(player->CfObject_getPosVector());
        scale = 180.0f *
                player->CfObject_getMoveHeadAngle() / ml::pi;
    } else {
        pos.set(0.0f, 0.0f, 0.0f);
    }

    // Map the player position into texture space. m1C/m1E are per-axis grid
    // scales and m20 the marker grid size; retail computes this with a
    // fctiwz/fmadds block over truncated grid coordinates.
    f32 ex = pos.x / self->m20;
    f64 rotE = (f64)self->m1E;
    f32 ez = pos.z / self->m20;
    f64 rotC = (f64)self->m1C;
    s32 gxi = (s32)ex;
    s32 gzi = (s32)ez;
    s32 twi = (s32)tsize.width;
    s32 thi = (s32)tsize.height;

    if (((mat->field_3C >> 4) & 0xF) == 0) {
        nw4r::db::Panic((const char*)sMiniMapPanicFileA, 0xA2, (const char*)sCMiniMapAssertField3C4Msg);
    }
    srt.translate.x =
        (1.0f / tsize.width *
             (0.5f * tsize.width + (f32)rotC) -
         0.5f) +
        (1.0f / (f32)rotC *
             (0.5f * (f32)twi + (f32)gxi) -
         0.5f);
    srt.translate.y =
        (1.0f / tsize.height *
             (0.5f * tsize.height + (f32)rotE) -
         0.5f) +
        (1.0f / (f32)thi *
             (0.5f * (f32)thi + (f32)gzi) -
         0.5f);

    nw4r::lyt::TexSRT* dst = ((nw4r::lyt::Material*)mat)->GetTexSRTAry();
    dst->translate = srt.translate;
    dst->rotate = srt.rotate;
    dst->scale = srt.scale;

    // Clock pane group: reposition it, then sweep the clock label panes'
    // child lists (either the idle layout or the battle-target tracking one).
    nw4r::lyt::Pane* group =
        self->m0C->GetRootPane()->FindPaneByName("pic_pc", true);
    nw4r::math::VEC3 gv(0.0f, 0.0f, scale);

    if (GetSysStateFlag11() == 0) {
        gv.z = scale + 180.0f;
        group->SetRotate(gv);
        pane->SetRotate(nw4r::math::VEC3(
            0.0f, 0.0f, 0.0f));
        for (u8 i = 0; sMiniMapClockPaneNames[i] != 0; i++) {
            nw4r::lyt::Pane* p =
                pane->FindPaneByName(sMiniMapClockPaneNames[i], true);
            if (p == NULL) continue;
            nw4r::lyt::PaneList& children = p->GetChildList();
            for (nw4r::lyt::PaneList::Iterator it = children.GetBeginIter();
                 it != children.GetEndIter(); ++it) {
                nw4r::math::VEC3 tmp(0.0f, 0.0f,
                                     0.0f);
                it->SetRotate(tmp);
            }
        }
    } else if (cf::CfGameManager::getInstance()->getCameraDataBlock() != NULL) {
        // Battle target present: pin the clock panes to the target position.
        cf::CfCam* tgt = cf::CfGameManager::getInstance()->getCameraDataBlock();
        f32 ty = tgt->getDir()->y;
        f64 t = 180.0f * ty / ml::pi;
        f32 zz = 180.0f + (scale - t);
        group->SetRotate(nw4r::math::VEC3(0.0f, 0.0f, zz));
        pane->SetRotate(nw4r::math::VEC3(gv.x, gv.y, -(f32)t));
        gv.z = (f32)(-t) * -1.0f;
        for (u8 i = 0; sMiniMapClockPaneNames[i] != 0; i++) {
            nw4r::lyt::Pane* p =
                pane->FindPaneByName(sMiniMapClockPaneNames[i], true);
            if (p == NULL) continue;
            nw4r::lyt::PaneList& children = p->GetChildList();
            for (nw4r::lyt::PaneList::Iterator it = children.GetBeginIter();
                 it != children.GetEndIter(); ++it) {
                it->SetRotate(gv);
            }
        }
    }

    // Minimap 'timg' pane: pin to the current battle target position.
    nw4r::lyt::Pane* pic =
        self->m0C->GetRootPane()->FindPaneByName("txt_rot", true);
    if (pic != NULL) {
        if (cf::CfGameManager::getInstance()->getCameraDataBlock() != NULL) {
            cf::CfCam* tgt = cf::CfGameManager::getInstance()->getCameraDataBlock();
            f32 ty = tgt->getDir()->y;
            f32 t = 180.0f * ty / ml::pi;
            pic->SetRotate(nw4r::math::VEC3(0.0f, 0.0f, t));
        }
    }
    self->m1B = (self->m38 != 0) ? 1 : 0;
}


// Init: register the IScnRender subobject as a scene render callback, build
// fresh CMMClock/CMiniMap temps on the stack and copy them over the process
// members (retail assigns whole objects - MWCC elides the vtable words), then
// request the clock arc / minimap arc files into MEM2 and re-seed the loader
// subobject before asking it for the map image.
void CMenuMiniMap2::Init() {
    // Buffers/subobject temps declared up front; filled at their use sites.
    char nameBuf[0x40];
    char rowBuf[0x20];
    CMMTex sub;

    // `this` converts to the IScnRender secondary base at +0x5C; MWCC emits
    // the mr/beq/addi adjusted-this sequence for the non-primary base cast.
    mScn->addRenderCB(this, 0xA, 0);

    // Real CMMClock temp; MWCC emits its vptr and member construction.
    CMMClock clockInit;

    // Whole-object member copy into mClock (vtable word skipped).
    mClock.mFileHandle = clockInit.mFileHandle;
    mClock.mAccessor = clockInit.mAccessor;
    mClock.mLayout = clockInit.mLayout;
    mClock.mAnimTrans0 = clockInit.mAnimTrans0;
    mClock.mAnimTrans1 = clockInit.mAnimTrans1;
    mClock.mState = clockInit.mState;
    mClock.mTransDone = clockInit.mTransDone;
    mClock.mReady = clockInit.mReady;
    mClock.mScratchHeap = clockInit.mScratchHeap;

    if (mClock.mReady == 0) {
        mClock.mFileHandle = CDeviceFile::readFile(
            mtl::MemManager::getHandleMEM2(), "menu/jp/mmClock.arc",
            (IWorkEvent*)&mClock, 0, 0);
    }

    // Fresh CMiniMap temp; the scope-exit dtor emits the two UnkClass D1 calls.
    {
        CMiniMap map;

        // Whole-object member copy into mMiniMap (both vtable words skipped).
        mMiniMap.mFileHandle = map.mFileHandle;
        mMiniMap.mAccessor = map.mAccessor;
        mMiniMap.mLayout0C = map.mLayout0C;
        mMiniMap.mAnimTrans0 = map.mAnimTrans0;
        mMiniMap.mAnimTrans1 = map.mAnimTrans1;
        mMiniMap.mState = map.mState;
        mMiniMap.mTransDone = map.mTransDone;
        mMiniMap.mReady = map.mReady;
        mMiniMap.mFlag1B = map.mFlag1B;
        mMiniMap.mMinimapX = map.mMinimapX;
        mMiniMap.mMinimapY = map.mMinimapY;
        mMiniMap.mMarkerScale = map.mMarkerScale;
        mMiniMap.mMarkerListTable = map.mMarkerListTable;
        mMiniMap.mGimmickTable = map.mGimmickTable;
        mMiniMap.mSub.mFileHandle = map.mSub.mFileHandle;
        mMiniMap.mSub.mData = map.mSub.mData;
        mMiniMap.mMarkerTable = map.mMarkerTable;
        mMiniMap.mGimmickData = map.mGimmickData;
        mMiniMap.m824 = map.m824;
        mMiniMap.m834 = map.m834;
    }

    if (mMiniMap.mReady == 0) {
        mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
        // Retail issues a second, unused MEM2 probe before the regions.
        mtl::MemManager::getHandleMEM2();
        mMiniMap.m824.createRegion(
            handle, 0x4000, "MiniMap2", 0);
        mMiniMap.m834.createRegion(
            handle, -0x8000, "MiniMap2_ObjM", 0);

        sprintf(nameBuf, "menu/jp/mm%04d.arc", sMiniMapRowIds[(u32)gCurFldMapRow - 1u]);
        mMiniMap.mFileHandle = CDeviceFile::readFile(
            mtl::MemManager::getHandleMEM2(), nameBuf,
            (IWorkEvent*)&mMiniMap, 0, 0);

        // Re-seed the loader subobject from scratch, refresh the global BDAT
        // pane-name cache for the current row, then request the map image.
        sub.mFileHandle = NULL;
        sub.mData = NULL;
        sub.mReady = 0;
        sub.mRow = 0;
        sub.mMode = 0;
        spMiniMapBdat = NULL;
        sprintf(rowBuf, "minimaplist%04d", sMiniMapRowIds[(u32)gCurFldMapRow - 1u]);
        spMiniMapBdat = getFP(rowBuf);
        mMiniMap.mSub.mFileHandle = sub.mFileHandle;
        mMiniMap.mSub.mData = sub.mData;
        mMiniMap.mSub.mReady = sub.mReady;
        mMiniMap.mSub.mRow = sub.mRow;
        mMiniMap.mSub.mMode = sub.mMode;
        ((CMMMapImg*)&mMiniMap.mSub)->MiniMapRequestMapImage();
    }
}

// Term: detach the render callback, wait for the VI draw to finish, cancel the
// clock's file request, free the clock layout/accessor/scratch region and the
// minimap subobject, then clear the singleton.
void CMenuMiniMap2::Term() {
    // `this` converts to the IScnRender secondary base at +0x5C.
    mScn->removeRenderCB(this);
    CDeviceVI::waitForDrawDone();

    mClock.mReady = 0;
    if (mClock.mFileHandle != 0) {
        CDeviceFile::cancel(mClock.mFileHandle);
        mClock.mFileHandle = 0;
    }
    if (mClock.mLayout != 0) {
        // `delete` emits its own null-check, so the single outer if gives the
        // retail two `beq`s (skip-all + skip-delete) around the vtable dtor.
        delete mClock.mLayout;
        mClock.mLayout = 0;
    }
    releaseArcResourceAccessor(mClock.mAccessor);
    mClock.mScratchHeap.deleteRegion();
    MiniMapTeardownMarkerPanes(&mMiniMap);
    spMiniMap2 = 0;
}

// ============================================================================
// MiniMapUpdateSubobject - per-frame minimap subobject update: while visible (states
// 2/5/7) recompute the player's floor-height band and the row's unlock flags,
// run the layout fade state machine on mState, then refresh the markers.
// ============================================================================
void MiniMapUpdateSubobject(CMiniMap* map) {
    if (map->mLayout0C == NULL) return;

    u8 state = map->mState;
    if (state == CMiniMap::MINIMAP_STATE_VISIBLE ||
        state == CMiniMap::MINIMAP_STATE_REFRESH_OUT ||
        state == CMiniMap::MINIMAP_STATE_WAIT_IMAGE) {
        // Player's height band = first BDAT floor-threshold row above player y.
        u8 band = 0;
        cf::CfObject* player = (cf::CfObject*)cf::CfGameManager::getPlayer(0);
        if (player == NULL) {
            band = 0;
        } else {
            ml::CVec3 ppos = *player->CfObject_getPosVector();
            u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
            f32 py = ppos.y;
            for (u8 i = 1; i <= count; i++) {
                s16 v = BdatGetS16Direct(spMiniMapBdat, "height", i);
                if ((f64)v > py) {
                    band = i;
                    break;
                }
            }
        }
        u8 curBand = map->mSub.mRow;
        if (band != curBand) {
            // Band changed -> re-run the fade-in to rebuild markers.
            map->mState = CMiniMap::MINIMAP_STATE_REFRESH_IN;
        } else {
            // Unlock-gated display flags for the current band; any change vs
            // the cached flag also kicks a fade-in.
            u16 unlockA = BdatGetU16Direct(spMiniMapBdat, "sflag",
                                         curBand);
            u16 unlockB = BdatGetU16Direct(spMiniMapBdat, "qflag1",
                                         curBand);
            u8 gateC = BdatGetU8Direct((const void*)spMiniMapBdat,
                                         "val1", curBand);
            u8 newFlag;
            if ((u16)unlockA != 0 && (u32)CtrlRemote_TouchBitByArg(0x20) >= (u16)unlockA) {
                if ((u16)unlockB == 0) {
                    newFlag = 1;
                } else if ((u32)CtrlRemote_TouchBitByArg((u16)unlockB + 0x220) >= gateC) {
                    newFlag = 2;
                } else {
                    newFlag = 1;
                }
            } else if ((u16)unlockB == 0) {
                newFlag = 0;
            } else if ((u32)CtrlRemote_TouchBitByArg((u16)unlockB + 0x220) >= gateC) {
                newFlag = 1;
            } else {
                newFlag = 0;
            }
            if (newFlag != map->mSub.mMode) {
                map->mState = CMiniMap::MINIMAP_STATE_REFRESH_IN;
            }
        }
    }

    switch (map->mState) {
    case CMiniMap::MINIMAP_STATE_FADE_IN:
        // Fade-in done -> switch to the loop animation.
        if (advanceAnimTransform(map->mAnimTrans0, 1.0f) != 0) {
            map->mState = CMiniMap::MINIMAP_STATE_VISIBLE;
            map->mTransDone = 1;
            map->mLayout0C->SetAnimationEnable(map->mAnimTrans0, false);
            map->mLayout0C->SetAnimationEnable(map->mAnimTrans1, true);
            map->mLayout0C->Animate(0);
        }
        break;
    case CMiniMap::MINIMAP_STATE_FADE_OUT:
        // Fade-out done -> idle.
        if (AnimRewindFrame(map->mAnimTrans0, 1.0f) != 0) {
            map->mState = CMiniMap::MINIMAP_STATE_IDLE;
            map->mTransDone = 1;
        }
        break;
    case CMiniMap::MINIMAP_STATE_REFRESH_IN:
        // Fade-in finished: bind the shared 'timg' picture onto 'panemapmark'.
        if (advanceAnimTransform(map->mAnimTrans1, 1.0f) != 0) {
            map->mState = CMiniMap::MINIMAP_STATE_LOAD_IMAGE;
            void* res =
                map->mAccessor->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0);
            if (res != NULL) {
                PaneSetTexPaletteByName(map->mLayout0C, "pic_map", (TPLPalette*)res);
            }
        }
        break;
    case CMiniMap::MINIMAP_STATE_REFRESH_OUT:
        if (AnimRewindFrame(map->mAnimTrans1, 1.0f) != 0) {
            map->mState = CMiniMap::MINIMAP_STATE_VISIBLE;
        }
        break;
    case CMiniMap::MINIMAP_STATE_LOAD_IMAGE:
        // Kick off the map-image load request for the current row.
        map->mState = CMiniMap::MINIMAP_STATE_WAIT_IMAGE;
        ((CMMMapImg*)&map->mSub)->MiniMapRequestMapImage();
        break;
    case CMiniMap::MINIMAP_STATE_WAIT_IMAGE:
        // Map image ready -> show it (uses the cached timg when present).
        if (map->mSub.mReady == 0) break;
        map->mState = CMiniMap::MINIMAP_STATE_REFRESH_OUT;
        {
            void* res = map->mSub.mData;
            if (res == NULL) {
                res = map->mAccessor->GetResource(0x74696D67,
                                                   "mf00_com00_dmy.tpl", 0);
                if (res == NULL) break;
            }
            PaneSetTexPaletteByName(map->mLayout0C, "pic_map", (TPLPalette*)res);
        }
        break;
    }

    MiniMapUpdateMapIcons((MiniMapSelf*)map);
    MiniMapUpdateMapView((MiniMapSelf*)map);
    map->mLayout0C->Animate(0);
}

// Move: per-frame minimap process update. Early-exit gate chain, then a
// four-state machine on mDisplayState (0 off / 1 fade-in / 2 active / 3 fade-out)
// that arms the clock+minimap animations, followed by the clock layout state
// machine (mClock.mState) that advances the clock hand to the game time.
// Snap the clock hand animation to the current play time.
static inline void SyncClockHand(CMMClock& clock) {
    u16 a = 0;
    u16 b = 0;
    CfT_GetPlayClock(&a, &b);
    f32 frame = sClockFrameStep * (f32)(a * 60 + b) + sClockFrameBase;
    f32 maxF = (f32)((u16)clock.mAnimTrans1->GetFrameSize());
    if (frame > maxF) frame -= maxF;
    clock.mAnimTrans1->SetFrame(frame);
}

void CMenuMiniMap2::Move() {
    // Gate chain: game is rendering, no menu overlay, no cutscene - two
    // short-circuit OR guards so MWCC emits the retail branch alternation
    // (first test bne-exit, second test beq-continue / b-exit).
    if (CTaskGame::getInstance()->isFlag01Set() ||
        (gmPauseFlags & 0x200000)) return;
    if (isMapSelectActive() || MapSelectSCIsCreated()) return;

    switch (mDisplayState) {
    case 0: {
        // Idle -> fade in: no menu overlay, clock and minimap loaded, and the
        // clock-show flag (mField38) plus minimap ready bit both set.
        if (gmGameFlags & 0xBFE40000) break;
        if (mClock.mReady == 0) break;
        if ((mMiniMap.mSub.mReady != 0 ? mMiniMap.mReady : 0) == 0) break;
        // Load the cached resource first (retail hoists lwz r5,0xc4 above the
        // store sequence); the fresh GetResource result merges into it.
        u8* res = mMiniMap.mSub.mData;
        mDisplayState = 1;
        mClock.mState = 1;
        mClock.mTransDone = 0;
        mMiniMap.mState = CMiniMap::MINIMAP_STATE_FADE_IN;
        mMiniMap.mTransDone = 0;
        if (res == 0) {
            u8* fetched = (u8*)mMiniMap.mAccessor->GetResource(0x74696D67,
                                                       "mf00_com00_dmy.tpl", 0);
            if (fetched == 0) break;
            res = fetched;
        }
        PaneSetTexPaletteByName(mMiniMap.mLayout0C, "pic_map", (TPLPalette*)res);
        break;
    }
    case 1:
        // Fade-in done once both sub-layouts report finished.
        if (mClock.mTransDone != 0 && mMiniMap.mTransDone != 0) {
            mDisplayState = 2;
        }
        break;
    case 2:
        // Active -> fade out: camera is in the map mode and event flag 0x1000
        // is cleared, so restart both animations.
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x10000000) != 0) {
            mDisplayState = 3;
            mClock.mState = 3;
            mClock.mTransDone = 0;
            if (mClock.mLayout != 0) {
                mClock.mLayout->SetAnimationEnable(mClock.mAnimTrans1, 0);
                mClock.mLayout->SetAnimationEnable(mClock.mAnimTrans0, 1);
                mClock.mLayout->Animate(0);
            }
            mMiniMap.mState = CMiniMap::MINIMAP_STATE_FADE_OUT;
            mMiniMap.mTransDone = 0;
            if (mMiniMap.mLayout0C != 0) {
                mMiniMap.mLayout0C->SetAnimationEnable(mMiniMap.mAnimTrans1, 0);
                mMiniMap.mLayout0C->SetAnimationEnable(mMiniMap.mAnimTrans0, 1);
                mMiniMap.mLayout0C->Animate(0);
            }
        }
        break;
    case 3:
        // Fade-out done -> back to idle.
        if (mClock.mReady != 0) {
            if ((mMiniMap.mSub.mReady != 0 ? mMiniMap.mReady : 0) != 0) {
                mDisplayState = 0;
            }
        }
        break;
    }

    // Clock layout animation state machine (only while the clock layout is
    // attached). State 1 fades in and snaps the hand to the game time,
    // state 2 keeps the hand tracking time, state 3 fades out. The advance
    // body is hand-duplicated (retail inlines it twice, each copy with its
    // own u16 a/b stack pair: case 1 at sp+8/0xa, case 2 at sp+0xc/0xe).
    if (mClock.mLayout != 0) {
        switch (mClock.mState) {
        case 1: {
            if (advanceAnimTransform(mClock.mAnimTrans0, 1.0f) != 0) {
                mClock.mState = 2;
                mClock.mTransDone = 1;
                mClock.mLayout->SetAnimationEnable(mClock.mAnimTrans0, 0);
                mClock.mLayout->SetAnimationEnable(mClock.mAnimTrans1, 1);
                mClock.mLayout->Animate(0);
                SyncClockHand(mClock);
            }
            break;
        }
        case 2:
            SyncClockHand(mClock);
            break;
        case 3:
            if (AnimRewindFrame(mClock.mAnimTrans0, 1.0f) != 0) {
                mClock.mState = 0;
                mClock.mTransDone = 1;
            }
            break;
        }
        mClock.mLayout->Animate(0);
    }

    MiniMapUpdateSubobject(&mMiniMap);
    if (gmGameFlags & 0xBFE40000) return;
    if (isVisionAnimating()) return;
    // Active state: Classic/Wiimote A dismisses the minimap.
    if (mDisplayState == 2) {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        int btn;
        // Pre-mangled form with an int arg: retail emits `li r3,-1` before the
        // call, which the cf::CfGameManager s16 inline wrapper would drop.
        if (cf::CfGameManager::isClassicController(-1) != 0) {
            btn = (pad->mPressedButtonFlags >> 10) & 1;
        } else {
            btn = (pad->mPressedButtonFlags >> 6) & 1;
        }
        if (btn) CUICfManager_queueWorldMapMenu();
    }
    RevealMinimapArea();
    if (mField55 != 0) mField54 = 1;
}

// cbRenderBefore: draw the clock layout and the minimap's sub-layout under a
// fresh DrawInfo when the game is in a renderable state.
void CMenuMiniMap2::cbRenderBefore(CScn*) {
    // Single OR so MWCC emits the short-circuit branches: A -> bne exit,
    // B -> beq continue / b exit (same shape as CSystemWindow::Move).
    if (CTaskGame::getInstance()->isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (!IsMenuState621F0()) return;
    if (!GetSysStateFlag10()) return;
    if (getUnk80664658()->mFlags & 0x100000) return;
    if (gmGameFlags & 0xAFA40000) return;
    if (isVisionAnimating()) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    if (mClock.mLayout != 0) {
        drawLayout(mClock.mLayout, &drawInfo, 0, 1);
    }
    if (mMiniMap.mLayout0C != 0 && mMiniMap.mFlag1B != 0) {
        drawLayout(mMiniMap.mLayout0C, &drawInfo, 0, 1);
    }
}

// Real constructor: base-class vptrs and member subobjects are constructed by
// MWCC; only the scene pointer and trailing flag byte are body assignments.
CMenuMiniMap2::CMenuMiniMap2(CScn* scn) : mScn(scn), mDisplayState(0) {}

// Singleton factory for the minimap process.
CMenuMiniMap2* CMenuMiniMap2::create(CProcess* parent, CScn* scene) {
    if (spMiniMap2 != 0) {
        return 0;
    }
    CMenuMiniMap2* obj = (CMenuMiniMap2*)mtl::MemManager::allocate(
        sizeof(CMenuMiniMap2), CWorkThreadSystem::getWorkMem());
    if (obj != 0) {
        new (obj) CMenuMiniMap2(scene);
    }
    spMiniMap2 = (u32)obj;
    ((CProcess*)obj)->Regist(parent, false);
    return (CMenuMiniMap2*)spMiniMap2;
}

extern u32 spMiniMap2;
s32 MiniMapHasGlobalData() {
    return spMiniMap2 != 0;
}

void MiniMapResetLayoutAnims(void) {
    // Fall-through `if (g != 0)` -- an early `return` on this s32 signature
    // keeps r3 live as the pending return and forces `li r4,3`.
    // First virtual call uses a block-local Layout*; later calls reload
    // from g so the pointer is not saved across bctrl (retail: r31 only).
    CMenuMiniMap2* g = (CMenuMiniMap2*)spMiniMap2;
    if (g != 0) {
        g->mDisplayState = 3;
        g->mClock.mState = 3;
        g->mClock.mTransDone = 0;
        nw4r::lyt::Layout* lay = g->mClock.mLayout;
        if (lay != 0) {
            lay->SetAnimationEnable(
                g->mClock.mAnimTrans1, false);
            g->mClock.mLayout
                ->SetAnimationEnable(
                    g->mClock.mAnimTrans0, true);
            g->mClock.mLayout->Animate(0);
        }
        g->mMiniMap.mState = CMiniMap::MINIMAP_STATE_FADE_OUT;
        g->mMiniMap.mTransDone = 0;
        nw4r::lyt::Layout* lay2 = g->mMiniMap.mLayout0C;
        if (lay2 != 0) {
            lay2->SetAnimationEnable(
                g->mMiniMap.mAnimTrans1, false);
            g->mMiniMap.mLayout0C
                ->SetAnimationEnable(
                    g->mMiniMap.mAnimTrans0, true);
            g->mMiniMap.mLayout0C->Animate(0);
        }
    }
}

// (The former MiniMapIf pad -- vt+2C/38 -- was retail's unmangled
// nw4r::lyt::Layout virtuals SetAnimationEnable/Animate: layout+0x2C = 0,
// anim enable at +0x20, animate at +0x38.)

void MiniMapSetActiveFlag()
{
    if (spMiniMap2 != 0)
    {
        ((CMenuMiniMap2*)spMiniMap2)->mField54 = 1;
    }
}

// --- hard-symbol stubs (scaffold_hard_symbols) ---
extern "C" void sinit_8011C418() {
    sClockFrameBase = 11.0f * (60.0f * sClockFrameStep);
}

// MiniMapInitTable3x5 - initialize the 3x5 minimap table object (retail unmangled
// name). Sets the scalar head/tail fields, resolves the BDAT table pointer via
// getFP, then zeroes the u16/u32/byte columns row by row (inner 5-wide loops
// fully unrolled by MWCC, outer 3-row loop kept as the counted loop).
static const char sLandmarkList[] = "landmarklist";

MiniMapTable* MiniMapInitTable3x5(MiniMapTable* table) {
    f32 zero = 0.0f;
    table->field_00 = 0;
    table->mLayout = 0;
    table->mScale = zero;
    table->mMarkerParentPane = 0;
    Bdat_GetTable_AA34();
    table->mBdatTable = (u32)getFP(sLandmarkList);
    // Inner 5-wide sweep: the two flat flag columns share one running byte
    // row offset, so MWCC recomputes their address as base+index with the
    // column delta in the displacement, while the u16/pane rows get pointer
    // induction vars (+0xA / +0x14 per row).
    u32 idx = 0;
    for (u32 i = 0; i < 3; i++) {
        for (u32 j = 0; j < 5; j++) {
            table->mMarkerIds[i][j] = 0;
            table->mMarkerPanes[i][j] = 0;
            table->field_2E[idx + j] = 0;
            table->mPaneAttached[idx + j] = 0;
        }
        idx += 5;
    }
    return table;
}
// ============================================================================
// MiniMapBuildMarkerPanes - build one marker picture pane per BDAT row whose 'map kind'
// column matches the current row index: resolve its texture, create/name the
// picture, reset its SRT to the zero constant, then record pane/id/position/
// flag into the marker tables (max 15 entries; hitting 16 ends the scan).
// ============================================================================
void MiniMapTable::BuildMarkerPanes(void* table, void* layout, f32 scale) {
    this->mLayout = (u32)layout;
    this->mBdatTable = (u32)table;
    this->mScale = scale;

    // Marker parent pane, looked up once through the layout's pane manager.
    this->mMarkerParentPane = ((nw4r::lyt::Layout*)layout)->GetRootPane()->FindPaneByName("txt_land", true);

    Bdat_GetTable_AA34();
    u16 count = Bdat_GetMaxRow_B1EC((void*)this->mBdatTable);
    // Loaded after the row count (retail keeps the constant off the fast path).
    f32 zero = 0.0f;
    u8 n = 0;
    for (u16 i = 1; i <= count; i++) {
        if ((int)gCurFldMapRow != (int)(u8)BdatGetU8Direct((const void*)this->mBdatTable,
                                   "mapID", i))
            continue;
        if ((u8)BdatGetU8Direct((const void*)this->mBdatTable,
                              "category", i) == 2)
            continue;

        char buf[0x20];
        sprintf(buf, "pic_land%d", (u32)i);
        void* texName = MakeIconTplName(0xe);
        nw4r::lyt::Pane* pane;
        ml::CVec3 pos;
        TPLPalette* tpl = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, (const char*)texName, 0));
        if (tpl == 0) {
            pane = 0;
        } else {
            pane = (nw4r::lyt::Pane*)CLibLayout::createPicture(tpl);
            pane->SetName(buf);
            pane->SetTranslate(nw4r::math::VEC3(zero, zero, zero));
            PaneSetVtxColorAll(pane, -1);            reinterpret_cast<nw4r::lyt::Pane*>(pane)->SetVisible(true);
        }
        if (pane == 0) continue;
        this->mMarkerPanes[0][n] = pane;
        this->mMarkerIds[0][n] = i;
        bdatGetPosXYZ(&pos, i);
        this->mMarkerPositions[0][n] = pos;
        this->mPaneAttached[n] = 0;
        if (n >= 15) return;
        n++;
    }
}
// MiniMapPlaceMarkers - per-frame marker placement: for each live MiniMapTable
// marker decide (by the player height band vs the marker band) whether the
// marker pane is attached to the layout root, then pin it to its grid cell.
// Retail keeps the player as (container-0x3E9C) so the CfObjectMove subobject
// at +0x3E9C is addressed with a constant displacement.
void MiniMapPlaceMarkers(void* self, u32 row) {
    MiniMapTable* table = (MiniMapTable*)self;
    if (table->mLayout == 0) return;

    cf::CfObjectActor* player =
        static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (player == 0) return;

    // Find the player's height band (first row whose threshold exceeds it).
    u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
    u8 best = 0;
    for (u8 i = 1; i <= count; i++) {
        s16 v = BdatGetS16Direct(spMiniMapBdat, "height", i);
        if ((f32)v > player->CfObject_getPosVector()->y) {
            best = i;
            break;
        }
    }

    f32 scale = 45.0f * table->mScale;
    for (u8 j = 0; j < 16; j++) {
        u16 markerId = table->mMarkerIds[0][j];
        if (markerId == 0) return;
        if (table->mMarkerPanes[0][j] == 0) continue;
        if (CtrlRemote_TouchBitByArg(markerId + 0x20c8) == 0) continue;

        // Marker in the player's band -> the pane is shown and positioned.
        bool found = false;
        for (u8 k = 1; k <= count; k++) {
            s16 v = BdatGetS16Direct(spMiniMapBdat, "height", k);
            if ((f32)v > table->mMarkerPositions[0][j].y) {
                if (best == k) found = true;
                break;
            }
        }

        // diff via operator-: VEC3Sub temp + set() copy, so MWCC allocates the
        // temp as a temporary (retail: temp@sp+8, out@sp+0x20).
        ml::CVec3 diff = *player->CfObject_getPosVector() -
                         table->mMarkerPositions[0][j];
        f32 lenSq = nw4r::math::VEC3LenSq(diff);
        if (lenSq > scale * scale || !found) {
            // Out of range: detach the marker pane from the root.
            if (table->mPaneAttached[j] != 0) {
                table->mMarkerParentPane->RemoveChild(table->mMarkerPanes[0][j]);
                table->mPaneAttached[j] = 0;
            }
        } else {
            // In range: attach the pane on first use, then place it.
            if (table->mPaneAttached[j] == 0) {
                table->mMarkerParentPane->PrependChild(table->mMarkerPanes[0][j]);
                table->mMarkerPanes[0][j]->SetVisible(true);
                table->mPaneAttached[j] = 1;
            }
            nw4r::lyt::Pane* pane = table->mMarkerPanes[0][j];
            s32 gx = -(s32)(diff.x / table->mScale);
            s32 gz = (s32)(diff.z / table->mScale);
            pane->SetTranslate(nw4r::math::VEC2((f32)gx, (f32)gz));
        }
    }
}
// ============================================================================
// MiniMapInitGimmickTables - initialize the gimmick-view tables (minimap+0x17C) from the
// BDAT gimmick table: stash table/layout/scale, resolve the marker parent pane
// via the layout's pane manager (+0x10), then fill the per-row enable/id/valid
// entries for rows 1..count and seed both name-lookup tables.
// ============================================================================
void CMiniMapGimmickData::InitGimmickTables(u32 table, void* layout, f32 scale) {
    this->mBdatTable = (const char*)table;
    this->mLayout = (u32)layout;
    this->mScale = scale;

    // Marker parent pane, looked up once through the layout's pane manager.
    this->mMarkerParentPane = (u32)((nw4r::lyt::Layout*)layout)->GetRootPane()->FindPaneByName("txt_qst3", true);

    this->mRowCount = (s32)Bdat_GetMaxRow_B1EC((void*)table);

    for (s32 i = 0; i < this->mRowCount; i++) {
        this->mRowTypes[i] = BdatGetU8Direct((const void*)this->mBdatTable,
                                            "type", i + 1);
        if (this->mRowTypes[i] != 0) {
            this->mMarkerIds[i] = BdatGetU16Direct((void*)this->mBdatTable,
                                                "marker", i + 1);
            u16 id = BdatGetU16Direct((void*)this->mBdatTable,
                                   "quest_no", i + 1);
            void* entry = gQuestBdatTables[SearchThresholdIdx(id)];
            u8 valid = (BdatGetU8Direct((const void*)entry, "qst_genre", id) != 0);
            this->mQuestValidFlags[i] = valid;
            if (!valid) {
                // Reassign id from the alternate column and retry the same
                // entry lookup (retail reuses the masked register).
                id = BdatGetU16Direct((void*)this->mBdatTable,
                                   "relate_no", i + 1);
                if (id != 0) {
                    this->mQuestValidFlags[i] =
                        (BdatGetU8Direct((const void*)entry, "qst_genre", id) != 0);
                }
            }
        }
    }

    for (s32 j = 0; j < this->mRowCount; j++) {
        u8 res = (u8)func_80138574(this->mBdatTable, j + 1);
        this->mEnableTableA[j] = res;
        this->mEnableTableB[j] = res;
    }
}
// ============================================================================
// MiniMapUpdateGimmickRows - update gimmick-view marker rows from the player's position.
// For each live row: diff = player pos - row pos. Rows with the update flag
// set are radius-clamped (Warning/FrSqrt idiom shared with the Move sections);
// rows without it just drop out of range (clear the entry's enable bit).
// Both paths then store integer-truncated grid coords into the pane record.
// ============================================================================
// MiniMapRequestMapImage - map-image loader request (retail symbol unmangled).
// Cancels any pending load and frees the previous buffer, selects the BDAT row
// whose floor height is above the player's y, resolves the unlock-gated
// resource variant, then requests the formatted image path into MEM2.
// ============================================================================
void CMMMapImg::MiniMapRequestMapImage() {
    closeFileHandle(&this->mFileHandle);
    if (this->mData != NULL) {
        mtl::MemManager::deallocate(this->mData);
        this->mData = NULL;
    }

    u8 best = 0;
    cf::CfObject* player = (cf::CfObject*)cf::CfGameManager::getPlayer(0);
    if (player == NULL) {
        best = 0;
    } else {
        ml::CVec3 ppos = *player->CfObject_getPosVector();
        u8 count = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
        f32 py = ppos.y;
        for (u8 i = 1; i <= count; i++) {
            s16 v = BdatGetS16Direct(spMiniMapBdat, "height", i);
            // Compare the s16 BDAT height directly as f64.
            if ((f64)v > py) {
                best = i;
                break;
            }
        }
    }
    this->mRow = best;
    if (best == 0) {
        this->mRow = 1;
    }

    u8 row = this->mRow;
    u16 va = BdatGetU16Direct(spMiniMapBdat, "sflag", row);
    u16 vb = BdatGetU16Direct(spMiniMapBdat, "qflag1", row);
    u8 vc = BdatGetU8Direct((const void*)spMiniMapBdat, "val1", row);

    // Unlock-gated resource variant: 2 needs both progress caps met,
    // 1 only the second, 0 neither.
    s32 mode;
    if ((u16)va != 0 && CtrlRemote_TouchBitByArg(0x20) >= (u16)va) {
        if ((u16)vb == 0 || CtrlRemote_TouchBitByArg((u16)vb + 0x220) < vc) {
            mode = 1;
        } else {
            mode = 2;
        }
    } else {
        if ((u16)vb != 0 && CtrlRemote_TouchBitByArg((u16)vb + 0x220) >= vc) {
            mode = 1;
        } else {
            mode = 0;
        }
    }

    const char* variant;
    switch (mode) {
    case 1:
        variant = "mapimg1";
        break;
    case 2:
        variant = "mapimg2";
        break;
    default:
        variant = "mapimg";
        break;
    }

    u16 nameId = BdatGetU16Direct(spMiniMapBdat, variant, this->mRow);
    ml::FixStr<128> path;
    path.format("menu/jp/tpl/%s", MakeTplNameSysFile((u16)nameId));

    this->mFileHandle = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), path.mString,
        reinterpret_cast<IWorkEvent*>(this), 0, 0);
    this->mReady = 0;
}

void MiniMapUpdateGimmickRows(CMiniMapGimmickData* self) {
    // The player is the CfObjectMove base of a CfObjectActor; retail
    // null-tests the downcast actor pointer before dereferencing.
    cf::CfObjectActor* player =
        static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (player == NULL) {
        return;
    }

    ml::CVec3* pposPtr = player->CfObject_getPosVector();

    // Retail computes the scale-derived constants between the position fetch
    // and the copy into locals.
    f32 gridStep = self->mScale * 45.0f;   // one grid cell (world units)

    f32 radius = self->mScale * 60.0f;     // clamp radius (flagged rows)

    ml::CVec3 ppos;
    ppos.x = pposPtr->x;
    ppos.y = pposPtr->y;
    ppos.z = pposPtr->z;

    for (u32 i = 0; i < self->mLiveRowCount; i++) {
        ml::CVec3 diff = ppos - self->mRowPositions[i];

        if (self->mUpdateFlags[i] != 0) {
            f32 mag = PSVECMag((const Vec*)&diff);
            if (mag > radius) {
                f32 len2 = nw4r::math::VEC3LenSq(diff);
                // Negated form compiles to the cror/beq branch shape.
                f32 len = nw4r::math::FSqrt(len2);
                f32 k = radius / len;
                diff.x *= k;
                diff.z *= k;
            }
        } else if (nw4r::math::VEC3LenSq(diff) > gridStep * gridStep) {
            // Row fell off the visible grid: hide its pane record and skip.
            self->field_0x594_entries[i]->SetVisible(false);
            continue;
        }

        nw4r::lyt::Pane* entry = self->field_0x594_entries[i];
        s32 gx = (s32)(diff.x / self->mScale);
        s32 gz = (s32)(diff.z / self->mScale);
        f32 fgx = (f32)gx;
        f32 fgz = (f32)gz;
        entry->SetTranslate(nw4r::math::VEC2(fgx, fgz));
    }
}
// MiniMapRebuildGimmickPanes - rebuild the gimmick-view marker panes each frame. For every
// enabled row (enable array selected by mEnableTableIndex) dispatch on its type byte:
// scan the matching object source (two global lists, the case-2 element array,
// a BDAT position probe, or the global gimmick table), find the first entry
// whose id and height band match the player's band, and record its position.
// For rows that produced a record, create/name a 'timg' picture pane (kind
// selects the resource name; 0 skips creation) and prepend it to the layout.
void MiniMapRebuildGimmickPanes(void* self) {
    CMiniMapGimmickData* view = (CMiniMapGimmickData*)self;
    if (view->mLayout == 0) return;

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == NULL) return;

    u32 collapsed = view->mEnableTableIndex;
    view->mFillCursor = 0;
    view->mEnableTableIndex = (collapsed == 0);
    view->mLiveRowCount = 0;

    // Clock pane lookup through the BDAT table object's pane manager
    // (vtable+0x3C); flag it visible up front.
    nw4r::lyt::Pane* tblMgr = *(nw4r::lyt::Pane**)((u8*)view->mLayout + 0x10);
    nw4r::lyt::Pane* clockPane = (nw4r::lyt::Pane*)tblMgr->FindPaneByName("txt_scene", true);
    if (clockPane != NULL) {
        reinterpret_cast<nw4r::lyt::Pane*>(clockPane)->SetVisible(true);
    }

    // Player height band: first row whose threshold exceeds the player's y.
    u8 rowCount = (u8)Bdat_GetMaxRow_B1EC(spMiniMapBdat);
    u32 band = 0;
    for (u32 k = 1; k <= rowCount; k++) {
        s16 v = BdatGetS16Direct(spMiniMapBdat, "height", k);
        ml::CVec3* pppos = player->CfObject_getPosVector();
        if ((f64)v > pppos->y) {
            band = k;
            break;
        }
    }

    char buf[0x20];
    for (s32 i = 0; i < view->mRowCount; i++) {
        u8* enArr = (view->mEnableTableIndex != 0) ? view->mEnableTableB : view->mEnableTableA;
        if (enArr[i] == 0) continue;
        if (view->mRowTypes[i] == 0) continue;

        s16 dispId = view->mMarkerIds[i];
        bool found = false;
        switch (view->mRowTypes[i]) {
        case 1: {
            // Global move-object list: match display id (+ valid check when
            // the row is flagged), then require the object to sit in the
            // player's height band.
            reslist<cf::CfObject*>* list = getReslistB68();
            for (_reslist_node<cf::CfObject*>* node = list->mStartNodePtr->mNext; node != list->mStartNodePtr;
                 node = node->mNext) {
                cf::CfObject* o = node->mItem;
                if (o->unk8C_3 != (u16)dispId) continue;
                if (view->mQuestValidFlags[i] != 0 || o->CfObject_checkSubReady() != 0) {
                    ml::CVec3* opos;
                    bool hit = false;
                    for (u32 k = 1; k <= rowCount; k++) {
                        s16 v = BdatGetS16Direct(spMiniMapBdat, "height", k);
                        opos = o->CfObject_getPosVector();
                        if ((f64)v > opos->y) {
                            if (band == k) hit = true;
                            break;
                        }
                    }
                    if (!hit) break;
                    u32 cnt = view->mLiveRowCount;
                    view->mRowPositions[cnt].x = opos->x;
                    view->mRowPositions[cnt].y = opos->y;
                    view->mRowPositions[cnt].z = opos->z;
                    sprintf(buf, "pic_obj%d", o->field_0x74);
                    found = true;
                    break;
                }
            }
            break;
        }
        case 2: {
            // Second list, filtered by flags bits 0x10000/0x20000.
            reslist<cf::CfObject*>* list = getReslistBC8();
            for (_reslist_node<cf::CfObject*>* node = list->mStartNodePtr->mNext; node != list->mStartNodePtr;
                 node = node->mNext) {
                cf::CfObject* o = node->mItem;
                u32 flg = o->unk64;
                if (!(flg & 0x20000) && !(flg & 0x10000)) continue;
                if (o->unk8C_3 != (u16)dispId) continue;
                if (view->mQuestValidFlags[i] != 0 || o->CfObject_checkSubReady() != 0) {
                    ml::CVec3* opos;
                    bool hit = false;
                    for (u32 k = 1; k <= rowCount; k++) {
                        s16 v = BdatGetS16Direct(spMiniMapBdat, "height", k);
                        opos = o->CfObject_getPosVector();
                        if ((f64)v > opos->y) {
                            if (band == k) hit = true;
                            break;
                        }
                    }
                    if (!hit) break;
                    u32 cnt = view->mLiveRowCount;
                    view->mRowPositions[cnt].x = opos->x;
                    view->mRowPositions[cnt].y = opos->y;
                    view->mRowPositions[cnt].z = opos->z;
                    sprintf(buf, "pic_point%d", o->field_0x74);
                    found = true;
                    break;
                }
            }
            break;
        }
        case 3: {
            // Fixed-stride element array (count word at base+0x9800).
            MiniMapCase2Elem* arr = (MiniMapCase2Elem*)CPartsChange_GetLandmarkTable();
            s32 count = ((MiniMapCase2Table*)arr)->mCount;
            for (MiniMapCase2Elem* el = arr; el < arr + count; el++) {
                if (el->m1C != (u16)dispId) continue;
                bool hit = false;
                for (u32 k = 1; k <= rowCount; k++) {
                    s16 v = BdatGetS16Direct(spMiniMapBdat, "height", k);
                    if ((f64)v > el->y) {
                        if (band == k) hit = true;
                        break;
                    }
                }
                if (!hit) break;
                u32 cnt = view->mLiveRowCount;
                view->mRowPositions[cnt].x = el->x;
                view->mRowPositions[cnt].y = el->y;
                view->mRowPositions[cnt].z = el->z;
                sprintf(buf, "pic_pop%d", el->m1C);
                found = true;
                break;
            }
            break;
        }
        case 4: {
            // BDAT position probe: band test against the probed y.
            bool hit = false;
            ml::CVec3 probe;
            for (u32 k = 1; k <= rowCount; k++) {
                s16 v = BdatGetS16Direct(spMiniMapBdat, "height", k);
                bdatGetPosXYZ(&probe, dispId);
                if ((f64)v > probe.y) {
                    if (band == k) hit = true;
                    break;
                }
            }
            if (!hit) break;
            ml::CVec3 pos;
            bdatGetPosXYZ(&pos, dispId);
            u32 cnt = view->mLiveRowCount;
            view->mRowPositions[cnt].x = pos.x;
            view->mRowPositions[cnt].y = pos.y;
            view->mRowPositions[cnt].z = pos.z;
            sprintf(buf, "pic_land%d", i + 1);
            found = true;
            break;
        }
        case 5: {
            // Per-row BDAT table: three coordinate columns compared against
            // the band threshold column.
            char* tbl = (char*)getFP("FLD_valpoplist");
            if (BdatGetU16Direct(tbl, "itm1ID", dispId) == 0) break;
            s32 cx = BdatGetS16Direct(tbl, "posX", dispId);
            s32 cy = BdatGetS16Direct(tbl, "posY", dispId);
            s32 cz = BdatGetS16Direct(tbl, "posZ", dispId);
            bool hit = false;
            for (u32 k = 1; k <= rowCount; k++) {
                s16 v = BdatGetS16Direct(spMiniMapBdat, "height", k);
                if (v > cy) {
                    if (band == k) hit = true;
                    break;
                }
            }
            if (!hit) break;
            u32 cnt = view->mLiveRowCount;
            // int -> float via the shared 0x4330 double-magic constant.
            view->mRowPositions[cnt].x = (f32)cx;
            view->mRowPositions[cnt].y = (f32)cy;
            view->mRowPositions[cnt].z = (f32)cz;
            sprintf(buf, "pic_val%d", dispId);
            found = true;
            break;
        }
        case 6: {
            // Global gimmick table position (skipped entirely for filtered ids).
            if (CheckState2CC8Active(dispId)) break;
            bool hit = false;
            for (u32 k = 1; k <= rowCount; k++) {
                s16 v = BdatGetS16Direct(spMiniMapBdat, "height", k);
                CGimmickVec3* p = GimFindPosByRow(getUnk80664658(), (u16)dispId);
                if ((f64)v > p->y) {
                    if (band == k) hit = true;
                    break;
                }
            }
            if (!hit) break;
            CGimmickVec3* p = GimFindPosByRow(getUnk80664658(), (u16)dispId);
            u32 cnt = view->mLiveRowCount;
            view->mRowPositions[cnt].x = p->x;
            view->mRowPositions[cnt].y = p->y;
            view->mRowPositions[cnt].z = p->z;
            sprintf(buf, "pic_gmk%d", dispId);
            found = true;
            break;
        }
        default:
            break;
        }
        if (!found) continue;

        // Create the marker picture: pane name from the layout table, kind
        // selects the resource-name lookup (0 = skip creation entirely).
        u16 nameId = BdatGetU16Direct((void*)view->mBdatTable, "quest_no", i + 1);
        u32 cnt = view->mLiveRowCount;
        u32 kind = 9;
        view->field_0x4C8[cnt] = 0;
        if ((u16)(u16)nameId == CtrlObjectParam_GetWorkField50()) {
            kind = 8;
            view->field_0x4C8[cnt] = 1;
        }

        view->mUpdateFlags[cnt] = view->mQuestValidFlags[i];
        if (view->mQuestValidFlags[i] == 0) {
            // Row inactive: hide the stale pane unless its resource is gone.
            u16 pid = BdatGetU16Direct((void*)view->mBdatTable, "relate_no", i + 1);
            if ((u16)pid != 0 && CtrlRemote_TouchBitByArg((u16)pid + 0x220) == 0) kind = 0xa;
        } else {
            if (clockPane == NULL) {
                kind = 5;
            } else {
                reinterpret_cast<nw4r::lyt::Pane*>(clockPane)->SetVisible(true);
            }
        }

        // Skip if a pane with this name already exists under the root.
        nw4r::lyt::Pane* root = (nw4r::lyt::Pane*)view->mMarkerParentPane;
        if (((nw4r::lyt::Pane*)root)->FindPaneByName(buf, true) != NULL) continue;

        nw4r::lyt::Pane* pane = NULL;
        f32 zero = 0.0f;
        if (kind != 0) {
            char* texName = (char*)MakeIconTplName(kind);
            TPLPalette* tpl = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, texName, 0));
            if (tpl == NULL) {
                kind = 0;
            } else {
                pane = (nw4r::lyt::Pane*)CLibLayout::createPicture(tpl);
                pane->SetName(buf);
                pane->SetTranslate(nw4r::math::VEC2(zero, zero));
                PaneSetVtxColorAll(pane, -1);
                reinterpret_cast<nw4r::lyt::Pane*>(pane)->SetVisible(true);
            }
        }
        if (pane == NULL) continue;
        root->PrependChild(pane);
        view->field_0x594_entries[cnt] = pane;
        view->mLiveRowCount = cnt + 1;
    }

    MiniMapUpdateGimmickRows(view);
}

// MiniMapResetGimmickTables - reset the minimap gimmick-view tables (retail unmangled
// name; the CMiniMapGimmickData subobject sits at minimap+0x17C).
void MiniMapResetGimmickTables(CMiniMapGimmickData* self) {
    f32 zero = 0.0f;
    self->mBdatTable = 0;
    u32 off = 0;
    self->mLayout = 0;
    self->mScale = zero;
    self->mRowCount = 0;
    self->mFillCursor = 0;
    self->mMarkerParentPane = 0;
    self->mEnableTableIndex = 0;
    self->mLiveRowCount = 0;
    // Byte-offset cursor; trip count stays 25.
    for (u32 k = 0; k < 25; k++, off += 8) {
        self->mEnableTableA[off + 0] = 0;
        self->mEnableTableB[off + 0] = 0;
        self->mEnableTableA[off + 1] = 0;
        self->mEnableTableB[off + 1] = 0;
        self->mEnableTableA[off + 2] = 0;
        self->mEnableTableB[off + 2] = 0;
        self->mEnableTableA[off + 3] = 0;
        self->mEnableTableB[off + 3] = 0;
        self->mEnableTableA[off + 4] = 0;
        self->mEnableTableB[off + 4] = 0;
        self->mEnableTableA[off + 5] = 0;
        self->mEnableTableB[off + 5] = 0;
        self->mEnableTableA[off + 6] = 0;
        self->mEnableTableB[off + 6] = 0;
        self->mEnableTableA[off + 7] = 0;
        self->mEnableTableB[off + 7] = 0;
    }
}

// MiniMapFillMarkerEntry - fill one marker-visibility table entry per call; returns 1
// when the row budget ran out (MiniMapUpdateMapIcons uses the result as a bool).
u32 CMiniMapGimmickData::FillMarkerEntry() {
    // Declaration order tuned for MWCC reverse-declaration reg allocation
    // (ret=r30, end=r29, i=r28).
    u32 ret = 0;
    s32 end;
    s32 count = this->mRowCount;
    s32 i = this->mFillCursor;
    if (i >= count) {
        ret = 1;
    } else {
        u8* tab = ((this->mEnableTableIndex != 0) ? this->mEnableTableA
                                            : this->mEnableTableB);
        end = i + count;
        while (i < end) {
            *(tab + i) = (u8)func_80138574(this->mBdatTable, i + 1);
            this->mFillCursor += 1;
            if (this->mFillCursor >= this->mRowCount) {
                ret = 1;
                break;
            }
            i++;
        }
    }
    MiniMapUpdateGimmickRows(this);
    return ret;
}
