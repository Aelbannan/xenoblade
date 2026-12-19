#pragma once

#include <types.h>
#include <revolution/GX.h>
#include <revolution/tpl/TPL.h>

#include "monolib/device/CFileHandle.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"

#include "monolib/scn/CScn.hpp"
#include "monolib/math/CCol4.hpp"

// cbRenderBefore imports: CView::fitRectToView's retail symbol is the
// pre-mangled global name (member `this` unused in the body, rect in r3 /
// view in r4 - see monolib/src/core/CView.cpp); the C++ member declaration
// in CView.hpp passes this in r3 (wrong call shape), and a plain global
// declaration would be re-mangled, so the import is pinned with C linkage
// (same scheme as kyoshin/cf/CTaskREvent.hpp, which uses the raw name).
class CView;
namespace ml {
struct CRect;
}


// Bottom edge of an ml::CRect (retail C-linkage helper defined in this unit).
s16 GamePicRectBottom(const ml::CRect* r);

// Texture/palette file data read by cbRenderBefore: the loaded TPL image is
// a palette header, its descriptor, and the first texture header.
struct CTaskGamePicTexData {
    TPLPalette mPalette;        // 0x00
    TPLDescriptor mDescriptor;  // 0x0C
    TPLHeader mTextureHeader;   // 0x14
};

// First-word view of the stack CDrawGX so cbRenderBefore can clear the
// texture-cache flag bit 27 (mFlags is private in the shared CDrawGX.hpp,
// which is outside this TU's writable scope).
struct CDrawGXFlagWord {
    u32 mFlags; // 0x0
};

// Generic task wrapper - canonical monolib template (declared-only members so
// the unit cpp can emit the retail out-of-line Move/Draw/dtor symbols via
// explicit `template<>` specializations).
#include "monolib/work/CTTask.hpp"

// Private interface bases: retail's RTTI base list names only the CTTask chain
// (same shape as CTaskGameEvt).
class CTaskGamePic : public CTTask<CTaskGamePic>, IWorkEvent, IScnRender {
    friend void GamePicStartFileLoad(CTaskGamePic* ths, const char* path);
public:
    CTaskGamePic(CScn* scene);
    virtual ~CTaskGamePic();
    static CTaskGamePic* create(CProcess* parent, CScn* scene);
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void Draw();
    virtual void cbRenderBefore(CScn* scene);
    virtual bool OnFileEvent(CEventFile* pEvent);

    // 0x0-0x54: CTTask<CTaskGamePic>
    // 0x54: IWorkEvent vptr, 0x58: IScnRender vptr
    CScn* mScene;                     // 0x5C
    CFileHandle* mFileHandle;         // 0x60 async file handle
    u8* field_64;                     // 0x64 palette / loaded data
    u8* mTexData;                     // 0x68 loaded TPL texture/palette data (alias of 0x64; OnFileEvent binds it, cbRenderBefore reads it as CTaskGamePicTexData)
    GXTexObj mTexObj;                 // 0x6C loaded GX texture object (0x20: 0x6C..0x8B)
    u8 mRenderActive;                 // 0x8C render-enabled flag (ctor zeroes it; cbRenderBefore gates on it)
    u8 field_8D[3];                   // 0x8D..0x8F gap after GXTexObj
    // 0x90-0xC4: colour fade state (current, from, to, countdown/total)
    ml::CCol4 mColCur;                // 0x90
    ml::CCol4 mColFrom;               // 0xA0
    ml::CCol4 mColTo;                 // 0xB0
    u32 param_C0;
    u32 param_C4;
}; // size: 0xC8

extern "C" void GamePicShiftTexParams(CTaskGamePic* pic, u32 index, const ml::CCol4& src);
