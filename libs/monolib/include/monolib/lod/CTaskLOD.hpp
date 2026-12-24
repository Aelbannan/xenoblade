#pragma once

#include <types.h>
#include "monolib/work/CTTask.hpp"
#include "monolib/lod/UnkClass_8046D144.hpp"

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
    static void resetActiveLOD(int param);
    static void enableLOD();
    static void disableLOD();
    static void restorePrimaryLOD();
    static void bindTaskToLOD(CScnItem* item);
    static void notifyLODTick(float scale);
    static void updateLODFrame(float scale);
    static float getLODScale();
    static void setLODFilterFlag(u32 enable);
    static void updateLODRange(u16 value, float amount);
    static void syncLODTask(int type);
    static void dispatchLODArgs(u16 a, u16 b, u16 c);
    static void activateLOD(int id);
    static void deactivateLOD(int id);
    static void setLODEnable(int id, int enable);
    static bool getLODData(int id);
    static void refreshLOD(int id, f32 value);
    static void setLODParam(u32 id, u32 flag, f32 value);
    static void addLODEntry(int id, int flag);
    static void removeLODEntry(int id, f32 value);
    static void clearLODEntry(int id);
    static f32 getLODDistance(int id);
    static void attachLODObject(int id, int flag);
    static void detachLODObject(int id, int flag);
    static void setLODObject(int id, u16 value);
    static u16 getLODObject(int id);
    static void updateLODObject(int id, f32 value);
    static f32 getLODLevel(int id);
    static void getLODOrSelf(int id);

    static CTaskLOD* spInstance;

    CScn* mScn;                                 // 0x54
    CView* mView;                               // 0x58
    LOD::LODManager mLODMemMan;          // 0x5C (0x1CE0)
    LOD::LODManager* mpSecondaryLOD;     // 0x1D3C
    LOD::LODManager* mpActiveLOD;        // 0x1D40
};
// Size: 0x1D44 bytes
