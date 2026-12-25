#pragma once

#include "kyoshin/cf/CActParamAnimGame.hpp"

#include <types.h>
namespace nw4r { namespace g3d { struct ResFileData; } }
class CActParamAnim;
class CActInput;
struct ResInfoEntry;
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"

namespace cf {
class CfObjectEff;
class CtrlNpc;
class CActParamAnimGame;
class CfObjectMove;
}

namespace ml {
struct CVec3;
}

#include "monolib/scn/CScn.hpp"  // canonical scene type

// Collision node (CColiNode) and CTaskColiManager::addNode / removeNode.
#include "monolib/coli/code_804B2FF0.hpp"
#include "monolib/coli/CColiNode.hpp"

// Retail data labels referenced by this unit.
#include "kyoshin/cf/CfGameManagerData.hpp"
// Global flag word (bits 25/9) gating updateTransparency's flag block. Non-volatile
// extern so the type agrees with CSystemWindow.hpp and the .sbss definition in
// CUICfManager.cpp; reads that must stay separate use explicit volatile casts
// in CfObjectMove.cpp (retail loads it twice there - see the double-lwz note).
extern u16 gmMapId;   // mode words checked by CfObjectMove::setPos (== 4 / == 1)
extern u16 gmAreaId;
#include "monolib/scn/code_804BD8E8.hpp" // ScnColi_slopeCos45

// Second heap handle query, same family as CfRes_getHeapHandle: used by
// createController for the CtrlEnemy/CtrlNpc allocations.
u32 CfRes_getAllocHandle();
// Imports only CfObjectMove.cpp needs live in CfObjectMoveImports.hpp.

namespace cf {
    // CfObjectMove::mActFlags as bitfields.
    struct CfActBits {
        u8 mNoBlend : 3;    // start the act at once instead of blending into it
        u8 mEye : 4;        // picture of the eye texture (script setEye), 5 at first
        u8 mModeChange : 1; // script setModeChange
    };
    //min size: 0x71c
    // Key function: the out-of-line virtual destructor, so this TU owns
    // __vt__Q22cf12CfObjectMove.
    class CfObjectMove : public CfObjectModel {
    public:
        CActParamAnimGame* getAnimTarget() { return mTarget[0]; }
        // One of the two sub anim targets (attached parts), NULL when absent.
        // name-guess: advance the two secondary anim targets (mTarget[1..2]).
        void tickSubAnims() {
            for (int i = 0; i < 2; i++) {
                if (mTarget[i + 1] != 0) {
                    mTarget[i + 1]->tickAnimFrame();
                }
            }
        }
        // Inline read of the primary anim target: CtrlMovePC adjusts to this class first and then
        // loads mTarget[0] (addi 0x3E9C; lwz 0xC4). getAnimTarget above is the out-of-line one.
        CActParamAnimGame* getMainAnimTarget() const { return mTarget[0]; }
        CActParamAnimGame* getSubAnimTarget(int i) { return mTarget[i + 1]; }
        // name-guess: move state of the object's own anim target (0 when it has none).
        s32 getMoveState() const { return mTarget[0] != 0 ? mTarget[0]->mMoveState : 0; }
        // One of the two attached part models, NULL when absent.
        ::CScnItemModel* getAttachModel(int i) { return mWeaponModels[i]; }
        CfObjectMove();
        virtual ~CfObjectMove();                                        //0x54

        // CObjectParam / CfObject / CfObjectModel overrides (slot order).
        virtual void update();                        //0x60
        virtual void updateFade();                         //0x64
        virtual void release();                     //0x68
        virtual void vfunc6C(const ml::CVec3* vec);                        //0x6C
        virtual int isReady();                        //0x74
        virtual int isModelLoaded();                        //0x78
        virtual void updateResource();                           //0x80
        virtual int isActEnd();                        //0x84
        virtual void setActSpeed(float value);            //0x88
        virtual float getActSpeed();                      //0x8C
        // name-guess: frames this update covers, scaled by the object's speed rate.
        float getFrameStep() {
            CScn* scene = gmScene;
            return scene->getFrameDelta() * getActSpeed();
        }
        virtual void setActSpeedScale(float value);            //0x90
        virtual float getActSpeedScale();                      //0x94
        virtual int isMoveAllowed();                        //0x98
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
        virtual int loadModel(u32 arg);                   //0xE4
        virtual int loadMotion(u32 arg);                   //0xE8
        virtual int equipWeapon0(u32 id, const char* tag);          //0xEC
        virtual int equipWeapon0(u32 id, u32 nameIdx);         //0xF0
        virtual int equipWeapon1(u32 id, const char* tag);          //0xF8
        virtual int equipWeapon1(u32 id, u32 nameIdx);         //0xFC
        virtual void setWeaponMount(const char* name, u32 index);      //0x104
        virtual void setController(CActInput* arg);              //0x108
        virtual void createController(int kind);               //0x10C
        virtual CActInput* getController() {                     //0x110
            if (mTarget[0] != NULL) return mTarget[0]->mInput;
            return mController;
        }
        virtual void setMoveMode(int action);             //0x114
        virtual int getMoveMode() { return mMoveMode; }  //0x118
        virtual int getPrevMoveMode() { return mPrevMoveMode; } //0x11C
        virtual void setRunSpeed(float value);                //0x134
        virtual f32* getRunSpeed();                       //0x138

        void updateTransparency();
        int isNearCamera();
        void updatePosition();
        void moveByController();
        void setupModel();
        virtual void setMoveSpeedRate(float value);                //0x13C
        virtual float getMoveSpeedRate();                         //0x140
        virtual void setResId(u32 a, u32 b);           //0x144
        virtual u32 getResId(u32 idx);                      //0x148
        virtual void setGravityOff(int flag);               //0x150
        virtual void setPosLocked(int flag);               //0x154
        virtual void setVisible(int flag);                         //0x158
        virtual void setTransparency(float value);               //0x168
        virtual void releaseModel();                   //0x178
        virtual void releaseMotion();                  //0x17C
        virtual u8* getBattleMotionData();                       //0x184
        virtual u8* getWeaponMotionData();                       //0x188
        virtual int requestModel(u32 id);         //0x18C
        virtual void removeEffect(void* arg);         //0x1BC
        virtual void setWeaponVisible(int flag);           //0x1C0

        // New CfObjectMove virtuals (0x1C8..0x220).
        virtual void releaseEffectRes();  //0x1C8
        virtual void releaseWeaponMotion();  //0x1CC
        virtual void releaseWeapon(int arg);  //0x1D0
        virtual void setWalkSpeed(float value);  //0x1D4
        virtual f32* getWalkSpeed();  //0x1D8 (&mWalkSpeed)
        virtual void setActBranch(u32 arg);  //0x1DC
        // Overrides CObjectParam slot 0x40. Retail emits its @16028@ thunk between those of
        // hasActorScale and setTargetC4Arg, so it was declared among the class's own virtuals.
        virtual const char* CObjectParam_getObjectName();
        virtual void movePoints(u32 begin, u32 end, int count, const ml::CVec3* points, float angle);  //0x1E0
        // The npc controller does these.
        virtual void moveTo(const ml::CVec3* vec, float step, float angle, bool run);  //0x1E4
        virtual int isMoveEnd() const;  //0x1E8 (1, or the CtrlNpc action-advance query)
        virtual void setWalkRadius(float value); //0x1EC
        virtual void setWalkIdleTime(int value); //0x1F0
        virtual void initWalk(const ml::CVec3* vec); //0x1F4
        virtual void loopMotion(int arg); //0x1F8
        virtual void corpMotion(int a, int b, int c); //0x1FC
        virtual int isActor() { return 0; } //0x200 (tested != 0 in syncReloadObjectNameScale)
        virtual void startEffect(int a, u32 b, int c, u16 d, u8 e); //0x204
        virtual void killEffect(u32 arg); //0x208
        virtual void stopEffect(u32 flag); //0x20C
        virtual int hasEffect(u32 flag); //0x210
        virtual void setEffectsVisible(u32 arg); //0x214
        virtual void clearStatusEffects(); //0x218
        virtual void killAllEffects(); //0x21C
        virtual CfObjectEff* createEffect(u32 id); //0x220 (loader result; 0 when mEffectResEntry/mEffectResToken NULL)

        void disappear();
        void stopFade();
        void setLoadDelay(float seconds);
        void updateCameraAlpha(u32 arg);
        void setupWeaponActs();
        ml::CVec3* getMoveDelta();
        // Play an act. noBlend: start at once; tag: kept in mActTag.
        void startAct(int anim, int noBlend, int tag, int seed);
        // name-guess: no animation, or its state bit 0x8000 is clear.
        int isAnimFlag8000Clear() const {
            int clear = 1;
            if (mTarget[0] != 0 && (mTarget[0]->mMoveFlags & 0x8000) != 0) clear = 0;
            return clear;
        }
        // name-guess: radius of the collision volume.
        f32 getColiRadius() const { return mColi.mBodySize.x; }
        // Movement rate over the rate scale (callers check the scale first).
        f32 getRateRatio() {
            f32 scale = *getRunSpeed();
            return *getWalkSpeed() / scale;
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
        int isVoicePlaying(int value);
        void stopVoice();
        // Entry of the resource (index and serial number) and its shared slot (CfResImpl).
        u16 getResEntrySerial();
        void setResEntrySerial(u16 serial);
        int getResEntryIndex();
        void setResEntryIndex(s16 index);
        int getSharedSlot();
        void setSharedSlot(s16 slot);
        const char* getDefMountName(u32 hand);
        const char* getBatMountName(u32 hand);
        void setColiEnabled(int enabled);
        void setResSuspended(int suspended);
        void playSound(int soundId, int arg3, int priority, f32 volume, f32 maxVolume);
        void stopSound(int soundId, int fade);
        int getSoundRecord();
        void releaseRes();
        void reloadRes();
        u32 getSizeUnits();
        void setModeChange(unsigned long bit);  // script setModeChange
        CfObjectMove* getNpc();
        CColiNode* getColi() { return &mColi; }

        //0x0: vtable
        //0x0-C3: CfObjectModel (mSavedEffectActs at +0xC0)
        // 0xC4-0xCF: primary + 2 sub anim targets. mAnimTarget aliases the
        // head slot: retail clears it in the mem-init (the +0xC4 store
        // precedes the mAnimGame/mColi ctor calls) while the slots are still
        // walked as an array (setActSpeed/Extra loops).
        union {
            cf::CActParamAnimGame* mTarget[3];
            cf::CActParamAnimGame* mAnimTarget;
        };
        CActParamAnimGame mAnimGame; // 0xD0-0x60B primary anim target (mTarget[0] once setupModel runs)
        // 0x60C-0x6BF collision node. Its
        // field_0x24[3..5] (0x63C) is the extent the camera follow limit
        // reads (CamEvtSolveAimPair); field_0xa8 (0x6B4) the behaviour flags;
        // field_0xac (0x6B8) is set to 2 when the region attaches
        // (CfResObjImpl); field_0xb2 (0x6BE) the chain actor's 0x64/0xEC.
        CColiNode mColi;
        CActInput* mController;  // 0x6C0 what moves the object (CtrlPc/CtrlNpc/CtrlEnemy/CtrlRemote, owned)
        u32 mActId;              // 0x6C4 act that runs, 1 = wait (startAct)
        s8 mActTag;              // 0x6C8 its tag, -1 = none
        union {
            u8 mActFlags;        // 0x6C9
            CfActBits mActBits;
        };
        s16 mControllerKind;     // 0x6CA argument of the last createController, -1 = none yet
        u16 mShadowMono;         // 0x6CC put into the model together with the shadow (setShadowVisible)
        s8 mMoveMode;            // 0x6CE last setMoveMode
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
        u8 _6D2[2];             // 0x6D2-0x6D3
        CScnItemAnim* mBattleMotion; // 0x6D4 motions with the weapon drawn (from mBattleMotionData)
        CScnItemAnim* mWeaponMotion; // 0x6D8 motions of the weapon models (from mWeaponMotionData)
        ResInfoEntry* mEffectResEntry; // 0x6DC effect file: where it is loaded
        u32 mEffectResToken;         // 0x6E0 and its packed id (createEffect)
        float mRunSpeed;             // 0x6E4 enemy table run_speed
        float mWalkSpeed;            // 0x6E8 enemy table move_speed
        float mSpeedRate;            // 0x6EC
        float mFadeTime;             // 0x6F0 frames of the running fadeIn or fadeOut
        u8 mBlocksView;              // 0x6F4 the object is between camera and player (isNearCamera)
        u8 _6F5[3];                  // 0x6F5
        ::CScnItemModel* mWeaponModels[2]; // 0x6F8 right and left hand
        nw4r::g3d::ResFileData* mWeaponResFile; // 0x700
        u8* mWeaponMotionData;       // 0x704 .mca file
        u8* mBattleMotionData;       // 0x708 .mca file
        u16 mWeaponMounts[2];        // 0x70C node the weapon hangs on (findWeaponMount)
        u16 mWeaponIds[2];           // 0x710 row in the weapon table
        u8 mWeaponDrawn;             // 0x714
        u8 unk715[3];                // 0x715
        float mShownTransparency;    // 0x718 what updateTransparency gave the model last
    };
}
int getVoicePriority(cf::CfObjectMove* moveObj);
u32 getWeaponDefMount(u32 id, u32 hand);
u32 getWeaponBatMount(u32 id, u32 hand);

// Inline bodies: retail emits them once, in the first object with the vtable (CfObjectEne).
inline u8* cf::CfObjectMove::getWeaponMotionData() { return this->mWeaponMotionData; }
inline u8* cf::CfObjectMove::getBattleMotionData() { return this->mBattleMotionData; }
