#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"

extern const s32 MpfBillboardCount;
// Billboard slot index mask (MpfBillboardCount - 1) and per-slot depth step
// (1 / MpfBillboardCount), shared with MPFDrawBillLayTex / MPFDrawDisplayList.
extern const u32 MpfBillboardIndexMask;
extern const f32 MpfBillboardInvCount;

// name-guess: billboard slots per batch. The const return type is retail's: setupBillDraw reads the
// constant again for the unroll limit of its loops only when the accessor returns const s32.
inline const s32 getBillboardCount() {
    return MpfBillboardCount;
}

// name-guess: depth step between two billboard slots, as a fraction of the layer depth.
inline const f32 getBillboardInvCount() {
    return MpfBillboardInvCount;
}

struct MPFDrawCfg;
struct MPFDrawSlot;

// Header of a map part file (name-guess). Most fields are offsets from the descriptor itself.
struct MpfFileHeader {
    template <typename T>
    T* getData(u32 offset) const { return (T*)((u8*)this + offset); }

    u32 magic;            // +0x00 magic 'MPFF'
    u32 revision;         // +0x04 revision (0x3EA)
    u32 ofsLayers;        // +0x08 offset of the MpfLayer records
    u32 layerCount;       // +0x0C number of layers
    u32 ofsDrawNode;      // +0x10 offset of the scatter-billboard arena (MPFDrawNode), 0: none
    u32 ofsResFile;       // +0x14 offset of the ResFile
    u32 hasResFile;       // +0x18 0: no ResFile
    u32 ofsTexCoords;     // +0x1C offset of the word that locates the texcoord array
    u32 field_0x20;       // +0x20
    u32 ofsVtxTables;     // +0x24 offset of MpfsysVtxTables
    u32 hasLayers;        // +0x28 name-guess: 0: no layers to mark and draw
    u32 ofsTexLists;      // +0x2C offset of the texture lists
    u32 flags;            // +0x30 flag (bit 0 = xlu layers)
};

// Node of the sphere tree over the elements of a map. (name-guess)
struct MpfCullNode {
    u8 count;       // 0x00 number of children or runs
    u8 type;        // 0x01 0: leaf
    u16 index;      // 0x02 first child number, or first run of a leaf
    ml::CVec3 pos;  // 0x04
    f32 radius;     // 0x10
};

// Tables found through MpfFileHeader::ofsVtxTables. The offsets are relative to the descriptor.
struct MpfsysVtxTables {
    u32 ofsCorners;        // +0x00 billboard corner offsets
    u32 ofsRuns;           // +0x04 MpfLayerRun records of the leaves
    u32 ofsChildren;       // +0x08 child numbers of the inner nodes
    u32 ofsColors;         // +0x0C RGB565 colours
    f32 mViewDistance;     // +0x10
    u8 field_0x14[0xC];
    MpfCullNode nodes[1];  // +0x20 the first is the root
};

typedef struct _GXColor GXColor;
class CScn;
class CView;
namespace nw4r { namespace g3d { class ResFile; } }

// One chain of three points: the first is fixed, the other two swing.
struct MpfsysLayerRec {
    ml::CVec3 mPos[3];  // 0x00
    ml::CVec3 mVel[3];  // 0x24
    ml::CVec3 mDir;     // 0x48  random unit direction of the push
    ml::CMat34 mMtxA;          // 0x54  orientation from point 0 to point 2
    ml::CMat34 mMtxB;          // 0x84  orientation from point 0 to point 1
};

// Billboard corner offsets for the current map
// resource; drawMapLayer / pushLayerDraw repoint it, loadLayerMatrix and the
// billboard drawers index it.
extern ml::CVec3* sBillboardCornerTable;

namespace mpfsys {

// Draw state of one map part: swinging layers, layer flags, view; and the GX state shared by all.
// (name-guess)
class MpfDrawState {
public:
    bool tryAttach(MpfFileHeader* desc, nw4r::g3d::ResFile* resFile, CScn* scene, CView* view);
    void update();
    void submitDraw(MpfFileHeader* desc, MPFDrawSlot* slotChain, u8* drawCfg, u32 paintMode);
    void buildDisplayList(const MpfFileHeader* desc, MPFDrawCfg* cfg, u32 size);
    void setLayerScale(f32 scale);
    void clearFlag(int index);
    void setFlag(int index);
    void getLayerColors(GXColor* outMat, GXColor* outFog);
    void initLayerRecords();
    void markDirty();
    void setColorMode(s32 mode);
    void simulateLayer(MpfsysLayerRec* rec, f32 dt);
    void updateLayers();
    MpfsysLayerRec* getLayerRecord(u8 layerIndex);
    static void setupLayerDraw(s32 index, f32 scale);
    static void drawMapLayer(MpfFileHeader* desc, nw4r::g3d::ResFile* texBase, const ml::CMat34& camera, MPFDrawSlot* slotChain, u8* drawCfg, u32 swapMode, f32 fovScale);
    static void pushLayerDraw(MpfFileHeader* desc, const ml::CMat34& camera, MPFDrawSlot* slotChain, u8* drawCfg, f32 fovScale);
    static void setupGfxMode0();
    static void setupGfxMode1();
    static void setupGfxMode2();
    static void setupGfxMode3();
    static void setupGfxMode4();
    static void setupGfxMode5();
    static void enableAlphaBlend();
    static void disableAlphaBlend();
    static void loadLayerMatrix(int idx, s32 layerIdx, f32 scale, u8 layerSel);
    static void loadTevKColor();
    static void applyMatColor(int index);
    static void applyTevColor(int index);
    static void setKeyAlpha(f32 value);
    static void setFogIndex(u8 fogIdx);
    static void resetAmbient();
    static void applyAmbient();
    static void resetTevSwap();
    static void disableZMode();
    static void enableZMode();

    // Two sets of 32 animation records (64 x 0xB4 = 0x2D00).
    MpfsysLayerRec mLayers[2][32]; // +0x0000

    // 256-bit layer flag array (clearFlag / setFlag); pushLayerDraw publishes it as
    // sMpfDispListBitMaskTable.
    u32 mFlags[8];            // +0x2D00
    // Viewpoint of each display-list item's last placement pass (MPFDrawDisplayList).
    Vec mItemViewPos[16];     // +0x2D20
    f32 mPushScaleRange;         // +0x2DE0 random part of mPushScale
    f32 mPushScaleMin;         // +0x2DE4 constant part of mPushScale
    f32 mPushScale;           // +0x2DE8 strength of the random push
    f32 mTimeStep;            // +0x2DEC
    f32 mTimeScale;         // +0x2DF0 time scale
    f32 mPushInterval;         // +0x2DF4 longest time until mPushScale changes
    f32 mPushTimeLeft;         // +0x2DF8 time left until mPushScale changes

    // Written by setLayerScale and read by mpfCullMarkLayers.
    f32 mLayerScale;          // +0x2DFC
    f32 mFoldedLayerScale;    // +0x2E00

    // name-guess: colour-mode selector written by setColorMode (+0x2E04).
    s32 mLayerColorMode;

    // name-guess: scene/camera pointer stored by tryAttach; callers use it
    // as the CScn argument of getScnGroupChild/getScnRootPtr.
    CScn* mCamera;            // +0x2E08
    CView* mView;             // +0x2E0C

    // markDirty sets this byte and submitDraw clears it.
    u8 mDirty;                // +0x2E10
    // Round-robin display-list cell index advanced by MPFDrawDisplayList
    // (paintDrawNode / trackGridStep / buildDrawItem).
    s16 mCellIndex;           // +0x2E12
    // name-guess: retail numbers this read like a call result (writeDispList).
    f32 getLayerScale() const { return mLayerScale; }
    static void bindTexture(int texIndex, f32 texScale);
    static void setupMapTexture(int texIndex, int texMap, f32 lodBias);
};
} // namespace mpfsys

// mpfsys render-state globals (.sbss).  Defined in lod/LODMemMan.cpp
// (MpfTevZModeFlags in mpfsys/MpfDrawStateGX.cpp).
extern mpfsys::MpfDrawState* sMpfsysDrawState; // active layer state (set by tryAttach / initMpfDrawBuffer)
extern MpfFileHeader* sMpfDrawDataBase;            // map file being drawn
extern u8* sDispListPtrTableBase;                  // display-list pointer table (GX_VA_TEX5 array)
extern nw4r::g3d::ResFile* MpfMapResFile;          // active map ResFile
extern u16* sBillboardTexCoordTable;               // billboard texcoord table
extern ml::CMat34 sMpfCameraRotMatrix;             // world matrix without the translation (MpfDrawStateGX)
extern s32 MpfTevSetupState;
extern s16 MpfBoundTextureIndex;
extern s16 MpfGfxMode;
extern s16 MpfFogIndex;
extern void* sLastBillDrawData;                    // data argument of the last MPFDraw call (billboards and models)
// name-guess: MpfTevZModeFlags
enum MpfStateFlag {
    MPF_STATE_BLEND = 0x2,           // blending is on, else an alpha test
    MPF_STATE_SQUARES_20 = 0x4,      // size of the grid squares that are filled, else 10
    MPF_STATE_SQUARES_40 = 0x8,
    MPF_STATE_ONE_COLOR = 0x10,      // colour 0 from the material register, else per vertex
    MPF_STATE_SECOND_AMBIENT = 0x20, // sMpfAmbientColor1 is loaded
    MPF_STATE_Z_READ_ONLY = 0x40
};

extern u32 MpfTevZModeFlags;                       // MpfStateFlag: what is set up
// Defined in mpfsys/MpfDrawStateGX.cpp (pushLayerDraw / setupMapView publish them).
extern u32* sMpfDispListBitMaskTable;              // 256-bit layer flag array (MpfDrawState::mFlags)
extern f32 sBillboardProbeScaleA;                  // 1 / |view axis|^2
extern f32 sBillboardProbeScaleB;                  // 2 * tan(fov / 2)

// name-guess: retail reads the scale through an inline function in mpfCullMarkLayers.
inline f32 getBillboardProbeScaleA() { return sBillboardProbeScaleA; }

// Camera position and unit view direction of the current draw, defined in MpfDrawStateGX.cpp.
extern ml::CVec3 sMpfProbeRefVec3;  // viewpoint
extern ml::CVec3 sColiProbeCoefVec; // view axis
