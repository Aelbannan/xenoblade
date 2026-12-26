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

// Fades of the element that is drawn (LODElemDraw.cpp). The first three
// return 0 when it is shown and set its fade alpha; times are seconds of the day,
// a range may pass midnight.
s32 updateLodFade(u32 flags);
s32 getLodFadeRatio(s32 group, u32 frames);
s32 applyLodTimeFade(s32 start, s32 end, s32 fadeIn, s32 fadeOut);
bool isLodTimeInRange(s32 start, s32 end);

void selectLodTexCoord(s32 value);
void uploadLodMatrix(s32 index, s32 offset, const f32 (*mtx)[3][4]);
void bindLodVertexArrays(s32 count);

namespace LOD {
struct LodDrawObject;
}

// name-guess: LodStateFlags
enum LodStateFlag {
    LOD_STATE_NEW_OBJECT = 0x1,    // the matrices of its nodes are not set up
    LOD_STATE_ARRAYS = 0x2,        // vertex arrays of the file are set
    LOD_STATE_SWING_MTX = 0x4,     // LodMatrixCacheSlot is loaded
    LOD_STATE_LOOK_1 = 0x8,        // alternative looks that are shown
    LOD_STATE_LOOK_2 = 0x10,
    LOD_STATE_LOOK_ANY = 0x20,
    LOD_STATE_GROUP_FADE = 0x40,   // the element changes its group
    LOD_STATE_GROUP_FADING = 0x80  // and the fade is not over
};

// name-guess: sLodDrawFlags
enum LodDrawFlag {
    LOD_DRAW_ARRAYS = 0x1,        // vertex arrays are set
    LOD_DRAW_FADED = 0x2,         // sAmbientAlpha is not 255
    LOD_DRAW_ELEMENT_ALPHA = 0x4  // sAmbientAlphaScale is used
};

// name-guess: flags of a draw command (LodBatchCommand, LodBillboardCommand, LODBillboard).
// "Look": the alternative looks of the map, LODManager::mChannels.
enum LodCommandFlag {
    LOD_COMMAND_TIME_RANGE = 0x2,  // is shown at a time of day
    LOD_COMMAND_NEAR_FADE = 0x4,   // fades out near the camera
    LOD_COMMAND_NOT_LOOK_1 = 0x8,  // not shown with an alternative look
    LOD_COMMAND_NOT_LOOK_2 = 0x10,
    LOD_COMMAND_LOOK_1 = 0x20,     // only shown with an alternative look
    LOD_COMMAND_LOOK_2 = 0x40,
    LOD_COMMAND_GROUP = 0x80       // belongs to a group
};

// name-guess: how an element is drawn (applyLodRecState).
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

    u16 mTexSelIndex;  // texture-selector table index
    u16 mTexCount;  // texture/stage count
    u8 mBlendMode;   // blend-mode table select
    u8 mCullMode;   // cull mode
    u8 mAlphaCompare;   // channel-control table select
    u8 mFogId;   // fog id
    u8 mTevScale;   // TEV scale for the extra combiner stage
    u8 mAmbientMode;   // texcoord handler index
    u8 mLightMode;   // texture / light index
    u16 mFlags;  // Flag
    u8 pad_0E[0x10 - 0x0E];
    GXColor mMatColor;  // material colour
    GXColor mAmbColor;  // ambient colour
    f32 mTexLodBias;  // texture LOD bias
    u16 mIndTexMtx;  // indirect-texture matrix index
    u16 mAlphaCurve;  // fade-distance cache index
    u8 pad_20[0x2C - 0x20];
};

// Indirect-texture matrix entry (stride 0x24).
struct LodIndTexMtxEntry {
    f32 mScaleS;
    f32 mScaleT;
    u8 pad_08[0x24 - 0x08];
};

// Texture selector record consumed by buildLodTexObj.
struct LodTexSel {
    // name-guess
    enum Flag {
        FLAG_NAMED = 0x10,    // texture of the model of LODManager::attachSceneObjects
        FLAG_ANIMATED = 0x20, // has mTexAnim
        FLAG_INDIRECT = 0x40
    };

    u16 mTexIndex;  // texture index
    u16 mPlttIndex;  // palette index
    u8 mTexGen;   // render-state dispatch index
    u8 mTevSetup;   // TEV stage setup index
    u8 mKonstColor;   // TEV constant-colour select
    u8 mFlags;   // Flag; bits 0-1 and 2-3: wrap modes
    u16 mTexMtx;  // texture matrix index (LODElemDraw::dispatchLodPair)
    u16 mTexAnim;
};

// State of the draw code (LODElemDraw.cpp, LODGXState.cpp).
extern const u32 sLodMask;                    // flags of a command that can hide it
extern LODFileHeader* LodBufferBase;          // current file
extern ml::CVec3 sLodCameraRight;
extern ml::CVec3 sLodCameraUp;
extern ml::CVec3 sLodCameraEyePos;
extern ml::CMat34 sLodFixedViewMatrix;        // world to camera
extern ml::CMat34 LodViewMatrix;              // element to world
extern f32 LodFadeScalars[4];                 // alternative looks of the map (LODManager::mChannels)
extern ml::CMat34 LodMatrixWorkArea[8];       // nodes of the draw object
extern ml::CMat34 LodBillboardMatrixTable[8]; // camera to node
extern ml::CCol4 sAmbientScaleLut;            // light colours of the scene
extern ml::CCol4 sAmbientAltScaleLut;
extern int sLodAttnFnTable[3];                // GXAttnFn of each light group
extern int sLodDiffuseFnTable[3];             // GXDiffuseFn of each light group
extern ml::CMat34 sLodFogRamp;                 // normal to sphere map coordinate
extern ml::CMat34 sLodFixedTexMtx;          // camera projection texture matrix
extern ml::CMat34 LodFixedMatrixTable;       // camera to element
extern LOD::LodDrawObject* LodCurrentObject;  // draw object
extern u8* LodTexCoordArray;                // of the file
extern u8* LodColorArray;                   // of the file
extern LODTypeDesc* LodTypeDescs;     // type descriptors
extern LODElemDesc* LodElemDescs;         // element descriptors
extern nw4r::g3d::ResFile* LodCurrentResFile;               // textures
extern LOD::LODG3dMgr* LodObjectRecords;                // lights and blocks
extern const u16* LodMatrixIndexTable;      // element index -> LodMatrixDataTable index
extern LODAnimElem* LodMatrixDataTable;        // animated elements
extern s32 LodTexcoordHighWater;            // texture coordinate arrays set so far
extern s32 LodObjectIndex;                  // draw pass
extern s32 LodMatrixCacheSlot;              // last uploadLodMatrix
extern const Mtx* LodMatrixCachePtr;
extern s32 LodMatrixSlotBias;               // index of the element
extern f32 LodNodeMtxFrame;               // frame of LodMatrixWorkArea
extern s32 LodFadeAlpha;                    // LODElem::mNearAlpha
extern LOD::LODSwing* LodMatrixRecordBase; // swinging and wandering points
extern u32 LodStateFlags;                   // LodStateFlag
extern u32 LodCurrentRecordId;
extern s32 LodTimeOfDay;                    // in seconds
extern u32 LodFadeGroupA;                   // current group
extern u32 LodFadeGroupB;                   // previous group
extern u32 LodFadeGroupValue;               // frames since the change
extern s16 LodNormalStride;                 // size of a normal
extern s32 sLastTexCoordSel;                // last selectLodTexCoord value
extern s32 sLastStateRec;                   // last applied state record
extern s32 sLastBlendRec;                   // last applied blend record
extern s32 sLastColorChanMode;
extern s32 sLastAlphaChanMode;
extern f32 sAmbientIntensityScale;
extern u32 sLodDrawFlags;                   // LodDrawFlag
extern u32 sLodLightMask0;
extern u32 sLodLightMask1;
extern u32 sLodLightMask2;
extern u32 sLodTevStageMask;                // indirect TEV stages in use
extern s32 sLastFogIndex;
extern f32 sLastLodFrame;
extern u32 sLodTexCoordFnBase;              // texcoord handler table base (0 or 6)
extern f32 sAmbientAlphaScale;
extern const nw4r::g3d::ResTexPlttInfo* sLodTexPlttInfo;                 // textures of the named texture group
extern LOD::LODG3dMgr* sLodG3dMgr;                      // current LODG3dMgr
extern s32 sAmbientAlpha;
extern s32 sCachedCurrentMtx;
extern LodStateRec* LodStateRecords;
extern LodTexSel* LodTexSelRecords;
extern LodIndTexMtxEntry* LodIndTexMtxRecords;
namespace LOD {

// Moves a billboard with the swinging and wandering points
// (sLodBillboardPosFuncTable, indexed by LodDrawRec::mMoveType).
struct LodDrawRec;
typedef void (*LodBillboardPosFn)(ml::CVec3* pos, ml::CVec3* corner, LodDrawRec* rec, s32 index);

struct LodCommand;

// Draws a stream command (indexed by its type); returns the next command.
typedef LodCommand* (*LodDrawCommandFn)(LodCommand* cmd);

// Sets `visible` when a stream command (indexed by its type) is shown at the
// current time of day; returns the next command.
typedef LodCommand* (*LodCullCommandFn)(LodCommand* cmd, u8* visible);

// Header of a draw object in the LOD buffer. The arrays with three entries are
// indexed by LodObjectIndex (one command stream per draw pass).
struct LodDrawObject {
    // name-guess
    enum Flag {
        FLAG_HAS_NODES = 0x10
    };

    u16 mFlags;              // 0x00 Flag; bits 0-3: texture matrix
    u16 mTexCount;           // 0x02 texcoord arrays
    u16 mRecordCount;        // 0x04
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
// stream. mType indexes sLodBatchDrawFuncTable and sLodCullFuncTable.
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
    u16 mTexCoordSel;       // 0x08
    u16 mStateIndex;        // 0x0A
    u32 mDisplayListOffset; // 0x0C from the draw object
    u32 mDisplayListSize;   // 0x10
    u16 mNodeMtx;           // 0x14 matrix of the node (1-based), 0 = of the object
    u16 mFlags;             // 0x16 LodCommandFlag
};

// Display list drawn with the matrix of a node or of the object.
struct LodNodeBatchCommand : public LodBatchCommand {
    u16 mGroup;             // 0x18
    u16 mGroupFadeFrames;   // 0x1A
    u8  mPad_1C[0x24 - 0x1C];
};

// Display list that brings its own matrix and swings.
struct LodMtxBatchCommand : public LodBatchCommand {
    u8  mMtxSet;            // 0x18
    u8  mMtxElem;           // 0x19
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
    u16 mTexCoordSel;       // 0x06
    u16 mStartMinute;       // 0x08 time of day it is shown from (minutes)
    u16 mEndMinute;         // 0x0A
    u8  mFadeInMinutes;     // 0x0C
    u8  mFadeOutMinutes;    // 0x0D
    union {
        struct {
            u8 mMtxSet;     // 0x0E (LodMtxBillboardCommand)
            u8 mMtxElem;    // 0x0F
        };
        u16 mNodeMtx;       // 0x0E matrix of the node (1-based), 0 = of the object
    };
    u16 mGroup;             // 0x10
    u16 mGroupFadeFrames;   // 0x12
    u8  mPad_14[0x18 - 0x14];
};

// One billboard.
struct LodDrawRec {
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
    u8  mMoveType;   // 0x29
    u8  mMtxIndex;   // 0x2A billboard matrix index
    u8  mFlags;   // 0x2B Flag
};

// Billboards drawn with the matrix of a node or of the object.
struct LodNodeBillboardCommand : public LodBillboardCommand {
    u8 mPad_18[0x1C - 0x18];

    // The billboards (mCount) follow the command, then the next command.
    LodDrawRec* getRecords() { return (LodDrawRec*)(this + 1); }
};

// Billboards that bring their own matrix and swing.
struct LodMtxBillboardCommand : public LodBillboardCommand {
    Mtx mMtx;                 // 0x18

    // The billboards (mCount) follow the command, then the next command.
    LodDrawRec* getRecords() { return (LodDrawRec*)(this + 1); }
};

// Draw object renderer: walks the command stream of a draw object through
// sLodBatchDrawFuncTable (draw) or sLodCullFuncTable (visibility test). (name-guess)
class LODObjectDraw {
public:
    static LodCommand* drawLodBillDual(LodCommand* cmd);
    static s32 dispatchLodRecords(LodDrawObject* obj);
    static LodCommand* drawLodBillNorm(LodCommand* cmd);
    static LodCommand* drawLodBillView1C(LodCommand* cmd);
    static LodCommand* drawLodBillView48(LodCommand* cmd);
    static LodCommand* renderLodBatchAlt(LodCommand* cmd);
    static LodCommand* renderLodBatch(LodCommand* cmd);
    static LodCommand* cullLodRecordA(LodCommand* cmd, u8* visible);
    static LodCommand* cullLodRecordB(LodCommand* cmd, u8* visible);
    static LodCommand* cullLodEntry(LodCommand* cmd, u8* visible);
    static LodCommand* cullLodEntryAlt(LodCommand* cmd, u8* visible);
    static void copySpawnPos(ml::CVec3* pos, ml::CVec3* corner, LodDrawRec* rec, s32 index);
    static void transformSpawnPos(ml::CVec3* pos, ml::CVec3* corner, LodDrawRec* rec, s32 index);
    static void transformSpawnPosAlt(ml::CVec3* pos, ml::CVec3* corner, LodDrawRec* rec, s32 index);
    static void submitLodBillMtx(u32 idx, const LODElemDesc* elem, u8 moverIndex);
    static void dispatchLodRecord(LodDrawObject* obj, LODElemDesc* elem);
};

} // namespace LOD

// [.data] record dispatch tables (defined in LODObjectDraw.cpp).
extern LOD::LodDrawCommandFn sLodBatchDrawFuncTable[];
extern LOD::LodCullCommandFn sLodCullFuncTable[];
extern LOD::LodBillboardPosFn sLodBillboardPosFuncTable[];
