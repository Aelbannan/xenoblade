// Voice thread state machines for the battle-main voice system.
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActParamAnimForeign.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_MAIN.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "monolib/math/Random.hpp"

// The voice ids of one battle event: its id (0 ends the table) and pools of voices to
// draw from, each ended by a number below 1 or by its size.
struct VoiceIdListEntry {
    s32 id;          // 0x00
    s16 valsA[4];    // 0x04: pool for BmVoice_FindPoolA
    s16 valsB[22];   // 0x0C: pool for BmVoice_FindPoolB
    s16 valsC[2];    // 0x38: pool for BmVoice_FindPoolC
};
extern VoiceIdListEntry bmVoiceIdTable[];

// Sibling voice-id selectors implemented below.
int BmVoice_FindEquip(cf::CfObjectActor* owner);
int BmVoice_FindGated(cf::CfObjectActor* thread, cf::CfObjectActor* handle, int id);
int BmVoice_FindRatio(cf::CfObjectActor* owner, int arg);

int BmVoice_FindPoolB(cf::CfObjectActor* owner);
int BmVoice_FindPoolC(cf::CfObjectActor* owner);

// name-guess: 22 events, ended by id 0.
VoiceIdListEntry bmVoiceIdTable[24] = {
    { 268, { 211, 201, 202, 203 }, { -1, 205, 206, 205, 206, 205, 206, 205, 206, 205, 206, 205, 206, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, { -1, 0 } },
    { 416, { 211, 201, 202, 203 }, { -1, 206, -1, 207, -1, 205, -1, 208, -1, 209, -1, -1, -1, -1, -1, -1, -1, 212, 213, -1, -1, 214 }, { -1, 0 } },
    { 417, { 211, 201, 202, 203 }, { 203, 205, -1, 206, -1, 205, -1, 208, -1, 207, -1, 207, -1, 213, -1, -1, -1, -1, -1, 212, 204, -1 }, { -1, 0 } },
    { 905, { 211, 201, 202, 203 }, { 204, 206, 208, 206, 208, 207, -1, 205, -1, 209, -1, 210, -1, -1, -1, -1, -1, -1, -1, 212, 213, -1 }, { -1, 0 } },
    { 1205, { 211, 201, 202, 203 }, { 204, 206, 208, 205, -1, 208, -1, 207, -1, 206, -1, -1, -1, -1, -1, -1, -1, -1, 213, 214, 215, 212 }, { -1, 0 } },
    { 1436, { 211, 201, 202, 203 }, { 204, 206, 207, 208, -1, 205, 208, 206, -1, 208, 205, 209, -1, 205, -1, -1, -1, -1, -1, 212, 213, -1 }, { -1, 0 } },
    { 1535, { 211, 201, 202, 203 }, { 204, 209, 207, 205, 208, 206, -1, 209, 211, 212, -1, 209, -1, -1, -1, -1, -1, -1, -1, 214, 215, -1 }, { -1, 0 } },
    { 1622, { 211, 201, 202, 203 }, { -1, 207, -1, 205, -1, 205, -1, 206, -1, 205, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, { -1, 0 } },
    { 1914, { 211, 201, 202, 203 }, { -1, 205, -1, 206, -1, 205, -1, 206, -1, 205, 206, 205, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, { -1, 0 } },
    { 2115, { 211, 201, 202, 203 }, { -1, 209, 207, 208, 205, 205, 208, 206, -1, 205, -1, 209, 207, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, { -1, 0 } },
    { 2116, { 212, 201, 202, 203 }, { 204, 209, 207, 208, 205, 205, 208, 206, -1, 205, -1, 209, 207, -1, -1, -1, -1, -1, -1, 213, -1, -1 }, { -1, 0 } },
    { 2117, { 211, 201, 202, 203 }, { 204, 208, -1, 209, -1, 205, 206, 207, -1, 208, -1, 208, -1, -1, -1, -1, -1, -1, -1, 212, 213, -1 }, { -1, 0 } },
    { 2123, { 211, 201, 202, 203 }, { -1, 209, -1, 207, 208, 206, -1, 207, 205, 205, 209, 205, -1, -1, -1, -1, -1, 212, -1, -1, -1, -1 }, { -1, 0 } },
    { 2501, { 207, 201, 202, 203 }, { 204, 208, 205, 208, 205, 208, 205, 205, 206, 205, -1, 207, -1, 207, -1, -1, -1, -1, -1, 213, 212, -1 }, { 204, 0 } },
    { 2505, { 211, 201, 202, 203 }, { -1, 208, -1, 208, -1, 206, -1, 205, 207, 205, 207, 206, -1, 206, -1, -1, -1, 212, -1, -1, -1, -1 }, { -1, 0 } },
    { 2309, { 211, 201, 202, 203 }, { 204, 207, -1, 205, -1, 207, -1, 209, 206, 210, -1, 208, -1, -1, -1, -1, -1, -1, 213, 214, 215, -1 }, { -1, 0 } },
    { 1316, { 211, 201, 202, 203 }, { -1, 205, 206, 205, 206, 205, 206, 205, 206, 205, 206, 208, -1, 207, -1, 209, -1, -1, 213, -1, -1, -1 }, { -1, 0 } },
    { 1317, { 212, 201, 202, 203 }, { 204, 209, -1, 206, 205, 208, 207, 207, 206, 210, -1, 207, -1, 208, -1, 209, -1, -1, 213, 214, 215, -1 }, { -1, 0 } },
    { 2411, { 211, 201, 202, 203 }, { -1, 207, -1, -1, -1, -1, -1, 206, -1, -1, -1, -1, -1, 205, -1, -1, -1, -1, -1, -1, 213, -1 }, { 212, 0 } },
    { 2407, { 214, 201, 202, 203 }, { -1, 205, 206, 205, 208, 209, -1, 206, -1, 205, 208, 209, -1, 208, 206, 210, 207, -1, -1, -1, -1, -1 }, { -1, 0 } },
    { 2408, { 211, 201, 202, 203 }, { 204, 205, 206, 205, 208, 209, -1, 206, -1, 205, 208, 209, -1, 208, 206, 210, 207, -1, 212, 213, 214, -1 }, { -1, 0 } },
    { 1619, { -1, 201, 202, 203 }, { -1, 211, 213, 211, 213, 204, -1, 216, 213, -1, -1, -1, -1, -1, -1, -1, -1, 216, 215, -1, -1, -1 }, { 216, 0 } },
    { 0, { 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0 } },
    { 0, { 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0 } },
};

// The entry for the event of an actor, or null.
static __inline VoiceIdListEntry* bmFindEntry(cf::CfObjectActor* owner) {
    int cur;
    VoiceIdListEntry* p = bmVoiceIdTable;
    while ((cur = p->id) != 0) {
        if (cur == (s32)owner->unk8C_3)
            return p;
        p++;
    }
    return NULL;
}

// Draws a voice from pool A of the current event; -1 when there is none.
int BmVoice_FindPoolA(cf::CfObjectActor* owner) {
    VoiceIdListEntry* e = bmFindEntry(owner);
    if (e == NULL)
        return -1;
    int i;
    for (i = 0; i < 1 && e->valsA[i] > 0; i++) {
    }
    int n = i < 1 ? 1 : i;
    return e->valsA[ml::math::mtRand(n)];
}


// Draws a voice for the current event. The pool depends on the state of `handle` and
// on `id`.
int BmVoice_FindGated(cf::CfObjectActor* thread,
                             cf::CfObjectActor* handle, int id) {
    VoiceIdListEntry* e = bmFindEntry(thread);
    if (e == NULL)
        return -1;

    // Gate: flag bit 1, battle state 1, work state within [0x10,0x17].
    int gated;
    if (!(handle->unk64 & 2)) {
        gated = 0;
    } else if (HpVoice_MapSubState(handle) != 1) {
        gated = 0;
    } else {
        int st = handle->mTarget[0]->owner08->mField18;
        if (st < 0x10 || 0x17 < st)
            gated = 0;
        else
            gated = 1;
    }

    if (gated != 0) {
        int i;
        for (i = 0; i < 1 && e->valsB[21 + i] > 0; i++) {
        }
        int n = i < 1 ? 1 : i;
        s16 pick = (&e->valsB[21])[ml::math::mtRand(n)];
        if (pick > 0)
            return pick;
    }

    if (id != 0) {
        int i;
        for (i = 0; i < 1 && e->valsA[3 + i] > 0; i++) {
        }
        int n = i < 1 ? 1 : i;
        return (&e->valsA[3])[ml::math::mtRand(n)];
    }

    int i;
    for (i = 0; i < 2 && e->valsA[1 + i] > 0; i++) {
    }
    int n = i < 1 ? 1 : i;
    return (&e->valsA[1])[ml::math::mtRand(n)];
}

// Draws a voice from pool B of the current event.
int BmVoice_FindPoolB(cf::CfObjectActor* owner) {
    VoiceIdListEntry* e = bmFindEntry(owner);
    if (e == NULL)
        return -1;
    int i;
    for (i = 0; i < 1 && e->valsB[i] > 0; i++) {
    }
    int n = i < 1 ? 1 : i;
    return e->valsB[ml::math::mtRand(n)];
}


// Draws a voice from the pool that belongs to the weapon of the actor's current move;
// -1 when its target is not in a fitting state (0x10..0x18).
int BmVoice_FindEquip(cf::CfObjectActor* owner) {
    VoiceIdListEntry* p = bmFindEntry(owner);
    if (p == NULL)
        return -1;

    cf::CActParamAnimGame* target = owner->mTarget[0];
    if (target == NULL)
        return -1;
    CActInput* inner = target->owner08;
    int state = inner->mField18;
    if (!(0x10 <= state && state <= 0x18))
        return -1;

    cf::CAttackParam* equip = owner->CActorParam_getMoveRecord()->unk50;
    if (equip == NULL)
        return -1;

    char* c = (char*)p;
    c += equip->unk77 * 4;
    p = (VoiceIdListEntry*)(c + 0xE);
    s16* v = (s16*)p;
    int i;
    for (i = 0; i < 2 && *v > 0; v++, i++) {
    }
    int n = i < 1 ? 1 : i;
    return ((s16*)p)[ml::math::mtRand(n)];
}

// The voice for how much of the gauge is left after a change by `arg`: one per
// threshold that is crossed.
int BmVoice_FindRatio(cf::CfObjectActor* owner, int arg) {
    VoiceIdListEntry* p = bmFindEntry(owner);
    if (p == NULL)
        return -1;

    cf::CActorParam* vtv = (cf::CActorParam*)owner;
    float num = vtv->CActorParam_getDamageScale();
    float den = vtv->CActorParam_getHp();
    float ratio = ((float)arg + den) / num;
    // Third virtual is fetched after the ratio; each threshold must also
    // exceed this value for its bucket to win.
    float c = vtv->CActorParam_UnkVirtualFunc39();

    int idx;
    if (ratio < 0.2f && 0.2f <= c)
        idx = 3;
    else if (ratio < 0.5f && 0.5f <= c)
        idx = 2;
    else if (ratio < 0.8f && 0.8f <= c)
        idx = 1;
    else if (ratio < 0.9f && 0.9f <= c)
        idx = 0;
    else
        idx = -1;

    if (idx < 0)
        return -1;
    if (4 <= idx)
        return -1;
    return (&p->valsB[17])[idx];
}

// Draws a voice from pool C of the current event.
int BmVoice_FindPoolC(cf::CfObjectActor* owner) {
    VoiceIdListEntry* e = bmFindEntry(owner);
    if (e == NULL)
        return -1;
    int i;
    for (i = 0; i < 1 && e->valsC[i] > 0; i++) {
    }
    int n = i < 1 ? 1 : i;
    return e->valsC[ml::math::mtRand(n)];
}

// Whether the actor may speak and the table has an entry for its event.
int BmVoice_HasEntry(cf::CfObjectActor* owner) {
    if (!(owner->unk64 & 4))
        return 0;
    return bmFindEntry(owner) != NULL;
}

// Battle-main play helper (0xA0-byte variant): when the owner passes the
// +0x3F00 bit-2 gate, aim the embedded voice at +0x3E9C, fetch the voice id
// from the selector, and call the playback helper.
cf::CVS_THREAD* BmVoice_PlayA0(cf::CfObjectActor* owner) {
    if (!(owner->unk64 & 4))
        return NULL;
    cf::CfObjectMove* voicePtr = owner;
    int voiceId = BmVoice_FindEquip(owner);
    RequestVoicePlayback(voicePtr, voiceId, 0xA0);
    return NULL;
}

// Same shape as BmVoice_PlayA0 with the gated selector and buffer size; the
// handle and sub-state id are forwarded to the selector untouched.
cf::CVS_THREAD* BmVoice_Play12C(cf::CfObjectActor* owner, cf::CfObjectActor* handle, int id) {
    if (!(owner->unk64 & 4))
        return NULL;
    cf::CfObjectMove* voicePtr = owner;
    int voiceId = BmVoice_FindGated(owner, handle, id);
    RequestVoicePlayback(voicePtr, voiceId, 0x12C);
    return NULL;
}


// Battle-main play helper (0x0A-byte variant): when the owner passes the
// +0x3F00 bit-2 gate, aim the embedded voice at +0x3E9C, fetch the voice id
// from the selector, and call the playback helper.
cf::CVS_THREAD* BmVoice_Play0A(cf::CfObjectActor* owner) {
    if (!(owner->unk64 & 4))
        return NULL;
    cf::CfObjectMove* voicePtr = owner;
    int voiceId = BmVoice_FindPoolB(owner);
    RequestVoicePlayback(voicePtr, voiceId, 0xA);
    return NULL;
}

// Playback helper gated on a negative request parameter: only when param < 0
// and the +0x3F00 bit-2 gate passes is a voice drawn from the local selector
// and played through the embedded cf::CCharVoice with a 0xB4 buffer.
cf::CVS_THREAD* BmVoice_PlayReqB4(cf::CfObjectActor* owner, int param) {
    if (param >= 0)
        return NULL;
    if (!(owner->unk64 & 4))
        return NULL;
    cf::CfObjectMove* voicePtr = owner;
    int voiceId = BmVoice_FindRatio(owner, param);
    RequestVoicePlayback(voicePtr, voiceId, 0xB4);
    return NULL;
}

cf::CVS_THREAD* BmVoice_Play32(cf::CfObjectActor* owner) {
    if (!(owner->unk64 & 4))
        return NULL;
    cf::CfObjectMove* voicePtr = owner;
    int voiceId = BmVoice_FindPoolC(owner);
    RequestVoicePlayback(voicePtr, voiceId, 0x32);
    return NULL;
}

namespace cf {

// Factory/constructor for the battle-main voice thread. Registers against
// the player's voice handle (embedded voice at +0x3E9C), allocates the
// priority slot (0x10E) and the 0x24-byte thread, constructs it with the
// caller's flag, then installs the first state handler.
CVS_THREAD_BATTLE_MAIN* CVS_THREAD_BATTLE_MAIN::create(int arg) {
    cf::CfObjectMove* voice = (cf::CfObjectMove*)cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* handle = static_cast<cf::CfObjectActor*>(voice);
    if (handle == NULL)
        return NULL;

    u32 captured =
        *handle->cf::CActorState::unk4->getStateData();
    if (testActorStatus(handle, &captured, 0x803) == 0)
        return NULL;

    // Idle check via the handle's vtable slot at 0x2BC.
    if (handle->CActorParam_isBattleLocked() != 0)
        return NULL;

    // Reserve the priority slot, then placement-construct the thread in the
    // voice arena and install the first voice-event handler.
    if (CCharVoiceMan_DispatchById(0x10e, 1) == NULL)
        return NULL;
    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_BATTLE_MAIN));
    if (mem == NULL)
        return NULL;

    CVS_THREAD_BATTLE_MAIN* self = new (mem) CVS_THREAD_BATTLE_MAIN(arg);
    self->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_BATTLE_MAIN::refreshBase);
    return self;
}

// Periodic battle voice refresh: restore the init-state triple, and while
// the player's voice handle reports idle, play a random line (range picked
// by the thread's flag byte) through the embedded voice.
void CVS_THREAD_BATTLE_MAIN::refreshBase() {
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_BATTLE_MAIN::refreshRemap);

    cf::CfObjectMove* voice = (cf::CfObjectMove*)cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* handle = static_cast<cf::CfObjectActor*>(voice);
    if (handle != NULL && handle->CActorParam_isBattleLocked() == 0) {
        if (this->field_0x20 != 0) {
            cf::CfObjectMove* v = handle;
            if (TryRequestVoice(this, v, ml::math::mtRand(2) + 0x51B) == 0)
                this->PlayThreadVoice();
        } else {
            cf::CfObjectMove* v = handle;
            if (TryRequestVoice(this, v, ml::math::mtRand(2) + 0x519) == 0)
                this->PlayThreadVoice();
        }
    }
}

// Same refresh shape as BmVoice_RefreshBase but gated on the thread-blocked check
// and an extra handle remap through HpVoice_PickIdleVoice before the idle probe.
void CVS_THREAD_BATTLE_MAIN::refreshRemap() {
    if (IsThreadVoiceActive(this) != 0)
        return;

    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_BATTLE_MAIN::dispatchUpdate);

    cf::CfObjectMove* voice = (cf::CfObjectMove*)cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* handle = static_cast<cf::CfObjectActor*>(voice);
    // Remap the handle, requiring both the input and the result non-null.
    cf::CfObjectActor* mapped = HpVoice_PickIdleVoice(handle);
    if (handle != NULL && mapped != NULL && mapped->CActorParam_isBattleLocked() == 0) {
        if (this->field_0x20 != 0) {
            cf::CfObjectMove* v = mapped;
            if (TryRequestVoice(this, v, ml::math::mtRand(2) + 0x523) == 0)
                this->PlayThreadVoice();
        } else {
            cf::CfObjectMove* v = mapped;
            if (TryRequestVoice(this, v, ml::math::mtRand(2) + 0x521) == 0)
                this->PlayThreadVoice();
        }
    }
}

// When the CVS thread is not blocked, dispatch the vtable+8 slot (the
// battle-main update virtual) through the +0x1C vtable pointer.
void CVS_THREAD_BATTLE_MAIN::dispatchUpdate() {
    if (IsThreadVoiceActive(this) != 0)
        return;
    (this)->PlayThreadVoice();
}

int CVS_THREAD_BATTLE_MAIN::GetPriority() { return 270; }

} // namespace cf

// Bit-1 gate on +0x3F00 plus the handle's idle-check virtual (vtable 0x2BC),
// then reserve a scratch buffer and play the requested voice through the
// embedded cf::CCharVoice. Any failure returns 0 without playing.

cf::CVS_THREAD* BmVoice_PlayGated(cf::CfObjectActor* owner, int param, int size) {
    if (!(owner->unk64 & 2))
        return NULL;
    if (owner->CActorParam_isBattleLocked() != 0)
        return NULL;
    if (CCharVoiceMan_DispatchById(size, 1) == NULL)
        return NULL;
    cf::CfObjectMove* voicePtr = owner;
    RequestVoicePlayback(voicePtr, param, size);
    return NULL;
}
