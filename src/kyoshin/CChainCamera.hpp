#pragma once

#include <types.h>

namespace cf {
class CfObjectActor;
}
class CScnItemCamera;

// Hides the bodies that stand between the camera and the target.
struct CViewBlockers {
    u8 isActive;  // +0x00 some bodies are marked
    void update(int flag);
    void clearMarks();
    void release();
    void markBlockers(cf::CfObjectActor* player, cf::CfObjectActor* candidate, CScnItemCamera* camera);
};

// The camera a chain step has asked for (embedded in cf::CChain).
struct CChainCamera {
    /* 0x00 */ u32 mOwnerId; // name-guess
    /* 0x04 */ s32 mState; // 1 wait, 2 select or 3 action camera, the one started last; 0 none
    /* 0x08 */ u8 mIsPc; // the owner is a playable character. name-guess
    /* 0x09 */ CViewBlockers sub;

    void clear();
    void updateBlockers();
    void restoreFollowCamera();
    void startWaitCamera(cf::CfObjectActor* owner);
    void startSelectCamera(cf::CfObjectActor* owner);
    void startActionCamera(cf::CfObjectActor* owner);
};

// CViewBlockers.cpp
int pickTargetChangeVoiceId(cf::CfObjectActor* enemy, cf::CfObjectActor* oldTarget, cf::CfObjectActor* newTarget);
