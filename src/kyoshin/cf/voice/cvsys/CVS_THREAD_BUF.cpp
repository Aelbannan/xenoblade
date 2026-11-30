// cf::CVS_THREAD_BUF: voice thread that plays a short scheduled queue.
// Retail .text order: create, advanceSlot, advanceIndex, DetachThreadVoice,
// BufVxFillSchedDesc, GetPriority. The vtable, RTTI and state PMF constants
// are emitted by the compiler.
// BufVxFillSchedDesc is not decompiled yet.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BUF.hpp"
#include "kyoshin/harness_catalog.hpp"

// TU-local helper declarations (moved from CVS_THREAD_BUF.hpp).
// C-linkage imports (genuine retail C-ABI symbols from sibling voice modules).
extern "C" {
    int    RequestVoicePlayback(cf::CCharVoice* voicePtr, int voiceId, int arg);

    void*  findObjectById__Fi(int id);
    void*  MapFx_ResolveOwner(void* src);
}
CVoiceHandle* HpVoice_FindBySubState(int a);

// Phantom vtable view over a CVoiceHandle vtable (vtable pointer at +0x00) so
// the idle-check slot at byte offset 0x2BC (index 175) can be dispatched as a
// real r12-chained virtual call matching retail. Only cast + call a slot, so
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

namespace cf {

// us-802a757c
// Factory for CVS_THREAD_BUF: build the voice queue for the two owners; a
// single entry is played directly, otherwise the priority slot is reserved,
// the thread is placement-constructed in the voice arena with the queued
// handles/ids and the first voice-event handler is installed.
CVS_THREAD_BUF* CVS_THREAD_BUF::create(CVoiceHandle* owner1, CVoiceHandle* owner2, void* arg) {
    CVoiceHandle* handles[3];
    int ids[3];
    CVSPlayQueue init;
    init.handleArr = handles;
    init.idArr = ids;
    init.count = 0;
    CVSPlayQueue queue = init;

    int count = BufVxFillSchedDesc(&queue, owner1, owner2, arg);
    if (count <= 0) {
        return NULL;
    }
    if (CCharVoiceMan_DispatchById(0x104, 1) == NULL) {
        return NULL;
    }
    if (count == 1) {
        CVoiceHandle* h = handles[0];
        CCharVoice* vp = (CCharVoice*)h;
        if (h != NULL) {
            vp = &h->voice;
        }
        RequestVoicePlayback(vp, ids[0], 0x104);
        return NULL;
    }

    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_BUF));
    if (mem == NULL) {
        return NULL;
    }

    CVS_THREAD_BUF* self = new (mem) CVS_THREAD_BUF(handles, ids, count);
    self->mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BUF::advanceSlot);
    return self;
}

// us-802a76d8
// Advance the current voice slot: install advanceIndex, then if the current
// slot's voice is idle try to play the slot's recorded voice ID; otherwise
// (no handle / still active / play rejected) restart via the playback virtual.
void CVS_THREAD_BUF::advanceSlot() {
    CVS_THREAD_BUF* self = this;
    mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BUF::advanceIndex);

    CVoiceHandle* handle = self->slotHandles[self->field_0x3c];
    if (handle == NULL) {
        goto restart;
    }
    // If the voice is still strongly active, do not push another line.
    if (((CVoiceVTV*)handle)->idle() != 0) {
        goto restart;
    }

    // Voice not active -- try to play the slot's recorded voice ID.
    handle = self->slotHandles[self->field_0x3c];
    CCharVoice* vp = (CCharVoice*)handle;
    if (handle != NULL) {
        vp = &handle->voice;
    }
    if (TryRequestVoice(self, vp, self->slotIds[self->field_0x3c]) == 0) {
        goto restart;
    }
    return;

restart:
    self->PlayThreadVoice();
}

// us-802a7794
// Advance the slot index; when it passes the slot limit, restart the thread,
// otherwise go back to advanceSlot.
void CVS_THREAD_BUF::advanceIndex() {
    CVS_THREAD_BUF* self = this;
    if (IsThreadVoiceActive(self) != 0) {
        return;
    }

    int idx = self->field_0x3c + 1;
    self->field_0x3c = idx;
    if (idx < self->field_0x38) {
        mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BUF::advanceSlot);
    } else {
        self->PlayThreadVoice();
    }
}

// us-802a7814 (BufVxRemoveVoice)
// Detach a voice: run the base detach, then clear each slot whose owner's
// embedded CCharVoice (+0x3E9C, or NULL for an empty slot) is that voice.
void CVS_THREAD_BUF::DetachThreadVoice(CCharVoice* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    CVoiceHandle* h;
    CCharVoice* vp;
    CVS_THREAD_BUF* p = this;
    int i;
    for (i = 0; i < 3; i++) {
        h = p->slotHandles[0];
        vp = (CCharVoice*)h;
        if (h != NULL) {
            vp = &h->voice;
        }
        if (vp == voice) {
            p->slotHandles[0] = NULL;
        }
        // Walk one word per iteration (reproduces retail's cursor register).
        p = (CVS_THREAD_BUF*)((u8*)p + 4);
    }
}

// us-802a78a8: BufVxFillSchedDesc (0x6B4) is not decompiled yet. It is
// left undefined rather than stubbed: a trivial stub would be auto-inlined
// into create() and fold it away.

// us-802a7f5c (BufVxAllocSize)
int CVS_THREAD_BUF::GetPriority() {
    return 0x104;
}

} // namespace cf
