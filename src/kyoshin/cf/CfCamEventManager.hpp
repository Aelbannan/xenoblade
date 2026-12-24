#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"

#include "kyoshin/cf/CfCamBase.hpp"
class CScnItemCamera;
struct CfCamDataTable;
namespace cf { class CfObjectActor; class CfObject; }

// Camera pose: what the event tracks are keyed with.
struct CamEventVecSrc {
    ml::CVec3 pos;     // +0x00
    ml::CVec3 lookat;  // +0x0C
    ml::CVec3 dir;     // +0x18 - angles
    f32 fov;           // +0x24
};

// Actor an event is about.
struct CamEventActor {
    void set(cf::CfObject* object);

    cf::CfObject* mObject;  // +0x00
    u32 mId;                // +0x04 - its actor id
    ml::CVec3 mAim;         // +0x08 - its aim point
};

// Shake-table element (0x14 bytes): a key position, its time point and
// waveform kind.
struct CfCamEventElem {
    ml::CVec3 pos; // +0x00 - key value (pos.y is the angle unwrapped by unwrapYaw)
    u16 id;        // +0x0C - time point
    u16 c;         // +0x0E - waveform kind (1=bell, 2=bump, 4=sine, 3=clamp-sine)
    u16 d;         // +0x10 - marker word
};

// One key track (0x178): up to 16 keys, and `base`, the value interpolated between them.
struct CfCamEventShake {
    int advance(int mode);

    CfCamEventShake() : flag_active(0), flag_finish(0), count(0), index(0) {}

    bool isActive() const { return flag_active; }
    bool isFinished() const { return flag_finish != 0; }

    void reset(u16 method);
    void addKey(const ml::CVec3& pos, u16 time, u16 kind, u16 mark);
    void unwrapYaw();
    CfCamEventElem& getElem(int idx) { return elems[idx]; }
    u16 getKind(u32 idx) const { return elems[idx].c; }
    ml::CVec3* getPos(int idx) { return &elems[idx].pos; }
    int getCount() const { return count; }
    void start(bool isAngle);

    CfCamEventElem elems[16];    // +0x000
    u8  _140[0x154 - 0x140];     // +0x140
    ml::CVec3 base;              // +0x154 - interpolated anchor (spline output)
    s16 splineMethod;            // +0x160 - 0 / 2 = lerp, 1 = Catmull-Rom (read with lha)
    u8  flag_active;             // +0x162
    u8  flag_demo;               // +0x163 - demo unwrap flag (gated on cfCamEventDataTable.h00)
    u8  flag_finish;             // +0x164
    u8  field_0x165;             // +0x165
    s16 count;                   // +0x166 - element count
    s16 index;                   // +0x168 - current element index
    f32 field_0x16C;             // +0x16C
    f32 val;                     // +0x170 - running value
    f32 end;                     // +0x174 - end value
};

class CfCamEventManager;
extern CfCamEventManager* cfCamEventManagerPtr;

// Camera-event manager (0x4E4), owned by cf::CfGameManager (+0xB4) and
// published as cfCamEventManagerPtr while alive.
struct MenuFxList;

class CfCamEventManager {
public:
    enum Track { TRACK_POS, TRACK_ROT, TRACK_FOV };

    CfCamEventManager();
    ~CfCamEventManager();

    static CfCamEventManager* getInstance() { return cfCamEventManagerPtr; }
    s16 getSlotIndex() { return field_0x3C; }
    cf::CfCam* getSlot(u32 idx);
    // Slot 0 holds the follow camera.
    cf::CfCam* getActiveCam() { return getSlot(0); }
    void stopShake();
    void releaseAllSlots();
    void resetTracks(int type, u16 method);
    void setActors(cf::CfObject* voice, cf::CfObject* follow);
    void addKey(Track track, const ml::CVec3& pos, u16 time, u16 kind, u16 mark) {
        getTrack(track)->addKey(pos, time, kind, mark);
    }
    void pushCamPose(u16 frame, int kind);
    void releaseSlot(int slot);
    void releaseMappedSlot(u32 idx);
    CfCamEventShake* getTrack(int track) { return &tracks[track]; }
    // Clear the "current camera" flag of every slot.
    void deselectSlots() {
        for (int i = 0; i < 3; i++) {
            if (slots[i] != 0) slots[i]->clearFlag(0x80000000);
        }
    }
    bool testEvent(u32 flag) const { return (field_0x48 & flag) != 0; }
    int classId(int idx);
    void copyFrom(CScnItemCamera* src);
    int advanceEvent();
    int pickWeightedRow(int type_, cf::CfObjectActor* src, cf::CfObjectActor* other, u32* outRow,
                        u32* outCol);
    int setupFollowCam(int unk34, cf::CfObject* srcArg, CfCamDataTable* cam);
    int buildFollowState(int unk34, cf::CfObject* srcArg, u32 rowOverride);
    cf::CfCam* releaseThenFire(u32 idx, cf::CfObject* target);
    void start(u32 first, u32 second, u32 third, u32 fourth, cf::CfObject* target);
    void dispatchState(u16 frame, int kind, CamEventVecSrc* pose, int mark);
    void pushCamEntry(u16 frame, const ml::CVec3& pos, const ml::CVec3& target, f32 fov, int kind, int mark);
    void stepShake();
    bool isShakeActive();
    ml::CVec3 adjustOffset(const ml::CVec3& offset, const ml::CVec3& extent);
    int updateFrame();
    int advanceBusy();
    void checkAimAngles();

    cf::CfCam* slots[3];  // 0x00 - camera slots (0: CfCamFollow, 1/2: event cams)
    CamEventActor mVoice;        // 0x0C - voice (source) object
    CamEventActor mFollow;       // 0x20 - follow object
    cf::CfObject* mFollowTarget; // 0x34 - offset anchor for the event cam
    MenuFxList* mFxList; // 0x38 camera shake entries
    s16 field_0x3C;     // 0x3C
    s16 field_0x3E;     // 0x3E - cam state id
    u16 field_0x40;     // 0x40
    u8  field_0x42;     // 0x42
    u8  field_0x43;     // 0x43
    u16 field_0x44;     // 0x44
    bool field_0x46;     // 0x46
    u8  field_0x47;     // 0x47
    u32 field_0x48;     // 0x48 - flag/state word
    u32 field_0x4C;     // 0x4C
    u32 field_0x50;     // 0x50 - flags word
    CamEventVecSrc mPose;       // 0x54 - outgoing pose, start of a blend
    CfCamEventShake tracks[3];  // 0x7C - position, rotation (or look-at point) and field of view
};

