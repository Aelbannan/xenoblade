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
    u8 isActive;  // +0x00 - active flag (cleared by Win_ClearAllLists)
    void Win_UpdateSub(int flag);
    void Win_ClearAllLists();
    void clearSubIfActive();
    void playVoice(cf::CfObjectActor* player, cf::CfObjectActor* candidate, CScnItemCamera* camera);
};

// Error-message record (embedded in cf::CChain at +0x1F14).
struct CErrMesEntry {
    /* 0x00 */ u32 field_0;
    /* 0x04 */ s32 field_4;   // state word (retail compares it signed: cmpwi)
    /* 0x08 */ u8 field_8;
    /* 0x09 */ CErrMesSub sub;  // embedded sub-object

    void clear();
    void refreshSub();
    void resetRecord();
    void regEntryS1(cf::CfObjectActor* owner);
    void regEntryS2(cf::CfObjectActor* owner);
    void regEntryS3(cf::CfObjectActor* owner);
};
