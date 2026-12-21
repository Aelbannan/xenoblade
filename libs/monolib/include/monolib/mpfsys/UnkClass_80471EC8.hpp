#pragma once

#include <types.h>
#include <revolution/MTX.h>

extern const s32 MpfBillboardCount;
// Billboard slot index mask (MpfBillboardCount - 1) and per-slot depth step
// (1 / MpfBillboardCount), shared with MPFDrawBillLayTex / MPFDrawDisplayList.
extern const u32 MpfBillboardIndexMask;
extern const f32 MpfBillboardInvCount;

struct MpfsysResFileHandle;
struct MpfsysMapHead;
struct MpfsysDlBuf;
struct UnkDesc8047BB54;
struct UnkSceneDataObj;
typedef struct _GXColor GXColor;
class CScn;
namespace nw4r { namespace g3d { class ResFile; } }

// Per-layer animation record laid out by initLayerRecords (stride 0xB4).
// Uses a trivial POD vector so member copies stay inline word copies
// (retail never calls the ml::CVec3 assignment operator here).
struct MpfsysVec3 {
    // Empty inline ctor: the member arrays below make owners emit an
    // (empty) element-construct loop over mLayers, as retail does.
    MpfsysVec3() {}
    union {
        struct {
            f32 x;
            f32 y;
            f32 z;
        };
        u32 w[3];
    };
};
struct MpfsysLayerRec {
    MpfsysVec3 chain[3];  // +0x00 point chain (simulateLayer P[])
    MpfsysVec3 target[3]; // +0x24 target points (simulateLayer Q[])
    MpfsysVec3 dir;   // +0x48
    Mtx mtxA;         // +0x54
    Mtx mtxB;         // +0x84
};

// Billboard corner offsets (12-byte Vec records) for the current map
// resource; drawMapLayer / pushLayerDraw repoint it, loadLayerMatrix and the
// billboard drawers index it.
extern Vec* sBillboardCornerTable;

namespace mpfsys {

class UnkClass_80471EC8 {
public:
    bool tryAttach(void* data, MpfsysResFileHandle* resHandle, void* scene, u32 view);
    void update();
    void submitDraw(void* desc, void* slotChain, void* drawCfg, u32 paintMode);
    void buildDisplayList(MpfsysMapHead* src, MpfsysDlBuf* out, u32 total);
    void setLayerScale(f32 scale);
    void clearFlag(int index);
    void setFlag(int index);
    void getLayerColors(GXColor* outMat, GXColor* outFog);
    void initLayerRecords();
    void markDirty();
    void setColorMode(s32 mode);
    void simulateLayer(MpfsysLayerRec* rec, f32 dt);
    void updateLayers();
    void* getLayerRecord(u8 layerIndex);
    static void setupLayerDraw(s32 index, f32 scale);
    static void drawMapLayer(UnkDesc8047BB54* desc, nw4r::g3d::ResFile* texBase, const Mtx srcMtx, UnkSceneDataObj* slotChain, u8* drawCfg, u32 swapMode, f32 fovScale);
    void pushLayerDraw(void* viewMtx, void* slotChain, void* drawCfg, f32 fovScale);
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
    void applyMatColor();
    void applyTevColor();
    static void setKeyAlpha(f32 value);
    static void setFogIndex(u8 fogIdx);
    static void resetAmbient();
    static void applyAmbient();
    static void resetTevSwap();
    static void disableZMode();
    static void enableZMode();

    // 64 per-layer animation records (64 x 0xB4 = 0x2D00).
    MpfsysLayerRec mLayers[64]; // +0x0000

    union {
        // name-guess: weight table reset by initLayerRecords (+0x2D00..+0x2DDC).
        f32 mWeights[56];
        // 256-bit layer flag array (clearFlag / setFlag); pushLayerDraw
        // publishes it as sMpfDispListBitMaskTable.
        u32 mFlags[8];
    };
    // name-guess: LOD constant triples reset by initLayerRecords.
    f32 mLod0[3];             // +0x2DE0
    f32 mLod1[4];             // +0x2DEC

    // Written by setLayerScale and read by mpfCullMarkLayers.
    f32 mLayerScale;          // +0x2DFC
    f32 mFoldedLayerScale;    // +0x2E00

    // name-guess: colour-mode selector written by setColorMode (+0x2E04).
    s32 mLayerColorMode;

    // name-guess: scene/camera pointer stored by tryAttach; callers use it
    // as the CScn argument of getScnGroupChild/getScnRootPtr.
    CScn* mCamera;            // +0x2E08
    // name-guess: second pointer passed with mCamera to Scn_HasCamItem.
    void* mView;              // +0x2E0C

    // markDirty sets this byte and submitDraw clears it.
    u8 mDirty;                // +0x2E10
    // Round-robin display-list cell index advanced by MPFDrawDisplayList
    // (paintDrawNode / trackGridStep / buildDrawItem); retail reads it with lha.
    s16 mCellIndex;           // +0x2E12
    static void bindTexture(int texIndex, f32 texScale);
    static void setupMapTexture(int texIndex, int texMap, f32 lodBias);
};
} // namespace mpfsys

// mpfsys render-state globals (.sbss).  Defined in lod/code_80471450.cpp
// (MpfTevZModeFlags in mpfsys/code_804774D0.cpp).
extern mpfsys::UnkClass_80471EC8* sMpfsysDrawState; // active layer state (set by tryAttach / initMpfDrawBuffer)
extern u8* sMpfDrawDataBase;                       // draw-data arena base
extern u8* sDispListPtrTableBase;                  // display-list pointer table (GX_VA_TEX5 array)
extern nw4r::g3d::ResFile* MpfMapResFile;          // active map ResFile
extern u16* sBillboardTexCoordTable;               // billboard texcoord table
extern s32 MpfTevSetupState;
extern s16 MpfBoundTextureIndex;
extern s16 MpfGfxMode;
extern s16 MpfFogIndex;
extern u32 MpfTevZModeFlags;                       // shared TEV/Z-mode flag state
// Defined in mpfsys/code_804774D0.cpp (pushLayerDraw / setupMapView publish them).
extern u32* sMpfDispListBitMaskTable;              // 256-bit layer flag array (UnkClass_80471EC8::mFlags)
extern f32 sBillboardProbeScaleA;                  // 1 / |view axis|^2
extern f32 sBillboardProbeScaleB;                  // 2 * tan(fov / 2)
