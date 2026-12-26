#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"

// Every element has one of 32 variants, by its number: a swaying one follows the chain of that number, and the height
// or size of the variants differs. (name-guess)
extern const s32 MpfVariantCount;
// MpfVariantCount - 1 and 1 / MpfVariantCount.
extern const u32 MpfVariantIndexMask;
extern const f32 MpfVariantInvCount;

// name-guess. The const return type is retail's: setupBillDraw reads the
// constant again for the unroll limit of its loops only when the accessor returns const s32.
inline const s32 getVariantCount() {
    return MpfVariantCount;
}

// name-guess
inline const f32 getVariantInvCount() {
    return MpfVariantInvCount;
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
    u32 ofsBillboards;      // +0x10 offset of the scatter-billboard arena (MPFDrawHeader), 0: none
    u32 ofsResFile;       // +0x14 offset of the ResFile
    u32 hasResFile;       // +0x18 0: no ResFile
    u32 ofsTexCoords;     // +0x1C offset of the word that locates the texcoord array
    u32 pad_20;           // +0x20
    u32 ofsElementTables;     // +0x24 offset of MpfElementTables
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

// Tables found through MpfFileHeader::ofsElementTables. The offsets are relative to the descriptor.
// (name-guess)
struct MpfElementTables {
    u32 ofsPositions;      // +0x00 positions of the elements
    u32 ofsRuns;           // +0x04 MpfLayerRun records of the leaves
    u32 ofsChildren;       // +0x08 child numbers of the inner nodes
    u32 ofsColors;         // +0x0C RGB565 colours of the elements
    f32 mViewDistance;     // +0x10
    u8 pad_14[0xC];
    MpfCullNode nodes[1];  // +0x20 the first is the root
};

typedef struct _GXColor GXColor;
class CScn;
class CView;
namespace nw4r { namespace g3d { class ResFile; } }

// One chain of three points: the first is fixed, the other two swing. (name-guess)
struct MpfSwayChain {
    ml::CVec3 mPos[3];  // 0x00
    ml::CVec3 mVel[3];  // 0x24
    ml::CVec3 mDir;     // 0x48  random unit direction of the push
    ml::CMat34 mTipMtx;          // 0x54  turns the y axis to the line from point 0 to point 2
    ml::CMat34 mMiddleMtx;          // 0x84  turns the y axis to the line from point 0 to point 1
};

// Positions of the elements (billboards and small models) of the current map.
extern ml::CVec3* sMpfElementPositions; // name-guess

namespace mpfsys {

// Draw state of one map part file: its swinging chains, hidden parts and view; and the GX state shared by all.
// (name-guess)
class MpfDrawState {
public:
    bool tryAttach(MpfFileHeader* desc, nw4r::g3d::ResFile* resFile, CScn* scene, CView* view);
    void update();
    void updateBillboards(MpfFileHeader* desc, MPFDrawSlot* slotChain, u8* drawCfg, u32 place);
    void initDisplayLists(const MpfFileHeader* desc, MPFDrawCfg* cfg, u32 total);
    void setNearFade(f32 end);
    void showPart(int index);
    void hidePart(int index);
    void getAmbientColors(GXColor* out0, GXColor* out1);
    void initChains();
    void markDirty();
    void setWind(s32 wind);
    void simulateChain(MpfSwayChain* chain, f32 rate);
    void updateChains();
    MpfSwayChain* getChains(u8 chainSet);
    static void bindTextureList(s32 index, f32 lodBias);
    static void setupMapDraw(MpfFileHeader* desc, nw4r::g3d::ResFile* texBase, const ml::CMat34& camera, MPFDrawSlot* slotChain, u8* drawCfg, u32 grey, f32 fovY);
    static void setupPlacement(MpfFileHeader* desc, const ml::CMat34& camera, MPFDrawSlot* slotChain, u8* drawCfg, f32 fovY);
    static void setupGfxMode0();
    static void setupGfxMode1();
    static void setupGfxMode2();
    static void setupGfxMode3();
    static void setupGfxMode4();
    static void setupGfxMode5();
    static void enableAlphaBlend();
    static void disableAlphaBlend();
    static void loadModelMatrix(int element, s32 swayOffset, f32 scale, u8 chainSet);
    static void resetKeyAlpha();
    static void applyMatColor(int index);
    static void applyTevColor(int index);
    static void setKeyAlpha(f32 value);
    static void setFogIndex(u8 fogIdx); // name-guess
    static void resetAmbient();
    static void applyAmbient();
    static void resetTevSwap();
    static void enableZWrite(); // name-guess
    static void disableZWrite(); // name-guess

    // Two sets of chains, one for every variant. The second swings slower.
    MpfSwayChain mChains[2][32]; // +0x0000

    // One bit for each of the 256 parts of the map; setupPlacement publishes it as sMpfHiddenParts.
    u32 mHiddenParts[8];            // +0x2D00
    // Viewpoint of each display-list item's last placement pass (MPFDrawDisplayList).
    Vec mItemViewPos[16];     // +0x2D20
    f32 mPushScaleRange;         // +0x2DE0 random part of mPushScale
    f32 mPushScaleMin;         // +0x2DE4 constant part of mPushScale
    f32 mPushScale;           // +0x2DE8 strength of the random push
    f32 mTimeStep;            // +0x2DEC
    f32 mTimeScale;         // +0x2DF0 time scale
    f32 mPushInterval;         // +0x2DF4 longest time until mPushScale changes
    f32 mPushTimeLeft;         // +0x2DF8 time left until mPushScale changes

    // Elements closer than mNearFadeStart are not drawn, and those up to mNearFadeEnd are translucent.
    f32 mNearFadeEnd;         // +0x2DFC
    f32 mNearFadeStart;       // +0x2E00

    // Strength of the wind: 0 none, 1 weak, 2 medium, anything else strong. Only written.
    s32 mWind;                // +0x2E04

    CScn* mScene;             // +0x2E08 (name-guess)
    CView* mView;             // +0x2E0C

    // The next updateBillboards places everything at once, without fades.
    u8 mDirty;                // +0x2E10
    // Item that MPFDrawDisplayList places next; one a frame.
    s16 mItemIndex;           // +0x2E12 (name-guess)
    // name-guess: retail numbers this read like a call result (writeDispList).
    f32 getNearFadeEnd() const { return mNearFadeEnd; }
    static void bindTexture(int texIndex, f32 lodBias);
    static void setupMapTexture(int texIndex, int texMap, f32 lodBias);
};
} // namespace mpfsys

// mpfsys render-state globals (.sbss).  Defined in lod/LODMemMan.cpp
// (MpfStateFlags in mpfsys/MpfDrawStateGX.cpp).
extern mpfsys::MpfDrawState* sMpfsysDrawState; // active layer state (set by tryAttach / MpfMapPart::drawCallback)
extern MpfFileHeader* sMpfFile;            // map file being drawn
extern u8* sMpfTexCoordArray;                  // texture coordinates of the current map (name-guess)
extern nw4r::g3d::ResFile* MpfMapResFile;          // active map ResFile
extern u16* sMpfElementColors;               // RGB565 colours of the elements (name-guess)
extern ml::CMat34 sMpfCameraRotMatrix;             // world matrix without the translation (MpfDrawStateGX)
extern s32 MpfTevStageCount;               // number of TEV stages set
extern s16 MpfBoundTextureIndex;
extern s16 MpfGfxMode;                     // n of the setupGfxMode that is set, 6: bindTextureList
extern s16 MpfFogIndex;
extern void* sLastBillDrawData;                    // data argument of the last MPFDraw call (billboards and models)
// name-guess: MpfStateFlags
enum MpfStateFlag {
    MPF_STATE_BLEND = 0x2,           // blending is on, else an alpha test
    MPF_STATE_SQUARES_20 = 0x4,      // size of the grid squares that are filled, else 10
    MPF_STATE_SQUARES_40 = 0x8,
    MPF_STATE_ONE_COLOR = 0x10,      // colour 0 from the material register, else per vertex
    MPF_STATE_SECOND_AMBIENT = 0x20, // sMpfAmbientColor1 is loaded
    MPF_STATE_Z_READ_ONLY = 0x40
};

extern u32 MpfStateFlags;                       // MpfStateFlag: what is set up
// Defined in mpfsys/MpfDrawStateGX.cpp (setupPlacement / setupMapDraw publish them).
extern u32* sMpfHiddenParts;              // MpfDrawState::mHiddenParts
extern f32 sMpfViewAxisInvLenSq;                  // 1 / |view axis|^2
extern f32 sMpfViewHeightScale;                  // 2 * tan(fov / 2)

// name-guess: retail reads the scale through an inline function in mpfCullMarkLayers.
inline f32 getViewAxisInvLenSq() { return sMpfViewAxisInvLenSq; }

// Camera position and unit view direction of the current draw, defined in MpfDrawStateGX.cpp.
extern ml::CVec3 sMpfViewPos;  // viewpoint
extern ml::CVec3 sMpfViewAxis; // view axis
