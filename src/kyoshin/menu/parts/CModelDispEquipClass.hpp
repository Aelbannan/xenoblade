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

    CScnItemModel* mModel;                     // +0x00
    CScnItemAnim* mMotion;    // +0x04 .mca "BBB" of the character
    CScnItemAnim* mBattleMotion;               // +0x08 .mca "FFF" of the character
    cf::CActParamAnimGame mActParam;           // +0x0C
    s32 mIdleTimer;   // +0x548 frames until the next idle animation
    CScnItemAnim* mWeaponMotion;               // +0x54C .mca of the held weapon
    cf::CActParamAnimGame mWeaponActParams[2]; // +0x550
    CScnItemModel* mWeaponModels[2];           // +0xFC8 one for each hand
    u32 mResIds[8];         // +0xFD0 resource ids: [1] to [5] equipment, [6] weapon
    cf::CfObjectPc* mActor;                    // +0xFF0 name-guess: the character in the field the model is a copy of
    CSchedule* mWeaponEffects[2]; // +0xFF4 running effects of the weapons
};

// Shows a party member with its equipment and weapons, in the party and the equipment menu.
class CModelDispEquip : public IWorkEvent, IActParamEvent, CScheduleChild {
public:
    CModelDispEquip(CScn* scene, s32 memberIndex);
    virtual ~CModelDispEquip();
    virtual bool OnFileEvent(CEventFile* event);
    virtual void onItemMount(CActParamAnim* parent, int kind, int index);
    virtual void onTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 prevKind, u32 actionNo);
    virtual void onRequest(CActParamAnim* src, const ActParamRequestRec* rec);
    virtual void onSound(CActParamAnim* src, const ActParamSoundRec* rec);
    virtual void onEffect(CActParamAnim* src, const ActParamEffectRec* rec);
    virtual void OnScheduleDelete(CSchedule* pSchedule);

    void InitCamera();
    void Update();
    bool IsFadeDone();
    bool IsBuilt();
    void StartFadeIn();
    void StartFadeOut();
    u32 GetMember();
    void StepFadeIn();
    void StepFadeOut();
    void ReleaseHolder(CActParamHolder* holder);
    void Teardown();
    void MoveWeapon(const char* name, int index);
    void MoveFieldWeapon(cf::CfObjectPc* actor, const char* name, int index);
    void MountFieldWeapon(CActParamAnim* parent,
                              int kind, int subKind);
    void MountReserveWeapon(CActParamAnim* unused,
                              int kind, int subKind);
    void SetMember(s32 val);
    void NextMember();
    void PrevMember();
    void TurnModelPlus();
    void TurnModelMinus();
    void MoveCameraUp();
    void MoveCameraDown();
    void MoveCameraNear();
    void MoveCameraFar();
    void ResetViewShifted();
    void ResetView();
    void BuildFieldModel();
    void BuildReserveModel();
    void TickAnim();
    void BuildModel();
    void StepShown();

    // +0x00/+0x04/+0x08: vtables of IWorkEvent, IActParamEvent and CScheduleChild
    CScn* mScene;  // 0x0C owning scene
    CActParamHolder mHolder; // 0x10
    u32 mWeaponId;  // 0x100C row of ITM_wpnlist
    s32 mMemberIndex; // 0x1010 place in the party; the first three are in the field
    u8 mState;     // 0x1014 a State
    f32 mTransparency; // 0x1018 1 invisible, 0 fully shown
    f32 mFadeInDelay; // 0x101C frames waited before the fade in, up to 5
    bool mFadeDone;   // 0x1020 no fade is running
    bool mBuilt;    // 0x1021 the model is up to date; 0 asks for a new one
    FileSlot mFileSlots[9]; // 0x1024-0x108F
    CFileHandle* mEffectFileHandle; // 0x1090
    SchedResData* mEffectData; // 0x1094 effect file of the weapons
    ml::CVec3 mModelPos; // 0x1098
    f32 mModelRotY;     // 0x10A4
    ml::CVec3 mCameraPos;  // 0x10A8
    ml::CVec3 mCameraTarget;  // 0x10B4
    int LoadEffectFile(u32 pcId);

    enum State {
        MODEL_DISP_EQUIP_STATE_HIDDEN = 0,
        MODEL_DISP_EQUIP_STATE_FADE_IN = 1,
        MODEL_DISP_EQUIP_STATE_SHOWN = 2,
        MODEL_DISP_EQUIP_STATE_FADE_OUT = 3
    };
};

// Points an act-rec anim at its event listener (both listener words).
class CActParamAnim;
void setActParamParent(CActParamAnim* anim, IActParamEvent* listener);
