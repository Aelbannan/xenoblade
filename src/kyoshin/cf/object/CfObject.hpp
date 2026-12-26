#pragma once

class CActInput;

#include <types.h>
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/MathConstants.hpp"

namespace ml { struct CMat34; }

// name-guess: the run speed of an object that has none of its own (CfObject::getRunSpeed).
extern f32 gObjectMoveRateScale;

namespace cf {

    class CfObjectModel;
    class CfObjectImpl;

    //size: 0x90
    class CfObject : public CObjectParam {
    public:
        // Kinds of objects, the low half of mKindFlags. CfObjectManager::createObject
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

        // Bits of the high half of mKindFlags. name-guess
        enum KindFlag {
            KIND_EVENT = 0x10000,         // made during an event
            KIND_MAP_EFFECT = 0x100000,   // effect from the file of the map
            KIND_COMMON_EFFECT = 0x400000, // effect from the file for all maps
            KIND_CHARA_EFFECT = 0x800000, // effect from the file of a character
            KIND_BIT_25 = 0x2000000,      // meaning not known: set with CfPopPoint::POP_FLAG_4, never read
            KIND_PARTY_LEADER = 0x4000000, // enemy that leads its party, see CfPartyInfo::updateLeader
            KIND_AIRBORNE = 0x8000000,    // no gravity, does not stand on the ground
            KIND_AREA_NPC = 0x10000000,   // script npc that goes when the area script stops
            KIND_HUMAN_NPC = 0x80000000   // npc with the parts of a player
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
            OBJ_AREA_PUSHES = 0x10000,        // name-guess, CfObjectColl: gives the position it pushes an object to
            OBJ_SHADOW = 0x20000,             // dispShadow
            OBJ_AREA_OFF = 0x40000,           // name-guess, CfObjectColl: nothing is inside
            OBJ_AREA_ENTERED = 0x80000,       // name-guess, CfObjectColl: the player is inside this landmark
            OBJ_VISIBLE = 0x100000,           // dispOn, dispOff
            OBJ_WEAPON_VISIBLE = 0x200000,    // dispWeapon
            OBJ_DRAW_ENABLED = 0x400000,      // setDrawEnabled
            OBJ_CAMERA_CLOSE = 0x800000,      // name-guess: mCameraAlpha goes to 0.7 instead of 1
            OBJ_GRAVITY_OFF = 0x1000000,      // setGravity
            OBJ_POS_LOCKED = 0x2000000,       // setPosLocked
            OBJ_LOAD_FIRST = 0x4000000,       // name-guess: its files are read before others
            OBJ_FADE_IN_LOCKED = 0x10000000,  // fadeIn does nothing
            OBJ_DISTANCE_TO_BODY = 0x20000000, // name-guess: distances are measured to its body, not its position
            OBJ_IN_SCRIPT = 0x40000000,       // name-guess: a script object holds it; survives release
            OBJ_NO_GRAVITY_ONCE = 0x80000000  // name-guess: no gravity in the next frame
        };

        // Bits of mLoadFlags: a request, then the parts that are asked for.
        enum LoadFlag {
            LOAD_REQUEST = 0x1,
            LOAD_UNLOAD = 0x2,
            LOAD_RELEASED = 0x4,        // name-guess: the files were given back for others, see CfResPcImpl
            LOAD_MOTION = 0x10,
            LOAD_MODEL = 0x20,
            LOAD_MODEL_2 = 0x40,        // the other parts of a character
            LOAD_MODEL_3 = 0x80,
            LOAD_MODEL_4 = 0x100,
            LOAD_MODEL_5 = 0x200,
            LOAD_WEAPON0 = 0x1000,
            LOAD_WEAPON1 = 0x2000,
            LOAD_MAP_PARTS = 0x8000,    // name-guess, CfObjectMap: mMpf is set up
            LOAD_BATTLE_MOTION = 0x10000,
            LOAD_WEAPON_MOTION = 0x20000,
            LOAD_EFFECT = 0x40000,
            LOAD_PC_NPC_WEAPON0 = 0x80000, // setPcNpcWeapon
            LOAD_PC_NPC_WEAPON1 = 0x100000, // setPcNpcWeapon2
            LOAD_SOUND = 0x200000,
            // name-guess: these are no parts
            LOAD_MADE_ROOM = 0x4000000, // unloaded once for a named enemy
            LOAD_DEFEATED = 0x8000000,  // an enemy taken out without a defeat of its own, counts as dead
            LOAD_HIDE_CULLED = 0x10000000, // CfMapObjList: hidden while it is culled
            LOAD_SHOW_WHEN_LOADED = 0x20000000 // a treasure box that fades in when it is ready
        };

        bool isPcKind();  // out of line in CfCam.cpp
        bool isEneKind() { return (mKindFlags & KIND_ENE) != 0; }
        bool isAirborne() { return (mKindFlags & KIND_AIRBORNE) != 0; }
        // Tests of mKindFlags, mObjectFlags and mLoadFlags. isMarkedDefeated and requestUnload go through the function
        // with the mask.
        bool isEffectKind() { return (mKindFlags & KIND_EFFECT) != 0; }
        bool testKindBit6() { return (mKindFlags >> 6) & 1; }
        bool isObjKind() { return (mKindFlags & KIND_OBJ) != 0; }
        bool isTboxKind() { return (mKindFlags & KIND_TBOX) != 0; }
        bool isMapKind() { return (mKindFlags & KIND_MAP) != 0; }
        bool isPointKind() { return (mKindFlags & KIND_POINT) != 0; }
        bool isAttrKind() { return (mKindFlags & KIND_ATTR) != 0; }
        bool isEventObject() { return (mKindFlags & KIND_EVENT) != 0; }
        bool isPartyLeader() { return (mKindFlags & KIND_PARTY_LEADER) != 0; }
        bool isHumanNpc() { return (mKindFlags & KIND_HUMAN_NPC) != 0; }
        bool isNpcKind() { return (mKindFlags & KIND_NPC) != 0; }
        bool testLoadFlags(u32 mask) { return (mLoadFlags & mask) != 0; }
        bool isMarkedDefeated() { return testLoadFlags(LOAD_DEFEATED); }
        bool isRemoveRequested() { return (mObjectFlags & OBJ_REMOVE) != 0; }
        int testObjectFlags(u32 mask) { return (mObjectFlags & mask) != 0; }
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
        // const, as fadeIn reads the flags again for the change.
        bool isFadeInLocked() const { return (mObjectFlags & OBJ_FADE_IN_LOCKED) != 0; }
        // mKindFlags is not initialised.
        CfObject() : mImpl(nullptr) {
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
            mUpdateStep = 0;
            resetState();
            mObjectFlags |= OBJ_VISIBLE;
        }

        // The names of the virtuals are name-guesses: from the bodies, from the script functions that end in them
        // (plugin/ocUnit.cpp) and from the bdat columns stored through them.
        virtual ~CfObject() { release(); } //0x54
        // Initialises the object with its impl, which the factory (CfObjectManager) creates. All versions return 1.
        virtual int initialize(CfObjectImpl* impl) = 0;  //0x58
        virtual void resetState() {} //0x5C (called by the constructors)
        virtual void update() = 0;  //0x60 (once per frame)
        virtual void updateFade() {} //0x64
        virtual void release() {}  //0x68 (frees impl, model and motion)
        virtual void vfunc6C(const ml::CVec3* vec) = 0;  //0x6C (forwards vec to the impl slot 0xA8, which is empty)
        // Deletes the old impl and starts the new one.
        virtual void setImpl(CfObjectImpl* impl) = 0;  //0x70
        // State of the object's resources (CfResImpl).
        virtual bool isReady() { return true; } //0x74
        virtual bool isModelLoaded() { return isReady(); } //0x78
        virtual bool isLoadRequested() { return (mLoadFlags & LOAD_REQUEST) != 0; } //0x7C
        virtual void updateResource() {} //0x80
        // Animation: whether the current motion is over, its speed (0 holds
        // the object, script setActSpd) and a second factor on the speed.
        virtual bool isActEnd() { return true; } //0x84
        virtual void setActSpeed(float speed) {} //0x88
        virtual float getActSpeed() { return 0.0f; } //0x8C
        virtual void setActSpeedScale(float scale) {} //0x90
        virtual float getActSpeedScale() { return 0.0f; } //0x94
        virtual bool isMoveAllowed() { return true; } //0x98 (flag 0x100 of the current motion)
        // Position. warp also restarts the model's dynamics (cloth, hair), so
        // that they do not swing over the distance.
        virtual void setPos(const ml::CVec3* pos) { mPos = *pos; } //0x9C
        virtual void setPosXZ(float x, float z);     //0xA0
        virtual void setPosXYZ(float x, float y, float z) {  // 0xA4 (stores x, z, y)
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
        // The weapon of each hand has three functions of the same name; as overloads they are emitted in the order that
        // CfObjectColl shows. The parameters of the third one of each set are unknown.
        virtual int equipWeapon0(u32 id, const char* mount) { return 0; } //0xEC
        virtual int equipWeapon0(u32 id, u32 mount) { return 0; } //0xF0
        virtual int equipWeapon0() { return 0; } //0xF4
        virtual int equipWeapon1(u32 id, const char* mount) { return 0; } //0xF8
        virtual int equipWeapon1(u32 id, u32 mount) { return 0; } //0xFC
        virtual int equipWeapon1() { return 0; } //0x100
        virtual void setWeaponMount(const char* mount, u32 hand) {} //0x104
        // What moves the object: Ctrl* (player, pad, enemy, npc). 0x10C is defined in CfGameManager.cpp, where it
        // stands in front of its first caller.
        virtual void setController(CActInput* controller) {} //0x108
        virtual void createController(int kind);     //0x10C
        virtual CActInput* getController() { return nullptr; } //0x110
        // Move mode of an npc (script moveMode / getMoveMode).
        virtual void setMoveMode(int mode) { (void)mode; } //0x114
        virtual int getMoveMode() { return -1; } //0x118
        virtual int getPrevMoveMode() { return -1; } //0x11C
        // World matrices of model nodes: by name, by index, of the node "move"
        // and of an effect point.
        virtual ml::CMat34* findNodeMatrix(const char* name) const { return nullptr; } //0x120
        virtual ml::CMat34* getNodeMatrix(u32 idx) const { return nullptr; } //0x124
        virtual ml::CMat34* getMoveNodeMatrix() { return nullptr; } //0x128
        virtual ml::CMat34* getEffectPointMatrix(int id) const { return nullptr; } //0x12C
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
        bool hasPcKind();
        bool hasEneKind();
        bool hasNpcKind();
        bool hasObjKind();
        virtual void setDrawEnabled(int enabled) { //0x15C
            if (enabled != 0) {
                mObjectFlags |= OBJ_DRAW_ENABLED;
            } else {
                mObjectFlags &= ~OBJ_DRAW_ENABLED;
            }
        }
        virtual bool isVisible() = 0; //0x160
        virtual bool isModelShown() { return false; } //0x164
        // 0 opaque, 1 invisible.
        virtual void setTransparency(float transparency) {} //0x168
        virtual float getTransparency() { return 0.0f; } //0x16C
        // 0 to 1 while the object appears, back to 0 while it disappears.
        virtual void setAppearAlpha(float alpha) {} //0x170
        virtual float getAppearAlpha() { return 1.0f; } //0x174

        // Whether the voice was started; callers ignore it.
        bool requestVoice(int voiceId, u32 priority, float volume, float range);
        // mObjectFlags helpers; clearFlags never clears OBJ_IN_SCRIPT.
        void clearFlags(u32 mask) { mObjectFlags &= ~(mask & ~OBJ_IN_SCRIPT); }
        // name-guess: writes the whole mKindFlags word.
        void setKindFlags(u32 value) { mKindFlags = value; }
        // name-guess: the bdat name and row the object was made from.
        void setDataName(const char* text, u32 row) {
            mObjectNameLen = strlen(text);
            strcpy(mObjectName, text);
            mDataIndex = row;
        }
        // name-guess: one coordinate of the position.
        f32 getPosX() { return getPosVector()->x; }
        f32 getPosY() { return getPosVector()->y; }
        f32 getPosZ() { return getPosVector()->z; }
        // Distance and direction of another object (defined in CREvtLight.cpp; used by the target filters of CAIAction).
        f32 getDistTo(CfObject* target);
        // name-guess: results of getAngleState.
        enum AngleState {
            ANGLE_FRONT = 1, // less than 60 degrees to either side
            ANGLE_BACK = 2, // more than 120 degrees
            ANGLE_SIDE = 4
        };

        int getAngleState(CfObject* target);
        bool testFlags(u32 mask) const { return (mObjectFlags & mask) != 0; }
        // name-guess
        bool isKind(u32 mask) const { return mKindFlags & mask; }
        // name-guess: the position by reference (what the virtual getter points at).
        const ml::CVec3& getPos() { return *getPosVector(); }
        // name-guess
        bool isFlagSet(u32 mask) const { return mObjectFlags & mask; }
        void toLocalPoints(ml::CVec3* pos1, ml::CVec3* pos2);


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

        // 0x70-0x8F: set by the constructor of CfObject.
        u32 mResToken;              // 0x70 packed id of the file the object is made from (formatToken)
        u32 mObjectId;              // 0x74 number of the object, counted up at every spawn; scripts, battle and
                                    // menus refer to objects by it (findObjectById)
        u32 getObjectId() const { return mObjectId; }
        u32 getResToken() { return mResToken; }
        void setLoadFlags(u32 mask, int enable) {
            if (enable) {
                mLoadFlags |= mask;
            } else {
                mLoadFlags &= ~mask;
            }
        }
        // const: with a plain read a change of the flags after the test does not read them again.
        u32 getLoadFlags(u32 mask) const { return mask & mLoadFlags; }
        char mObjectName[0x10];     // 0x78-0x87 bdat/object name
        u32 mObjectNameLen;         // 0x88 name length
        u16 mDataIndex;             // 0x8C number of the character, or row in the npc or enemy table
        u16 mUpdateStep; // 0x8E row of sUpdateFuncs that update calls (maps and effects)
    };

    class CfObjectModel;
}

namespace cf {
class CfObjectEne;
}
// The object as an enemy, or null.
cf::CfObjectEne* getObjectEne(cf::CfObject* obj);
