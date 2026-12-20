// cf::CVS_THREAD_PARTY_GAGE - voice thread for party gauge change events.
// Retail .text order: create, advanceA, advanceB, notifyDone,
// DetachThreadVoice, GetPriority, PartyGage_InitVoiceId_8628. The vtable,
// RTTI and state PMF constants are emitted by the compiler.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_PARTY_GAGE.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "monolib/math/Random.hpp"

// C-linkage imports from sibling voice modules (retail-unmangled names).
extern "C" {
    int           RequestVoicePlayback(cf::CfObjectMove* voicePtr, int voiceId, int arg);
    cf::CfObjectActor* HpVoice_PickIdleVoice(cf::CfObjectActor* exclude);
}
int           HpVoice_ValidIter(int iter);

// name-guess: the two party-gauge voice IDs (0x659/0x65A) read by advanceA.
static u32 sPartyGageVoiceIds[2] = { 0x659, 0x65A };

namespace cf {

// us-802aa8a8
// Factory.  Picks a gauge threshold level from the two owner counts, picks
// the two idle voice owners, reserves the priority slot, then
// placement-constructs the thread in the voice arena and installs the first
// voice-event handler.
CVS_THREAD_PARTY_GAGE* CVS_THREAD_PARTY_GAGE::create(int owner1, int owner2) {
    if (owner1 <= owner2) return NULL;
    if (HpVoice_CountActiveVoices(NULL) < 2) return NULL;

    int level;
    if (owner1 >= 0x12c) {
        level = CVS_THREAD_PARTY_GAGE::PARTY_GAGE_THRESHOLD_HIGH;
    } else if (owner2 < 0xc8 && owner1 >= 0xc8) {
        level = CVS_THREAD_PARTY_GAGE::PARTY_GAGE_THRESHOLD_MID;
    } else if (owner2 < 0x64 && owner1 >= 0x64) {
        level = CVS_THREAD_PARTY_GAGE::PARTY_GAGE_THRESHOLD_LOW;
    } else {
        return NULL;
    }

    cf::CfObjectActor* member = HpVoice_PickIdleVoice((cf::CfObjectActor*)0);
    cf::CfObjectActor* gauge = HpVoice_PickIdleVoice(member);
    if (member == NULL) return NULL;
    if (CCharVoiceMan_DispatchById(0x8c, 1) == NULL) return NULL;

    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_PARTY_GAGE));
    if (mem == NULL) return NULL;

    CVS_THREAD_PARTY_GAGE* thread = new (mem) CVS_THREAD_PARTY_GAGE(member, gauge, (u32)level);
    thread->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_PARTY_GAGE::advanceA);
    return thread;
}


// us-802aaa08 (PartyGage_AdvanceA_82D4)
// Advance/play function.  Copies init data into the base fields, then if the
// party-member handle is present and idle, plays a threshold-dependent voice;
// otherwise fires the playback-start virtual (blank1).
void CVS_THREAD_PARTY_GAGE::advanceA() {
    CVS_THREAD_PARTY_GAGE* self = this;
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_PARTY_GAGE::advanceB);
    cf::CfObjectActor* member = self->partyMember;

    if (member != NULL && member->CActorParam_isBattleLocked() == 0) {
        // Choose the voice ID based on the gauge-change threshold level.
        int voiceId = -1;
        switch ((s32)self->thresholdLevel) {
        case CVS_THREAD_PARTY_GAGE::PARTY_GAGE_THRESHOLD_LOW:
            voiceId = 0x641;
            break;
        case CVS_THREAD_PARTY_GAGE::PARTY_GAGE_THRESHOLD_MID:
            voiceId = 0x641 + (HpVoice_CheckHpBase((cf::CfObjectActor*)self->partyMember) == 0);
            break;
        case CVS_THREAD_PARTY_GAGE::PARTY_GAGE_THRESHOLD_HIGH:
            voiceId = sPartyGageVoiceIds[ml::math::mtRand(2)];
            break;
        }

        // Retail re-reads self->partyMember here rather than reusing the
        // cached `member` loaded at the top (both biased to embedded voice).
        cf::CfObjectMove* voicePtr = self->partyMember;
        if (TryRequestVoice(self, voicePtr, voiceId) != 0) return;
    }
    self->PlayThreadVoice();
}

// us-802aab00 (PartyGage_AdvanceB_83CC)
// Advance/play function.  If the thread is free, copies init data into the
// base fields, then (when both parties are present and the gauge is idle)
// selects a threshold-dependent voice ID, applies correction clauses for
// specific IDs, plays through TryRequestVoice, and otherwise fires the
// playback-start virtual (blank1 slot, vtable offset 0x08).
void CVS_THREAD_PARTY_GAGE::advanceB() {
    CVS_THREAD_PARTY_GAGE* self = this;
    if (IsThreadVoiceActive(self) != 0) return;

    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_PARTY_GAGE::notifyDone);

    // Declarations hoisted above the gotos (MWCC forbids jumping past an
    // initialized declaration).
    int iter;
    int voiceId;

    if (self->partyMember == NULL) goto fire;

    cf::CfObjectActor* gauge;
    gauge = self->gaugeData;
    if (gauge == NULL) goto fire;
    // Virtual dispatch via the gauge vtable slot at 0x2BC (r12 chain).
    if (gauge->CActorParam_isBattleLocked() != 0) goto fire;

    // Measure the member's iterator and pick a voice ID by gauge threshold.
    // Retail re-reads self->partyMember from memory (no long-lived cache).
    iter = HpVoice_MapSubState((cf::CfObjectActor*)self->partyMember);
    voiceId = -1;
    switch ((s32)self->thresholdLevel) {
    case CVS_THREAD_PARTY_GAGE::PARTY_GAGE_THRESHOLD_LOW:
        if (HpVoice_ValidIter(iter) != 0) voiceId = iter + 0x643;
        break;
    case CVS_THREAD_PARTY_GAGE::PARTY_GAGE_THRESHOLD_MID:
        if (HpVoice_ValidIter(iter) != 0) voiceId = iter + 0x64a;
        break;
    case CVS_THREAD_PARTY_GAGE::PARTY_GAGE_THRESHOLD_HIGH:
        voiceId = ml::math::mtRand(3) + 0x65b;
        break;
    }

    // Correction clauses: remap certain voice IDs based on companion state.
    if (voiceId == 0x649) {
        if (HpVoice_CheckPair26(self->gaugeData, self->partyMember) != 0) voiceId = 0x65b;
    }
    if (voiceId == 0x657) {
        if (HpVoice_CheckPair26(self->gaugeData, self->partyMember) != 0) voiceId = 0x65d;
    }
    if (voiceId == 0x64d) {
        if (HpVoice_CheckPair13(self->gaugeData, self->partyMember) != 0) voiceId = 0x5e8;
    }

    if (voiceId > 0) {
        // Bias the gauge handle to its embedded CCharVoice (voice lives at +0x3E9C).
        cf::CfObjectActor* g2 = self->gaugeData;
        cf::CfObjectMove* vp = g2;
        if (TryRequestVoice(self, vp, voiceId) != 0) return;
    }

fire:
    self->PlayThreadVoice();
}

// us-802aac94 (PartyGage_NotifyDone_8560)
// Completion callback: if the thread is not currently busy, fire the
// playback-start virtual (blank1 slot, vtable offset 0x08).
void CVS_THREAD_PARTY_GAGE::notifyDone() {
    if (IsThreadVoiceActive(this) == 0) {
        PlayThreadVoice();
    }
}

// us-802aacdc (PartyGage_RemoveVoice_85A8)
// Detach a voice: run the base detach, then clear any slot (partyMember,
// gaugeData) whose owner's embedded CCharVoice is that voice.
void CVS_THREAD_PARTY_GAGE::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    cf::CfObjectActor* handle = partyMember;
    cf::CfObjectMove* embedded = handle;
    if (embedded == voice) {
        partyMember = NULL;
    }

    handle = gaugeData;
    embedded = handle;
    if (embedded == voice) {
        gaugeData = NULL;
    }
}

// us-802aad54 (PartyGage_GetBufSize_8620)
// Priority of a party-gauge thread (also the size reserved by create()).
int CVS_THREAD_PARTY_GAGE::GetPriority() {
    return 0x8C;
}

} // namespace cf


// us-802aad5c (PartyGage_InitVoiceId_8628)
// Voice-ID init helper.  If the handle has its manager flag set, is not
// actively playing, and a handle buffer can be allocated, play a random
// party-gauge voice (base 0x385) through the sound system.
cf::CVS_THREAD* PartyGage_InitVoiceId_8628(cf::CfObjectActor* handle) {
    if ((handle->unk64 & 2) == 0) return NULL;
    if (handle->CActorParam_isBattleLocked() != 0) return NULL;
    if (CCharVoiceMan_DispatchById(0xc8, 1) == NULL) return NULL;

    cf::CfObjectMove* voicePtr = handle;
    RequestVoicePlayback(voicePtr, ml::math::mtRand(2) + 0x385, 0xc8);
    return NULL;
}
