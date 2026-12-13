#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"

namespace cf {

/**
 * cf::CVS_THREAD_BATTLE_MAIN - battle-main voice thread (0x24 bytes).
 *
 * Retail __vt__Q22cf22CVS_THREAD_BATTLE_MAIN = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice, GetPriority (override, 270), IsReleasable, PlayVoice};
 * base list {__RTTI__Q22cf10CVS_THREAD, 0}.
 */
class CVS_THREAD_BATTLE_MAIN : public CVS_THREAD {
public:
    CVS_THREAD_BATTLE_MAIN(int arg) : field_0x20(arg) {}

    static CVS_THREAD_BATTLE_MAIN* create(int arg);

    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void refreshBase();
    void refreshRemap();
    void dispatchUpdate();

    u8 field_0x20;           // 0x20: flag selecting the voice-id range
};

} // namespace cf

// Canonical C++ declarations (definitions live in CVS_THREAD_BATTLE_MAIN.cpp).
int BmVoice_PlayA0(cf::CfObjectActor* owner);
int BmVoice_Play12C(cf::CfObjectActor* owner, cf::CfObjectActor* handle, int id);
int BmVoice_Play0A(cf::CfObjectActor* owner);
int BmVoice_PlayReqB4(cf::CfObjectActor* owner, int param);
int BmVoice_Play32(cf::CfObjectActor* owner);
int BmVoice_PlayGated(cf::CfObjectActor* owner, int param, int size);
