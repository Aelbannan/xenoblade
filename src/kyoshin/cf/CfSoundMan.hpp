#pragma once

#include <types.h>
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include <nw4r/snd.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

#include "kyoshin/cf/code_801C2C14.hpp"

namespace cf {

    struct CfSoundSlot;
    struct CfSoundSlotParam;
    struct CfSoundActorPos;

    // Sound-slot record: 0x268-byte entries in the manager's record array
    // (CfSoundMan::mRecords at +0x9FC). Bit 0 of mFlag marks the slot
    // active; each slot embeds an nw4r SoundArchivePlayer at +0x17C.
    struct CfSoundRecord {
        // Out of line: retail emits it beside the record methods, not in the
        // manager constructor's file.
        CfSoundRecord();

        /* 0x00 */ u16 mFlag;
        u8 field_0x02[0x02];
        /* 0x04 */ u32 field_0x04; // sound-data buffer base (passed to mArchive.Setup)
        /* 0x08 */ u32 field_0x08; // aligned data size
        /* 0x0C */ u32 field_0x0C; // work-buffer size
        /* 0x10 */ u32 field_0x10;
        /* 0x14 */ void* field_0x14; // sound-data buffer; freed by CfSoundMan_ReleaseRecord
        /* 0x18 */ u32 field_0x18;
        /* 0x1C */ u32 field_0x1C;
        /* 0x20 */ u32 field_0x20;
        /* 0x24 */ u32 field_0x24;
        /* 0x28 */ s32 field_0x28; // record id, -1 when unused
        /* 0x2C */ nw4r::snd::MemorySoundArchive mArchive;
        /* 0x17C */ nw4r::snd::SoundArchivePlayer mArchivePlayer;

        void releaseRecord();
        bool loadRecordBuffer(u8* data, u32 size, u32 bufSize);
        bool commitRecordSetup(u32 a, u32 b, u32 c);
        void setRecordFxSend(nw4r::snd::AuxBus bus, float volume);
        void tickRecordPlayer();
        int lookupSoundByParam(s32 target);
        u32 startSlotSound(s32 id, float volume, u32 fadeFrames, CfSoundSlot* slotParam);
        u32 startRecordSound(s32 userParam, float f1, u32 b);
        u32 startTableSound(u32 a, const CfSoundSlotParam* param, float gain1, float gain2);
        u32 playSoundSimple(s32 param, u32 soundId, float gainArg1, float gainArg2);
        void pauseRecordVoices(bool pause, int fade);
        void stopRecordVoices(s32 mode);
        void setSoundVolume(u32 soundId, u32 fadeFrames, float volume);
        void stopRecordSounds(s32 mode, u32 fadeFrames);
        void stopSound(u32 soundId, s32 stopFlag);
        void pauseRecordSounds(s32 targetId, u32 pauseFlag, u32 fadeFrames);
        void setSoundPan(u32 soundId, float pan);
        void applySlotGain(u32 a, u32 b);
    };

    // Sound manager singleton (retail gSoundManInstance, .sbss). Layout:
    // 0x00 header word, 0x04 the two FX slots (2 x 0x4FC = 0x9F8), 0x9FC the
    // 13-record array (0x268 each).
    class CfSoundMan {
    public:
        CfSoundMan();
        ~CfSoundMan();

        static u32 playActorSound(u32 idx, u32 a, u32 b, u32 c, float volume);

        /* 0x00 */ u16 field_0x00;
        u8 field_0x02[0x02];
        /* 0x04 */ FxSoundPair mFx;
        /* 0x9FC */ CfSoundRecord mRecords[13];
    }; // size: 0x2944

    // 0x30-byte sound-slot record: 64 entries in the global table
    // (gCfSoundSlots). Initialized by its ctor, looked up by id
    // (CfSoundMan_FindSlotById), torn down by CfSoundMan_StopSlotsOfSound.
    struct CfSoundSlot {
        CfSoundSlot();

        /* 0x00 */ nw4r::snd::SoundHandle mHandle;
        /* 0x04 */ u16 mId;
        u8 field_0x06[0x02];
        /* 0x08 */ u32 field_0x08;
        /* 0x0C */ u32 field_0x0C;
        /* 0x10 */ u32 field_0x10;
        /* 0x14 */ u32 mSoundId;
        /* 0x18 */ f32 field_0x18;
        /* 0x1C */ f32 field_0x1C;
        /* 0x20 */ u32 field_0x20;
        /* 0x24 */ u32 field_0x24;
        /* 0x28 */ u16 field_0x28;
        /* 0x2A */ u16 field_0x2A;
        /* 0x2C */ u16 field_0x2C;
        /* 0x2E */ s16 field_0x2E;

        s32 readSlotPosition(CfSoundActorPos* out);
        void updateSlot();
    };

    // 12-byte parameter block copied into a sound-slot record at +0x08
    // (see CfSoundMan_WriteSlotParam).
    struct CfSoundSlotParam {
        /* 0x00 */ u32 field_0x00;
        /* 0x04 */ u32 field_0x04;
        /* 0x08 */ u32 field_0x08;
    };

    // 12-byte position block returned by CfSoundActorSrc::getPosition
    // (vtable +0xAC). Copied word-wise into CfSoundSlot::field_0x08..0x10 by
    // the sound-slot starters (CfSoundMan_PlaySoundSimple / CfSoundMan_ReadSlotPosition).
    struct CfSoundActorPos {
        /* 0x00 */ u32 field_0x00;
        /* 0x04 */ u32 field_0x04;
        /* 0x08 */ u32 field_0x08;
    };

    // 3-float staging block used by CfSoundMan_ReadSlotPosition: the struct member layout
    // pins the frame slots (x lowest) while the assignment statement order
    // controls the retail lfs load sequence.
    struct CfSoundPos3f {
        f32 x, y, z;
    };

    // findObjectById(id) result view ("voice source"): the sound-slot starters
    // call the vtable+0xAC slot (getPosition) and the vtable+0x12C slot
    // (vf73, position query) to fetch the actor's position blocks. 74
    // virtuals so getPosition lands at 0x8 + 41*4 = 0xAC and vf73 at
    // 0x8 + 73*4 = 0x12C (MWCC reserves vtable[0]=offset-to-top,
    // vtable[1]=typeinfo).
    class CfSoundActorSrc {
    public:
        virtual void vf00();  virtual void vf01();  virtual void vf02();
        virtual void vf03();  virtual void vf04();  virtual void vf05();
        virtual void vf06();  virtual void vf07();  virtual void vf08();
        virtual void vf09();  virtual void vf10();  virtual void vf11();
        virtual void vf12();  virtual void vf13();  virtual void vf14();
        virtual void vf15();  virtual void vf16();  virtual void vf17();
        virtual void vf18();  virtual void vf19();  virtual void vf20();
        virtual void vf21();  virtual void vf22();  virtual void vf23();
        virtual void vf24();  virtual void vf25();  virtual void vf26();
        virtual void vf27();  virtual void vf28();  virtual void vf29();
        virtual void vf30();  virtual void vf31();  virtual void vf32();
        virtual void vf33();  virtual void vf34();  virtual void vf35();
        virtual void vf36();  virtual void vf37();  virtual void vf38();
        virtual void vf39();  virtual void vf40();
        virtual CfSoundActorPos* getPosition();   // vtable +0xAC
        virtual void vf42();  virtual void vf43();  virtual void vf44();
        virtual void vf45();  virtual void vf46();  virtual void vf47();
        virtual void vf48();  virtual void vf49();  virtual void vf50();
        virtual void vf51();  virtual void vf52();  virtual void vf53();
        virtual void vf54();  virtual void vf55();  virtual void vf56();
        virtual void vf57();  virtual void vf58();  virtual void vf59();
        virtual void vf60();  virtual void vf61();  virtual void vf62();
        virtual void vf63();  virtual void vf64();  virtual void vf65();
        virtual void vf66();  virtual void vf67();  virtual void vf68();
        virtual void vf69();  virtual void vf70();  virtual void vf71();
        virtual void vf72();
        virtual void* vf73(u16 id);                 // vtable +0x12C
        u8 field_0x04[0x98 - 0x04];
        /* 0x98 */ void* field_0x98;              // sub-position object
    };

    // vf73 (vtable +0x12C) result view: floats at +0x0C/+0x1C/+0x2C read by
    // CfSoundMan_ReadSlotPosition (position block).
    struct CfSoundActorPos3 {
        u8 field_0x00[0x0C];
        /* 0x0C */ f32 field_0x0C;
        u8 field_0x10[0x1C - 0x10];
        /* 0x1C */ f32 field_0x1C;
        u8 field_0x20[0x2C - 0x20];
        /* 0x2C */ f32 field_0x2C;
    };

    // obj->field_0x98 sub-object: floats at +0x2DC/+0x2E0/+0x2E4 read by
    // CfSoundMan_ReadSlotPosition (position block).
    struct CfSoundActorSub98 {
        u8 field_0x00[0x2DC];
        /* 0x2DC */ f32 field_0x2DC;
        /* 0x2E0 */ f32 field_0x2E0;
        /* 0x2E4 */ f32 field_0x2E4;
    };

    // Sound-pause request parameters read by CfSoundMan_PauseMatchingSlot (retail .bss,
    // 0x10 bytes). field_0x00 is the target sound id (-1 = all sounds),
    // field_0x04 the fade frames, field_0x08 the pause flag.
    struct CfSoundPauseParam {
        /* 0x00 */ s32 field_0x00;
        /* 0x04 */ u16 field_0x04;
        u8 field_0x06[0x02];
        /* 0x08 */ u32 field_0x08;
        /* 0x0C */ u32 field_0x0C;
    };
}

namespace cf {
    // 64-entry sound-slot table (retail .bss, 0xC00 bytes).
    struct CfSoundSlotTable {
        CfSoundSlot mSlots[64];
    };
}
extern cf::CfSoundSlotTable gCfSoundSlots;



#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>

// MWCC runtime helpers (C linkage so the call relocs bind to the
// retail-unmangled names; same pattern as CMenuQstCnt.hpp).
extern "C" void* __register_global_object(void* object, void* destructor, void* registration);

// Sound-pause request parameters (retail .bss, 0x10 bytes).
extern cf::CfSoundPauseParam gCfSoundPauseParam;

// Default sound-slot constants (retail .sdata2 floats; const routes them into
// the readonly pool so MWCC can hoist the lfs loads early).
extern const float lbl_eu_80667E9C;

// Master-volume backing store (retail .sdata, 8 bytes; written by
// setMasterVolume).
extern float gSoundMasterVolume;

// Retail sound-manager pointer (unmangled at global scope).
extern cf::CfSoundMan* gSoundManInstance;

// Global event/presentation flag words (.sbss). gmGameFlags bit 9 / bit 11
// and gmPauseFlags bit 7 gate the CfSoundMan_PlayRequest sound-start dispatch.

// Sound-start gate helpers (defined in other TUs; C ABI so the call relocs
// bind to the retail-unmangled names).
u32 SysWinSaveIsCreated();
u32 isSaveMenuActive();
u32 ClearMenu_IsPresent();

// Sound-id counter for freshly allocated slots (retail .sdata u16; read and
// written by CfSoundMan_StartSlotSound when a new slot id is assigned).
extern u16 gSoundSlotIdCounter;

// Sound-system-init flag byte (retail .sbss, one byte; cleared by the
// manager ctor before the first InitSoundSystem call).
extern u8 gSoundSystemInitFlag;

// No-op notification handler. Called from CfSoundMan_StartSlotSound when
// nw4r::snd::detail::SoundStartable::detail_StartSound succeeds.
// Left intentionally empty in the retail binary (single blr).
extern "C" void CfSoundMan_PlayFailHook();


// Sound-start gate helpers (defined in other TUs; C ABI so the call relocs
// bind to the retail-unmangled names).
u32 SysWinSaveIsCreated();
u32 isSaveMenuActive();
u32 ClearMenu_IsPresent();

// Sound-id counter for freshly allocated slots (retail .sdata u16; read and
// written by CfSoundMan_StartSlotSound when a new slot id is assigned).
extern u16 gSoundSlotIdCounter;

// Sound-system-init flag byte (retail .sbss, one byte; cleared by the
// manager ctor before the first InitSoundSystem call).
extern u8 gSoundSystemInitFlag;

// No-op notification handler. Called from CfSoundMan_StartSlotSound when
// nw4r::snd::detail::SoundStartable::detail_StartSound succeeds.
// Left intentionally empty in the retail binary (single blr).
extern "C" void CfSoundMan_PlayFailHook();


// Position triple view over CfSoundSlot::field_0x08 (three f32 words copied
// word-wise by the sound-slot starters and read as floats by the per-slot
// update).
struct CfSoundPos3 {
    f32 x;
    f32 y;
    f32 z;
};

// Opaque pose block returned by CScn::findCamera(scene, -1); passed straight
// through to CamMan_ComputeViewFalloff.
struct CfSndPoseBlock {
    u8 data[0x20];
};

// Sound-start gate helpers used by cf::CfSoundMan::playActorSound (defined in
// other TUs).
u32 Pause_IsActive();
class CScn;
CScn* CfRes_getScene();

// Canonical C++ declarations for this unit's exported free functions.
void CfSoundMan_UpdateAllRecords();
void CfSoundMan_BindRecordBuffer(u32 idx, u32 p1, u32 p2, u32 p3);
void CfSoundMan_OpenRecordPlayer(u32 idx, u32 p1, u32 p2, u32 p3);
u32 CfSoundMan_IsRecordActive(u32 idx);
u32 CfSoundMan_PlayRequest(u32 a, u32 b, u32 c, float volume);
u32 CfSoundMan_PlayLinkedParam(u32 idx, u32 a, u32 b, float f1, float f2);
void CfSoundMan_SetSlotVolume(s32 idx, u32 a, u32 b, float volume);
void CfSoundMan_StopSlotByMode(s32 idx, s32 mode, u32 fadeFrames);
void CfSoundMan_ApplySlotStop(s32 idx, u32 a, u32 b);
void CfSoundMan_StopSoundSlots(u32 idx, u32 soundId, s32 stopFlag);
void CfSoundMan_PauseSlotByMode(u32 idx, s32 mode, bool a, u32 b);
void CfSoundMan_SetSlotPan(s32 idx, u32 a, float pan);
void CfSoundMan_WriteSlotGain(s32 idx, u32 a, u32 b);
void CfSoundMan_StopAllModes(s32 mode);
void CfSoundMan_StopMaskedSlots(u32 mask, int stopFlag);
void CfSoundMan_PauseAllRecords(bool pause, int fade);
void CfSoundMan_ApplyFxSendAll(int idx, int fxType, float volume);
void CfSoundMan_ClearFxEffect(u32 index, u32 frame);
void stopSoundMan();
// Stores the master volume and ramps the AX master volume to it over
// fadeTime seconds.
void setMasterVolume(float volume, float fadeTime);
float getMasterVolume();

// Sound-slot table (retail unmangled symbols).
extern "C" cf::CfSoundSlot* CfSoundMan_FindSlotById(u32 id);
extern "C" cf::CfSoundSlot* CfSoundMan_TouchSlotById(u32 id);
// Sets the world position of a playing slot.
extern "C" void CfSoundMan_WriteSlotParam(u32 id, const ml::CVec3* pos);
// Plays sound `a` on record `idx` for the actor with id `b`; returns the slot id.
extern "C" u32 CfSoundMan_PlayActorParam(u32 idx, u32 a, u32 b, float f1, float f2);
extern "C" void CfSoundMan_SweepIdleSlots();
extern "C" void CfSoundMan_ResetAllSlots(s32 stopFlag);
extern "C" void CfSoundMan_StopSlotsOfSound(u32 soundId, s32 stopFlag);
