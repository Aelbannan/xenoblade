#pragma once

// The class alone, for CPartyStateWin, which has it as a member.
#include <types.h>
#include <revolution/MTX.h>
#include "monolib/core/CSchedule.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"

class CFileHandle;
class CEventFile;
class CScnItemAnim;
class CScnItemModel;
struct SchedResData;
namespace cf { class CfObjectPc; }

// File slot: 12 bytes per entry
struct FileSlot {
    FileSlot() : handle(nullptr), data(nullptr), flag(0) {}

    CFileHandle* handle; // 0x00 file handle (CDeviceFile::readFile result)
    void* data;          // 0x04 the file: slots 0 to 5 models, 6 to 8 motions
    u8 flag;             // 0x08
    u8 _pad[3];
};

struct CActParamHolder {
    CActParamHolder() {}

    CScnItemModel* mModel; // +0x00 display model (CScn::loadModel result)
    CScnItemAnim* mMcaAnim;   // +0x04 base MCA anim (initMcaFile result; pushAnimNode source)
    CScnItemAnim* mStateAnim; // +0x08 state MCA anim (initMcaFile result; attachAnimObj target)
    cf::CActParamAnimGame actParam; // +0x0C (0x53C bytes)
    s32 timer;        // +0x548
    CScnItemAnim* mWeaponAnim; // 0x54C motion of the weapon model (the .mca of the held weapon)
    cf::CActParamAnimGame actParams[2]; // +0x550 (0xA78 bytes)
    CScnItemModel* animModelPtrs[2]; // +0xFC8 attached weapon models (CScn::loadModel results)
    u32 equipPtrs[8];       // +0xFD0
    cf::CfObjectPc* currentActor; // +0xFF0 actor the model was built from (name ours)
    CSchedule* animPtrs[2];      // +0xFF4 attached effect schedules (addSchedReq results)
};

// Shows a party member with its equipment and weapons, in the party and the equipment menu.
class CModelDispEquip : public IWorkEvent, IActParamEvent, CScheduleChild {
public:
    CModelDispEquip(CScn* scene, s32 equipSlot);
    virtual ~CModelDispEquip();
    virtual bool OnFileEvent(CEventFile* event);
    virtual void onItemMount(CActParamAnim* parent, int kind, int index);
    virtual void driveTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 chainId, u32 extra);
    virtual void dispatchRequest(CActParamAnim* src, const CfMoveReqParam* cmd);
    virtual void driveMoveSounds(CActParamAnim* src, const CfMoveSndParam* param);
    virtual void driveRequest(CActParamAnim* src, const CfMoveParam* param);
    virtual void OnScheduleDelete(CSchedule* pSchedule);

    void SyncScalePose();
    void StepStateDispatch();
    bool IsFadeDone();
    bool IsBuilt();
    void StartFadeOut();
    void StartFadeIn();
    u32 GetEquipSlot();
    void StepFadeOut();
    void StepFadeIn();
    void TeardownHolder(CActParamHolder* holder);
    void ResetDisplay();
    void RearmAnimSlot(const char* name, int index);
    void RearmAnimSlotChecked(cf::CfObjectPc* actor, const char* name, int index);
    void SwapPartyEquip(CActParamAnim* parent,
                              int kind, int subKind);
    void SwapWeaponEquip(CActParamAnim* unused,
                              int kind, int subKind);
    void SetEquipSlot(s32 val);
    void NextEquipSlot();
    void PrevEquipSlot();
    void TurnModelPlus();
    void TurnModelMinus();
    void MoveCameraUp();
    void MoveCameraDown();
    void MoveCameraNear();
    void MoveCameraFar();
    void ResetViewShifted();
    void ResetView();
    void BuildPartyModel();
    void BuildEquipModel();
    void TickAnim();
    void BuildDisplay();
    void StepIdleBuildOrTick();

    // +0x00/+0x04/+0x08: vtables of IWorkEvent, IActParamEvent and CScheduleChild
    CScn* mScene;  // 0x0C owning scene
    CActParamHolder actParamHolder; // 0x10 (extends to 0x100C, covers the
                                    // equipPtrs/currentActor/animPtrs tail)
    u32 weaponId;  // 0x100C
    s32 equipSlot; // 0x1010
    u8 state;      // 0x1014
    f32 alpha;     // 0x1018
    f32 alphaTimer; // 0x101C
    bool fadeDone;   // 0x1020 no fade is running
    bool built;    // 0x1021 the model is up to date; 0 asks StepIdleBuildOrTick to build it
    FileSlot fileSlots[9]; // 0x1024-0x108F
    CFileHandle* modelFileHandle; // 0x1090
    SchedResData* effectData; // 0x1094 effect file of the weapons
    ml::CVec3 mModelPos; // 0x1098
    f32 mModelRotY;     // 0x10A4
    ml::CVec3 mCameraPos;  // 0x10A8
    ml::CVec3 mCameraTarget;  // 0x10B4
    int LoadModelArc(u32 pcId);

    enum State {
        MODEL_DISP_EQUIP_STATE_BUILD_DISPLAY = 0,
        MODEL_DISP_EQUIP_STATE_STEP_FADE_OUT = 1,
        MODEL_DISP_EQUIP_STATE_STEP_IDLE_BUILD_OR_TICK = 2,
        MODEL_DISP_EQUIP_STATE_STEP_FADE_IN = 3
    };
};

// Points an act-param anim at its event listener (both listener words).
class CActParamAnim;
void setActParamParent(CActParamAnim* anim, IActParamEvent* listener);
