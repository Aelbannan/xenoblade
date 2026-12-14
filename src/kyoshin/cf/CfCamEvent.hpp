#pragma once

namespace cf { class CfObjectMove; }

#include "monolib/scn/code_804BD8E8.hpp"
#include <types.h>
#include "monolib/math.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include <string.h>

extern "C" float cfCam_vecToAngles(const ml::CVec3* from, const ml::CVec3* to, float* out);

namespace cf {

class CfCamEvent;

// Camera interface objects. Stateless: each instance is just a vptr, kept as
// a function-local static in CfCamEvent::getCamIntf. CfCamIntf is abstract
// (no emitted vtable); the three leaves are emitted in CfCamEvent.o.
class CfCamIntf {
public:
    virtual void update(CfCamEvent* cam) = 0;                                 // 0x08
    virtual void setPos(CfCamEvent* cam, const ml::CVec3* pos) = 0;           // 0x0C
    virtual void setDir(CfCamEvent* cam, const ml::CVec3* dir) = 0;           // 0x10
    virtual void setLookat(CfCamEvent* cam, const ml::CVec3* lookat) = 0;     // 0x14
};

// Direction camera: the lookat follows the position and the direction.
class CfCamDirectionIntf : public CfCamIntf {
public:
    virtual void update(CfCamEvent* cam);
    virtual void setPos(CfCamEvent* cam, const ml::CVec3* pos);
    virtual void setDir(CfCamEvent* cam, const ml::CVec3* dir);
    virtual void setLookat(CfCamEvent* cam, const ml::CVec3* lookat);
};

// Lookat camera: the position follows the lookat and the direction.
class CfCamLookatIntf : public CfCamIntf {
public:
    virtual void update(CfCamEvent* cam);
    virtual void setPos(CfCamEvent* cam, const ml::CVec3* pos);
    virtual void setDir(CfCamEvent* cam, const ml::CVec3* dir);
    virtual void setLookat(CfCamEvent* cam, const ml::CVec3* lookat);
};

class CfCamTargetIntf : public CfCamLookatIntf {
public:
    virtual void update(CfCamEvent* cam);
    virtual void setPos(CfCamEvent* cam, const ml::CVec3* pos);
    virtual void setDir(CfCamEvent* cam, const ml::CVec3* dir);
    virtual void setLookat(CfCamEvent* cam, const ml::CVec3* lookat);
};

// Camera source object referenced by CfCamEvent::unk160 (ctor arg2).
struct CfCamSrc160 {
    u8 unk00[0x9C];       // 0x00
    CfCamBlock48 block;   // 0x9C
};

// Linked-list node iterated by the cam-event flush loop in CfCamEvt_Update.
struct CfCamNode {
    CfCamNode* next;      // 0x00
    u8 unk04[4];          // 0x04
    void* payload;      // 0x08 - payload object (name-guess: flushed as CfObjectModel* in frameDriver)
};

// List head returned by CfGameManager::getFirstGimmick. field_4 is a sentinel
// node: iteration starts at sentinel->next and stops back at the sentinel.
struct CfCamNodeList {
    CfCamNode* field_0;    // 0x00
    CfCamNode* sentinel;   // 0x04
};

// Event camera pose (0x34 bytes at CfCamEvent+0x25C). Retail addresses all
// of it relative to the block's own base, so it is a sub-object rather than
// loose CfCamEvent fields.
struct CfCamEventState {
    ml::CVec3 dir;      // 0x00 - direction (pitch, yaw, roll)
    ml::CVec3 lookat;   // 0x0C - current lookat target
    ml::CVec3 pos;      // 0x18 - base position / orbit pivot
    f32 fov;            // 0x24
    f32 distance;       // 0x28 - position-to-lookat distance
    f32 unk2C;          // 0x2C
    u8 unk30[4];        // 0x30
};

// Scripted event camera (0x298). Retail vtable __vt__Q22cf10CfCamEvent is
// emitted in CfCamEvent.o; the dtor and isEventCam are inline (weak tail of
// CfCamEvent.o). Position/direction/lookat edits go through the
// CfCamIntf selected by mType (8 lookat, 9 direction, 10 target).
class CfCamEvent : public CfCamFollow {
public:
    inline CfCamEvent(CfObject* target, CScnItemCamera* camera);
    static CfCamEvent* create(CfObject* target, CScnItemCamera* camera);
    CfCamIntf* getCamIntf();

    virtual ~CfCamEvent() {}                                     // 0x08
    virtual void resetCamEntry(int arg);                         // 0x0C
    virtual void setPos(const ml::CVec3* pos);                   // 0x14
    virtual ml::CVec3* getDir();                                 // 0x1C
    virtual void frameDriver();                                  // 0x20
    virtual void resetCamConsts();                               // 0x28
    virtual void setFov(float fov);                              // 0x3C
    virtual void setType(int type);                              // 0x40
    virtual bool isEventCam() { return true; }                   // 0x44
    virtual void setDir(const ml::CVec3* dir);                   // 0x4C
    virtual void setRotX(f32 rot);                               // 0x50
    virtual void setRotY(f32 rot);                               // 0x54
    virtual float getFov();                                      // 0x58
    virtual void setLookat(const ml::CVec3* lookat);             // 0x64
    virtual void setPosOfs(CfObject* src, ml::CVec3* pos, int sel);    // 0x68
    virtual void setLookatOfs(CfObject* src, ml::CVec3* pos, int sel); // 0x6C

    CfCamEventState mState;   // 0x25C
    s32 mAngleTriggerCountdown; // 0x290 - angle trigger countdown (name-guess)
    u8 field_0x294;           // 0x294
};

} // namespace cf

// C-linkage imports (retail symbol names; bodies in CfCam.cpp).
extern "C" float cfCam_vecToAngles(const ml::CVec3* from, const ml::CVec3* to, float* out);
extern "C" void cfCam_pickFollowAim(ml::CVec3* out, cf::CfObject* src, ml::CVec3* pos, int sel);
extern "C" void cfCam_posFromLookat(ml::CVec3* out, const ml::CVec3* lookat, const ml::CVec3* dir, f32 dist);
extern "C" void cfCam_posMinusOff(ml::CVec3* out, const ml::CVec3* pos, const ml::CVec3* dir, f32 dist);
extern "C" void cfCam_andcUnk04(void* self, u32 mask);  // clears bits in the 0x04 flag word

// Camera-event factory imports.
u32 CfRes_getHeapHandle();

// Per-frame update imports.
extern "C" void stubEmptyE__Q22cf13CfGameManagerFv(u32);
extern "C" void cfCam_nopVirtFloat(void* self, float f);
extern "C" void cfCam_syncCamFlags(cf::CfCamFollow* self, void* arg);
extern "C" cf::CfObjectMove* func_800BBC0C(void*);
int lookupWorkAtAddr(void*);
extern "C" void cfCam_nop07C0(cf::CfCamFollow* self, ml::CVec3* a, ml::CVec3* b);
extern "C" int cfCam_correctCamGround(cf::CfCamFollow* self, ml::CVec3* arg2, ml::CVec3* out, ml::CVec3* pos, int reset);
extern "C" void cfCam_applyRelPos(cf::CfCamFollow* self, void* a, void* b, int c, float f1, float f2);
class CScn;
CScn* CfRes_getScene();
extern f32 sCamGroundProbeOffsetY;
