#include "nw4r_g3d.mch"

#define CTTASK_INLINE_DTOR // retail emits ~CTTask<CArrow3D> weakly after its first use

// CMenuSymbolMark: the quest / landmark marks drawn over the field, and CArrow3D, the arrow model that
// points at the current touch-mark target.

#include "kyoshin/menu/CMenuSymbolMark.hpp"

#include "monolib/core/CViewRoot.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/lib/CLibStaticData.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/util.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/ObjListAccess.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_801862C0.hpp" // Bdat_GetTable_AA34 / Bdat_GetMaxRow_B1EC
#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CPartsChange.hpp" // landmark table (CPartsChangeMan)
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"

#include <nw4r/lyt/lyt_arcResourceAccessor.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_pane.h>
#include <nw4r/math.h>
#include <nw4r/ut/ut_PackedFont.h>
#include <revolution/GX.h>
#include <string.h>

// Per-map marker BDAT table names, indexed by map id - 1; maps without a
// marker table are NULL.

const char* sSymbolMarkMarkerNames[36] = {
    "markerlist0000", "markerlist0101", "markerlist0201", "markerlist0301",
    "markerlist0401", "markerlist0402", "markerlist0501", "markerlist0601",
    "markerlist0701", "markerlist0801", "markerlist0901", "markerlist1001",
    "markerlist1101", "markerlist1201", "markerlist1202", "markerlist1301",
    "markerlist1401", "markerlist1501", "markerlist1601", "markerlist1601",
    "markerlist1701", "markerlist1801", "markerlist1901", "markerlist2001",
    "markerlist2101", "markerlist2201", "markerlist2301", "markerlist2401",
};

// Arrow offset in front of the camera: wide-screen view, then 4:3 view.
const float sArrowViewPos[2][3] = { { -0.2f, 1.81f, -260.26f }, { -0.18f, 1.76f, -338.3f } };
// Arrow light colour, then material colour.
float sArrowLightColors[2][3] = { { 1.0f, 1.0f, 1.0f }, { 0.9f, 0.7f, 0.9f } };

// Header of the arrow model: offsets are measured from the start of the file.
struct ArrowModelHeader {
    u32 posOffset;     // 0x00 GX_VA_POS array (stride 0xC)
    u32 nrmOffset;     // 0x04 GX_VA_NRM array (stride 0xC)
    u32 clrOffset;     // 0x08 GX_VA_CLR0 array (stride 4)
    u32 texOffset;     // 0x0C GX_VA_TEX0 array (stride 8), 0 = untextured
    u32 meshOffset;    // 0x10 ArrowMesh[meshCount]
    u32 meshCount;     // 0x14
    u32 resFileOffset; // 0x18 brres with the textures, 32-byte aligned, 0 = none
};

struct ArrowMesh {
    u32 dlOffset; // 0x00 display list
    u32 dlSize;   // 0x04
    u16 texIndex; // 0x08
    u16 pltIndex; // 0x0A
    u32 flags;    // 0x0C bit 0: translucent (no Z write)
};

// Name plate of the arrow. Evidence for the class: the retail extab of
// ~CArrow3D destroys a member at +0x70 with the empty deleting dtor that
// opens this TU; isNew takes &arrow->+0x70 in r3 and never reads it. The
// layout strings lead the TU's string pool although CArrow3D's (inline)
// functions come last, so the functions using them were defined here.
class CSymbolMarkLayout {
public:
    CSymbolMarkLayout() : mLayout(nullptr) {}
    ~CSymbolMarkLayout();

    void init();
    void term();
    void setDistance(int distance);
    void showDistance(bool visible);
    int isNew();
    void updateQuestIcon();
    void draw();

    void setVisible(const char* name, bool visible) {
        mLayout->GetRootPane()->FindPaneByName(name, true)->SetVisible(visible);
    }

    nw4r::lyt::Layout* mLayout; // 0x0
    bool mDistanceVisible;      // 0x4
};

// Generic bodies of the task callbacks. Retail emits CTTask<CArrow3D>'s copies
// weakly at the end of this TU, so they are implicit instances.
template <typename TDerived>
void CTTask<TDerived>::Move() {
    if (mMoveFunc) {
        (static_cast<TDerived*>(this)->*mMoveFunc)();
    }
}

template <typename TDerived>
void CTTask<TDerived>::Draw() {
    if (mDrawFunc) {
        (static_cast<TDerived*>(this)->*mDrawFunc)();
    }
}

class CArrow3D : public CTTask<CArrow3D>, public IScnRender {
public:
    CArrow3D() {}

    virtual void Init() {
        gmScene->addRenderCB(this, 9, 0);
        StaticDataHandle handle;
        handle.data = nullptr;
        CLibStaticData::getStaticFileData("ARROW", &handle, nullptr);
        mData = static_cast<u8*>(handle.data);
        mHeader = static_cast<ArrowModelHeader*>(handle.data);
        mPos.set(0.0f, 0.0f, 0.0f);
        mHasTarget = false;
        if (mHeader->resFileOffset != 0) {
            mResFile = nw4r::g3d::ResFile(mData + mHeader->resFileOffset);
        }
        mMarkLayout.init();
    }

    virtual void Term() {
        CDeviceVI::waitForDrawDone();
        mMarkLayout.term();
        gmScene->removeRenderCB(this);
    }

    virtual void Move() {}

    // Draws the arrow in front of the camera, turned from the player towards mPos, then the name plate.
    virtual void cbRenderBefore(CScn* scene) {
        if (CTaskGame::getInstance()->isFlag01Set() || (gmPauseFlags & 0x200000)) {
            return;
        }
        bool hidden = gmGameFlags & 0x400000;
        if (hidden) {
            return;
        }
        if (CtrlRemote_TouchBitByArg(0x20) <= 4) {
            return;
        }
        if (IsMenuState621F0() == 0) {
            return;
        }
        if (GetSysStateFlag25() == 0) {
            return;
        }
        if (gmGameFlags & 0xAFA40200) {
            return;
        }
        if (getUnk80664658()->mFlags & 0x100000) {
            return;
        }
        if (cf::CBattleManager::getInstance()->mActorList1.size() != 0) {
            return;
        }
        bool allDead = true;
        for (int i = 0; i < 3; i++) {
            cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
            if (actor != nullptr && actor->CActorParam_getHp() > 0.0f) {
                allDead = false;
                break;
            }
        }
        if (allDead) {
            return;
        }
        if (mHasTarget) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
            if (player == nullptr) {
                return;
            }
            CScnItemCamera* camera = scene->findCamera(-1);
            ml::CVec3 dir = *player->CfObject_getPosVector() - mPos;
            float pitch = ml::math::atan2Rad(dir.y, ml::math::sqrt(dir.x * dir.x + dir.z * dir.z));
            float yaw = -ml::math::atan2Rad(dir.x, -dir.z);
 yaw -= ml::pi + camera->mTransform.mPrevRot.y;
            if (yaw >= ml::pi) {
                yaw -= ml::tau;
            }
            if (yaw <= -ml::pi) {
                yaw += ml::tau;
            }
            dir.y = 0.0f;
            dir.normalizeSub();
            ml::CVec3 front(0.0f, 0.0f, 1.0f);
            nw4r::math::VEC3TransformNormal(front, camera->mTransform.mLocalMat, front);
            front.y = 0.0f;
            front.normalizeSub();
            float dot = nw4r::math::VEC3Dot(dir, front);
            if (dot < 0.0f) {
                pitch = -pitch;
            }
            pitch += camera->mTransform.mPrevRot.x;
            pitch *= dot;
            float roll = ml::math::degToRad(30.0f) * ml::math::sin(ml::math::acos(dot));
            if (yaw < 0.0f) {
                roll *= -1.0f;
            }

            CDeviceGX::getCacheInstance()->resetGXStateA();
            Mtx44 proj;
            CDeviceGX::getCacheInstance()->makePerspProj(proj, 1.0f, 0.1f, 1000.0f);
            GXSetProjection(proj, GX_PERSPECTIVE);
            const float* viewPos = CDeviceSC::isWideAspectRatio() ? sArrowViewPos[0] : sArrowViewPos[1];
            ml::CMat34 mtx;
            mtx.setRotZ(roll);
            mtx.addRotX(-pitch);
            mtx.addRotY(yaw);
            mtx.addTranslation(viewPos[0], viewPos[1], viewPos[2]);
            GXSetCurrentMtx(GX_PNMTX0);
            GXLoadPosMtxImm(mtx.mtx, GX_PNMTX0);
            GXLoadNrmMtxImm(ml::CMat34::identity.mtx, GX_PNMTX0);

            GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
            GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
            GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGB, GX_RGBA8, 0);
            GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
            GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_LEQUAL, 255);
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
            GXSetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);
            GXSetCullMode(GX_CULL_FRONT);
            GXSetNumTexGens(1);
            GXSetNumTevStages(1);
            GXSetNumChans(1);
            GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0, GX_DF_CLAMP, GX_AF_NONE);

            GXLightObj light;
            GXInitLightColor(&light, ml::CCol4(sArrowLightColors[0][0], sArrowLightColors[0][1],
                                               sArrowLightColors[0][2], 1.0f));
            GXInitLightPos(&light, 0.0f, 0.0f, -400.0f);
            GXLoadLightObjImm(&light, GX_LIGHT0);

            GXSetArray(GX_VA_POS, mData + mHeader->posOffset, 12);
            GXSetArray(GX_VA_NRM, mData + mHeader->nrmOffset, 12);
            GXSetArray(GX_VA_CLR0, mData + mHeader->clrOffset, 4);
            if (mHeader->texOffset != 0) {
                GXSetArray(GX_VA_TEX0, mData + mHeader->texOffset, 8);
                GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
                GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
                GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
                GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
            } else {
                GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
                GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
            }
            GXSetNumTevStages(1);
            GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXClearVtxDesc();
            GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
            GXSetVtxDesc(GX_VA_NRM, GX_INDEX16);
            GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
            if (mHeader->texOffset != 0) {
                GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
            }
            GXColor color = { 0, 0, 0, 255 };
            color.r = 255.0f * sArrowLightColors[1][0];
            color.g = 255.0f * sArrowLightColors[1][1];
            color.b = 255.0f * sArrowLightColors[1][2];
            GXSetChanMatColor(GX_COLOR0A0, color);
            GXSetChanAmbColor(GX_COLOR0A0, color);

            // Depth first, then colour.
            GXSetColorUpdate(GX_FALSE);
            const ArrowMesh* meshes = reinterpret_cast<const ArrowMesh*>(mData + mHeader->meshOffset);
            for (u32 i = 0; i < mHeader->meshCount; i++) {
                const ArrowMesh& mesh = meshes[i];
                loadTexture(&mesh);
                GXCallDisplayList(mData + mesh.dlOffset, mesh.dlSize);
            }
            GXSetColorUpdate(GX_TRUE);
            for (u32 i = 0; i < mHeader->meshCount; i++) {
                const ArrowMesh& mesh = meshes[i];
                if (mesh.flags & 1) {
                    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
                } else {
                    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
                }
                loadTexture(&mesh);
                GXCallDisplayList(mData + mesh.dlOffset, mesh.dlSize);
            }
        }
        CDeviceGX::getCacheInstance()->resetGXStateA();
        CViewRoot::updateViewRoot();
        mMarkLayout.draw();
    }

    virtual ~CArrow3D() {}

    void setDistance(int distance) { mMarkLayout.setDistance(distance); }

    void clearTarget() {
        mHasTarget = false;
        mMarkLayout.showDistance(mHasTarget);
    }

    void setTarget(const ml::CVec3* pos) {
        mHasTarget = true;
        if (pos != nullptr) {
            mPos = *pos;
        }
        mHasTarget = !mMarkLayout.isNew();
        mMarkLayout.showDistance(mHasTarget);
    }

    void updateQuestIcon() { mMarkLayout.updateQuestIcon(); }

private:
    // Loads the mesh's texture (and palette) into GX_TEXMAP0.
    void loadTexture(const ArrowMesh* mesh) {
        GXTexObj texObj;
        nw4r::g3d::ResTex tex = mResFile.GetResTex(static_cast<int>(mesh->texIndex));
        float minLod, maxLod;
        GXBool mipMap;
        if (tex.IsCIFmt()) {
            nw4r::g3d::ResPltt pltt = tex.GetParent().GetResPltt(static_cast<int>(mesh->pltIndex));
            void* image;
            u16 width, height;
            GXCITexFmt format;
            tex.GetTexObjCIParam(&image, &width, &height, &format, &minLod, &maxLod, &mipMap);
            u32 tlut = GX_TLUT0;
            if (format == GX_TF_C14X2) {
                tlut = GX_BIGTLUT0;
            }
            GXTlutObj tlutObj;
            GXInitTlutObj(&tlutObj, pltt.GetPlttData(), pltt.GetFmt(), pltt.GetNumEntries());
            GXLoadTlut(&tlutObj, tlut);
            GXInitTexObjCI(&texObj, image, width, height, static_cast<GXTexFmt>(format), GX_CLAMP, GX_CLAMP, mipMap, tlut);
        } else {
            void* image;
            u16 width, height;
            GXTexFmt format;
            tex.GetTexObjParam(&image, &width, &height, &format, &minLod, &maxLod, &mipMap);
            GXInitTexObj(&texObj, image, width, height, format, GX_CLAMP, GX_CLAMP, mipMap);
        }
        if (mipMap) {
            GXInitTexObjLOD(&texObj, GX_LIN_MIP_LIN, GX_LINEAR, minLod, maxLod, -0.5f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        } else {
            GXInitTexObjLOD(&texObj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        }
        GXLoadTexObj(&texObj, GX_TEXMAP0);
    }

    // 0x54: IScnRender
    u8* mData;                     // 0x58
    ArrowModelHeader* mHeader;     // 0x5C
    ml::CVec3 mPos;                // 0x60 the point the arrow shows
    bool mHasTarget;               // 0x6C
    CSymbolMarkLayout mMarkLayout; // 0x70
    nw4r::g3d::ResFile mResFile;   // 0x78 textures of the arrow model
};

// Empty out of line; auto-inlined into ~CArrow3D, which still names it in its
// exception table for the +0x70 member.
CSymbolMarkLayout::~CSymbolMarkLayout() {}

void CSymbolMarkLayout::init() {
    buildLayout(&mLayout, CUICfManager_getArcResourceAccessor(), "mf70_cf10_dst.brlyt");
    ApplyFontToTxtPanes(mLayout->GetRootPane(), CUICfManager_getPackedFont9C());
    LayoutSetTextBoxFmtValue(mLayout, "txt_km", "", 0);
    setVisible("txt_km", false);
    setVisible("pic_other", false);
    setVisible("pic_qest", false);
}

void CSymbolMarkLayout::term() {
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
}

// The distance is not shown on map 26.
void CSymbolMarkLayout::setDistance(int distance) {
    if (mLayout == nullptr) {
        return;
    }
    if (static_cast<int>(gCurFldMapRow) == 26) {
        LayoutSetTextBoxFmtValue(mLayout, "txt_km", "", 0);
    } else {
        setLayoutTextBoxNumber(mLayout, "txt_km", distance);
    }
}

// Either the distance or the "other" picture is shown.
void CSymbolMarkLayout::showDistance(bool visible) {
    mDistanceVisible = visible;
    setVisible("txt_km", visible);
    setVisible("pic_other", !visible);
}

void CSymbolMarkLayout::updateQuestIcon() {
    setVisible("pic_qest", false);
    if (!mLayout->GetRootPane()->FindPaneByName("txt_km", true)->IsVisible() && isNew()) {
        setVisible("pic_qest", true);
        setVisible("pic_other", false);
    }
}

void CSymbolMarkLayout::draw() {
    if (mLayout != nullptr) {
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);
        drawLayout(mLayout, &drawInfo, 0, 1);
    }
}

// Is one of this game's quests open in genre 1?
int CSymbolMarkLayout::isNew() {
    for (u32 rank = 1; rank < 27; rank++) {
        u16 start = GetU16PairEntry((u16)rank);
        if (start == 0) {
            continue;
        }
        u16 end = GetU16PairEntry((u16)(rank + 1));
        for (u16 id = start; id < end; id++) {
            u32 kind = (u8)CtrlRemote_TouchBitByArg(id + 0x220);
            if ((kind != 0 && kind != 0xc8 && kind != 0xfe && kind != 0xff) != 0 &&
                BdatGetU8Direct(gQuestBdatTables[SearchThresholdIdx(id)], "qst_genre", id) == 1) {
                return 1;
            }
        }
    }
    return 0;
}

void SymbolMarkEntry::clear() {
    nameId = 0;
    visible = false;
    trackObject = false;
    pos = ml::CVec3();
    posSample = nullptr;
    nw4r::lyt::Pane* pane = layout->GetRootPane()->FindPaneByName("txt_km", true);
    if (pane != nullptr) {
        pane->SetVisible(false);
    }
}

CMenuSymbolMark* CMenuSymbolMark::sInstance;

CMenuSymbolMark::CMenuSymbolMark(CScn* scn) : mScn(scn) {
    mInitialized = false;
    mEntryCount = 0;
    mTimer = 0.0f;
    mMarkerFP = nullptr;
    mScMarkerFP = nullptr;
    mIconFP = nullptr;
    mQuestFP = nullptr;
    mMarkerMaxRow = 0;
    mQuestFirstRow = 0;
    mQuestEndRow = 0;
    mMarkerRowCount = 0;
    mMarkerTimer = 0.0f;
    mIdsACount = 0;
    mIdsATimer = 10.0f;
    mIdsBCount = 0;
    mIdsBTimer = 20.0f;
    mRenderItem = nullptr;
    for (u8 i = 0; i < 16; i++) {
        mEntries[i] = SymbolMarkEntry();
    }

    u32 mapIndex = gCurFldMapRow - 1;
    if (sSymbolMarkMarkerNames[mapIndex] != nullptr) {
        Bdat_GetTable_AA34();
        mMarkerFP = getFP(sSymbolMarkMarkerNames[mapIndex]);
        Bdat_GetTable_AA34();
        mScMarkerFP = getFP("scmarkerlist");
        Bdat_GetTable_AA34();
        mIconFP = getFP("SYS_iconlist");
        mMarkerMaxRow = Bdat_GetMaxRow_B1EC(mMarkerFP);
        mQuestFirstRow = GetU16PairEntry((u16)(mapIndex + 1));
        mQuestFP = gQuestBdatTables[mapIndex];
        u32 questCount = Bdat_GetMaxRow_B1EC(mQuestFP);
        mQuestEndRow = questCount + mQuestFirstRow;
    }
    memset(mMarkerRows, 0, sizeof(mMarkerRows));
    for (u32 i = 0; i < 0x80; i++) {
        mArray4A0[i] = 0;
        mArray6A8[i] = 0;
    }
}

CMenuSymbolMark::~CMenuSymbolMark() {}

// Builds the mark layouts and the arrow, and registers the render callback.
void CMenuSymbolMark::Init() {
    if (mMarkerFP == nullptr) {
        return;
    }
    mUnkClass.createRegion((int)mtl::MemManager::getHandleMEM2(), 0x5400, "CMenuSymbolMark", 0);
    Class_8045F858 regionGuard(&mUnkClass);
    for (u8 i = 0; i < 16; i++) {
        SymbolMarkEntry& entry = mEntries[i];
        buildLayout(&entry.layout, CUICfManager_getArcResourceAccessor(), "mf70_cf10_tagicon.brlyt");
        entry.layout->Animate();
        ApplyFontToTxtPanes(entry.layout->GetRootPane(), getPackedFont());
    }
    mInitialized = true;
    mScn->addRenderCB(this, 7, 0);
    mUnkClass.validateHeap();
    mRenderItem = new (CWorkThreadSystem::getWorkMem()) CArrow3D;
    mRenderItem->Regist(static_cast<CProcess*>(GetParent()), false);
}

void CMenuSymbolMark::Term() {
    CDeviceVI::waitForDrawDone();
    if (mRenderItem != nullptr) {
        mRenderItem->SetRemove();
        mRenderItem = nullptr;
    }
    mScn->removeRenderCB(this);
    for (u8 i = 0; i < 16; i++) {
        SymbolMarkEntry& entry = mEntries[i];
        if (entry.layout != nullptr) {
            delete entry.layout;
            entry.layout = nullptr;
        }
    }
    mUnkClass.deleteRegion();
    sInstance = nullptr;
}

// Is the point inside the camera's view cone?
inline int CMenuSymbolMark::isInView(const ml::CVec3& pos) const {
    CScnItemCamera* camera = mScn->findCamera(-1);
    ml::CVec3 eye = camera->mTransform.mPrevPos;
    ml::CVec3 target = camera->mTarget;
    return CheckViewAngle60(eye, target, pos);
}

inline void CMenuSymbolMark::storeNear(u32 id, const ml::CVec3& pos, ml::CMat34* posSample, bool trackObject) {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == nullptr) {
        return;
    }
    if ((*player->CfObject_getPosVector() - pos).lenSq() < 900.0f) {
        SymMark_Store(id, pos, posSample, trackObject, false);
    }
}

// Retail vtable-4 slot 0x228 (no args, int result; retail cmpwi 3): the
// occupant is cf::CfObjectActor's CfObjectActor_UnkVirtualFunc2 (Ene table
// lbl_eu_80528A18: loadResourceById@0x220, __dt__@0x224, UVF2@0x228; the
// Ene impl returns int). A decl on CfObjectMove would append/shift the
// Actor/Ene tables, and an Actor* spelling needs a -0x3E9C this-adjustment
// retail does not have, so the slot is carried here on a
// single-inheritance CfObjectMove child: zero this-adjustment from
// CfObject* and the exact retail slot. Never constructed as most-derived,
// so no vtable is emitted; only the call-site dispatch matters.
class CMenuMarkModeProbe : public cf::CfObjectMove {
public:
    // 0x224 placeholder: retail holds the deleting-dtor here (Ene table:
    // loadResourceById@0x220, __dt__@0x224, UVF2@0x228). MWCC assigns a
    // Move child's first new virtual to 0x224, so this reserve slot keeps
    // the real query below on the retail 0x228 word. Never called.
    virtual void reserved224();
    virtual int getMarkMode();
};


// Points of the map-icon kind.
inline void CMenuSymbolMark::addMapIconMarks() {
    for (u32 i = 0; i < mIdsBCount; i++) {
        cf::CfObject* object = findObjectById(mArray6A8[i]);
        if (object == nullptr || object->CfObject_checkSubReady() == 0) {
            continue;
        }
        u32 id = object->field_0x74;
        if (static_cast<cf::CfObjectPoint*>(object)->getKind() == cf::CfObjectPoint::CF_OBJECT_POINT_KIND_MAP_ICON && isNewMark(id)) {
            mEntries[mEntryCount].nameId = id;
            storeNear(0xF, *object->CfObject_getPosVector(), object->CfObject_getPosSample(100), false);
        }
    }
}

// Characters whose mark mode is 3.
inline void CMenuSymbolMark::addShopMarks() {
    for (u32 i = 0; i < mIdsACount; i++) {
        cf::CfObject* object = findObjectById(mArray4A0[i]);
        if (object == nullptr || object->CfObject_checkSubReady() == 0) {
            continue;
        }
        if (static_cast<CMenuMarkModeProbe*>(object)->getMarkMode() == 3 && isNewMark(object->field_0x74)) {
            mEntries[mEntryCount].nameId = object->field_0x74;
            storeNear(0xC, *object->CfObject_getPosVector(), object->CfObject_getPosSample(100), true);
        }
    }
}

// Points of the target kind.
inline void CMenuSymbolMark::addTargetMarks() {
    for (u32 i = 0; i < mIdsBCount; i++) {
        cf::CfObject* object = findObjectById(mArray6A8[i]);
        if (object == nullptr || object->CfObject_checkSubReady() == 0) {
            continue;
        }
        if (static_cast<int>(static_cast<cf::CfObjectColl*>(object)->mFlag91) == cf::CfObjectPoint::CF_OBJECT_POINT_KIND_TARGET && isNewMark(object->field_0x74)) {
            mEntries[mEntryCount].nameId = object->field_0x74;
            storeNear(0x10, *object->CfObject_getPosVector(), object->CfObject_getPosSample(100), false);
        }
    }
}

// While an event or menu hides the marks they are only cleared once; otherwise the three id lists are
// refreshed and the marks are collected again every 30 frames.
void CMenuSymbolMark::Move() {
    if ((gmPauseFlags & 0x200000) != 0) {
        return;
    }
    if (mMarkerFP == nullptr) {
        return;
    }
    if (IsMenuState621F0() == 0) {
        return;
    }
    if (gmGameFlags & 0xAFA40000) {
        if (mTimer <= 30.0f) {
            mTimer = 60.0f;
            clearEntries();
            mMarkerTimer = 0.0f;
            mIdsACount = 0;
            mIdsATimer = 10.0f;
            mIdsBCount = 0;
            mIdsBTimer = 20.0f;
        }
        return;
    }
    SymMark_RebuildEntryBuf();
    SymMark_RebuildIdsA();
    SymMark_RebuildIdsB();
    mTimer += 1.0f;
    if (mTimer >= 30.0f) {
        mTimer = 0.0f;
        clearEntries();
        SymMark_AddTouchMark();
        bool mapIconsOff = CtrlRemote_TouchBitByArg(0x3354) == 0;
        if (!mapIconsOff) {
            addMapIconMarks();
        }
        SymMark_SyncBufMarks();
        SymMark_AddRangeMarks();
        addShopMarks();
        addTargetMarks();
        SymMark_AddKindMarks();
    }
    SymMark_Refresh();
}

void CMenuSymbolMark::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isFlag01Set() || (gmPauseFlags & 0x200000)) return;
    if (mMarkerFP == nullptr) return;
    if (IsMenuState621F0() == 0) return;
    if (getUnk80664658()->mFlags & 0x100000) return;
    if (gmGameFlags & 0xAFA40000) return;
    if (mEntryCount == 0) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    for (u32 i = 0; i < 16; i++) {
        if ((u8)i >= mEntryCount) {
            break;
        }
        SymbolMarkEntry& entry = mEntries[(u8)i];
        if (entry.visible) {
            drawLayout(entry.layout, &drawInfo, entry.scaleByDistance, 1);
        }
    }
}

CMenuSymbolMark* CMenuSymbolMark::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CMenuSymbolMark* menu = new (CWorkThreadSystem::getWorkMem()) CMenuSymbolMark(scene);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

// Adds a mark. Kind 7 is the touch-mark target: with a player it only updates the distance texts of the
// next entry and of the arrow.
void CMenuSymbolMark::SymMark_Store(u32 id, const ml::CVec3& pos, ml::CMat34* posSample, bool trackObject, bool raised) {
    if (mEntryCount >= 16) {
        return;
    }
    SymbolMarkEntry* entry = &mEntries[mEntryCount];
    if (id == 7) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        if (player != nullptr) {
            ml::CVec3 diff = pos - *player->CfObject_getPosVector();
            int distance = PSVECMag(diff);
            setLayoutTextBoxNumber(entry->layout, "txt_km", distance);
            mRenderItem->setDistance(distance);
            return;
        }
    }
    if (id == 5 || id == 9 || id == 0xA || id == 0xC || id == 0xF || id == 0x10 || (id >= 0x15 && id <= 0x18)) {
        entry->scaleByDistance = true;
    }
    SymMark_Place(entry, pos, posSample, raised);
    const char* fileName = BdatGetPtrDirect(mIconFP, "filename_1", id);
    ml::FixStr<32> name;
    name.format("%s.tpl", fileName);
    TPLPalette* palette = static_cast<TPLPalette*>(
        CUICfManager_getArcResourceAccessor()->GetResource('timg', name.c_str(), nullptr));
    if (palette != nullptr) {
        PaneSetTexPaletteByName(entry->layout, "pic_icon", palette);
    }
    entry->kindId = id;
    entry->visible = true;
    entry->trackObject = trackObject;
    entry->pos = pos;
    entry->posSample = posSample;
    mEntryCount++;
}

// Projects the mark's anchor and either places the layout in the world, scaled by its distance, or slides it
// along the screen. Without a pose sample the anchor is lifted above worldIn.
void CMenuSymbolMark::SymMark_Place(SymbolMarkEntry* entry, const ml::CVec3& worldIn, ml::CMat34* posSrc, bool raised) {
    ml::CVec3 world = posSrc != nullptr ? posSrc->getTranslation() : worldIn;
    CScnItemCamera* camera = mScn->findCamera(-1);
    if (posSrc == nullptr) {
        world.y += raised ? 1.3f : 1.0f;
    }
    ml::CVec3 screen;
    CamMan_ProjectToScreen(&screen, camera, world);
    if (screen.x <= 0.0f || screen.y <= 0.0f) {
        entry->layout->GetRootPane()->SetVisible(false);
    } else {
        entry->layout->GetRootPane()->SetVisible(true);
    }
    if (entry->scaleByDistance) {
        // One unit right and up of the anchor on screen gives the pixel size there.
        ml::CVec3 unit(1.0f, 1.0f, 0.0f);
        nw4r::math::VEC3TransformNormal(unit, camera->mTransform.mLocalMat, unit);
        camera->projectToScreen(unit, world + unit);
        float scaleX = 1.0f / ml::math::abs(screen.x - unit.x);
        float scaleY = 1.0f / ml::math::abs(screen.y - unit.y);
        if (!CDeviceVI::isWideAspectRatio()) {
            scaleX *= 1.3333334f;
        }
        entry->layout->GetRootPane()->SetTranslate(*static_cast<nw4r::math::VEC3*>(world));
        float toDegrees = 180.0f / ml::pi;
        entry->layout->GetRootPane()->SetRotate(
            *static_cast<const nw4r::math::VEC3*>(camera->mTransform.mPrevRot * toDegrees));
        entry->layout->GetRootPane()->SetScale(nw4r::math::VEC2(scaleX, scaleY));
    } else {
        screen.x -= 320.0f;
        screen.y -= 224.0f;
        screen.y *= -1.0f;
        screen.z = 0.0f;
        if (screen.y + 32.0f > 224.0f) {
            screen.y -= screen.y + 32.0f - 224.0f;
        } else if (screen.y - 32.0f < -224.0f) {
            screen.y += -224.0f - (screen.y - 32.0f);
        }
        entry->layout->GetRootPane()->SetTranslate(*static_cast<nw4r::math::VEC3*>(screen));
    }
}

// Follows the objects of the tracking marks and re-places every mark.
void CMenuSymbolMark::SymMark_Refresh() {
    SymbolMarkEntry* entry;
    for (u8 i = 0; i < mEntryCount; i++) {
        entry = &mEntries[i];
        if (entry->trackObject) {
            cf::CfObject* object = findObjectById(entry->nameId);
            if (object == nullptr) {
                entry->visible = false;
                continue;
            }
            if ((entry->kindId - 9) <= 1 && object->CfObject_checkSubReady() == 0) {
                entry->visible = false;
                continue;
            }
            SymMark_Place(entry, *object->CfObject_getPosVector(), object->CfObject_getPosSample(100), false);
        } else {
            SymMark_Place(entry, entry->pos, entry->posSample, false);
        }
    }
}

// Rows of the map's marker table whose conditions hold, every 30 frames.
void CMenuSymbolMark::SymMark_RebuildEntryBuf() {
    mMarkerTimer += 1.0f;
    if (mMarkerTimer < 30.0f) {
        return;
    }
    mMarkerTimer = 0.0f;
    mMarkerRowCount = 0;
    memset(mMarkerRows, 0, sizeof(mMarkerRows));
    BdatHeader* fp = mMarkerFP;
    for (u32 id = 1; id <= mMarkerMaxRow; id++) {
        if (func_80138574(fp, id) == 0) {
            continue;
        }
        if (BdatGetU8Direct(fp, "type", id) == 0) {
            continue;
        }
        mMarkerRows[mMarkerRowCount++] = id;
        if (mMarkerRowCount >= 0x80) {
            return;
        }
    }
}

void CMenuSymbolMark::SymMark_RebuildIdsA() {
    mIdsATimer += 1.0f;
    if (mIdsATimer < 30.0f) {
        return;
    }
    mIdsATimer = 0.0f;
    mIdsACount = 0;
    for (u32 i = 0; i < 0x80; i++) {
        mArray4A0[i] = 0;
    }
    if (cf::CfGameManager::getPlayer(0) == nullptr) {
        return;
    }
    reslist<cf::CfObject*>* list = getReslistB68();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObject* object = *it;
        if (object == nullptr) {
            continue;
        }
        mArray4A0[mIdsACount++] = object->field_0x74;
        if (mIdsACount >= 0x80) {
            return;
        }
    }
}

// Handles of the points that are flagged 0x4000 or 0x8000 and in view.
void CMenuSymbolMark::SymMark_RebuildIdsB() {
    mIdsBTimer += 1.0f;
    if (mIdsBTimer < 30.0f) {
        return;
    }
    mIdsBTimer = 0.0f;
    mIdsBCount = 0;
    for (u32 i = 0; i < 0x80; i++) {
        mArray6A8[i] = 0;
    }
    if (cf::CfGameManager::getPlayer(0) == nullptr) {
        return;
    }
    reslist<cf::CfObject*>* list = getReslistBC8();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObject* object = *it;
        if (object == nullptr) {
            continue;
        }
        if (!(object->unk64 & 0x4000) && !(object->unk64 & 0x8000)) {
            continue;
        }
        if (!isInView(*object->CfObject_getPosVector())) {
            continue;
        }
        mArray6A8[mIdsBCount++] = object->field_0x74;
        if (mIdsBCount >= 0x80) {
            return;
        }
    }
}

// The current touch-mark target of this map (scmarkerlist row = touch bit 0x20).
void CMenuSymbolMark::SymMark_AddTouchMark() {
    mRenderItem->clearTarget();

    int row = CtrlRemote_TouchBitByArg(0x20);
    if (row <= 0) {
        return;
    }
    u8 map = gCurFldMapRow;
    u8 markerMap = BdatGetU8Direct(mScMarkerFP, "map", row);
    if (markerMap != map) {
        return;
    }
    u8 type = BdatGetU8Direct(mScMarkerFP, "type", row);
    u16 marker = BdatGetU16Direct(mScMarkerFP, "marker", row);
    switch (type) {
    case 1: {
        reslist<cf::CfObject*>* list = prepareReslistArg(1);
        for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
            cf::CfObject* object = *it;
            if (!isNewMark(object->field_0x74)) {
                return;
            }
            mEntries[mEntryCount].nameId = object->field_0x74;
            SymMark_Store(7, *object->CfObject_getPosVector(), object->CfObject_getPosSample(100), false, false);
            mRenderItem->setTarget(object->CfObject_getPosVector());
            return;
        }
        return;
    }
    case 2: {
        if (marker == 0) {
            return;
        }
        cf::CPartsChangeMan* table = CPartsChange_GetLandmarkTable();
        for (CfPartsElem4C* elem = table->mElems; elem != table->mElems + table->mElemCount; elem++) {
            if (elem->field_1C != marker) {
                continue;
            }
            if (!isNewMark(elem->field_1C)) {
                return;
            }
            mEntries[mEntryCount].nameId = elem->field_1C;
            SymMark_Store(7, elem->mPos, nullptr, false, false);
            mRenderItem->setTarget(&elem->mPos);
            return;
        }
        return;
    }
    case 3: {
        if (marker == 0) {
            return;
        }
        reslist<cf::CfObject*>* list = getReslistBC8();
        for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
            cf::CfObject* object = *it;
            if ((!(object->unk64 & 0x4000) && !(object->unk64 & 0x8000)) || marker != object->unk8C_3) {
                continue;
            }
            if (!isNewMark(object->field_0x74)) {
                return;
            }
            mEntries[mEntryCount].nameId = object->field_0x74;
            SymMark_Store(7, *object->CfObject_getPosVector(), object->CfObject_getPosSample(100), false, false);
            mRenderItem->setTarget(object->CfObject_getPosVector());
            return;
        }
        return;
    }
    case 4: {
        if (marker == 0) {
            return;
        }
        reslist<cf::CfObject*>* list = getReslistB68();
        for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
            cf::CfObject* object = *it;
            if (marker != object->unk8C_3) {
                continue;
            }
            if (!isNewMark(object->field_0x74)) {
                return;
            }
            mEntries[mEntryCount].nameId = object->field_0x74;
            SymMark_Store(7, *object->CfObject_getPosVector(), object->CfObject_getPosSample(100), true, false);
            mRenderItem->setTarget(object->CfObject_getPosVector());
            return;
        }
        return;
    }
    case 5: {
        if (marker == 0) {
            return;
        }
        reslist<cf::CfObject*>* list = getReslistB68();
        for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
            cf::CfObject* object = *it;
            if (marker != object->unk8C_3) {
                continue;
            }
            if (!isNewMark(object->field_0x74)) {
                return;
            }
            mEntries[mEntryCount].nameId = object->field_0x74;
            SymMark_Store(7, *object->CfObject_getPosVector(), object->CfObject_getPosSample(100), true, false);
            mRenderItem->setTarget(object->CfObject_getPosVector());
            return;
        }
        return;
    }
    default:
        return;
    }
}

// Quest givers of this map that have an open quest and stand near the player.
void CMenuSymbolMark::SymMark_AddRangeMarks() {
    for (u32 i = 0; i < mIdsACount; i++) {
        cf::CfObject* object = findObjectById(mArray4A0[i]);
        if (object == nullptr || object->CfObject_checkSubReady() == 0) {
            continue;
        }
        for (u32 row = mQuestFirstRow; row < mQuestEndRow; row++) {
            u16 npcId = BdatGetU16Direct(mQuestFP, "npc_id", row);
            if (npcId != object->unk8C_3) {
                continue;
            }
            if (CheckEntryConditions(mQuestFP, row) == 0) {
                continue;
            }
            if (isInView(*object->CfObject_getPosVector()) && isNewMark(object->field_0x74)) {
                mEntries[mEntryCount].nameId = object->field_0x74;
                storeNear(0xA, *object->CfObject_getPosVector(), object->CfObject_getPosSample(100), true);
            }
        }
    }
}

// The markers of the map's marker table (rows collected by SymMark_RebuildEntryBuf).
void CMenuSymbolMark::SymMark_SyncBufMarks() {
    mRenderItem->updateQuestIcon();

    BdatHeader* fp = mMarkerFP;
    for (u32 i = 0; i < mMarkerRowCount; i++) {
        BdatHeader* questFP;
        u32 row = mMarkerRows[i];
        u8 type = BdatGetU8Direct(fp, "type", row);
        u16 marker = BdatGetU16Direct(fp, "marker", row);
        u16 quest = BdatGetU16Direct(fp, "quest_no", row);
        questFP = gQuestBdatTables[(u8)SearchThresholdIdx(quest)];
        bool isStory = BdatGetU8Direct(questFP, "qst_genre", quest) == 1;
        bool isRelateNew = false;
        if (!isStory) {
            quest = BdatGetU16Direct(fp, "relate_no", row);
            if (quest != 0) {
                isStory = BdatGetU8Direct(questFP, "qst_genre", quest) == 1;
                if ((u8)CtrlRemote_TouchBitByArg(quest + 0x220) == 0) {
                    isRelateNew = true;
                }
            }
        }
        switch (type) {
        case 1:
            for (u32 j = 0; j < mIdsACount; j++) {
                cf::CfObject* object = findObjectById(mArray4A0[j]);
                if (object == nullptr || (!isStory && object->CfObject_checkSubReady() == 0)) {
                    continue;
                }
                if (object->unk8C_3 != marker) {
                    continue;
                }
                if (!isInView(*object->CfObject_getPosVector())) { continue; }
                u32 id = object->field_0x74;
                if (isNewMark(id)) {
                    mEntries[mEntryCount].nameId = id;
                    if (isStory) {
                        SymMark_Store(5, *object->CfObject_getPosVector(), object->CfObject_getPosSample(100), true, false);
                    } else {
                        u32 kind = 9;
                        if (isRelateNew) {
                            kind = 10;
                        }
                        storeNear(kind, *object->CfObject_getPosVector(),
                                  object->CfObject_getPosSample(100), true);
                    }
                    break;
                }
            }
            break;
        case 2:
            for (u32 j = 0; j < mIdsBCount; j++) {
                cf::CfObject* object = findObjectById(mArray6A8[j]);
                if (object == nullptr || (!isStory && object->CfObject_checkSubReady() == 0)) {
                    continue;
                }
                if (object->unk8C_3 != marker) {
                    continue;
                }
                if (!isInView(*object->CfObject_getPosVector())) { continue; }
                u32 id = object->field_0x74;
                if (isNewMark(id)) {
                    mEntries[mEntryCount].nameId = id;
                    if (isStory) {
                        SymMark_Store(5, *object->CfObject_getPosVector(), object->CfObject_getPosSample(100), false, false);
                    } else {
                        u32 kind = 9;
                        if (isRelateNew) {
                            kind = 10;
                        }
                        SymMark_Store(kind, *object->CfObject_getPosVector(),
                                      object->CfObject_getPosSample(100), false, false);
                    }
                    break;
                }
            }
            break;
        case 3: {
            cf::CPartsChangeMan* table = CPartsChange_GetLandmarkTable();
            for (CfPartsElem4C* elem = table->mElems; elem != table->mElems + table->mElemCount; elem++) {
                if (elem->field_1C != marker) {
                    continue;
                }
                if (isInView(elem->mPos) && isNewMark(elem->field_1C)) {
                    mEntries[mEntryCount].nameId = elem->field_1C;
                    if (isStory) {
                        SymMark_Store(5, elem->mPos, nullptr, false, false);
                    } else {
                        u32 kind = 9;
                        if (isRelateNew) {
                            kind = 10;
                        }
                        storeNear(kind, elem->mPos, nullptr, false);
                    }
                    break;
                }
            }
            break;
        }
        case 4: {
            ml::CVec3 pos;
            bdatGetPosXYZ(pos, marker);
            if (isNewMark(row) && isInView(pos)) {
                mEntries[mEntryCount].nameId = row;
                if (isStory) {
                    SymMark_Store(5, pos, nullptr, false, false);
                } else {
                    u32 kind = 9;
                    if (isRelateNew) {
                        kind = 10;
                    }
                    storeNear(kind, pos, nullptr, false);
                }
            }
            break;
        }
        case 5:
            if (isNewMark(row)) {
                BdatHeader* popFP = getFP("FLD_valpoplist");
                BdatGetU16Direct(popFP, "itm1ID", marker);
                if (CtrlRemote_TouchBitByArg(marker + 0x2B9C) == 0) {
                    Vec rec;
                    rec.x = BdatGetS16Direct(popFP, "posX", marker);
                    rec.y = BdatGetS16Direct(popFP, "posY", marker);
                    rec.z = BdatGetS16Direct(popFP, "posZ", marker);
                    if (isInView(ml::CVec3(rec.x, rec.y, rec.z))) {
                        mEntries[mEntryCount].nameId = row;
                        if (isStory) {
                            SymMark_Store(5, ml::CVec3(rec.x, rec.y, rec.z), nullptr, false, false);
                        } else {
                            u32 kind = 9;
                            if (isRelateNew) {
                                kind = 10;
                            }
                            storeNear(kind, ml::CVec3(rec.x, rec.y, rec.z), nullptr, false);
                        }
                    }
                }
            }
            break;
        case 6:
            if (isNewMark(row) && !CheckState2CC8Active(marker)) {
                ml::CVec3 rec = *getUnk80664658()->findPosByRow(marker);
                if (isInView(ml::CVec3(rec.x, rec.y, rec.z))) {
                    mEntries[mEntryCount].nameId = row;
                    if (isStory) {
                        SymMark_Store(5, ml::CVec3(rec.x, rec.y, rec.z), nullptr, false, false);
                    } else {
                        u32 kind = 9;
                        if (isRelateNew) {
                            kind = 10;
                        }
                        storeNear(kind, ml::CVec3(rec.x, rec.y, rec.z), nullptr, false);
                    }
                }
            }
            break;
        }
    }
}

// Marks of the visible points, by point kind.
void CMenuSymbolMark::SymMark_AddKindMarks() {
    for (u32 i = 0; i < mIdsBCount; i++) {
        cf::CfObject* object = findObjectById(mArray6A8[i]);
        if (object == nullptr || object->CfObject_checkSubReady() == 0) {
            continue;
        }
        switch (static_cast<cf::CfObjectColl*>(object)->mFlag91) {

        case cf::CfObjectPoint::CF_OBJECT_POINT_KIND_SYMBOL_MARK:
            if (isNewMark(object->field_0x74)) {
                mEntries[mEntryCount].nameId = object->field_0x74;
                storeNear(0x17, *object->CfObject_getPosVector(), object->CfObject_getPosSample(100), false);
            }
            break;

        case cf::CfObjectPoint::CF_OBJECT_POINT_KIND_10:
            if (isNewMark(object->field_0x74)) {
                mEntries[mEntryCount].nameId = object->field_0x74;
                storeNear(0x15, *object->CfObject_getPosVector(), object->CfObject_getPosSample(100), false);
            }
            break;

        case cf::CfObjectPoint::CF_OBJECT_POINT_KIND_11:
            if (isNewMark(object->field_0x74)) {
                mEntries[mEntryCount].nameId = object->field_0x74;
                storeNear(0x16, *object->CfObject_getPosVector(), object->CfObject_getPosSample(100), false);
            }
            break;

        case cf::CfObjectPoint::CF_OBJECT_POINT_KIND_15:
            if (isNewMark(object->field_0x74)) {
                mEntries[mEntryCount].nameId = object->field_0x74;
                storeNear(0x18, *object->CfObject_getPosVector(), object->CfObject_getPosSample(100), false);
            }
            break;

        }
    }
}

