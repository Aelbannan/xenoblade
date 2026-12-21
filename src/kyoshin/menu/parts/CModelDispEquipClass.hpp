#pragma once

// Class-only header for CModelDispEquip: the class, its CActParamHolder member
// and FileSlot. No imports here, so units that embed the class (CPartyStateWin
// at +0x3090) can include it without the unit-private declarations in
// CModelDispEquip.hpp.
#include <types.h>
#include "monolib/core/CSchedule.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"

class CFileHandle;
class CEventFile;
class CScnItemAnim;
class CScnItemModel;
namespace cf { class CfObjectPc; }

// File slot: 12 bytes per entry
struct FileSlot {
    CFileHandle* handle; // 0x00 file handle (CDeviceFile::readFile result)
    u8* data;            // 0x04 loaded file buffer (CFileHandle::mData)
    u8 flag;             // 0x08
    u8 _pad[3];
};

// Retail __dt__801FF6F0 is this struct's out-of-line (global) destructor: an
// empty body whose extab destroys actParams[] then actParam. The ctor is the
// implicit one, inlined into CModelDispEquip's ctor.
struct CActParamHolder {
    CActParamHolder() {}
    ~CActParamHolder();
    CScnItemModel* mModel; // +0x00 display model (CScn::loadModel result)
    CScnItemAnim* mMcaAnim;   // +0x04 base MCA anim (initMcaFile result; pushAnimNode source)
    CScnItemAnim* mStateAnim; // +0x08 state MCA anim (initMcaFile result; attachAnimObj target)
    cf::CActParamAnimGame actParam; // +0x0C (0x53C bytes)
    s32 timer;        // +0x548
    CScnItemAnim* unk_55C; // +0x54C anim item (CScn::createItemAnim result)
    cf::CActParamAnimGame actParams[2]; // +0x550 (0xA78 bytes)
    CScnItemModel* animModelPtrs[2]; // +0xFC8 attached weapon models (CScn::loadModel results)
    u32 equipPtrs[8];       // +0xFD0
    u32 currentModelPtr;    // +0xFF0
    CSchedule* animPtrs[2];      // +0xFF4 attached effect schedules (EffRoot_AddSchedReq results)
};

// Real retail class. The base list (lbl_eu_805355A4) names only IWorkEvent,
// so IActParamEvent (+0x4) and CScheduleChild (+0x8) are private bases. The
// overrides are declared in retail vtable-append order (actParamNop0,
// driveTransition, dispatchRequest, driveMoveSounds, driveRequest,
// OnScheduleDelete); MWCC emits the @4@/@8@ this-adjust thunks.
class CModelDispEquip : public IWorkEvent, IActParamEvent, CScheduleChild {
public:
    CModelDispEquip(u32 somePtr, s32 equipSlot);
    virtual ~CModelDispEquip();
    virtual bool OnFileEvent(CEventFile* event);
    virtual void actParamNop0(CActParamAnim* parent, int kind, int index);
    virtual void driveTransition(CActParamAnim* src, u32 kind, u32 arg2, u32 chainId, u32 extra);
    virtual void dispatchRequest(CActParamAnim* src, const CfMoveReqParam* cmd);
    virtual void driveMoveSounds(CActParamAnim* src, CfMoveSndParam* param);
    virtual void driveRequest(CActParamAnim* src, CfMoveParam* param);
    virtual void OnScheduleDelete(CSchedule* pSchedule);

    void resetBase();
    u8 getState20();
    u8 getState21();
    void setState14();
    void setState14_3();
    static void storeFloats(float* dest, float a, float b, float c, float d);
    void SyncScalePose();
    void StepStateDispatch();
    int GetState20();
    int GetState21();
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
    void FadeAlphaUp();
    void FadeAlphaDown();
    void ScaleHeightUp();
    void ScaleHeightDown();
    void ScaleDepthDown();
    void ScaleDepthUp();
    void ResetColorStep();
    void ResetColorWhite();
    void BuildPartyModel();
    void BuildEquipModel();
    void TickAnim();
    void BuildDisplay();
    void StepIdleBuildOrTick();

    // ---- Layout ----
    // +0x00/+0x04/+0x08: IWorkEvent / IActParamEvent / CScheduleChild vptrs.
    CScn* somePtr;  // 0x0C owning scene
    CActParamHolder actParamHolder; // 0x10 (extends to 0x100C, covers the
                                    // equipPtrs/currentModelPtr/animPtrs tail)
    u32 weaponId;  // 0x100C
    s32 equipSlot; // 0x1010
    u8 state;      // 0x1014
    u8 _pad1015[3];
    f32 alpha;     // 0x1018
    f32 alphaTimer; // 0x101C
    u8 state20;    // 0x1020
    u8 state21;    // 0x1021
    u8 _pad1022[2];
    FileSlot fileSlots[9]; // 0x1024-0x108F
    CFileHandle* modelFileHandle; // 0x1090
    u8* modelData;  // 0x1094
    f32 colorR;     // 0x1098
    f32 colorG;     // 0x109C
    f32 colorB;     // 0x10A0
    f32 colorA;     // 0x10A4
    f32 scale1[3];  // 0x10A8
    f32 scale2[3];  // 0x10B4
    int LoadModelArc(u32 param);

    enum State {
        MODEL_DISP_EQUIP_STATE_BUILD_DISPLAY = 0,
        MODEL_DISP_EQUIP_STATE_STEP_FADE_OUT = 1,
        MODEL_DISP_EQUIP_STATE_STEP_IDLE_BUILD_OR_TICK = 2,
        MODEL_DISP_EQUIP_STATE_STEP_FADE_IN = 3
    };
};

// Points an act-param anim at its event listener (both listener words).
class CActParamAnim;
void ModelDispEquip_SetActParamParent(CActParamAnim* anim, IActParamEvent* listener);
