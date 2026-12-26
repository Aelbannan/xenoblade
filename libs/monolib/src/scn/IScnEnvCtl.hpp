#pragma once

#include <types.h>

// Abstract environment-light controller interface (the items of the
// CScnEnvLgtCtrlResList light ring, CScn::mLgtCtrl). Split out of
// CScnEnvLgtCtrl.hpp so game-side owners of a controller handle (CfObjectMap,
// CREvtLight, CREvtModelMap, CTaskREvtSequence) can dispatch through the real
// interface without pulling in the whole light-controller header.

class CLightEnv;
class CScnEnvLgtData;
namespace ml { struct CVec3; struct CCol4; }
struct CScnBlend;
class CScnBloom;
class CScnBloomView;
namespace nw4r { namespace g3d { class ScnRoot; } }

// Real abstract base interface for environment light controllers (40-slot
// vtable: 2 RTTI slots + virtual dtor + 37 pure virtual methods). No vtable
// is emitted for IScnEnvCtl itself; its RTTI (__RTTI__10IScnEnvCtl) and weak
// deleting destructor (__dt__10IScnEnvCtlFv) are emitted via CScnEnvLgtCtrl.
class IScnEnvCtl {
public:
    virtual ~IScnEnvCtl() {} // slot  2 (+0x08)
    virtual void advance(float step) = 0; // slot  3 (+0x0C)
    virtual void updateSlots(const ml::CVec3* src) = 0; // slot  4 (+0x10)
    virtual void setAnimSpeed(float val) = 0; // slot  5 (+0x14)
    virtual float getAnimSpeed() = 0; // slot  6 (+0x18)
    virtual float getAnimTime() = 0; // slot  7 (+0x1C)
    virtual void setAnimTime(float val) = 0; // slot  8 (+0x20)
    virtual float getAnimLength() = 0; // slot  9 (+0x24)
    virtual void setTime(u32 val) = 0; // slot 10 (+0x28)
    virtual void exportAmbient(CLightEnv* env) = 0; // slot 11 (+0x2C)
    virtual void exportLights(CLightEnv* env, const ml::CVec3* pos) = 0; // slot 12 (+0x30)
    virtual void importFogs(nw4r::g3d::ScnRoot* root, u32 monochrome) = 0; // slot 13 (+0x34)
    virtual bool getMapAmbient(ml::CCol4* out) const = 0; // slot 14 (+0x38)
    virtual bool getIndoorAmbient(ml::CCol4* out) const = 0; // slot 15 (+0x3C)
    virtual void exportModelAmbient(CScnEnvLgtData* data) = 0; // slot 16 (+0x40)
    virtual u32 exportModelLights(CScnEnvLgtData* data, const ml::CVec3* pos, u32 index, float radius) = 0; // slot 17 (+0x44)
    virtual void loadIndoorFog(nw4r::g3d::ScnRoot* root) = 0; // slot 18 (+0x48)
    virtual void loadOutdoorFog(nw4r::g3d::ScnRoot* root) = 0; // slot 19 (+0x4C)
    virtual void loadBlendedFog(nw4r::g3d::ScnRoot* root, float indoorRate) = 0; // slot 20 (+0x50)
    virtual int applyBlend(CScnBlend* blend, int indoor) = 0; // slot 21 (+0x54)
    virtual int applySceneBloom(CScnBloomView* view, int indoor) = 0; // slot 22 (+0x58)
    virtual int applyBloom(CScnBloom* bloom, int indoor) = 0; // slot 23 (+0x5C)
    virtual void setWeather(int enable, int area, float frames) = 0; // slot 24 (+0x60)
    virtual bool isRunning() = 0; // slot 25 (+0x64)
    virtual void setActive(int active) = 0; // slot 26 (+0x68)
    virtual void setSuspended(int suspended) = 0; // slot 27 (+0x6C)
    virtual void enableLight(int id, int enable) = 0; // slot 28 (+0x70)
    virtual void fadeLight(int id, int fadeIn, float frames) = 0; // slot 29 (+0x74)
    virtual void getActiveFog(u32* out) = 0; // slot 30 (+0x78)
    virtual bool isKept() = 0; // slot 31 (+0x7C)
    virtual bool isExclusive() = 0; // slot 32 (+0x80)
    virtual void enableSlots(int enable, int indoor) = 0; // slot 33 (+0x84)
    virtual void setDirectionalSlot(int indoor, int index, const ml::CVec3* dir, const ml::CCol3* color) = 0; // slot 34 (+0x88)
    virtual void setPointSlot(int indoor, int index, const ml::CCol3* color, float radius) = 0; // slot 35 (+0x8C)
    virtual void clearSlot(int indoor, int index) = 0; // slot 36 (+0x90)
    virtual void setSlotWindow(int indoor, int index, int startHour, int startMinute, int endHour, int endMinute, int fadeMinutes) = 0; // slot 37 (+0x94)
    virtual void clearSlotWindow(int indoor, int index) = 0; // slot 38 (+0x98)
    virtual void pickSunLight(int enable) = 0; // slot 39 (+0x9C)
};
