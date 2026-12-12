// CVS_THREAD_BATTLE_BEGIN: voice thread for battle-start audio events.
// Minimal 30-byte thread buffer; walks a small slot array driving the
// battle-start voice lines.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_BEGIN.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/math/Random.hpp"
#include <cstring>

// us-8053aaa8 (JP 8053e1c0): per-slot voice-relation table read by
// reinitSlots as table[row][col] (row stride 0x30 = 12 ints, 10 rows).
// Defined ahead of the functions so it precedes the ptmf constants in .data,
// as in retail (JP split: CVS_THREAD_BATTLE_BEGIN .data starts here).
int btlBegVoiceRelationTable[10][12] = {
    {0, 2, 2, 0, 0, 2, 0, 2, 2, 0, 1, 0},
    {0, 0, 2, 0, 0, 2, 0, 0, 2, 0, 1, 0},
    {0, 0, 0, 2, 2, 2, 2, 2, 2, 0, 0, 0},
    {0, 0, 0, 0, 2, 2, 0, 0, 0, 0, 2, 1},
    {0, 0, 0, 1, 0, 0, 0, 0, 0, 2, 0, 0},
    {0, 0, 0, 2, 0, 0, 2, 2, 2, 0, 2, 1},
    {1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 0, 2},
    {0, 0, 0, 2, 1, 1, 0, 0, 0, 1, 2, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};

// TU-local helper declarations (moved from CVS_THREAD_BATTLE_BEGIN.hpp).
// C-linkage imports used by this TU's thread helpers (genuine retail C/ABI
// symbols from sibling modules).
extern "C" {
    int RequestVoicePlayback(cf::CCharVoice* voicePtr, int voiceId, int arg);
    int BmVoice_FindPoolA(CVoiceHandle* owner);
    int BmVoice_HasEntry(CVoiceHandle* a);
}

#include "kyoshin/cf/object/CActorParam.hpp"

namespace cf {

// us-802b24f0 (__ct__802AFA80)
// Factory/constructor for the battle-begin voice thread.  Verifies the voice
// handle's embedded character matches player 0 (and the data source is
// ready), computes a phase count from the handle/data sizes (0, 1 or 2),
// then allocates and initialises a new CVS_THREAD_BATTLE_BEGIN object.
CVS_THREAD_BATTLE_BEGIN* CVS_THREAD_BATTLE_BEGIN::create(CVoiceHandle* handle, CVoiceHandle* A) {
    // Bias the handle to its embedded character voice (or keep NULL).
    CCharVoice* biased = (CCharVoice*)handle;
    if (handle != NULL) {
        biased = &handle->voice;
    }
    if (biased != (CCharVoice*)cf::CfGameManager::getPlayer(0)) {
        return NULL;
    }
    if (BmVoice_HasEntry(A) != 0) {
        return NULL;
    }

    // Phase count from the size delta between the handle and the data source.
    // Retail re-computes both sizes for the second comparison (no caching).
    // MWCC evaluates comparison operands right-to-left, so the handle's call
    // is written as the right operand to land its +/-6 boundary between the
    // two virtual calls.
    int count;
    if ((int)((cf::CActorParam*)A)->CActorParam_getActorLevel() <= (int)((cf::CActorParam*)handle)->CActorParam_getActorLevel() - 6)
        count = 0;
    else
        count = (int)((int)((cf::CActorParam*)A)->CActorParam_getActorLevel() < (int)((cf::CActorParam*)handle)->CActorParam_getActorLevel() + 6 ? 1 : 2);

    // Reserve the priority slot, then placement-construct the object in the
    // voice arena and install the first voice-event handler.
    if (CCharVoiceMan_DispatchById(0x1e, 1) == NULL) {
        return NULL;
    }
    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_BATTLE_BEGIN));
    if (mem == NULL) {
        return NULL;
    }

    CVS_THREAD_BATTLE_BEGIN* obj = new (mem) CVS_THREAD_BATTLE_BEGIN(A, count);
    obj->mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BATTLE_BEGIN::initSlots);
    return obj;
}

// us-802b26c4 (BtlBeg_InitSlots_FC54)
// Init: restore the base state triple, seed the slot array from the manager
// (capacity 3), then dispatch to the process virtual when the slot count is
// non-positive.
void CVS_THREAD_BATTLE_BEGIN::initSlots() {
    CVS_THREAD_BATTLE_BEGIN* self = this;
    mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BATTLE_BEGIN::reinitSlots);

    int cnt = HpVoice_CollectIdle((CVoiceHandle**)&self->field_0x28[0], 3, 0);
    s16 scnt = (s16)cnt;
    self->field_0x38 = scnt;
    if (scnt > 0) return;
    self->PlayThreadVoice();
}

void CVS_THREAD_BATTLE_BEGIN::reinitSlots(){
    mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BATTLE_BEGIN::advanceSlot);
}

// us-802b2b5c (BtlBeg_AdvanceSlot_00EC)
// Advance the active-slot counter (up or down, per the direction flag).  When
// the counter wraps back to 0 the process virtual is dispatched again.
void CVS_THREAD_BATTLE_BEGIN::advanceSlot() {
    CVS_THREAD_BATTLE_BEGIN* self = this;
    if (IsThreadVoiceActive(self) != 0) return;

    mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BATTLE_BEGIN::reinitSlots);

    if (self->field_0x3a == 0) {
        // forward direction: bump the counter, wrap to 0 at the limit
        int nv = self->field_0x36 + 1;
        self->field_0x36 = (s16)nv;
        if (self->field_0x38 <= (s16)nv) self->field_0x36 = 0;
    } else {
        // reverse direction: decrement, wrap to limit-1 on underflow
        s16 newv = (s16)(self->field_0x36 - 1);
        self->field_0x36 = newv;
        if (newv < 0) self->field_0x36 = (s16)(self->field_0x38 - 1);
    }

    if (self->field_0x36 != 0) return;
    self->PlayThreadVoice();
}

// us-802b2c20 (BtlBeg_RemoveVoice_01B0)
// Remove a released voice from the slot array (and the dedicated slot) by
// matching the embedded CCharVoice pointer against the one being freed.
void CVS_THREAD_BATTLE_BEGIN::DetachThreadVoice(CCharVoice* voicePtr) {
    CVS_THREAD_BATTLE_BEGIN* self = this;
    CVS_THREAD::DetachThreadVoice(voicePtr);
    CVoiceHandle* handle;
    CCharVoice* vp;
    // Word-walk over the object so the slot loads fold the 0x28 field offset
    // (retail walks with base = self, load offset 0x28, step 4).
    u32* w = (u32*)self;
    int i = 0;
    while (i < self->field_0x38) {
        handle = *(CVoiceHandle**)(w + 0xA);
        vp = (CCharVoice*)handle;
        if (handle != NULL) {
            vp = &handle->voice;
        }
        if (vp == voicePtr) {
            *(CVoiceHandle**)(w + 0xA) = NULL;
        }
        w++;
        i++;
    }
    handle = self->field_0x24;
    vp = (CCharVoice*)handle;
    if (handle != NULL) {
        vp = &handle->voice;
    }
    if (vp == voicePtr) {
        self->field_0x24 = NULL;
    }
}

// us-802b2cb8 (BtlBeg_SelectVoiceId_0248)
// Select a battle-start voice ID from the current handle playback state.
// Dispatches on HpVoice_MapSubState(handle); `this` is unused.
int CVS_THREAD_BATTLE_BEGIN::selectVoiceId(CVoiceHandle* handle) {
    int r;
    switch (HpVoice_MapSubState(handle)) {
    case 1: {
        int x = (int)handle->field_0x3374;
        if ((x & 0x4000) != 0) {
            r = 1;
        } else {
            r = -(x >> 15 & 1) & 2;
        }
        break;
    }
    case 2:
        r = 3;
        break;
    case 3: {
        int y = handle->field_0x3F28;
        r = (((y - 8) == 0) ? 1 : 0) + 4;
        break;
    }
    case 4: {
        int x = (int)handle->field_0x3374;
        if ((x & 0x4000) != 0) {
            r = 7;
        } else {
            r = 6;
            if ((x & 0x8000) != 0) {
                r = 8;
            }
        }
        break;
    }
    case 5:
        r = 9;
        break;
    case 6:
        r = 10;
        break;
    case 7:
        r = 11;
        break;
    default:
        r = -1;
        break;
    }
    return r;
}

// us-802b2dac (BtlBeg_PlayGate_033C)
int CVS_THREAD_BATTLE_BEGIN::GetPriority() {
    return 0x1E;
}

} // namespace cf

// us-802b2db4 (BtlBeg_PlayLine_0344)
// Play a battle-start line: when the manager flags are active, compute the
// embedded voice pointer and play the 0x1E-byte voice for the current ID.
extern "C" int BtlBeg_PlayLine_0344(CVoiceHandle* self) {
    if (!(self->field_0x3F00 & 0x04)) return 0;
    CVoiceHandle* h = self;
    cf::CCharVoice* vp = (cf::CCharVoice*)h;
    if (h != NULL) vp = &h->voice;
    RequestVoicePlayback(vp, BmVoice_FindPoolA(self), 0x1e);
    return 0;
}

// us-802b2e14 (BtlBeg_IsVoiceBit_03A4)
// Bit test on the shared voice-ID helper: report whether its second-lowest
// bit is set.
extern "C" int BtlBeg_IsVoiceBit_03A4(CVoiceHandle* self) {
    int x = BmVoice_FindPoolA(self);
    return (int)((((u32)(-x) & (u32)(~x)) >> 31) & 1);
}
