#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/mpfsys/UnkClass_80471EC8.hpp"
#include <nw4r/g3d/res/g3d_resfile.h>

struct UnkSceneDataObj;
struct UnkDrawObj;
class CScn;
class CView;
namespace ml { struct CMat34; }
struct UnkDesc8047BB54;

namespace nw4r {
namespace g3d {
class G3dObj;
class ScnProc;
}
} // namespace nw4r

// Map-layer owner embedded at +0xF0 of the field map object (size 0x2E3C).
// Layout recovered from the retail destructor/accessor bodies.
class UnkClass_8047BB54 {
public:
    // Inline in retail: CfObjectMap's ctor/dtor inline both.
    UnkClass_8047BB54() : field_0x10(0), field_0x14(0), mResFile(NULL), field_0x2E38(NULL) {
        clear();
    }
    ~UnkClass_8047BB54() { clear(); }

    // Clears the map-layer state and releases the ResFile / scratch buffer /
    // G3D object (us-8047fd78; the ctor, dtor and resetMpfInstance call it).
    void clear();

    static UnkSceneDataObj* spInstance; // retail .sbss symbol spInstance__17UnkClass_8047BB54
    int initMpfSystem(UnkDesc8047BB54* desc, CScn* scn, CView* view);
    void checkMpfFlags(ml::CMat34* viewMtx);
    void resetMpfInstance();
    // name-guess: (re)allocates the scratch buffer at field_0x14 (us-8047fc44).
    void allocMpfBuffer(u32 sizeA, u32 sizeB);
    static void initMpfDrawBuffer(nw4r::g3d::ScnProc* proc, bool opa);
    static UnkDrawObj* getMpfStatus();
    static void mpfCullMarkLayers(UnkDrawObj* obj, u8* viewPtr, u32 count);
    static void mpfDrawLayerOpa(UnkDrawObj* obj, UnkDesc8047BB54* desc, UnkSceneDataObj* slotChain, u8* drawCfg, u8* markBuf, nw4r::g3d::ResFile* resFile, const Mtx viewMtx, u32 swapMode, f32 fovScale);
    static void mpfDrawLayerXlu(UnkDrawObj* obj, UnkDesc8047BB54* desc, UnkSceneDataObj* slotChain, u8* drawCfg, u8* markBuf, nw4r::g3d::ResFile* resFile, const Mtx viewMtx, u32 swapMode, f32 fovScale);

    void setMpfFloatParam(float value);
    void forwardMpfCallA(int mode);
    void forwardMpfCallB(int index);
    void forwardMpfCallC(int index);
    void flushMpfBuffer();
    static void createMpfInstance();  // name-guess (us-8047ff78)
    static void destroyMpfInstance(); // name-guess (us-8047ffcc)

    /* 0x00 */ ml::CVec3 mPos;                    // position
    /* 0x0C */ UnkDesc8047BB54* field_0xC;        // map descriptor
    /* 0x10 */ u32 field_0x10;                    // flags (bit0: ResFile live)
    /* 0x14 */ UnkSceneDataObj* field_0x14;       // scratch buffer
    /* 0x18 */ u8* field_0x18;                    // buffer + sizeA
    /* 0x1C */ u8* field_0x1C;                    // buffer + (sizeA - headerSize)
    /* 0x20 */ nw4r::g3d::ResFile mResFile;
    /* 0x24 */ mpfsys::UnkClass_80471EC8 mSub;    // embedded map-layer state
    /* 0x2E38 */ nw4r::g3d::G3dObj* field_0x2E38;
};
