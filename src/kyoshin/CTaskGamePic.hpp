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
#include "monolib/math/CRect16.hpp"

s16 GamePicRectBottom(const ml::CRect16* r);

// The start of the picture file.
struct CTaskGamePicTexData {
    TPLPalette mPalette;        // 0x00
    TPLDescriptor mDescriptor;  // 0x0C
    TPLHeader mTextureHeader;   // 0x14
};

#include "monolib/work/CTTask.hpp"

// The interfaces are private bases: the type information names only the CTTask chain.
class CTaskGamePic : public CTTask<CTaskGamePic>, IWorkEvent, IScnRender {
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
    u8* mFileData;                     // 0x64 palette / loaded data
    CTaskGamePicTexData* mTexData;    // 0x68
    GXTexObj mTexObj;                 // 0x6C
    u8 mRenderActive;                 // 0x8C render-enabled flag (ctor zeroes it; cbRenderBefore gates on it)
    u8 pad_8D[3];                     // 0x8D..0x8F gap after GXTexObj
    // 0x90-0xC4: colour fade state (current, from, to, countdown/total)
    ml::CCol4 mColCur;                // 0x90
    ml::CCol4 mColFrom;               // 0xA0
    ml::CCol4 mColTo;                 // 0xB0
    u32 mFadeLeft;                    // 0xC0 frames left, 8.8 fixed point; name-guess
    u32 mFadeTotal;                   // 0xC4 length of the fade, 8.8 fixed point; name-guess
    void startFileLoad(const char* path);

    void shiftTexParams(u32 frames, const ml::CCol4& src);
}; // size: 0xC8

