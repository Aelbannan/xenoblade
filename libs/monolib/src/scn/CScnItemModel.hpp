#pragma once

class CScnItemAnim;

#include <types.h>
#include <monolib/scn/CScnItem.hpp>
#include "libs/monolib/src/scn/IScnPolyShadow.hpp"
#include "libs/monolib/src/scn/IEffectAct.hpp"
#include "monolib/scn/IScnItemModelCallback.hpp"
#include "libs/monolib/src/scn/CScnChrAnm.hpp"
#include "monolib/math/CAABB.hpp"
#include "monolib/math/CSphere.hpp"
#include "monolib/math/CAttrTransform.hpp"
#include "monolib/util/CFlag.hpp"
#include "monolib/util/resvector.hpp"
#include "monolib/scn/CScnEnvLgtData.hpp"
#include <nw4r/g3d/res/g3d_resfile.h>


class CScnItemPool;
class CScnItemModel;
class CScnItemModelNw4r;

// Bits of CScnItemModel::mFlags; the names are guesses.
enum ScnModelFlag {
    SCN_MODEL_OWN_LIGHT = 0x1, // lit by mEnvLight, not by the scene's lights
    SCN_MODEL_VISIBLE = 0x2,
    SCN_MODEL_HAS_BLOOM_NODES = 0x4,
    SCN_MODEL_HAS_DYNAMICS = 0x8,
    SCN_MODEL_MONOCHROME = 0x10,
    SCN_MODEL_ATTACHED = 0x20,     // in mAttached of its owner
    SCN_MODEL_ANIM_STARTED = 0x80, // since the last draw
    SCN_MODEL_COUPLED = 0x100,
    SCN_MODEL_FIRST_ANIM = 0x200, // the animation started since the last draw is the first one
    SCN_MODEL_FADE_MATERIALS = 0x400, // the materials are set up for a transparency
    SCN_MODEL_DEPTH_FIRST = 0x800,    // drawn into the depth buffer before the colour
    SCN_MODEL_IN_DRAW_GROUP = 0x1000,
    SCN_MODEL_WHOLE_FRAMES = 0x2000, // animations advance by whole frames
    SCN_MODEL_BIT_4000 = 0x4000, // set by setLeafFlag4000; only passed on to coupled models
    SCN_MODEL_FADED_OUT = 0x8000,
    SCN_MODEL_CULLED = 0x10000,
    SCN_MODEL_TIME_STOPPED = 0x20000,
    SCN_MODEL_DYNAMICS_OFF = 0x80000,
    SCN_MODEL_DYNAMICS_RESTART = 0x100000, // the dynamics restart with every new animation
    SCN_MODEL_HIDDEN = 0x200000,
    SCN_MODEL_NO_OCCLUSION = 0x400000, // too large or too important for the occluder test
    SCN_MODEL_BIND_FAILED = 0x800000,
    SCN_MODEL_LIGHT_UPDATE = 0x1000000, // mEnvLight follows the position
    SCN_MODEL_HIDDEN_BY_CULLING = 0x2000000,
    SCN_MODEL_TAKEN_OUT = 0x4000000, // not in a draw group because it is hidden
    SCN_MODEL_HIDE_WHEN_CULLED = 0x8000000,
    SCN_MODEL_SWING_NODES = 0x10000000,
    SCN_MODEL_ALWAYS_SCALED = 0x20000000, // see CScnEffectActNw4r::isScaled()
    SCN_MODEL_MTX_READY = 0x40000000,     // the world matrices have been calculated
    SCN_MODEL_STOP_ONE_FRAME = 0x80000000 // no animation in the next update
};

// Bits of CScnItemModel::mFlags2; the names are guesses.
enum ScnModelFlag2 {
    SCN_MODEL2_LOOK_HEAD = 0x1,
    SCN_MODEL2_LOOK_SPINE = 0x2,
    SCN_MODEL2_PARTS_FULL_SPEED = 0x4, // blinking, dynamics and swinging nodes ignore mAnimSpeed
    SCN_MODEL2_FRAME_SET = 0x8,        // setAnimFrame() moved the animation
    SCN_MODEL2_LIGHT_MODE_0 = 0x10,    // setFixedLight() uses this mode
    SCN_MODEL2_LIGHT_MODE_1 = 0x20,
    SCN_MODEL2_LIGHT_MODE_2 = 0x40,
    SCN_MODEL2_NO_CULLING = 0x80,
    SCN_MODEL2_SUPPRESSED = 0x100,    // hidden like SCN_MODEL_HIDDEN, by a second owner
    SCN_MODEL2_TEX_OWN_SPEED = 0x200, // the texture animations follow mAnimSpeed
    SCN_MODEL2_CULL_TESTED = 0x400,
    SCN_MODEL2_COUPLED_TO_OWNER = 0x800, // is mCoupled of another model
    SCN_MODEL2_KEEP_DYNAMICS = 0x1000    // the dynamics are not reset while nothing is drawn
};

// A bone of a scene model that has a bounding volume, with its visibility. The bone is drawn while
// all of NODE_ON, NODE_BLOOM_PASS and NODE_VISIBLE are set.
struct CScnItemModelNode {
    // The names are guesses.
    enum {
        NODE_ON = 0x1,
        NODE_BLOOM = 0x2,      // "bloom" is in its user data
        NODE_BLOOM_PASS = 0x4, // drawn in the pass that is running
        NODE_VISIBLE = 0x8     // see CScnItemModel::setNodeVisible()
    };

    CScnItemModelNode(u16 nodeId, u16 nodeFlags) : id(nodeId), flags(nodeFlags) {}

    u16 id;        // 0x00 node id
    CFlag16 flags; // 0x02
};

/**
 * CScnItemModel - scene model item (kind 1): the common base of the nw4r model items.
 *
 * A model can carry others: up to four attached ones (mAttached) and up to four linked to one of
 * its nodes (mNodeLinked). A coupled model (mCoupled) takes over the animation: its bones drive
 * those of the same name here, and what sets or reads the animation goes to the last model of the
 * mCoupled chain. Most setters are passed on to all of them.
 *
 * bindResource, linkToNamedNode and unlinkFromNode have empty bodies in CREvtModelObj.cpp and
 * CModelDisp.cpp. The virtual names are guesses.
 */
class CScnItemModel : public CScnItem {
public:
    CScnItemModel(CScn* pParent, nw4r::g3d::ResFileData* resData);
    // Creates the nw4r model item of the index-th model of a file (name-guess).
    static CScnItemModel* create(CScn* scene, nw4r::g3d::ResFileData* data, s32 drawGroup, u32 enable, int index);
    // Creates the model item of the first model and returns its effect table (name-guess).
    static IEffectAct* createEffectAct(CScn* scene, nw4r::g3d::ResFileData* data, u32 drawGroup);
    virtual ~CScnItemModel(); // 0x08

    virtual void update();                                                             // 0x0C
    virtual void* getResData() { return mResFileData; }                                // 0x1C
    // For setShadowType. (name-guess)
    enum ShadowType { SHADOW_NONE = 0, SHADOW_ROUND = 1 };

    // The nodes that have a bounding volume, by index in mNodes or by name.
    virtual u32 getNodeCount() = 0;                                                    // 0x20
    virtual const char* getNodeName(u32 index) const = 0;                              // 0x24
    virtual void setNodeVisible(const char* name, u32 visible);                        // 0x28
    virtual bool isNodeVisible(const char* name);                                      // 0x2C
    virtual void setNodeVisibleAt(u32 index, u32 visible);                             // 0x30
    virtual bool isNodeVisibleAt(u32 index);                                           // 0x34
    virtual bool hasNode(const char* name) const = 0;                                  // 0x38
    // All nodes of the resource. getNodeId returns -1 when there is no such node.
    virtual nw4r::math::MTX34* getNodeMtx(const char* name) = 0;                       // 0x3C
    virtual nw4r::math::MTX34* getNodeMtxAt(u32 nodeId) = 0;                           // 0x40
    virtual int getNodeId(const char* name) const = 0;                                 // 0x44
    // 0 opaque to 1 invisible.
    virtual void setTransparency(float transparency);                                  // 0x48
    virtual float getTransparency();                                                   // 0x4C
    virtual void setShadowType(u32 type);                                              // 0x50
    // Whether the resource gives the shadow sizes of the bones.
    virtual bool hasShadowTable() { return false; }                                    // 0x54
    virtual void setTalking(int talking, int reset) = 0;                               // 0x58
    virtual void setMouthScale(f32 scale) = 0;                                         // 0x5C
    virtual u32 isTalking() = 0;                                                       // 0x60
    virtual void setEyeState(u32 state) = 0;                                           // 0x64 CMdlAnmEye::EyeState
    virtual int getEyeState() = 0;                                                     // 0x68
    virtual void setLookTarget(const ml::CVec3* target) = 0;                           // 0x6C
    virtual void setLookLimits(f32 pitch, f32 yaw) = 0;                                // 0x70 radians
    // Whether the model hangs on another one or is coupled.
    virtual bool isLinked() = 0;                                                       // 0x74
    // Resolves the resource's references (textures) from the file of another model.
    virtual void bindResource(CScnItemModel* source);                                  // 0x78
    virtual void rebindResource() {}                                                   // 0x7C
    virtual void setSuppressed(u32 enable);                                            // 0x80
    virtual void setHidden(u32 enable);                                                // 0x84
    virtual void setHideWhenCulled(int enable);                                        // 0x88
    // Ambient colour of the materials, of all or of one light set.
    virtual void setAmbient(const f32* rgb);                                           // 0x8C
    virtual int setLightSetAmbient(const f32* rgb, s32 lightSet);                      // 0x90
    virtual void setEnvAmbient(const ml::CVec3* color);                                // 0x94
    virtual void restoreAmbient();                                                     // 0x98
    virtual void setFixedLight(u32 defaultMode, u32 keepState);                        // 0x9C
    virtual void clearFixedLight() = 0;                                                // 0xA0
    // Hands the visibility of the nodes to the scene object.
    virtual void updateNodeVisibility(u32 enable) = 0;                                 // 0xA4
    virtual IEffectAct* getEffectAct() = 0;                                            // 0xA8
    virtual int attach(CScnItemModel* model);                                          // 0xAC
    virtual int couple(CScnItemModel* model);                                          // 0xB0
    virtual void setMonochrome(u32 enable);                                            // 0xB4
    virtual void uncouple() = 0;                                                       // 0xB8
    virtual int vfuncBC() { return 1; }                                                // 0xBC
    // Links a model to a node of this one, at an offset from it when mtx is not null.
    virtual int linkToNode(CScnItemModel* other, u32 nodeId, const ml::CMat34* mtx) { return 0; }       // 0xC0
    virtual int linkToNamedNode(CScnItemModel* other, const char* name, const ml::CMat34* mtx); // 0xC4
    virtual int unlinkFromNode(CScnItemModel* other);                                  // 0xC8
    // Releases what the model holds; it is out of the scene afterwards.
    virtual void releaseParts();                                                       // 0xCC
    // After the scene root has calculated the frame.
    virtual void lateUpdate();                                                         // 0xD0
    virtual void onAttached(CScnItemModel* owner);                                     // 0xD4
    virtual void onCoupled(CScnItemModel* model);                                      // 0xD8

    // Animation of the last model of the mCoupled chain.
    u32 playChrAnim(CScnItemAnim* anim, int index, u16 blendFrames, s32 movesModel, bool withSub, u32 startFrame);
    u32 crossfadeChrAnim(CScnItemAnim* anim, int index, u16 frames, s32 startFrame);
    void releaseChrAnim(CScnItemAnim* anim);
    bool isAnimPlaying() const;
    bool isFirstAnimSet();
    bool isAnimLooping();
    void setAnimSpeed(f32 speed);
    f32 getAnimSpeed();
    void setAnimFrame(float frame);
    float getAnimFrame();
    float getAnimFrameNum();
    f32 getSubAnimFrame();
    float getSubAnimFrameNum();
    bool isAnimAtEnd();
    bool isSubAnimAtEnd();
    // The layer of crossfadeChrAnim() drives the nodes below this one.
    void setSubAnimNode(const char* name);
    void setLeafFlag4000(u32 enable);
    ml::CAttrTransform* getTransform();

    // Settings of the whole model tree.
    void setVisible(u32 enable);
    void setOwnLight(u32 enable);
    void setLightUpdate(u32 enable);
    void setDynamicsOff(u32 enable);
    void setDynamicsRestart(u32 enable);
    void setWholeFrames(u32 enable);
    void setEnvLight(CScnEnvLgtData* light);

    // Leaves only the nodes marked for the bloom pass, or all of them. Returns whether there is
    // something to draw.
    int setBloomNodesOnly(u32 enable);
    void clearModelRefs(CScnItemModel* model);
    void setHiddenByCulling(u32 enable);
    void setLookParts(u32 head, u32 spine);
    void addCallback(IScnItemModelCallback* callback);
    void removeCallback(IScnItemModelCallback* callback);
    // Load a model and attach or couple it.
    u32 attachModel(nw4r::g3d::ResFileData* data);
    u32 coupleModel(nw4r::g3d::ResFileData* data);

    void setDynamicsSteps(u32 steps);
    u32 getDynamicsSteps() const { return mDynamicsSteps; }

    // Drawn this frame.
    bool isDrawn() const {
        bool drawn = false;
        if (mFlags.test(SCN_MODEL_VISIBLE) && !mFlags.test(SCN_MODEL_FADED_OUT) && !mFlags.test(SCN_MODEL_CULLED)) {
            drawn = true;
        }
        return drawn;
    }
    bool isShown() const { return mFlags.test(SCN_MODEL_VISIBLE) && !mFlags.test(SCN_MODEL_FADED_OUT); }
    bool isVisible() const { return mFlags.test(SCN_MODEL_VISIBLE); }
    bool hasDynamics() const { return mFlags.test(SCN_MODEL_HAS_DYNAMICS); }
    bool isAnimStarted() const { return mFlags.test(SCN_MODEL_ANIM_STARTED); }
    bool isTimeStopped() const { return mFlags.test(SCN_MODEL_TIME_STOPPED); }
    bool isDynamicsOff() const { return mFlags.test(SCN_MODEL_DYNAMICS_OFF); }
    bool isDynamicsRestart() const { return mFlags.test(SCN_MODEL_DYNAMICS_RESTART); }

    CScnChrAnm mChrAnim;                    // 0x00C
    ml::CAttrTransform mTransform;          // 0x1F8
    ml::CSphere mBound;                     // 0x2DC bounding sphere in world space
    ml::CAABB mBox;                         // 0x2EC bounding box of the resource
    ml::CVec3 mScale;                       // 0x304
    ml::CVec3 mPos;                         // 0x310 world position, see lateUpdate()
    CScnEnvLgtData mEnvLight;               // 0x31C
    CFlag32 mFlags;                         // 0x7A4 ScnModelFlag
    CFlag32 mFlags2;                        // 0x7A8 ScnModelFlag2
    f32 mBaseRadius;                        // 0x7AC radius of mBound at scale 1
    f32 mAnimSpeed;                         // 0x7B0
    CScnItemModel* mAttached[4];            // 0x7B4
    CScnItemModel* mCoupled;                // 0x7C4
    CScnItemModel* mOwner;                  // 0x7C8 model this one is attached to; mCoupled after onCoupled()
    ml::CVec3 mDeltaTrans;                  // 0x7CC movement of the root node in the frame
    ml::CVec3 mDeltaRot;                    // 0x7D8
    nw4r::g3d::ResFileData* mResFileData;   // 0x7E4
    u32 mDynamicsSteps;                     // 0x7E8 steps of the dynamics in the next frame
    IScnPolyShadow* mPolyShadow;            // 0x7EC
    IScnItemModelCallback* mCallbacks[0xC]; // 0x7F0
    int mCallbackCount;                     // 0x820
    resvector<CScnItemModelNode> mNodes;    // 0x824
    CScnItemModel* mNodeLinked[4];          // 0x834
    ml::CMat34* mNodeLinkMtx[4];            // 0x844 matrices of the nodes mNodeLinked are linked to
    CScnItemModel* mNodeOwner;              // 0x854 model whose node this one is linked to
    f32 mTransparency;                      // 0x858
    u32 mPoolFlags;                         // 0x85C POOL_ bits
    u32 mPoolUsed;                          // 0x860
    u8 mPool[0xC00];                        // 0x864 for the small buffers of the model
};

// Defined in CScnItemModelNw4r.cpp. Both creators return null when the scene is busy, has no room for
// the model, or the file is invalid.

// drawGroup: draw group of the scene root (-1: the default one). flags: CScnItemModelNw4r::BuildFlag.
CScnItemModelNw4r* createScnItemModelNw4r(CScn* scene, nw4r::g3d::ResFileData* resFileData, u32 drawGroup,
                                          u32 enable, int index, u32 flags);
IEffectAct* createEffectActNw4r(CScn* scene, nw4r::g3d::ResFileData* resFileData, u32 drawGroup);
// Transform of node `name` in the model's animation at `frame`.
nw4r::g3d::ChrAnmResult* evalModelNodeAnim(CScnItemModel* model, const char* name, f32 frame);
// Animation frames per video frame. (name-guess)
float getFrameStep();
