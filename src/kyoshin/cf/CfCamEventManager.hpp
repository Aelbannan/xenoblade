#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"

namespace cf { class CfCam; }
class CScnItemCamera;
struct CfCamDataTable;
struct CamEventVecSrc;
namespace cf { class CfObjectActor; class CfObject; }

// Shake-table element (0x14 bytes): a key position, its time point and
// waveform kind.
struct CfCamEventElem {
    ml::CVec3 pos; // +0x00 - key value (pos.y is the angle unwrapped by unwrapYaw)
    u16 id;        // +0x0C - time point
    u16 c;         // +0x0E - waveform kind (1=bell, 2=bump, 4=sine, 3=clamp-sine)
    u16 d;         // +0x10 - marker word
};

// 0x178-byte shake state; the manager embeds three (tab0 at 0x7C, shake[0]
// at 0x1F4, shake[1] at 0x36C). Elements start at +0x00, the interpolated
// base anchor sits at +0x154, followed by the run state. advance() steps one
// frame for all three.
struct CfCamEventShake {
    int advance(int mode);

    bool isActive() const { return flag_active; }
    bool isFinished() const { return flag_finish != 0; }

    // Back to an empty Catmull-Rom track.
    void reset() {
        splineMethod = 1;
        count = 0;
        index = 0;
        field_0x16C = 0.5f;
        val = 0.0f;
        end = 0.0f;
        flag_active = 0;
        flag_finish = 0;
    }

    // Append a key; the first one also seeds the anchor.
    void addKey(const ml::CVec3& pos, u16 time, u16 kind, u16 mark) {
        if (count < 16) {
            CfCamEventElem& key = elems[count];
            key.pos = pos;
            key.id = time;
            key.c = kind;
            key.d = mark;
            if (count == 0) {
                base = pos;
            }
            count++;
            end = time;
        }
    }

    // Keep neighbouring yaw keys less than half a turn apart.
    void unwrapYaw() {
        for (int i = 1; i < count; i++) {
            float diff = elems[i].pos.y - elems[i - 1].pos.y;
            if (ml::math::abs(diff) >= ml::pi) {
                if (diff > 0.0f) {
                    elems[i].pos.y -= ml::tau;
                } else {
                    elems[i].pos.y += ml::tau;
                }
            }
        }
    }

    // Start the track; angle tracks get their yaw keys unwrapped first.
    void start(bool isAngle) {
        flag_active = 1;
        flag_demo = isAngle;
        if (flag_demo) {
            unwrapYaw();
        }
    }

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

// Camera-event manager (0x4E4), owned by cf::CfGameManager (+0xB4) and
// published as cfCamEventManagerPtr while alive.
struct MenuFxList;

class CfCamEventManager {
public:
    CfCamEventManager();
    ~CfCamEventManager();

    static CfCamEventManager* getInstance();
    cf::CfCam* getSlot(u32 idx);
    cf::CfCam* getActiveCam();
    void stopShake();
    void releaseAllSlots();
    void releaseMappedSlot(u32 idx);
    int classId(int idx);
    void copyFrom(CScnItemCamera* src);
    int advanceEvent();
    int pickWeightedRow(int type_, cf::CfObjectActor* src, cf::CfObjectActor* other, u32* outRow,
                        u32* outCol);
    int setupFollowCam(int unk34, cf::CfObject* srcArg, CfCamDataTable* cam);
    int buildFollowState(int unk34, cf::CfObject* srcArg, u32 rowOverride);
    cf::CfCam* releaseThenFire(u32 idx, cf::CfObject* target);
    void start(u32 first, u32 second, u32 third, u32 fourth, cf::CfObject* target);
    void dispatchState(u32 a, u32 b, CamEventVecSrc* c, u32 d);
    void pushCamEntry(int add, ml::CVec3* p5, ml::CVec3* aimVec, int p7, int p8, f32 p1);
    void stepShake();
    bool isShakeActive();
    ml::CVec3 adjustOffset(const ml::CVec3& offset, const ml::CVec3& extent);
    int updateFrame();
    int advanceBusy();
    void checkAimAngles();

    cf::CfCam* slots[3];  // 0x00 - camera slots (0: CfCamFollow, 1/2: event cams)
    cf::CfObject* mVoiceObj;    // 0x0C - voice (source) object
    u32 mVoiceObjId;            // 0x10 - its actor id
    ml::CVec3 mVoiceAim;        // 0x14 - aim point taken from the voice
    cf::CfObject* mFollowObj;   // 0x20 - follow object
    u32 mFollowObjId;           // 0x24 - its actor id
    ml::CVec3 mFollowAim;       // 0x28 - aim point taken from the follow object
    cf::CfObject* mFollowTarget; // 0x34 - offset anchor for the event cam
    MenuFxList* mFxList; // 0x38 camera shake entries
    s16 field_0x3C;     // 0x3C (retail lha)
    s16 field_0x3E;     // 0x3E - cam state id
    u16 field_0x40;     // 0x40
    u8  field_0x42;     // 0x42
    u8  field_0x43;     // 0x43
    u16 field_0x44;     // 0x44 (retail lhz)
    bool field_0x46;     // 0x46
    u8  field_0x47;     // 0x47
    u32 field_0x48;     // 0x48 - flag/state word
    u32 field_0x4C;     // 0x4C
    u32 field_0x50;     // 0x50 - flags word
    // Vector regions: implicit CVec3 assignment reproduces retail's GPR
    // word copies from the zero global without a ctor or __as__ call.
    ml::CVec3 field_0x54;       // 0x54
    ml::CVec3 field_0x60;       // 0x60
    ml::CVec3 field_0x6C;       // 0x6C
    f32 field_0x78;     // 0x78
    CfCamEventShake tab0;  // 0x7C - full 0x178 shake state (table payload
                                // + tail flags/counts). The state tail doubles
                                // as the legacy field_0x1DC/0x1DE/0x1E2/...
                                // region of the manager.
    CfCamEventShake shake[2];  // 0x1F4 - units at 0x1F4 / 0x36C
};

extern CfCamEventManager* cfCamEventManagerPtr;
