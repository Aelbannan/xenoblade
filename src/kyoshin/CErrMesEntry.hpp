#pragma once

#include <types.h>

namespace cf {
class CfObjectActor;
}
class CScnItemCamera;

// Hides the bodies that stand between the camera and the target.
struct CErrMesSub {
    u8 isActive;  // +0x00 some bodies are marked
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
    /* 0x09 */ CErrMesSub sub;

    void clear();
    void refreshSub();
    void resetRecord();
    void regEntryS1(cf::CfObjectActor* owner);
    void regEntryS2(cf::CfObjectActor* owner);
    void regEntryS3(cf::CfObjectActor* owner);
};

// CErrMesSub.cpp
int pickErrMesVoiceId(cf::CfObjectActor* a, cf::CfObjectActor* b, cf::CfObjectActor* c);
