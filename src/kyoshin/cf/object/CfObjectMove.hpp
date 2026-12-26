#pragma once

#include "kyoshin/cf/CActParamAnimGame.hpp"

#include <types.h>
namespace nw4r { namespace g3d { struct ResFileData; } }
class CActInput;
struct ResInfoEntry;
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"

namespace cf {
class CfObjectEff;
class CActParamAnimGame;
class CfObjectMove;
}

namespace ml {
struct CVec3;
}

#include "monolib/scn/CScn.hpp"

// Collision node (CColiNode) and CTaskColiManager::addNode / removeNode.
#include "monolib/coli/ColiShape.hpp"
#include "monolib/coli/CColiNode.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"
// The current map (CfObjectMove::setPos tests for map 4, area 1).
#include "monolib/scn/ScnColi.hpp" // ScnColi_slopeCos45

namespace cf {
    // CfObjectMove::mActFlags as bitfields.
    struct CfActBits {
        u8 mNoBlend : 3;    // start the act at once instead of blending into it
        u8 mEye : 4;        // CMdlAnmEye::EyeState (script setEye), EYE_NOT_SET at first
        u8 mModeChange : 1; // script setModeChange
    };
    // name-guess: mEye before a script has set the eyes; the model keeps its state then
    enum { EYE_NOT_SET = 5 };

    // An object that can move: characters, enemies, NPCs and map objects.
    class CfObjectMove : public CfObjectModel {
    public:
        // name-guess: how an NPC moves (CtrlNpc::mMoveMode).
        enum MoveMode {
            MOVE_MODE_STAND = 0,
            MOVE_MODE_WALK = 1, // walks around where it stands
            MOVE_MODE_WALK_AND_STAND = 2, // the same, stands for a while after each walk
            MOVE_MODE_POINTS = 3, // script movePoint
            MOVE_MODE_LOOP_MOTION = 4, // script loopMotion
            MOVE_MODE_CORP_MOTION = 5, // script corpMotion
            MOVE_MODE_TO_POINT = 6 // script moveTo
        };

        // name-guess: kinds of createController.
        enum ControllerKind {
            CONTROLLER_REMOTE = 0, // the player (CtrlRemote), up to CONTROLLER_REMOTE_LAST
            CONTROLLER_REMOTE_LAST = 3,
            CONTROLLER_PAD = 4, // the player with a gamepad (CtrlPad), up to CONTROLLER_PAD_LAST
            CONTROLLER_PAD_LAST = 7,
            CONTROLLER_ENEMY = 8,
            CONTROLLER_NPC = 9,
            CONTROLLER_PC = 10 // a party member that the player does not control
        };

        CActParamAnimGame* getAnimTarget() { return mTarget[0]; }
        // name-guess: advances the animations of the weapons (mTarget[1..2]).
        void tickSubAnims() {
            for (int i = 0; i < 2; i++) {
                if (mTarget[i + 1] != nullptr) {
                    mTarget[i + 1]->tickAnimFrame();
                }
            }
        }
        CActParamAnimGame* getMainAnimTarget() const { return mTarget[0]; }
        CActParamAnimGame* getSubAnimTarget(int i) { return mTarget[i + 1]; }
        // name-guess: move state of the object's own anim target (0 when it has none).
        s32 getMoveState() const { return mTarget[0] != nullptr ? mTarget[0]->mMoveState : 0; }
        // One of the two attached part models, NULL when absent.
        ::CScnItemModel* getAttachModel(int i) { return mWeaponModels[i]; }
        CfObjectMove();
        virtual ~CfObjectMove();                                        //0x54

        // CObjectParam / CfObject / CfObjectModel overrides (slot order).
        virtual void update();                        //0x60
        virtual void updateFade();                         //0x64
        virtual void release();                     //0x68
        virtual void vfunc6C(const ml::CVec3* vec);                        //0x6C
        virtual bool isReady();                        //0x74
        virtual bool isModelLoaded();                        //0x78
        virtual void updateResource();                           //0x80
        virtual bool isActEnd();                        //0x84
        virtual void setActSpeed(float value);            //0x88
        virtual float getActSpeed();                      //0x8C
        // name-guess: frames this update covers, scaled by the object's speed rate.
        float getFrameStep() {
            CScn* scene = gmScene;
            return scene->getFrameDelta() * getActSpeed();
        }
        virtual void setActSpeedScale(float value);            //0x90
        virtual float getActSpeedScale();                      //0x94
        virtual bool isMoveAllowed();                        //0x98
        virtual void setPos(const ml::CVec3* vec);   //0x9C
        virtual void warp(const ml::CVec3* vec);     //0xA8
        virtual ml::CVec3* getPosVector();                     //0xAC
        virtual void setPosOnGround(const ml::CVec3* pos, float scale); //0xB4
        virtual void warpToGround(const ml::CVec3* vec, float amount); //0xB8
        virtual void setRot(const ml::CVec3* vec);          //0xBC
        virtual void setRotY(float value);            //0xC4
        virtual void snapRotY(float value);                  //0xC8
        virtual void setRotYDeg(float deg);                  //0xD0
        virtual void snapRotYDeg(float deg);                  //0xD4
        virtual int loadModel(u32 id);                   //0xE4
        virtual int loadMotion(u32 motionId);                   //0xE8
        virtual int equipWeapon0(u32 id, const char* tag);          //0xEC
        virtual int equipWeapon0(u32 id, u32 nameIdx);         //0xF0
        virtual int equipWeapon1(u32 id, const char* tag);          //0xF8
        virtual int equipWeapon1(u32 id, u32 nameIdx);         //0xFC
        virtual void setWeaponMount(const char* name, u32 index);      //0x104
        virtual void setController(CActInput* controller);              //0x108
        virtual void createController(int kind);               //0x10C
        virtual CActInput* getController() {                     //0x110
            if (mTarget[0] != nullptr) return mTarget[0]->mInput;
            return mController;
        }
        virtual void setMoveMode(int mode);               //0x114
        virtual int getMoveMode() { return mMoveMode; }  //0x118
        virtual int getPrevMoveMode() { return mPrevMoveMode; } //0x11C
        virtual void setRunSpeed(float value);                //0x134
        virtual f32* getRunSpeed();                       //0x138

        void updateTransparency();
        bool isNearCamera();
        void updatePosition();
        void moveByController();
        void setupModel();
        virtual void setMoveSpeedRate(float value);                //0x13C
        virtual float getMoveSpeedRate();                         //0x140
        virtual void setResId(u32 slot, u32 id);         //0x144
        virtual u32 getResId(u32 idx);                      //0x148
        virtual void setGravityOff(int flag);               //0x150
        virtual void setPosLocked(int flag);               //0x154
        virtual void setVisible(int flag);                         //0x158
        virtual void setTransparency(float value);               //0x168
        virtual void releaseModel();                   //0x178
        virtual void releaseMotion();                  //0x17C
        virtual ActParamStream* getBattleMotionData();                       //0x184
        virtual ActParamStream* getWeaponMotionData();                       //0x188
        virtual int requestModel(u32 id);         //0x18C
        virtual void removeEffect(CfObjectEff* effect);        //0x1BC
        virtual void setWeaponVisible(int flag);           //0x1C0

        // New CfObjectMove virtuals (0x1C8..0x220).
        virtual void releaseEffectRes();  //0x1C8
        virtual void releaseWeaponMotion();  //0x1CC
        virtual void releaseWeapon(int index);  //0x1D0
        virtual void setWalkSpeed(float value);  //0x1D4
        virtual f32* getWalkSpeed();  //0x1D8 (&mWalkSpeed)
        virtual void setActBranch(u32 id);  //0x1DC
        // The order of these functions is that of the vtable.
        virtual const char* getObjectName();
        virtual void movePoints(u32 begin, u32 end, int count, const ml::CVec3* points, float angle);  //0x1E0
        // The npc controller does these.
        virtual void moveTo(const ml::CVec3* vec, float time, float angle, bool run);  //0x1E4
        virtual bool isMoveEnd() const;  //0x1E8 (true, or the CtrlNpc action-advance query)
        virtual void setWalkRadius(float value); //0x1EC
        virtual void setWalkIdleTime(int value); //0x1F0
        virtual void initWalk(const ml::CVec3* vec); //0x1F4
        virtual void loopMotion(int motionId); //0x1F8
        virtual void corpMotion(int animMain, int animAlt1, int animAlt2); //0x1FC
        virtual bool isActor() { return false; } //0x200 (tested in CfResReloadImpl::setupModel)
        virtual void startEffect(int slot, CfObjectModel* target, int effectId, u16 interval, u8 flags); //0x204
        virtual void killEffect(u32 slot); //0x208
        virtual void stopEffect(u32 slot); //0x20C
        virtual bool hasEffect(u32 slot); //0x210
        virtual void setEffectsVisible(u32 visible); //0x214
        virtual void clearWeaponEffects(); //0x218
        virtual void killAllEffects(); //0x21C
        virtual CfObjectEff* createEffect(u32 id); //0x220 (loader result; 0 when mEffectResEntry/mEffectResToken NULL)

        void disappear();
        void stopFade();
        void setLoadDelay(float seconds);
        void updateCameraAlpha(u32 blocksView);
        void setupWeaponActs();
        ml::CVec3* getMoveDelta();
        // Play an act (CActParamAnim::startAnimSlot). noBlend: start at once.
        void startAct(int actionId, int noBlend, int branch, int forceMain);
        // name-guess: also when there is no animation.
        bool isOffGround() const {
            bool offGround = true;
            if (mTarget[0] != nullptr && (mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_ON_GROUND) != 0) offGround = false;
            return offGround;
        }
        // name-guess: radius of the collision volume.
        f32 getColiRadius() const { return mColi.mBodySize.x; }
        // name-guess: walk speed as a part of the run speed (callers check first that this is not 0).
        f32 getWalkSpeedRatio() {
            f32 runSpeed = *getRunSpeed();
            return *getWalkSpeed() / runSpeed;
        }
        void resetAct();
        void setScheduleType(u8 enable);  // script setScheduleType, npc only
        void setShadowVisible(int flag);
        void useBattleMotion(int flag);
        void requestBattleMotion();
        void requestWeapon(u32 id, u32 hand);
        void pauseSound(int soundId, bool pause, int fade);
        // Change the transparency over a number of frames; stopFade leaves it as it is.
        void fadeIn(float frames);
        void fadeOut(float frames);
        // Blend the object in with its shadow and collision, or out (script dispOn, dispOff).
        void appear();
        void syncNpcColi();
        void setEye(u32 value);  // script setEye: picture of the eye texture
        bool isVoicePlaying(int value);
        int getVoicePriority();
        void stopVoice();
        // Entry of the resource (mEntryIndex and mEntryNo) and its shared slot (CfResImpl).
        u16 getResEntryNo();
        void setResEntryNo(u16 entryNo);
        int getResEntryIndex();
        void setResEntryIndex(s16 index);
        int getSharedSlot();
        void setSharedSlot(s16 slot);
        const char* getDefMountName(u32 hand);
        const char* getBatMountName(u32 hand);
        void setColiEnabled(int enabled);
        void setResSuspended(int suspended);
        void playSound(int soundId, int relayId, int priority, f32 volume, f32 maxVolume);
        void stopSound(int soundId, int fade);
        int getSoundRecord();
        void releaseRes();
        void reloadRes();
        u32 getSizeUnits();
        void setModeChange(unsigned long bit);  // script setModeChange
        CfObjectMove* getNpc();
        CColiNode* getColi() { return &mColi; }

        // CfObjectModel takes 0x00 to 0xC3. 0xC4 to 0xCF: the motions of the body and of the two weapons. mAnimTarget
        // is the first of them, as the constructor clears only that one in its initializers.
        union {
            cf::CActParamAnimGame* mTarget[3];
            cf::CActParamAnimGame* mAnimTarget;
        };
        CActParamAnimGame mAnimGame; // 0xD0-0x60B primary anim target (mTarget[0] once setupModel runs)
        // 0x60C-0x6BF collision node. CfResObjImpl sets its mFilter to 2.
        CColiNode mColi;
        CActInput* mController;  // 0x6C0 what moves the object (CtrlPc/CtrlNpc/CtrlEnemy/CtrlRemote, owned)
        u32 mActId;              // 0x6C4 action that runs (startAct), ACTION_IDLE while it waits
        s8 mStartBranch;         // 0x6C8 its branch (startAnimSlot), -1 = none
        union {
            u8 mActFlags;        // 0x6C9
            CfActBits mActBits;
        };
        s16 mControllerKind;     // 0x6CA argument of the last createController, -1 = none yet
        u16 mShadowJointMode;    // 0x6CC put into the model together with the shadow (setShadowVisible)
        s8 mMoveMode;            // 0x6CE last setMoveMode (MoveMode)
        s8 mPrevMoveMode;        // 0x6CF the npc controller's mode before that
        u16 mGroupId;           // 0x6D0-0x6D1 group id (high 12 bits) / slot (low nibble); ctor stores 0
        // name-guess: group id and slot nibble.
        void setGroupId(u16 index, u32 slot) {
            u32 value = index * 16;
            value += slot;
            mGroupId = value;
        }
        void getGroupId(u16& index, u16& slot) const {
            index = mGroupId >> 4;
            slot = mGroupId & 0xF;
        }
        u8 pad_6D2[2];          // 0x6D2-0x6D3
        CScnItemAnim* mBattleMotion; // 0x6D4 motions with the weapon drawn (from mBattleMotionData)
        CScnItemAnim* mWeaponMotion; // 0x6D8 motions of the weapon models (from mWeaponMotionData)
        ResInfoEntry* mEffectResEntry; // 0x6DC effect file: where it is loaded
        u32 mEffectResToken;         // 0x6E0 and its packed id (createEffect)
        float mRunSpeed;             // 0x6E4 enemy table run_speed
        float mWalkSpeed;            // 0x6E8 enemy table move_speed
        float mSpeedRate;            // 0x6EC
        float mFadeTime;             // 0x6F0 frames of the running fadeIn or fadeOut
        u8 mBlocksView;              // 0x6F4 the object is between camera and player (isNearCamera)
        u8 pad_6F5[3];               // 0x6F5
        ::CScnItemModel* mWeaponModels[2]; // 0x6F8 right and left hand
        nw4r::g3d::ResFileData* mWeaponResFile; // 0x700
        ActParamStream* mWeaponMotionData; // 0x704 .mca file
        ActParamStream* mBattleMotionData; // 0x708 .mca file
        u16 mWeaponMounts[2];        // 0x70C node the weapon hangs on (findWeaponMount)
        u16 mWeaponIds[2];           // 0x710 row in the weapon table
        u8 mWeaponDrawn;             // 0x714
        u8 pad_715[3];               // 0x715
        float mShownTransparency;    // 0x718 what updateTransparency gave the model last
    };
}
u32 getWeaponDefMount(u32 id, u32 hand);
u32 getWeaponBatMount(u32 id, u32 hand);

inline ActParamStream* cf::CfObjectMove::getWeaponMotionData() { return this->mWeaponMotionData; }
inline ActParamStream* cf::CfObjectMove::getBattleMotionData() { return this->mBattleMotionData; }
