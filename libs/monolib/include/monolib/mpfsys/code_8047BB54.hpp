#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/mpfsys/UnkClass_80471EC8.hpp"
#include <nw4r/g3d/res/g3d_resfile.h>

struct MPFDrawSlot;

class CScn;
class CView;
namespace ml { struct CMat34; }
struct MpfFileHeader;

namespace nw4r {
namespace g3d {
class G3dObj;
class ScnProc;
}
} // namespace nw4r

// The map part file of a field map: its resources, its draw buffer and its place in the
// scene. (name-guess)
class MpfMapPart {
public:
    // Inline in retail: CfObjectMap's ctor/dtor inline both.
    MpfMapPart() : mFlags(0), mSlots(0), mResFile(NULL), mScnProc(NULL) {
        clear();
    }
    ~MpfMapPart() { clear(); }

    // Releases everything.
    void clear();

    static MPFDrawSlot* spInstance; // draw buffer shared by all maps
    int initMpfSystem(MpfFileHeader* desc, CScn* scn, CView* view);
    void checkMpfFlags(ml::CMat34* viewMtx);
    void resetMpfInstance();
    // name-guess: (re)allocates the draw buffer.
    void allocMpfBuffer(u32 sizeA, u32 sizeB);
    static void initMpfDrawBuffer(nw4r::g3d::ScnProc* proc, bool opa);

    void setMpfFloatParam(float value);
    void forwardMpfCallA(int mode);
    void forwardMpfCallB(int index);
    void forwardMpfCallC(int index);
    void flushMpfBuffer();
    static void createMpfInstance();  // name-guess
    static void destroyMpfInstance(); // name-guess

    enum Flag {
        FLAG_LOADED = 0x1,  // mResFile is in use
        FLAG_BUFFER = 0x2,  // mSlots is allocated
        FLAG_VISIBLE = 0x4,
        FLAG_GREY = 0x8,
        FLAG_PAINT_MODE = 0x10  // `paintMode` of submitDraw (name-guess)
    };

    ml::CVec3 mPos;                  // 0x00
    MpfFileHeader* mDesc;          // 0x0C
    u32 mFlags;                      // 0x10
    MPFDrawSlot* mSlots;             // 0x14 draw buffer: slots, marks and display lists
    u8* mDrawCfg;                    // 0x18 display lists (MPFDrawCfg)
    u32* mMarks;                     // 0x1C mark lists of MpfLayerDrawer
    nw4r::g3d::ResFile mResFile;     // 0x20
    mpfsys::MpfDrawState mSub;  // 0x24
    nw4r::g3d::G3dObj* mScnProc;     // 0x2E38
};
