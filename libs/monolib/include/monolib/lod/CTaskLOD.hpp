#pragma once

#include <types.h>
#include "monolib/work/CTTask.hpp"
#include "monolib/lod/LODManager.hpp"

class CScn;
class CView;

// Draws the elements of a map (LOD::LODManager). There is one task; the functions
// below work on it, and an `id` names map elements (LODElemDesc::mId).
class CTaskLOD : public CTTask<CTaskLOD> {
public:
    CTaskLOD(CScn* scn, CView* view, u32 handle, u32 size);
    virtual ~CTaskLOD();
    virtual void Init();
    virtual void Term();
    virtual void Move();

    // name-guess: all function names below.
    static CTaskLOD* create(CProcess* parent, CScn* scn, CView* view, u32 handle, u32 size);
    static bool openLODFile(void* data, bool ownManager);
    static void closeLODFile(int forgetFile);
    static void enableLOD();
    static void disableLOD();
    static void restorePrimaryLOD();
    static void setLODPaletteModel(CScnItem* item);
    static void setLODColiLeadFrames(float frames);
    static void setLODPlaySpeed(float speed);
    static float getLODPlaySpeed();
    static void setLODRedOnly(u32 enable);
    static void setLODWeather(u16 weather, float fadeFrames);
    static void setLODWind(int wind);
    static void setLODTime(u16 hour, u16 minute, u16 second);
    static void showLOD(int id);
    static void hideLOD(int id);
    static void setLODVisible(int id, int visible);
    static bool isLODVisible(int id);
    static void setLODAlpha(int id, f32 value);
    static void fadeLOD(u32 id, u32 show, f32 frames);
    static void setLODLoop(int id, int loop);
    static void setLODFrame(int id, f32 frame);
    static void setLODLastFrame(int id);
    static f32 getLODFrame(int id);
    static void setLODPlaying(int id, int playing);
    static void setLODReverse(int id, int reverse);
    static void setLODGroup(int id, u16 group);
    static u16 getLODGroup(int id);
    static void setLODEndFrame(int id, f32 frame);
    static f32 getLODEndFrame(int id);
    static void updateLOD(int id);

    static CTaskLOD* spInstance;

    CScn* mScn;                                 // 0x54
    CView* mView;                               // 0x58
    LOD::LODManager mManager;          // 0x5C (0x1CE0)
    LOD::LODManager* mpSecondaryManager;     // 0x1D3C
    LOD::LODManager* mpActiveManager;        // 0x1D40
};
// Size: 0x1D44 bytes
