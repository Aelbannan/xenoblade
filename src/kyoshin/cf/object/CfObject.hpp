#pragma once

class CActInput;

#include <types.h>
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/MathConstants.hpp"

namespace ml { struct CMat34; }

// Shared move-rate scale word handed out by the base CfObject slot 0x138.
extern f32 gObjectMoveRateScale;

namespace cf {

    class CfObjectModel;
    class CfObjectImpl;

    //size: 0x90
    class CfObject : public CObjectParam {
    public:
        // Kinds of objects, the low half of mKindFlags. UnkClass_805764CC::spawnMaskedObject
        // makes one class for each; the names are what the scripts call them
        // (plugin/ocUnit.cpp isPC, isENE, isNPC, getTargetOC).
        enum ObjectKind {
            KIND_PC = 0x2,       // CfObjectPc
            KIND_ENE = 0x4,      // CfObjectEne
            KIND_NPC = 0x8,      // CfObjectNpc
            KIND_EFFECT = 0x20,  // CfObjectEff
            KIND_OBJ = 0x80,     // CfObjectObj
            KIND_TBOX = 0x100,   // CfObjectTbox
            KIND_MAP = 0x200,    // CfObjectMap
            KIND_POINT = 0x4000, // CfObjectPoint
            KIND_ATTR = 0x8000   // CfObjectColl
        };

        // Bits of mObjectFlags. Where a script command sets the bit, the comment names it.
        enum ObjectFlag {
            OBJ_ANIM_READY = 0x4,             // name-guess: model and motion are set up
            OBJ_KEEP_POS = 0x10,              // name-guess: the setup leaves the position alone
            OBJ_FADE_REMOVE = 0x20,           // fades out before it is removed
            OBJ_REMOVE = 0x40,                // is removed with the next update of the list
            OBJ_PUT_ON_GROUND = 0x100,        // the setup puts it on the ground
            OBJ_FADE_IN = 0x400,
            OBJ_FADE_OUT = 0x800,
            OBJ_APPEAR = 0x2000,              // setAppearAlpha rises to 1
            OBJ_DISAPPEAR = 0x4000,           // setAppearAlpha falls to 0
            OBJ_DYNAMICS_RESET_OFF = 0x8000,  // setDyRstOff
            OBJ_SHADOW = 0x20000,             // dispShadow
            OBJ_VISIBLE = 0x100000,           // dispOn, dispOff
            OBJ_WEAPON_VISIBLE = 0x200000,    // dispWeapon
            OBJ_DRAW_ENABLED = 0x400000,      // setDrawEnabled
            OBJ_GRAVITY_OFF = 0x1000000,      // setGravity
            OBJ_POS_LOCKED = 0x2000000,       // setPosLocked
            OBJ_LOAD_FIRST = 0x4000000,       // name-guess: its files are read before others
            OBJ_FADE_IN_LOCKED = 0x10000000,  // fadeIn does nothing
            OBJ_IN_SCRIPT = 0x40000000        // name-guess: a script object holds it; survives release
        };

        // Bits of mLoadFlags: a request, then the parts that are asked for.
        enum LoadFlag {
            LOAD_REQUEST = 0x1,
            LOAD_UNLOAD = 0x2,
            LOAD_MOTION = 0x10,
            LOAD_MODEL = 0x20,
            LOAD_WEAPON0 = 0x1000,
            LOAD_WEAPON1 = 0x2000,
            LOAD_BATTLE_MOTION = 0x10000,
            LOAD_WEAPON_MOTION = 0x20000,
            LOAD_EFFECT = 0x40000,
            LOAD_SOUND = 0x200000
        };

        int isPcKind();  // mKindFlags bit 1 (out of line in CfCam.cpp)
        int isEneKind() { return (mKindFlags >> 2) & 1; }
        int testKindBit27() { return (mKindFlags >> 27) & 1; }
        // mKindFlags / mObjectFlags / mLoadFlags flag accessors. Retail emits the copy of the mask
        // function right after testLoadBit27 and requestUnload, which go through it.
        int isEffectKind() { return (mKindFlags >> 5) & 1; }
        int testKindBit6() { return (mKindFlags >> 6) & 1; }
        u32 isObjKind() { return (mKindFlags >> 7) & 1; }
        int isTboxKind() { return (mKindFlags >> 8) & 1; }
        int isMapKind() { return (mKindFlags >> 9) & 1; }
        int isPointKind() { return (mKindFlags >> 14) & 1; }
        int isAttrKind() { return (mKindFlags >> 15) & 1; }
        int testKindBit16() { return (mKindFlags & 0x10000) != 0; }
        int testKindBit26() { return (mKindFlags >> 26) & 1; }
        u32 testKindBit31() { return (mKindFlags >> 31) & 1; }
        int isNpcKind() { return (mKindFlags >> 3) & 1; }
        int testLoadFlags(u32 mask) { return (mLoadFlags & mask) != 0; }
        u32 testLoadBit27() { return testLoadFlags(0x08000000); }
        int isRemoveRequested() { return (mObjectFlags >> 6) & 1; }
        int testObjectFlags(u32 mask) { return (mObjectFlags & mask) != 0; }
        u32 getLoadFlags(u32 mask) { return mask & mLoadFlags; }
        void requestLoad() {
            mLoadFlags &= ~LOAD_UNLOAD;
            addLoadFlags(LOAD_REQUEST);
        }
        void requestUnload() {
            mLoadFlags &= ~LOAD_REQUEST;
            addLoadFlags(LOAD_UNLOAD);
        }
        void requestRemove() { mObjectFlags |= OBJ_REMOVE; }
        void requestFadeRemove() { mObjectFlags |= OBJ_FADE_REMOVE | OBJ_REMOVE; }
        void addLoadFlags(u32 mask) { mLoadFlags |= mask; }
        // A const read: retail reloads +0x68
        // for the later read-modify-write (fadeIn).
        bool isFadeInLocked() const { return (mObjectFlags & OBJ_FADE_IN_LOCKED) != 0; }
        // Inline ctor: retail inlines it into every direct subclass ctor
        // (CfObjectModel / CfObjectEff / the Coll-Point family). Zero/one
        // fills, then the slot-0x5C hook dispatched through the just-stored
        // CfObject vtable, then the 0x100000 "constructed" flag. +0x64 is
        // left uninitialised (retail never stores it here).
        CfObject() : mImpl(0) {
            mPos.x = 0.0f;
            mPos.y = 0.0f;
            mPos.z = 0.0f;
            mRot.x = 0.0f;
            mRot.y = 0.0f;
            mRot.z = 0.0f;
            mMoveDelta.x = 0.0f;
            mMoveDelta.y = 0.0f;
            mMoveDelta.z = 0.0f;
            mObjScale = 1.0f;
            mObjectFlags = 0;
            mLoadFlags = 0;
            mResToken = 0;
            mObjectId = 0;
            mObjectName[0] = 0;
            mObjectNameLen = 0;
            mDataIndex = 0;
            field_0x8E = 0;
            resetState();
            mObjectFlags |= OBJ_VISIBLE;
        }

        //vtable 1 (CfObject)
        // Inline: retail never calls __dt__Q22cf8CfObjectFv - every derived
        // dtor inlines it (vptr restore + slot-0x68 cleanup); the out-of-line
        // copy is the weak one the EH cleanup actions reference.
        // The names of the slots are name-guesses from the bodies, the
        // script functions that end in them (plugin/ocUnit.cpp) and the bdat
        // columns stored through them.
        virtual ~CfObject() { release(); } //0x54
        // Slot 0x58 initialises the object around a driver impl: every retail
        // body forwards its r4 untouched to slot 0x70 (or the parent's 0x58)
        // and returns 1; the factory (code_800B06A4) passes the new impl.
        virtual int initialize(CfObjectImpl* impl) = 0;  //0x58
        virtual void resetState() {} //0x5C (called by the constructors)
        virtual void update() = 0;  //0x60 (once per frame)
        virtual void updateFade() {} //0x64
        virtual void release() {}  //0x68 (frees impl, model and motion)
        virtual void vfunc6C(const ml::CVec3* vec) = 0;  //0x6C (forwards vec to the impl slot 0xA8, which is empty)
        // Slot 0x70 replaces the +0x38 driver impl (Model/Eff: reset and
        // delete the old one, store and bind the new one).
        virtual void setImpl(CfObjectImpl* impl) = 0;  //0x70
        // State of the object's resources (CfResImpl).
        virtual int isReady() { return true; } //0x74
        virtual int isModelLoaded() { return isReady(); } //0x78
        virtual int isLoadRequested() { return mLoadFlags & LOAD_REQUEST; } //0x7C
        virtual void updateResource() {} //0x80
        // Animation: whether the current motion is over, its speed (0 holds
        // the object, script setActSpd) and a second factor on the speed.
        virtual int isActEnd() { return 1; } //0x84
        virtual void setActSpeed(float speed) {} //0x88
        virtual float getActSpeed() { return 0.0f; } //0x8C
        virtual void setActSpeedScale(float scale) {} //0x90
        virtual float getActSpeedScale() { return 0.0f; } //0x94
        virtual int isActIdle() { return 1; } //0x98 (flag 0x100 of the current motion)
        // Position. warp also restarts the model's dynamics (cloth, hair), so
        // that they do not swing over the distance.
        virtual void setPos(const ml::CVec3* pos) { mPos = *pos; } //0x9C
        virtual void setPosXZ(float x, float z);     //0xA0
        virtual void setPosXYZ(float x, float y, float z) { //0xA4 (retail stores x, z, y)
            mPos.x = x;
            mPos.z = z;
            mPos.y = y;
        }
        virtual void warp(const ml::CVec3* pos) { mPos = *pos; } //0xA8
        virtual ml::CVec3* getPosVector() { return &mPos; } //0xAC
        virtual ml::CVec3* getModelPos() { return &mPos; } //0xB0
        // Put on the ground found at most `height` below the position.
        virtual void setPosOnGround(const ml::CVec3* pos, float height); //0xB4
        virtual void warpToGround(const ml::CVec3* pos, float height) { //0xB8
            (void)height;
            setPos(pos);
            mObjectFlags |= OBJ_PUT_ON_GROUND;
        }
        // Rotation in radians; Y is the heading. snapRotY turns at once, setRotY
        // lets a character turn to the new heading.
        virtual void setRot(const ml::CVec3* rot) { mRot = *rot; } //0xBC
        virtual ml::CVec3* getRot() { return &mRot; } //0xC0
        virtual void setRotY(float angle) { mRot.y = angle; } //0xC4
        virtual void snapRotY(float angle) { setRotY(angle); } //0xC8
        virtual float getRotY();     //0xCC (out of line: pluginCfs)
        virtual void setRotYDeg(float deg) { mRot.y = deg * ml::deg2rad; } //0xD0
        virtual void snapRotYDeg(float deg) { setRotYDeg(deg); } //0xD4
        virtual float getRotYDeg() { return mRot.y * ml::rad2deg; } //0xD8
        virtual void setObjScale(float scale) { mObjScale = scale; } //0xDC
        virtual float getObjScale() { return mObjScale; } //0xE0
        // Model, motion and weapons, by packed resource id.
        virtual int loadModel(u32 id) { return 0; } //0xE4
        virtual int loadMotion(u32 id) { return 0; } //0xE8
        // The weapon of each hand is one three-member overload set. MWCC emits
        // inline virtuals in reverse declaration order, but the members of an
        // overload set forwards, and retail's CfObjectColl copies come out that
        // way. The parameters of the third member of each set are unknown.
        virtual int equipWeapon0(u32 id, const char* mount) { return 0; } //0xEC
        virtual int equipWeapon0(u32 id, u32 mount) { return 0; } //0xF0
        virtual int equipWeapon0() { return 0; } //0xF4
        virtual int equipWeapon1(u32 id, const char* mount) { return 0; } //0xF8
        virtual int equipWeapon1(u32 id, u32 mount) { return 0; } //0xFC
        virtual int equipWeapon1() { return 0; } //0x100
        virtual void setWeaponMount(const char* mount, u32 hand) {} //0x104
        // What moves the object: Ctrl* (player, pad, enemy, npc). 0x10C stays
        // out of line in CfGameManager.cpp: retail emits it there ahead of its
        // first caller of ours.
        virtual void setController(CActInput* controller) {} //0x108
        virtual void createController(int kind);     //0x10C
        virtual CActInput* getController() { return 0; } //0x110
        // Move mode of an npc (script moveMode / getMoveMode).
        virtual void setMoveMode(int mode) { (void)mode; } //0x114
        virtual int getMoveMode() { return -1; } //0x118
        virtual int getPrevMoveMode() { return -1; } //0x11C
        // World matrices of model nodes: by name, by index, of the node "move"
        // and of an effect point.
        virtual ml::CMat34* findNodeMatrix(const char* name) const { return 0; } //0x120
        virtual ml::CMat34* getNodeMatrix(u32 idx) const { return nullptr; } //0x124
        virtual ml::CMat34* getMoveNodeMatrix() { return 0; } //0x128
        virtual ml::CMat34* getEffectPointMatrix(int id) const { return 0; } //0x12C
        virtual float getHeight() const { return 0.0f; } //0x130
        virtual void setRunSpeed(float speed) {} //0x134 (bdat run_speed)
        virtual f32* getRunSpeed() { return &gObjectMoveRateScale; } //0x138
        // Part of the run speed the object moves at.
        virtual void setMoveSpeedRate(float rate) {} //0x13C
        virtual float getMoveSpeedRate() { return 0.0f; } //0x140
        virtual void setResId(u32 slot, u32 id) {} //0x144
        virtual u32 getResId(u32 slot) { return 0; } //0x148
        virtual u32 getKindFlags();     //0x14C
        virtual void setGravityOff(int off) { //0x150 (script setGravity)
            if (off) {
                mObjectFlags |= OBJ_GRAVITY_OFF;
            } else {
                mObjectFlags &= ~OBJ_GRAVITY_OFF;
            }
        }
        virtual void setPosLocked(int locked) { //0x154 (the animation no longer moves the object)
            if (locked != 0) {
                mObjectFlags |= OBJ_POS_LOCKED;
            } else {
                mObjectFlags &= ~OBJ_POS_LOCKED;
            }
        }
        // Shown at all (script dispOn / dispOff). The model is drawn when
        // setDrawEnabled allows it too.
        virtual void setVisible(int visible) = 0; //0x158
        u32 hasPcKind();
        u32 hasEneKind();
        u32 hasNpcKind();
        u32 hasObjKind();
        virtual void setDrawEnabled(int enabled) { //0x15C
            if (enabled != 0) {
                mObjectFlags |= OBJ_DRAW_ENABLED;
            } else {
                mObjectFlags &= ~OBJ_DRAW_ENABLED;
            }
        }
        virtual int isVisible() = 0; //0x160
        virtual u32 isModelShown() { return 0; } //0x164
        // 0 opaque, 1 invisible.
        virtual void setTransparency(float transparency) {} //0x168
        virtual float getTransparency() { return 0.0f; } //0x16C
        // 0 to 1 while the object appears, back to 0 while it disappears.
        virtual void setAppearAlpha(float alpha) {} //0x170
        virtual float getAppearAlpha() { return 1.0f; } //0x174

        // Retail requestVoice__Q22cf8CfObjectFiUlff returns the voice
        // dispatch result (0 when no sub-object); callers ignore it.
        bool requestVoice(int, u32, float, float);
        // mObjectFlags helpers; clearFlags never clears OBJ_IN_SCRIPT.
        void clearFlags(u32 mask) { mObjectFlags &= ~(mask & ~OBJ_IN_SCRIPT); }
        // name-guess: writes the whole mKindFlags word.
        void setObj64(u32 value) { mKindFlags = value; }
        // name-guess: the bdat name and row the object was made from.
        void setObjectName(const char* text, u32 row) {
            mObjectNameLen = strlen(text);
            strcpy(mObjectName, text);
            mDataIndex = row;
        }
        // Distance / facing-sector queries against another object (defined in
        // CREvtLight.cpp; called by CAIAction's target filters).
        // name-guess: one coordinate of the position.
        f32 getPosX() { return getPosVector()->x; }
        f32 getPosY() { return getPosVector()->y; }
        f32 getPosZ() { return getPosVector()->z; }
        f32 getDistTo(CfObject* target);
        int getAngleState(CfObject* target);
        bool testFlags(u32 mask) const { return (mObjectFlags & mask) != 0; }
        // name-guess: inline kind-mask test (mKindFlags).
        bool isKind(u32 mask) const { return mKindFlags & mask; }
        // name-guess: the position by reference (what the virtual getter points at).
        const ml::CVec3& getPos() { return *getPosVector(); }
        // name-guess: inline mObjectFlags test.
        bool isFlagSet(u32 mask) const { return mObjectFlags & mask; }
        void xformAimPairInv(ml::CVec3* dst1, ml::CVec3* dst2);


        //0x0: vtable
        // CObjectParam ends at 0x38 (mNameLength at +0x30, mTargetId at +0x34).
        CfObjectImpl* mImpl;        // 0x38 what the object does (owned; deleted on replace)
        ml::CVec3 mPos;             // 0x3C
        ml::CVec3 mRot;             // 0x48 radians
        ml::CVec3 mMoveDelta;       // 0x54 way of the last update (position minus the one before)
        float mObjScale;            // 0x60
        u32 mKindFlags;             // 0x64 what the object is: ObjectKind and state bits above it
        u32 mObjectFlags;           // 0x68 ObjectFlag
        u32 mLoadFlags;             // 0x6C LoadFlag
        u16 getDataIndex() { return mDataIndex; }
        void setDataIndex(u16 value) { mDataIndex = value; } // name-guess

        // 0x70-0x8F: initialised by the CfObject ctor itself (retail stores
        // them before the slot-0x5C dispatch in every subclass ctor).
        u32 mResToken;              // 0x70 packed id of the file the object is made from (Tok_FormatStr)
        u32 mObjectId;              // 0x74 number of the object, counted up at every spawn; scripts, battle and
                                    // menus refer to objects by it (findObjectById)
        u32 getObjectId() const { return mObjectId; }
        u32 getResToken() { return mResToken; }
        void maskField_6C(u32 mask, int enable) {
            if (enable) {
                mLoadFlags |= mask;
            } else {
                mLoadFlags &= ~mask;
            }
        }
        // Const flag test: a const-path load is not CSE-merged with a later
        // non-const read-modify-write of the same word (retail reloads +0x6C).
        u32 testFlags6C(u32 mask) const { return mLoadFlags & mask; }
        char mObjectName[0x10];     // 0x78-0x87 bdat/object name
        u32 mObjectNameLen;         // 0x88 name length
        u16 mDataIndex;             // 0x8C number of the character, or row in the npc or enemy table
        u16 field_0x8E;             // 0x8E
    };

    class CfObjectModel;
}

namespace cf {
class CfObjectEne;
}
// Enemy downcast (defined in CfObjectEne.cpp): the owning CfObjectEne when the
// object's +0x64 enemy bit (0x4) is set, else null.
cf::CfObjectEne* getEffOwner__(cf::CfObject* obj);
