#pragma once

#include <types.h>

namespace cf {
class CfObjectActor;
}
class CScnItemCamera;

// Sub-object embedded at CErrMesEntry +0x09, managed by the
// ErrWin_ClearSubIfActive / ErrWin_UpdateSub_515C /
// ErrWin_ClearAllLists_58A4 family. Its first byte is an active flag;
// the rest of the layout is opaque to this TU.
struct CErrMesSub {
    u8 isActive;  // +0x00 - active flag (cleared by clearAllLists)
    void update(int flag);
    void clearAllLists();
    void clearSubIfActive();
    void playVoice(cf::CfObjectActor* player, cf::CfObjectActor* candidate, CScnItemCamera* camera);
};

// The camera a chain step has asked for (embedded in cf::CChain).
struct CErrMesEntry {
    /* 0x00 */ u32 mOwnerId; // name-guess
    /* 0x04 */ s32 mState; // the regEntrySN that ran last; 0 none
    /* 0x08 */ u8 mIsPc; // the owner is a playable character. name-guess
    /* 0x09 */ CErrMesSub sub;  // embedded sub-object

    void clear();
    void refreshSub();
    void resetRecord();
    void regEntryS1(cf::CfObjectActor* owner);
    void regEntryS2(cf::CfObjectActor* owner);
    void regEntryS3(cf::CfObjectActor* owner);
};

// CErrMesSub.cpp
int pickErrMesVoiceId(cf::CfObjectActor* a, cf::CfObjectActor* b, cf::CfObjectActor* c);
