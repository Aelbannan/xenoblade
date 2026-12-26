#pragma once
#include "monolib/math/CMat34.hpp"

#include <types.h>
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/g3d/res/g3d_resmat.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CMat34.hpp"
#include <revolution/MTX.h>
#include <nw4r/g3d/res/g3d_resfile.h>
#include "nw4r/math/math_types.h"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CVec4.hpp"

// Fades of the element that is drawn (LODElemDraw.cpp). The first three set its fade
// alpha and return 1 when it is not shown at all; times are seconds of the day, a range
// may pass midnight.
bool applyLodWeatherFade(u32 flags);
bool applyLodGroupFade(s32 group, u32 frames);
bool applyLodTimeFade(s32 start, s32 end, s32 fadeIn, s32 fadeOut);
bool isLodTimeInRange(s32 start, s32 end);

// Bit 0: 16-bit indices, bits 1-5: sLodVtxLayoutTable index, from bit 8: number of texture coordinates.
void selectLodVtxLayout(s32 layout);
void loadLodSwingMtx(s32 set, s32 chain, const f32 (*mtx)[3][4]);
void bindLodVertexArrays(s32 count);

namespace LOD {
struct LodDrawObject;
}

// name-guess: LodStateFlags
enum LodStateFlag {
    LOD_STATE_NEW_OBJECT = 0x1,    // the matrices of its nodes are not set up
    LOD_STATE_ARRAYS = 0x2,        // vertex arrays of the file are set
    LOD_STATE_SWING_MTX = 0x4,     // LodSwingMtxChain is loaded
    LOD_STATE_WEATHER_A = 0x8,     // weathers that are shown, also while they fade
    LOD_STATE_WEATHER_B = 0x10,
    LOD_STATE_WEATHER_ANY = 0x20,
    LOD_STATE_GROUP_FADE = 0x40,   // the element changes its group
    LOD_STATE_GROUP_FADING = 0x80  // and the fade is not over
};

// name-guess: sLodDrawFlags
enum LodDrawFlag {
    LOD_DRAW_ARRAYS = 0x1,        // vertex arrays are set
    LOD_DRAW_FADED = 0x2,         // sLodFadeAlpha is used
    LOD_DRAW_ELEMENT_ALPHA = 0x4  // sLodElementAlpha is used
};

// name-guess: flags of a draw command (LodBatchCommand, LodBillboardCommand, LODBillboard).
// WEATHER_A, _B: the two weathers of a map area, LODManager::mWeatherAlphas.
enum LodCommandFlag {
    LOD_COMMAND_TIME_RANGE = 0x2,  // is shown at a time of day
    LOD_COMMAND_NEAR_FADE = 0x4,   // fades out near the camera
    LOD_COMMAND_NOT_WEATHER_A = 0x8, // not shown in this weather
    LOD_COMMAND_NOT_WEATHER_B = 0x10,
    LOD_COMMAND_WEATHER_A = 0x20,  // only shown in this weather
    LOD_COMMAND_WEATHER_B = 0x40,
    LOD_COMMAND_GROUP = 0x80       // belongs to a group
};

// name-guess: how an element is drawn (applyState).
struct LodStateRec {
    // name-guess
    enum Flag {
        FLAG_Z_WRITE = 0x1,
        FLAG_Z_TEST = 0x2,
        FLAG_LIGHT_LAST = 0x8,   // the light colour gets its own TEV stage behind the textures
        FLAG_LIGHT_FIRST = 0x10, // in front of them
        FLAG_ANIMATED = 0x20,    // set up again for every frame
        FLAG_ALPHA_CURVE = 0x40  // has mAlphaCurve
    };

    u16 mTexSelIndex;  // first LodTexSel
    u16 mTexCount;  // number of them
    u8 mBlendMode;   // sLodBlendModeTable index
    u8 mCullMode;   // GXCullMode
    u8 mAlphaCompare;   // sLodAlphaCompareTable index
    u8 mFogId;   // 1 + index of the fog, 0: none
    u8 mTevScale;   // GXTevScale of the last TEV stage
    u8 mAmbientMode;   // sLodAmbColorTable index
    u8 mLightMode;   // sLodColorChanTable index
    u16 mFlags;  // Flag
    u8 pad_0E[0x10 - 0x0E];
    GXColor mMatColor;  // material colour
    GXColor mAmbColor;  // ambient colour
    f32 mTexLodBias;  // texture LOD bias
    u16 mIndTexMtx;  // first LodIndTexMtxEntry
    u16 mAlphaCurve;  // list of the curve that fades it out (0..1)
    u8 pad_20[0x2C - 0x20];
};

// Indirect-texture matrix entry (stride 0x24).
struct LodIndTexMtxEntry {
    f32 mScaleS;
    f32 mScaleT;
    u8 pad_08[0x24 - 0x08];
};

// A texture and how it is applied.
struct LodTexSel {
    // name-guess
    enum Flag {
        FLAG_NAMED = 0x10,    // texture of the model of LODManager::setPaletteModel
        FLAG_ANIMATED = 0x20, // has mTexAnim
        FLAG_INDIRECT = 0x40
    };

    u16 mTexIndex;  // texture index
    u16 mPlttIndex;  // palette index
    u8 mTexGen;   // sLodTexGenTable index
    u8 mTevSetup;   // sLodTevStageSetupTable index
    u8 mKonstColor;   // GXTevKColorSel
    u8 mFlags;   // Flag; bits 0-1 and 2-3: wrap modes
    u16 mTexMtx;  // curve list of its matrix (LODElemDraw::buildTexMtx)
    u16 mTexAnim;  // curve list of its texture and palette (LODCurve::getTexKey)
};

// State of the draw code (LODElemDraw.cpp, LODGXState.cpp).
extern const u32 sLodHideFlags;                    // flags of a command that can hide it
extern LODFileHeader* LodFile;          // current file
extern ml::CVec3 sLodCameraRight;
extern ml::CVec3 sLodCameraUp;
extern ml::CVec3 sLodCameraEyePos;
extern ml::CMat34 sLodViewMtx;        // world to camera
extern ml::CMat34 LodElemMtx;              // element to world
extern f32 LodWeatherAlphas[4];                 // of LODManager::mWeatherAlphas
extern ml::CMat34 LodNodeMtxs[8];       // nodes of the draw object
extern ml::CMat34 LodInvNodeMtxs[8]; // camera to node
extern ml::CCol4 sLodMapAmbient;            // light colours of the scene
extern ml::CCol4 sLodIndoorAmbient;
extern int sLodAttnFnTable[3];                // GXAttnFn of each light group
extern int sLodDiffuseFnTable[3];             // GXDiffuseFn of each light group
extern ml::CMat34 sLodEnvMapMtx;                 // normal to sphere map coordinate
extern ml::CMat34 sLodProjTexMtx;          // camera projection texture matrix
extern ml::CMat34 LodInvElemMtx;       // camera to element
extern LOD::LodDrawObject* LodCurrentObject;  // draw object
extern u8* LodTexCoordArray;                // of the file
extern u8* LodColorArray;                   // of the file
extern LODTypeDesc* LodTypeDescs;     // type descriptors
extern LODElemDesc* LodElemDescs;         // element descriptors
extern nw4r::g3d::ResFile* LodCurrentResFile;               // textures
extern LOD::LODG3dMgr* LodG3dMgr;                // lights and blocks
extern const u16* LodAnimIndices;      // element index -> LodAnimElems index
extern LODAnimElem* LodAnimElems;        // animated elements
extern s32 LodTexCoordArrayCount;            // texture coordinate arrays set so far
extern s32 LodDrawChain;                  // 0 opaque, 1 translucent, 2 bloom
extern s32 LodSwingMtxChain;              // last loadLodSwingMtx
extern const Mtx* LodSwingMtxBase;
extern s32 LodElemIndex;               // index of the element
extern f32 LodNodeMtxFrame;               // frame of LodNodeMtxs
extern s32 LodNearAlpha;                    // LODElem::mNearAlpha
extern LOD::LODSwing* LodSwings; // swinging and wandering points
extern u32 LodStateFlags;                   // LodStateFlag
extern u32 LodCurrentTypeData;               // LODTypeDesc::mData of the last element
extern s32 LodTimeOfDay;                    // in seconds
extern u32 LodGroup;                   // current group
extern u32 LodPrevGroup;                   // previous group
extern u32 LodGroupFrame;               // frames since the change
extern s16 LodNormalStride;                 // size of a normal
extern s32 sLastVtxLayout;                // last selectLodVtxLayout value
extern s32 sLastStateRec;                   // last applied state record
extern s32 sLastBlendRec;                   // whose blend mode is set; + 3000: for a faded element
extern s32 sLastColorChanMode;
extern s32 sLastAlphaChanMode;
extern f32 sLodAmbientScale;
extern u32 sLodDrawFlags;                   // LodDrawFlag
extern u32 sLodMapAmbientLightMask;
extern u32 sLodMapLightMask;
extern u32 sLodIndoorLightMask;
extern u32 sLodTevStageMask;                // indirect TEV stages in use
extern s32 sLastFogIndex;
extern f32 sLastLodFrame;
extern u32 sLodAmbColorBase;              // start in sLodAmbColorTable (0 or 6)
extern f32 sLodElementAlpha;
extern const nw4r::g3d::ResTexPlttInfo* sLodTexPlttInfo;                 // textures of the named texture group
extern LOD::LODG3dMgr* sLodG3dMgr;                      // current LODG3dMgr
extern s32 sLodFadeAlpha;
extern s32 sCachedCurrentMtx;
extern LodStateRec* LodStateRecords;
extern LodTexSel* LodTexSelRecords;
extern LodIndTexMtxEntry* LodIndTexMtxRecords;
namespace LOD {

// Moves a billboard with the swinging and wandering points
// (sLodBillboardMoveTable, indexed by LodBillboardRec::mMoveType).
struct LodBillboardRec;
typedef void (*LodBillboardMoveFn)(ml::CVec3* pos, ml::CVec3* corner, LodBillboardRec* rec, s32 index);

struct LodCommand;

// Draws a stream command (indexed by its type); returns the next command.
typedef LodCommand* (*LodDrawCommandFn)(LodCommand* cmd);

// Sets `visible` when a stream command (indexed by its type) is shown at the
// current time of day; returns the next command.
typedef LodCommand* (*LodTestCommandFn)(LodCommand* cmd, u8* visible);

// Header of a draw object in the LOD buffer. The arrays with three entries are
// indexed by LodDrawChain (one command stream per draw chain).
struct LodDrawObject {
    // name-guess
    enum Flag {
        FLAG_ENV_MAP = 0x7,   // environment maps: needs the normal matrix
        FLAG_PROJECTED = 0x8, // projected textures: needs the position matrix
        FLAG_HAS_NODES = 0x10
    };

    u16 mFlags;              // 0x00 Flag
    u16 mTexCount;           // 0x02 texcoord arrays
    u16 mRecordCount;        // 0x04 nodes
    u16 mCommandCounts[3];   // 0x06
    u32 mPosOffset;          // 0x0C vertex arrays, 0 = absent
    u32 mNrmOffset;          // 0x10
    u32 mTexOffset;          // 0x14
    u32 mClrOffset;          // 0x18
    u32 mCommandOffsets[3];  // 0x1C
    u32 mRecordOffset;       // 0x28 LodNode array

    template <typename T> T* getData(u32 offset) { return (T*)((u8*)this + offset); }
};

// name-guess (all command structs): one entry of a draw object's command
// stream. mType indexes sLodDrawCommandTable and sLodTestCommandTable.
struct LodCommand {
    u8 mType;    // 0x00
};

// Start of the display list commands.
struct LodBatchCommand : public LodCommand {
    u8  mPad_01;
    u16 mStartMinute;       // 0x02 time of day it is shown from (minutes)
    u16 mEndMinute;         // 0x04
    u8  mFadeInMinutes;     // 0x06
    u8  mFadeOutMinutes;    // 0x07
    u16 mVtxLayout;         // 0x08 selectLodVtxLayout
    u16 mStateIndex;        // 0x0A
    u32 mDisplayListOffset; // 0x0C from the draw object
    u32 mDisplayListSize;   // 0x10
    u16 mNodeMtx;           // 0x14 LodNode::mMtxSlot of the node
    u16 mFlags;             // 0x16 LodCommandFlag
};

// Display list drawn with the matrix of a node or of the object.
struct LodNodeBatchCommand : public LodBatchCommand {
    u16 mGroup;             // 0x18
    u16 mGroupFadeFrames;   // 0x1A
    u8  mPad_1C[0x24 - 0x1C];
};

// Display list that brings its own matrix and swings.
struct LodSwingBatchCommand : public LodBatchCommand {
    u8  mSwingSet;          // 0x18 set of LODSwing::mChains, times 2
    u8  mSwingChain;        // 0x19 chain of the set for element 0
    u8  mPad_1A[0x1C - 0x1A];
    Mtx mMtx;               // 0x1C
    u16 mGroup;             // 0x4C
    u16 mGroupFadeFrames;   // 0x4E
    u8  mPad_50[0x58 - 0x50];
};

// Start of the billboard commands.
struct LodBillboardCommand : public LodCommand {
    u8  mFlags;             // 0x01 LodCommandFlag
    u16 mCount;             // 0x02 number of billboards
    u16 mStateIndex;        // 0x04
    u16 mVtxLayout;         // 0x06 selectLodVtxLayout
    u16 mStartMinute;       // 0x08 time of day it is shown from (minutes)
    u16 mEndMinute;         // 0x0A
    u8  mFadeInMinutes;     // 0x0C
    u8  mFadeOutMinutes;    // 0x0D
    union {
        struct {
            u8 mSwingSet;   // 0x0E as in LodSwingBatchCommand (LodSwingBillboardCommand)
            u8 mSwingChain; // 0x0F
        };
        u16 mNodeMtx;       // 0x0E matrix of the node (1-based), 0 = of the object
    };
    u16 mGroup;             // 0x10
    u16 mGroupFadeFrames;   // 0x12
    u8  mPad_14[0x18 - 0x14];
};

// One billboard.
struct LodBillboardRec {
    // name-guess
    enum Flag {
        FLAG_MOVES = 0x1  // has mMoveType
    };

    ml::CVec3 mPos;   // 0x00
    f32 mHalfWidth;    // 0x0C
    f32 mTop;   // 0x10
    f32 mViewOffset;   // 0x14
    f32 mBottom;   // 0x18
    u16 mColorIndices[4];// 0x1C..0x22 colour indices
    u8  mTexCoordIndices[4];// 0x24..0x27 texcoord indices
    u8  pad_28;       // 0x28
    u8  mMoveType;   // 0x29 sLodBillboardMoveTable index
    u8  mMtxIndex;   // 0x2A point of the swinging chain it is on
    u8  mFlags;   // 0x2B Flag
};

// Billboards drawn with the matrix of a node or of the object.
struct LodNodeBillboardCommand : public LodBillboardCommand {
    u8 mPad_18[0x1C - 0x18];

    // The billboards (mCount) follow the command, then the next command.
    LodBillboardRec* getRecords() { return (LodBillboardRec*)(this + 1); }
};

// Billboards that bring their own matrix and swing.
struct LodSwingBillboardCommand : public LodBillboardCommand {
    Mtx mMtx;                 // 0x18

    // The billboards (mCount) follow the command, then the next command.
    LodBillboardRec* getRecords() { return (LodBillboardRec*)(this + 1); }
};

// Draw object renderer: walks the command stream of a draw object through
// sLodDrawCommandTable (draw) or sLodTestCommandTable (visibility test). (name-guess)
class LODObjectDraw {
public:
    static LodCommand* drawNodeBillboards(LodCommand* cmd);
    static s32 isObjectShown(LodDrawObject* obj);
    static LodCommand* drawSwingBillboards(LodCommand* cmd);
    static LodCommand* drawUprightNodeBillboards(LodCommand* cmd);
    static LodCommand* drawUprightSwingBillboards(LodCommand* cmd);
    static LodCommand* drawSwingBatch(LodCommand* cmd);
    static LodCommand* drawNodeBatch(LodCommand* cmd);
    static LodCommand* testNodeBatch(LodCommand* cmd, u8* visible);
    static LodCommand* testSwingBatch(LodCommand* cmd, u8* visible);
    static LodCommand* testNodeBillboards(LodCommand* cmd, u8* visible);
    static LodCommand* testSwingBillboards(LodCommand* cmd, u8* visible);
    static void moveWithWanderPoint(ml::CVec3* pos, ml::CVec3* corner, LodBillboardRec* rec, s32 index);
    static void swingUpperEdge(ml::CVec3* pos, ml::CVec3* corner, LodBillboardRec* rec, s32 index);
    static void swingLowerEdge(ml::CVec3* pos, ml::CVec3* corner, LodBillboardRec* rec, s32 index);
    static void updateColiMatrices(u32 typeIndex, const LODElemDesc* elem, u8 moverIndex);
    static void drawObject(LodDrawObject* obj, LODElemDesc* elem);
};

} // namespace LOD

// [.data] record dispatch tables (defined in LODObjectDraw.cpp).
extern LOD::LodDrawCommandFn sLodDrawCommandTable[];
extern LOD::LodTestCommandFn sLodTestCommandTable[];
extern LOD::LodBillboardMoveFn sLodBillboardMoveTable[];
