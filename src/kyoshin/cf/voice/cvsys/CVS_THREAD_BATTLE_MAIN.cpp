// Voice thread state machines for the battle-main voice system.
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_MAIN.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "monolib/math/Random.hpp"

// C-linkage imports from sibling modules (no compatible declaring header in
// scope; mirrors CVS_THREAD_CHAIN.hpp).
extern "C" {
    int  RequestVoicePlayback(cf::CCharVoice* voicePtr, int voiceId, int arg);
}

// ── Shared views over the voice-owner object ─────────────────────────────

// Voice-owner object is CVoiceHandle (CVS_THREAD.hpp): manager flags at
// +0x3F00 (bit 2 gates battle-main playback), sub-state id at +0x3F28,
// target chain at +0x3F60.
// Retired owner-view struct -> CVoiceHandle (members field_0x3F00,
// field_0x3F28, unkTarget all declared in the shared header).
// (was: pad 0x3F00 / u32 field_0x3F00 / pad / u16 field_0x3F28 / pad /
// UnkTarget* unkTarget.)
// (line-count padding: this comment occupies the 9-line struct footprint)
// (padding)
// (padding)
// (padding)

// One 60-byte entry of the battle-main voice-id table; the leading word is
// the id (0 terminates the list) and the rest hold three halfword pools
// consumed by the per-event voice-id selectors.
struct VoiceIdListEntry {
    s32 id;          // 0x00
    s16 valsA[4];    // 0x04: pool for BmVoice_FindPoolA
    s16 valsB[22];   // 0x0C: pool for BmVoice_FindPoolB
    s16 valsC[2];    // 0x38: pool for BmVoice_FindPoolC
};
extern VoiceIdListEntry bmVoiceIdTable[];

// Sibling voice-id selectors implemented below.
extern "C" int BmVoice_FindEquip(CVoiceHandle* owner);
extern "C" int BmVoice_FindGated(CVoiceHandle* thread, CVoiceHandle* handle, int id);
// Retail exports this selector as an unmangled symbol, so it keeps C linkage
// (callers' bl relocs target the plain name).
int BmVoice_FindRatio(CVoiceHandle* owner, int arg);

// Import without a declaring header (compile-only scaffolding).
extern "C" CVoiceHandle* HpVoice_PickIdleVoice(CVoiceHandle* handle);

// BmHandleSubView retired -> CVoiceHandle::unk4 (declared in CVS_THREAD.hpp).
// (was: address-view struct over handle+0x04; the member exists, untyped.)
// (kept as 4 comment lines to preserve downstream line numbers.)
//

extern "C" int BmVoice_FindPoolA(CVoiceHandle* owner);
int BmVoice_PlayA0(CVoiceHandle* owner);
int BmVoice_Play12C(CVoiceHandle* owner, CVoiceHandle* handle, int id);
int BmVoice_Play0A(CVoiceHandle* owner);
int BmVoice_PlayReqB4(CVoiceHandle* owner, int param);
int BmVoice_Play32(CVoiceHandle* owner);
int BmVoice_PlayGated(CVoiceHandle* owner, int param, int size);
extern "C" int BmVoice_FindPoolB(CVoiceHandle* owner);
// C-linkage so the retail unmangled symbol BmVoice_FindPoolC is referenced.
extern "C" int BmVoice_FindPoolC(CVoiceHandle* owner);
extern "C" int BmVoice_HasEntry(CVoiceHandle* owner);

// name-guess: 0x8053A4B8 table: 22 rows keyed by CVoiceHandle::field_0x3F28
// (0 terminates), each with three voice-id pools; consumed by BmVoice_Find*.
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

// Same-TU inline search helper (btm_bda_to_acl pattern): the inlined
// `return p` lowers to retail's branch-over-branch `bne next; b found`
// split, which every direct loop form folds into a single beq.
static __inline VoiceIdListEntry* bmFindEntry(CVoiceHandle* owner) {
    int cur;
    VoiceIdListEntry* p = bmVoiceIdTable;
    while ((cur = p->id) != 0) {
        if (cur == (s32)owner->field_0x3F28)
            return p;
        p++;
    }
    return NULL;
}

// Scan the 60-stride list at bmVoiceIdTable for the entry whose id matches
// the owner's +0x3F28 sub-state, then draw a random voice from pool A.
int BmVoice_FindPoolA(CVoiceHandle* owner) {
    VoiceIdListEntry* e = bmFindEntry(owner);
    if (e == NULL)
        return -1;
    // Count the leading positive run of pool A (one step max).
    int i;
    for (i = 0; i < 1 && e->valsA[i] > 0; i++) {
    }
    int n = i < 1 ? 1 : i;
    return e->valsA[ml::math::mtRand(n)];
}

// Battle-main play helper (0x0A-byte variant): when the owner passes the
// +0x3F00 bit-2 gate, aim the embedded voice at +0x3E9C, fetch the voice id
// from the selector, and call the playback helper.
int BmVoice_Play0A(CVoiceHandle* owner) {
    if (!(owner->field_0x3F00 & 4))
        return 0;
    cf::CCharVoice* voicePtr = (cf::CCharVoice*)owner;
    if (owner != NULL) {
        voicePtr = &owner->voice;
    }
    int voiceId = BmVoice_FindPoolB((CVoiceHandle*)owner);
    RequestVoicePlayback(voicePtr, voiceId, 0xA);
    return 0;
}

// Same scan as BmVoice_FindPoolA, drawing from pool B. Retail keeps the
// selectors outlined (callers emit bl): the unit builds with -inline noauto.
int BmVoice_FindPoolB(CVoiceHandle* owner) {
    VoiceIdListEntry* e = bmFindEntry(owner);
    if (e == NULL)
        return -1;
    // Count the leading positive run of pool B (one step max).
    int i;
    for (i = 0; i < 1 && e->valsB[i] > 0; i++) {
    }
    int n = i < 1 ? 1 : i;
    return e->valsB[ml::math::mtRand(n)];
}

// Same scan as BmVoice_FindPoolA, drawing from pool C.
int BmVoice_FindPoolC(CVoiceHandle* owner) {
    VoiceIdListEntry* e = bmFindEntry(owner);
    if (e == NULL)
        return -1;
    // Count the leading positive run of pool C (one step max).
    int i;
    for (i = 0; i < 1 && e->valsC[i] > 0; i++) {
    }
    int n = i < 1 ? 1 : i;
    return e->valsC[ml::math::mtRand(n)];
}

// ── us-802b1a9c (BmVoice_FindEquip) ─────────────────────────────────────────────
// Scan the 60-stride list at bmVoiceIdTable for the entry matching the
// owner's +0x3F28 sub-state, validate the 0x3F60 -> 0x08 -> 0x18 chain
// (value must lie in [0x10,0x18]), fetch the equipment-data pool selected
// by the work object's byte at +0x77, and draw a random halfword from the
// leading run of positive entries (capped at 2).
int BmVoice_FindEquip(CVoiceHandle* owner) {
    VoiceIdListEntry* p = bmFindEntry(owner);
    if (p == NULL)
        return -1;

    // Guard chain: null target gets its own exit; the state range check
    // shares one load across an || so retail emits blt/ble around one
    // shared fail block.
    UnkTarget* target = owner->unkTarget;
    if (target == NULL)
        return -1;
    UnkTargetInner* inner = target->field_0x08;
    int state = inner->field_0x18;
    // Constant-first lower bound keeps retail's two cmpi tests (the
    // `state >= 0x10` spelling folds to subi/cmpli).
    if (!(0x10 <= state && state <= 0x18))
        return -1;

    // The move record (CActorParam +0x2A4) is the work object; its +0x50
    // selects the pool byte.
    UnkEquipData* equip = ((UnkWorkObj*)((cf::CActorParam*)owner)->CActorParam_getMoveRecord())->field_0x50;
    if (equip == NULL)
        return -1;

    // Pool base lands in the scan-variable register (r31 in retail) and a
    // separate cursor walks it; the random pick indexes the pool base.
    // Cursor copy of p advanced first; p then re-points via the cursor
    // (retail add-into-temp / addi-into-base / mr chain).
    char* c = (char*)p;
    c += equip->field_0x77 * 4;
    p = (VoiceIdListEntry*)(c + 0xE);
    s16* v = (s16*)p;
    int i;
    for (i = 0; i < 2 && *v > 0; v++, i++) {
    }
    int n = i < 1 ? 1 : i;
    return ((s16*)p)[ml::math::mtRand(n)];
}

// Bit-2 gate on +0x3F00, then scan the 60-stride list at bmVoiceIdTable for
// an entry matching the +0x3F28 id; returns whether a match was found.
int BmVoice_HasEntry(CVoiceHandle* owner) {
    if (!(owner->field_0x3F00 & 4))
        return 0;
    return bmFindEntry(owner) != NULL;
}

// Battle-main play helper (0xA0-byte variant): when the owner passes the
// +0x3F00 bit-2 gate, aim the embedded voice at +0x3E9C, fetch the voice id
// from the selector, and call the playback helper.
int BmVoice_PlayA0(CVoiceHandle* owner) {
    if (!(owner->field_0x3F00 & 4))
        return 0;
    cf::CCharVoice* voicePtr = (cf::CCharVoice*)owner;
    if (owner != NULL) {
        voicePtr = &owner->voice;
    }
    int voiceId = BmVoice_FindEquip((CVoiceHandle*)owner);
    RequestVoicePlayback(voicePtr, voiceId, 0xA0);
    return 0;
}

// Same shape as BmVoice_PlayA0 with the gated selector and buffer size; the
// handle and sub-state id are forwarded to the selector untouched.
int BmVoice_Play12C(CVoiceHandle* owner, CVoiceHandle* handle, int id) {
    if (!(owner->field_0x3F00 & 4))
        return 0;
    cf::CCharVoice* voicePtr = (cf::CCharVoice*)owner;
    if (owner != NULL) {
        voicePtr = &owner->voice;
    }
    int voiceId = BmVoice_FindGated(owner, handle, id);
    RequestVoicePlayback(voicePtr, voiceId, 0x12C);
    return 0;
}

// ── us-802b1828 (BmVoice_FindGated) ─────────────────────────────────────────────
// Full retail signature (thread state, voice handle, sub-state id).
// Scans the 60-stride id table for the thread's +0x3F28 sub-state; on a hit,
// draws a random voice id from the pool selected by the handle's battle
// state. When the handle gate (flag bit 1, state 1, work state 0x10-0x17)
// passes it probes pool +0x36 (cap 1) and only accepts a positive draw,
// otherwise it falls through to the id-based pools (+0xA cap 1 for nonzero
// id, +6 cap 2 for zero id).
extern "C" int BmVoice_FindGated(CVoiceHandle* thread,
                             CVoiceHandle* handle, int id) {
    VoiceIdListEntry* e = bmFindEntry(thread);
    if (e == NULL)
        return -1;

    // Gate: flag bit 1, battle state 1, work state within [0x10,0x17].
    int gated;
    if (!(handle->field_0x3F00 & 2)) {
        gated = 0;
    } else if (HpVoice_MapSubState((CVoiceHandle*)handle) != 1) {
        gated = 0;
    } else {
        int st = handle->unkTarget->field_0x08->field_0x18;
        if (st < 0x10 || 0x17 < st)
            gated = 0;
        else
            gated = 1;
    }

    if (gated != 0) {
        // Leading positive run of pool +0x36 (one step max); only a positive
        // draw is accepted, otherwise fall through to the id pools.
        int i;
        for (i = 0; i < 1 && e->valsB[21 + i] > 0; i++) {
        }
        int n = i < 1 ? 1 : i;
        s16 pick = (&e->valsB[21])[ml::math::mtRand(n)];
        if (pick > 0)
            return pick;
    }

    if (id != 0) {
        // Leading positive run of pool +0xA (one step max).
        int i;
        for (i = 0; i < 1 && e->valsA[3 + i] > 0; i++) {
        }
        int n = i < 1 ? 1 : i;
        return (&e->valsA[3])[ml::math::mtRand(n)];
    }

    // Leading positive run of pool +6 (two steps max).
    int i;
    for (i = 0; i < 2 && e->valsA[1 + i] > 0; i++) {
    }
    int n = i < 1 ? 1 : i;
    return (&e->valsA[1])[ml::math::mtRand(n)];
}

// Playback helper gated on a negative request parameter: only when param < 0
// and the +0x3F00 bit-2 gate passes is a voice drawn from the local selector
// and played through the embedded cf::CCharVoice with a 0xB4 buffer.
int BmVoice_PlayReqB4(CVoiceHandle* owner, int param) {
    if (param >= 0)
        return 0;
    if (!(owner->field_0x3F00 & 4))
        return 0;
    cf::CCharVoice* voicePtr = (cf::CCharVoice*)owner;
    if (owner != NULL) {
        voicePtr = &owner->voice;
    }
    // Retail forwards the request parameter into the selector unchanged.
    int voiceId = BmVoice_FindRatio((CVoiceHandle*)owner, param);
    RequestVoicePlayback(voicePtr, voiceId, 0xB4);
    return 0;
}

int BmVoice_Play32(CVoiceHandle* owner) {
    if (!(owner->field_0x3F00 & 4))
        return 0;
    cf::CCharVoice* voicePtr = (cf::CCharVoice*)owner;
    if (owner != NULL) {
        voicePtr = &owner->voice;
    }
    int voiceId = BmVoice_FindPoolC((CVoiceHandle*)owner);
    RequestVoicePlayback(voicePtr, voiceId, 0x32);
    return 0;
}

namespace cf {

// ── us-802b203c (__ct__802AF5CC) ────────────────────────────────────────────
// Factory/constructor for the battle-main voice thread. Registers against
// the player's voice handle (embedded voice at +0x3E9C), allocates the
// priority slot (0x10E) and the 0x24-byte thread, constructs it with the
// caller's flag, then installs the first state handler.
CVS_THREAD_BATTLE_MAIN* CVS_THREAD_BATTLE_MAIN::create(int arg) {
    cf::CCharVoice* voice = (cf::CCharVoice*)cf::CfGameManager::getPlayer(0);
    CVoiceHandle* handle = (CVoiceHandle*)voice;
    if (voice != NULL) {
        handle = (CVoiceHandle*)((u8*)voice - 0x3E9C);
    }
    if (handle == NULL)
        return NULL;

    // The actor's +0x04 Move sub-object (CObjectState::getStateData, +0x30)
    // returns a node whose leading word is captured into the frame local.
    u32 captured =
        *(u32*)((cf::CObjectState*)handle->unk4)->getStateData();
    if (testActorStatus(handle, &captured, 0x803) == 0)
        return NULL;

    // Idle check via the handle's vtable slot at 0x2BC.
    if (((cf::CActorParam*)handle)->CActorParam_isBattleLocked() != 0)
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

// ── us-802b2194 (BmVoice_RefreshBase) ─────────────────────────────────────────────
// Periodic battle voice refresh: restore the init-state triple, and while
// the player's voice handle reports idle, play a random line (range picked
// by the thread's flag byte) through the embedded voice.
void CVS_THREAD_BATTLE_MAIN::refreshBase() {
    CVS_THREAD_BATTLE_MAIN* self = this;
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_BATTLE_MAIN::refreshRemap);

    cf::CCharVoice* voice = (cf::CCharVoice*)cf::CfGameManager::getPlayer(0);
    CVoiceHandle* handle = (CVoiceHandle*)voice;
    if (voice != NULL) {
        handle = (CVoiceHandle*)((u8*)voice - 0x3E9C);
    }
    if (handle != NULL && ((cf::CActorParam*)handle)->CActorParam_isBattleLocked() == 0) {
        if (self->field_0x20 != 0) {
            cf::CCharVoice* v = (cf::CCharVoice*)handle;
            if (handle != NULL) {
                v = &handle->voice;
            }
            if (TryRequestVoice(self, v, ml::math::mtRand(2) + 0x51B) == 0)
                (self)->PlayThreadVoice();
        } else {
            cf::CCharVoice* v = (cf::CCharVoice*)handle;
            if (handle != NULL) {
                v = &handle->voice;
            }
            if (TryRequestVoice(self, v, ml::math::mtRand(2) + 0x519) == 0)
                (self)->PlayThreadVoice();
        }
    }
}

// ── us-802b22b4 (BmVoice_RefreshRemap) ─────────────────────────────────────────────
// Same refresh shape as BmVoice_RefreshBase but gated on the thread-blocked check
// and an extra handle remap through HpVoice_PickIdleVoice before the idle probe.
void CVS_THREAD_BATTLE_MAIN::refreshRemap() {
    CVS_THREAD_BATTLE_MAIN* self = this;
    if (IsThreadVoiceActive(self) != 0)
        return;

    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_BATTLE_MAIN::dispatchUpdate);

    cf::CCharVoice* voice = (cf::CCharVoice*)cf::CfGameManager::getPlayer(0);
    CVoiceHandle* handle = (CVoiceHandle*)voice;
    if (voice != NULL) {
        handle = (CVoiceHandle*)((u8*)voice - 0x3E9C);
    }
    // Remap the handle, requiring both the input and the result non-null.
    CVoiceHandle* mapped = HpVoice_PickIdleVoice(handle);
    if (handle != NULL && mapped != NULL && ((cf::CActorParam*)mapped)->CActorParam_isBattleLocked() == 0) {
        if (self->field_0x20 != 0) {
            cf::CCharVoice* v = (cf::CCharVoice*)mapped;
            if (mapped != NULL) {
                v = &mapped->voice;
            }
            if (TryRequestVoice(self, v, ml::math::mtRand(2) + 0x523) == 0)
                (self)->PlayThreadVoice();
        } else {
            cf::CCharVoice* v = (cf::CCharVoice*)mapped;
            if (mapped != NULL) {
                v = &mapped->voice;
            }
            if (TryRequestVoice(self, v, ml::math::mtRand(2) + 0x521) == 0)
                (self)->PlayThreadVoice();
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

// us-802b2348 (BmVoice_Cap270)
int CVS_THREAD_BATTLE_MAIN::GetPriority() { return 270; }

} // namespace cf

// Bit-1 gate on +0x3F00 plus the handle's idle-check virtual (vtable 0x2BC),
// then reserve a scratch buffer and play the requested voice through the
// embedded cf::CCharVoice. Any failure returns 0 without playing.
// ── us-802b1bac (BmVoice_FindRatio) ─────────────────────────────────────────────
// Scan the table for the owner's sub-state like BmVoice_FindEquip, then compute
// the ratio of the live pair of float virtuals (slots 0x12C/0x128) over an
// argument-biased denominator, fetch a third float virtual (slot 0x130),
// bucket the ratio against four descending float thresholds (each must also
// exceed the third virtual's value), and return the halfword pooled at
// entry+0x2E+bucket*2.
int BmVoice_FindRatio(CVoiceHandle* owner, int arg) {
    VoiceIdListEntry* p = bmFindEntry(owner);
    if (p == NULL)
        return -1;

    cf::CActorParam* vtv = (cf::CActorParam*)owner;
    float num = vtv->CActorParam_getDamageScale();
    float den = vtv->CActorParam_getHp();
    // Builtin int->float cast: MWCC lowers this to the 0x4330 trick whose
    // final single-rounded fsubs both removes the bias and rounds. The
    // thresholds are plain source literals; MWCC pools them in first-use
    // order, matching the retail .sdata2 layout.
    float ratio = ((float)arg + den) / num;
    // Third virtual is fetched after the ratio; each threshold must also
    // exceed this value for its bucket to win.
    float c = vtv->CActorParam_UnkVirtualFunc39();

    int idx;
    // Guard shape: test1 is a plain inverted `ratio < T` branch (bge);
    // test2 must stay as negated `T <= c` - folding it to `T > c` loses
    // the cror eq,lt,eq fusion MWCC emits for the le-test.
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

    // Commuted second bound blocks MWCC's unsigned range-check fusion.
    if (idx < 0)
        return -1;
    if (4 <= idx)
        return -1;
    return (&p->valsB[17])[idx];
}

int BmVoice_PlayGated(CVoiceHandle* owner, int param, int size) {
    if (!(owner->field_0x3F00 & 2))
        return 0;
    if (((cf::CActorParam*)owner)->CActorParam_isBattleLocked() != 0)
        return 0;
    if (CCharVoiceMan_DispatchById(size, 1) == NULL)
        return 0;
    cf::CCharVoice* voicePtr = (cf::CCharVoice*)owner;
    if (owner != NULL) {
        voicePtr = &owner->voice;
    }
    RequestVoicePlayback(voicePtr, param, size);
    return 0;
}
