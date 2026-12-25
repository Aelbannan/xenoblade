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
    static bool acquireLODResource(void* data, bool enable);
    static void resetActiveLOD(int forgetFile);
    static void enableLOD();
    static void disableLOD();
    static void restorePrimaryLOD();
    static void bindTaskToLOD(CScnItem* item);
    static void notifyLODTick(float scale);
    static void setLODPlaySpeed(float scale);
    static float getLODPlaySpeed();
    static void setLODFilterFlag(u32 enable);
    static void updateLODRange(u16 value, float amount);
    static void setLODVariation(int type);
    static void setLODTime(u16 hour, u16 minute, u16 second);
    static void showLOD(int id);
    static void hideLOD(int id);
    static void setLODVisible(int id, int enable);
    static bool isLODVisible(int id);
    static void setLODAlpha(int id, f32 value);
    static void fadeLOD(u32 id, u32 flag, f32 value);
    static void setLODLoop(int id, int flag);
    static void setLODFrame(int id, f32 value);
    static void setLODLastFrame(int id);
    static f32 getLODFrame(int id);
    static void setLODPlaying(int id, int flag);
    static void setLODReverse(int id, int flag);
    static void setLODGroup(int id, u16 value);
    static u16 getLODGroup(int id);
    static void setLODEndFrame(int id, f32 value);
    static f32 getLODEndFrame(int id);
    static void updateLOD(int id);

    static CTaskLOD* spInstance;

    CScn* mScn;                                 // 0x54
    CView* mView;                               // 0x58
    LOD::LODManager mLODMemMan;          // 0x5C (0x1CE0)
    LOD::LODManager* mpSecondaryLOD;     // 0x1D3C
    LOD::LODManager* mpActiveLOD;        // 0x1D40
};
// Size: 0x1D44 bytes
