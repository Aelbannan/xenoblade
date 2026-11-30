// cf::CVS_THREAD_PARTY_GAGE - voice thread for party gauge change events.
// Retail .text order: create, advanceA, advanceB, notifyDone,
// DetachThreadVoice, GetPriority, PartyGage_InitVoiceId_8628. The vtable,
// RTTI and state PMF constants are emitted by the compiler.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_PARTY_GAGE.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "monolib/math/Random.hpp"

// C-linkage imports from sibling voice modules (retail-unmangled names).
extern "C" {
    int           RequestVoicePlayback(cf::CCharVoice* voicePtr, int voiceId, int arg);
    CVoiceHandle* HpVoice_PickIdleVoice(CVoiceHandle* exclude);
}
int           HpVoice_ValidIter(int iter);

// Phantom vtable view over a CVoiceHandle vtable (vtable pointer at +0x00) so
// the idle-check slot at byte offset 0x2BC (index 175) can be dispatched as a
// real r12-chained virtual call matching retail.  Only cast + call a slot, so
// no vtable is emitted in this TU.
struct CVoiceVTV {
#define CVTV_N(n) virtual void s##n();
    CVTV_N(0) CVTV_N(1) CVTV_N(2) CVTV_N(3) CVTV_N(4) CVTV_N(5) CVTV_N(6) CVTV_N(7) CVTV_N(8) CVTV_N(9)
    CVTV_N(10) CVTV_N(11) CVTV_N(12) CVTV_N(13) CVTV_N(14) CVTV_N(15) CVTV_N(16) CVTV_N(17) CVTV_N(18) CVTV_N(19)
    CVTV_N(20) CVTV_N(21) CVTV_N(22) CVTV_N(23) CVTV_N(24) CVTV_N(25) CVTV_N(26) CVTV_N(27) CVTV_N(28) CVTV_N(29)
    CVTV_N(30) CVTV_N(31) CVTV_N(32) CVTV_N(33) CVTV_N(34) CVTV_N(35) CVTV_N(36) CVTV_N(37) CVTV_N(38) CVTV_N(39)
    CVTV_N(40) CVTV_N(41) CVTV_N(42) CVTV_N(43) CVTV_N(44) CVTV_N(45) CVTV_N(46) CVTV_N(47) CVTV_N(48) CVTV_N(49)
    CVTV_N(50) CVTV_N(51) CVTV_N(52) CVTV_N(53) CVTV_N(54) CVTV_N(55) CVTV_N(56) CVTV_N(57) CVTV_N(58) CVTV_N(59)
    CVTV_N(60) CVTV_N(61) CVTV_N(62) CVTV_N(63) CVTV_N(64) CVTV_N(65) CVTV_N(66) CVTV_N(67) CVTV_N(68) CVTV_N(69)
    CVTV_N(70) CVTV_N(71) CVTV_N(72) CVTV_N(73) CVTV_N(74) CVTV_N(75) CVTV_N(76) CVTV_N(77) CVTV_N(78) CVTV_N(79)
    CVTV_N(80) CVTV_N(81) CVTV_N(82) CVTV_N(83) CVTV_N(84) CVTV_N(85) CVTV_N(86) CVTV_N(87) CVTV_N(88) CVTV_N(89)
    CVTV_N(90) CVTV_N(91) CVTV_N(92) CVTV_N(93) CVTV_N(94) CVTV_N(95) CVTV_N(96) CVTV_N(97) CVTV_N(98) CVTV_N(99)
    CVTV_N(100) CVTV_N(101) CVTV_N(102) CVTV_N(103) CVTV_N(104) CVTV_N(105) CVTV_N(106) CVTV_N(107) CVTV_N(108) CVTV_N(109)
    CVTV_N(110) CVTV_N(111) CVTV_N(112) CVTV_N(113) CVTV_N(114) CVTV_N(115) CVTV_N(116) CVTV_N(117) CVTV_N(118) CVTV_N(119)
    CVTV_N(120) CVTV_N(121) CVTV_N(122) CVTV_N(123) CVTV_N(124) CVTV_N(125) CVTV_N(126) CVTV_N(127) CVTV_N(128) CVTV_N(129)
    CVTV_N(130) CVTV_N(131) CVTV_N(132) CVTV_N(133) CVTV_N(134) CVTV_N(135) CVTV_N(136) CVTV_N(137) CVTV_N(138) CVTV_N(139)
    CVTV_N(140) CVTV_N(141) CVTV_N(142) CVTV_N(143) CVTV_N(144) CVTV_N(145) CVTV_N(146) CVTV_N(147) CVTV_N(148) CVTV_N(149)
    CVTV_N(150) CVTV_N(151) CVTV_N(152) CVTV_N(153) CVTV_N(154) CVTV_N(155) CVTV_N(156) CVTV_N(157) CVTV_N(158) CVTV_N(159)
    CVTV_N(160) CVTV_N(161) CVTV_N(162) CVTV_N(163) CVTV_N(164) CVTV_N(165) CVTV_N(166) CVTV_N(167) CVTV_N(168) CVTV_N(169)
    CVTV_N(170) CVTV_N(171) CVTV_N(172)
#undef CVTV_N
    virtual int idle();
};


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
        level = 2;
    } else if (owner2 < 0xc8 && owner1 >= 0xc8) {
        level = 1;
    } else if (owner2 < 0x64 && owner1 >= 0x64) {
        level = 0;
    } else {
        return NULL;
    }

    CVoiceHandle* member = HpVoice_PickIdleVoice((CVoiceHandle*)0);
    CVoiceHandle* gauge = HpVoice_PickIdleVoice(member);
    if (member == NULL) return NULL;
    if (CCharVoiceMan_DispatchById(0x8c, 1) == NULL) return NULL;

    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_PARTY_GAGE));
    if (mem == NULL) return NULL;

    CVS_THREAD_PARTY_GAGE* self = new (mem) CVS_THREAD_PARTY_GAGE(member, gauge, (u32)level);
    self->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_PARTY_GAGE::advanceA);
    return self;
}


// us-802aaa08 (PartyGage_AdvanceA_82D4)
// Advance/play function.  Copies init data into the base fields, then if the
// party-member handle is present and idle, plays a threshold-dependent voice;
// otherwise fires the playback-start virtual (blank1).
void CVS_THREAD_PARTY_GAGE::advanceA() {
    CVS_THREAD_PARTY_GAGE* self = this;
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_PARTY_GAGE::advanceB);
    CVoiceHandle* member = self->partyMember;

    if (member != NULL && ((CVoiceVTV*)member)->idle() == 0) {
        // Choose the voice ID based on the gauge-change threshold level.
        int voiceId = -1;
        switch ((s32)self->thresholdLevel) {
        case 0:
            voiceId = 0x641;
            break;
        case 1:
            voiceId = 0x641 + (HpVoice_CheckHpBase((CVoiceHandle*)self->partyMember) == 0);
            break;
        case 2:
            voiceId = sPartyGageVoiceIds[ml::math::mtRand(2)];
            break;
        }

        // Retail re-reads self->partyMember here rather than reusing the
        // cached `member` loaded at the top (both biased to embedded voice).
        CCharVoice* voicePtr = (CCharVoice*)self->partyMember;
        if (self->partyMember != NULL) {
            voicePtr = &self->partyMember->voice;
        }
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

    CVoiceHandle* gauge;
    gauge = self->gaugeData;
    if (gauge == NULL) goto fire;
    // Virtual dispatch via the gauge vtable slot at 0x2BC (r12 chain).
    if (((CVoiceVTV*)gauge)->idle() != 0) goto fire;

    // Measure the member's iterator and pick a voice ID by gauge threshold.
    // Retail re-reads self->partyMember from memory (no long-lived cache).
    iter = HpVoice_MapSubState((CVoiceHandle*)self->partyMember);
    voiceId = -1;
    switch ((s32)self->thresholdLevel) {
    case 0:
        if (HpVoice_ValidIter(iter) != 0) voiceId = iter + 0x643;
        break;
    case 1:
        if (HpVoice_ValidIter(iter) != 0) voiceId = iter + 0x64a;
        break;
    case 2:
        voiceId = ml::math::mtRand(3) + 0x65b;
        break;
    }

    // Correction clauses: remap certain voice IDs based on companion state.
    if (voiceId == 0x649) {
        if (HpVoice_CheckPair26((CVoiceHandleState*)self->gaugeData, (CVoiceHandleState*)self->partyMember) != 0) voiceId = 0x65b;
    }
    if (voiceId == 0x657) {
        if (HpVoice_CheckPair26((CVoiceHandleState*)self->gaugeData, (CVoiceHandleState*)self->partyMember) != 0) voiceId = 0x65d;
    }
    if (voiceId == 0x64d) {
        if (HpVoice_CheckPair13((CVoiceHandleState*)self->gaugeData, (CVoiceHandleState*)self->partyMember) != 0) voiceId = 0x5e8;
    }

    if (voiceId > 0) {
        // Bias the gauge handle to its embedded CCharVoice (voice lives at +0x3E9C).
        CVoiceHandle* g2 = self->gaugeData;
        CCharVoice* vp = (CCharVoice*)g2;
        if (g2 != NULL) vp = &g2->voice;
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
void CVS_THREAD_PARTY_GAGE::DetachThreadVoice(CCharVoice* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    CVoiceHandle* handle = partyMember;
    CCharVoice* embedded = (CCharVoice*)handle;
    if (handle != NULL) {
        embedded = &handle->voice;
    }
    if (embedded == voice) {
        partyMember = NULL;
    }

    handle = gaugeData;
    embedded = (CCharVoice*)handle;
    if (handle != NULL) {
        embedded = &handle->voice;
    }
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
extern "C" int PartyGage_InitVoiceId_8628(CVoiceHandle* self) {
    if ((self->field_0x3F00 & 2) == 0) return 0;
    if (((CVoiceVTV*)self)->idle() != 0) return 0;
    if (CCharVoiceMan_DispatchById(0xc8, 1) == NULL) return 0;

    cf::CCharVoice* voicePtr = (cf::CCharVoice*)self;
    if (self != NULL) {
        voicePtr = &self->voice;
    }
    RequestVoicePlayback(voicePtr, ml::math::mtRand(2) + 0x385, 0xc8);
    return 0;
}
