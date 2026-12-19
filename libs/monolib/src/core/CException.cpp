#include "monolib/core/CException.hpp"
#include "monolib/core/CDesktop.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/core/CDrawGX.hpp"
#include "monolib/device/CDevice.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/device/CGXCache.hpp"
#include "monolib/lib/CLibHbm.hpp"
#include "monolib/lib/CLibCri.hpp"
#include "monolib/work/CWorkRoot.hpp"
#include "monolib/work/CWorkSystem.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/math.hpp"
#include <nw4r/ut/ut_TextWriterBase.h>
#include <revolution/enc/encunicode.h>
#include <nw4r/lyt/lyt_layout.h>
#include <cstring>
#include <cwchar>
#include <revolution/MTX.h>
#include <revolution/GX.h>
#include <new>

extern "C" {
    // C++ delete helper for the extern "C" deleting dtor.

    // CProc constructor declared by CProc.hpp.
    // Initializer-list calls use that real constructor.
    // No C-linkage constructor import remains.
    extern u32 sExceptionDrawCount;
    extern wchar_t sExceptionMessageBuffer[0x200];
    
    // Shared exception strings/data and external helpers.

    // Imports whose retail prototype still needs an out-of-scope fix.
    // CDeviceFont::getFontInfo takes only the font id (retail never sets r4);
    // the shared declaration still carries a layout parameter.
    IDeviceFontInfo* getFontInfo__11CDeviceFontFUlPQ34nw4r3lyt6Layout(u32 id);
    // CDrawGX's ctor/dtor are declared by CDrawGX.hpp.
    // The stack object uses the real declarations.
    //



    // SetupGX is a CharWriter member (nw4r/ut/ut_CharWriter.h).
    // TextWriterBase::Print is declared by nw4r/ut/ut_TextWriterBase.h.
    CMsgParamEntry* getMessageQueueSlot__10CExceptionFv(CMsgParamRing<8>* ring, u32 value);

    // CDevice::getException() is declared in CDevice.hpp.

    // C-style allocation helpers used by the retail factory.








    // CDesktop::getException() is declared by CDesktop.hpp.

    // CView::getCurrentView() is declared by CView.hpp.









    // ~CProc is declared by CProc.hpp.

    void updateCmd2Color__8CGXCacheFv(CGXCache* cache, const ml::CCol4* color, int flag);
    extern CGXCache* cacheInstance__9CDeviceGX;

    // Output rectangle/ring data helpers.
    // CView::setRect is declared by CView.hpp.
    // Call sites use the typed member call.


    // CLibHbm::isHbmStopPending is declared by CLibHbm.hpp.


}

// Shared .sdata2 float constants (retail pool; owned by another TU's range).
extern const f32 lbl_eu_8066A480;  // 0.0f
extern const f32 lbl_eu_8066A484;  // 0.8f

CException::CException(const char* pName, CWorkThread* pParent)
    : CProc(pName, pParent, 8) {
    mExceptionCode = -1;
    mMessage = nullptr;
    mAlphaStep = lbl_eu_8066A480;
    mAlpha = lbl_eu_8066A480;
    mAnimState = 0;
    mException = nullptr;
    unk204 = 0;
    unk208 = 0;
    mFrameCounter = 0;
    mFlag210 = 0;
    mMaxExceptions = 5;
    mType = CWorkThread::THREAD_CEXCEPTION;
    spExceptionInstance = this;
}

CException::~CException() {
    if (spExceptionInstance == this) {
        spExceptionInstance = 0;
    }
}

// Type check function
bool CException::isFadedIn() {
    extern const f32 lbl_eu_8066A484;
    return lbl_eu_8066A484 == mAlpha;
}

// Static factory function
CException* CException::createException(CWorkThread* pThread, const char* message,
                                      u32 value) {
    CException* exception;
    if (CLibHbm::isHbmActive()) {
        return nullptr;
    }

    exception = spExceptionInstance;
    if (exception != nullptr) {
        if (exception->mMaxExceptions <= value) {
            return nullptr;
        }
        exception->mFlag210 = 1;
        exception->wkSetEvent(CWorkThread::EVT_NONE);
    }

    CException* result;
    if (CDesktop::getException() != nullptr) {
        CView* view = CDesktop::getView();
        CWorkThread* parent = CDesktop::getException();
        mtl::ALLOC_HANDLE handle = CWorkThreadSystem::getWorkMem();
        result = (CException*)mtl::MemManager::allocate(0x218, handle);
        if (result != nullptr) {
            new (result) CException("CException", parent);
        }
        CWorkUtil::entryWork(result, parent, false);
        result->unk1E4 = view->mWorkID;
        exception = result->validateExceptionType();
    } else {
        CWorkThread* parent = CDevice::getException();
        mtl::ALLOC_HANDLE handle = CWorkThreadSystem::getWorkMem();
        result = (CException*)mtl::MemManager::allocate(0x218, handle);
        if (result != nullptr) {
            new (result) CException("CException", parent);
        }
        CWorkUtil::entryWork(result, parent, false);
        exception = result->validateExceptionType();
        CWorkRoot::setException(exception);
    }

    if (exception == nullptr) {
        return nullptr;
    }

    exception->mMaxExceptions = value;
    exception->mExceptionCode = pThread->mWorkID;
    exception->mMessage = message;

    // Push an EVT_EXCEPTION copy of the newest queue entry onto the thread's
    // message ring, then tag the new tail and link it to the exception.
    CMsgParamRing<8>& ring = pThread->mMsgQueue.mRing;
    u32 sum = ring.mFront + ring.mSize;
    u32 idx = sum % ring.mCapacity;
    CMsgParamEntry* slot = &ring.mArrayPtr[idx];
    CMsgParamEntry msg;
    *slot = msg;
    slot->command = CWorkThread::EVT_EXCEPTION;
    slot->unk23 = 0;
    ring.mSize += 1;
    ring.field6 = ring.mSize - 1;

    CMsgParamEntry* tail1 = getMessageQueueSlot__10CExceptionFv(
        &ring, ring.field6);
    tail1->unk23 = 3;
    CMsgParamEntry* tail2 = getMessageQueueSlot__10CExceptionFv(
        &ring, ring.field6);
    tail2->wid = exception->mWorkID;
    return exception;
}

// Type validation
CException* CException::validateExceptionType() {
    if (this == nullptr) {
        return nullptr;
    }
    if (mType == THREAD_CEXCEPTION) {
        return this;
    }
    return nullptr;
}

// Ring buffer index calculation
extern "C" CMsgParamEntry* getMessageQueueSlot__10CExceptionFv(CMsgParamRing<8>* ring, u32 value) {
    u32 offset = ring->mFront;
    u32 capacity = ring->mCapacity;
    u32 index = offset + value;
    u32 remainder = index / capacity;
    remainder = index - remainder * capacity;
    return &ring->mArrayPtr[remainder];
}

// Render function
void CException::wkRender() {
    s32 state = mAnimState;
    if (state == 0) {
        mAlpha += mAlphaStep;
        if (mAlpha >= lbl_eu_8066A484) {
            mAlpha = lbl_eu_8066A484;
            mAnimState = state + 1;
        }
    } else if (state == 1) {
        if ((mFlags & 1) != 0) {
            mAlpha -= mAlphaStep;
            if (mAlpha <= lbl_eu_8066A480) {
                mAlpha = lbl_eu_8066A480;
                mAnimState = state + 1;
            }
        }
    }

    // The CFontLayer subobject of the current view (implicit base upcast).
    CFontLayer* view = CView::getCurrentView();
    int width = 0;
    int height = 0;
    GXRenderModeObj* mode = CDeviceVI::getRenderModeObj();
    width = mode->fbWidth;
    mode = CDeviceVI::getRenderModeObj();
    height = mode->efbHeight;
    if (view == nullptr) {
        CDeviceFont::getFontLayer();
        CDeviceVI::setFlag0(false);
        CDeviceVI::setFlag4(false);
    } else {
        CView* current = CView::getCurrentView();
        width = current->mRectData.mViewSize.x;
        current = CView::getCurrentView();
        height = current->mRectData.mViewSize.y;
    }

    CDrawGX draw;
    draw.setCol(ml::CCol4(lbl_eu_8066A480, lbl_eu_8066A480, lbl_eu_8066A480, mAlpha));
    ml::CRect16 rect;
    rect.mPos.x = 0;
    rect.mPos.y = 0;
    rect.mSize.x = width;
    rect.mSize.y = height;
    draw.renderRect(rect);

    if (mAnimState >= 1 && (mFlags & 1) != 0) {
        return;
    }
    drawExceptionText(mMessage);
}

// Fatal-error screen text. `message` is UTF-8: it is converted into the
// UTF-16 line buffer, then drawn centred one line at a time ('&' ends a line,
// '%' ends a line and makes the following lines blink). Every line gets a
// black one-pixel shadow pass before the fading grey text.
void CException::drawExceptionText(const char* message) {
    if (spExceptionInstance == nullptr) {
        return;
    }
    u32 len = 0x200;
    memset(sExceptionMessageBuffer, 0, sizeof(sExceptionMessageBuffer));
    if (ENCConvertStringUtf8ToUtf16(reinterpret_cast<u16*>(sExceptionMessageBuffer), &len,
                                    reinterpret_cast<const u8*>(message), nullptr) != ENC_OK) {
        return;
    }
    sExceptionDrawCount++;

    bool smallFont = CDeviceFont::findFontByDevice(0) != nullptr;
    bool largeFont = false;
    if (CDeviceFont::findFontByDevice(1) != nullptr &&
        CDeviceFont::findFontByDevice(1)->getFont() != nullptr) {
        largeFont = true;
    }
    if (largeFont && smallFont) {
        smallFont = false;
    }

    f32 alpha = 1.0f;
    if (!CLibHbm::isHbmControlInitialized()) {
        spExceptionInstance->mFrameCounter++;
    }
    CException* exception = spExceptionInstance;
    if (exception->mFrameCounter >= CDeviceVI::getTargetFramerate() * 4) {
        exception->mFrameCounter = 0;
    } else if (spExceptionInstance->mFrameCounter >= CDeviceVI::getTargetFramerate() * 3) {
        f32 rate = CDeviceVI::getTargetFramerate();
        alpha = 0.5f + 0.5f * ((f32)(spExceptionInstance->mFrameCounter - CDeviceVI::getTargetFramerate() * 3) / rate);
    } else if (spExceptionInstance->mFrameCounter >= CDeviceVI::getTargetFramerate() * 2) {
        f32 rate = CDeviceVI::getTargetFramerate();
        alpha = 1.0f - 0.5f * ((f32)(spExceptionInstance->mFrameCounter - CDeviceVI::getTargetFramerate() * 2) / rate);
    }
    if (alpha < 0.5f) {
        alpha = 0.5f;
    } else if (alpha > 1.0f) {
        alpha = 1.0f;
    }

    if (!largeFont && !smallFont) {
        return;
    }
    if (sExceptionState == 0) {
        sExceptionState = 2;
    }
    if (sExceptionState != 2) {
        return;
    }

    nw4r::ut::TextWriterBase<wchar_t> writer;
    writer.SetupGX();
    writer.SetDrawFlag(0x110);
    writer.SetScale(1.0f, 1.2658228f);
    writer.SetCharSpace(2.0f);
    if (smallFont) {
        writer.SetCharSpace(1.0f);
        writer.SetScale(0.8f, 1.0126582f);
        if (getFontInfo__11CDeviceFontFUlPQ34nw4r3lyt6Layout(0)->getFont() == nullptr) {
            return;
        }
        writer.SetFont(*getFontInfo__11CDeviceFontFUlPQ34nw4r3lyt6Layout(0)->getFont());
    } else {
        writer.SetFont(*getFontInfo__11CDeviceFontFUlPQ34nw4r3lyt6Layout(1)->getFont());
    }

    f32 width;
    f32 centerX = 0.5f * CDeviceVI::getRenderModeObj()->fbWidth;
    f32 centerY = 0.5f * CDeviceVI::getRenderModeObj()->efbHeight;
    writer.SetupGX();
    Mtx44 mtx;
    PSMTXIdentity(mtx);
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    width = CDeviceVI::getRenderModeObj()->fbWidth;
    C_MTXOrtho(mtx, 0.0f, CDeviceVI::getRenderModeObj()->efbHeight, 0.0f, width, 0.0f, -16777216.0f);
    GXSetProjection(mtx, GX_ORTHOGRAPHIC);

    int lineCount = 0;
    const wchar_t* p = sExceptionMessageBuffer;
    for (;;) {
        const wchar_t* sep = p;
        for (;;) {
            if (*sep == L'&') {
                break;
            }
            if (*sep == L'%') {
                break;
            }
            if (*sep == 0) {
                sep = nullptr;
                break;
            }
            sep++;
        }
        p = sep == nullptr ? nullptr : sep + 1;
        if (p == nullptr) {
            break;
        }
        lineCount++;
    }

    wchar_t line[256];
    const wchar_t* cur = sExceptionMessageBuffer;
    u32 lineIdx;
    bool blink = false;
    lineIdx = 0;
    f32 y = centerY - lineCount * 28 / 2;
    for (;;) {
        line[0] = 0;
        const wchar_t* end = cur;
        int lineLen = 0;
        for (;;) {
            if (*end == L'&') {
                break;
            }
            if (*end == L'%') {
                blink = true;
                break;
            }
            if (*end == 0) {
                end = nullptr;
                break;
            }
            end++;
            lineLen++;
        }
        if (end == nullptr) {
            wcscpy(line, cur);
            cur = nullptr;
        } else {
            wcsncpy(line, cur, ((u32)end - (u32)cur) / 2);
            line[((u32)end - (u32)cur) / 2] = 0;
            cur = end + 1;
        }
        if (lineLen <= 1) {
            writer.SetScale(0.8f, 1.0126582f);
        }
        if (!blink || (blink && ((sExceptionDrawCount >> 7) & 1) == lineIdx)) {
            writer.SetTextColor(nw4r::ut::Color(0, 0, 0, 255));
            writer.SetCursor(centerX - 1.0f, y - 1.0f, -1.0f);
            writer.Print(line);
            writer.SetCursor(1.0f + centerX, y - 1.0f, -1.0f);
            writer.Print(line);
            writer.SetCursor(centerX - 1.0f, 1.0f + y, -1.0f);
            writer.Print(line);
            writer.SetCursor(1.0f + centerX, 1.0f + y, -1.0f);
            writer.Print(line);
            f32 grey = 255.0f * alpha;
            writer.SetTextColor(nw4r::ut::Color(grey, grey, grey, 255));
            writer.SetCursor(centerX, y, 0.0f);
            writer.Print(line);
            if (!smallFont) {
                writer.SetCursor(centerX, y, 0.0f);
                writer.Print(line);
                writer.SetCursor(centerX, y, 0.0f);
                writer.Print(line);
            }
        }
        if (cur == nullptr) {
            break;
        }
        if (!blink) {
            y += 28.0f;
        }
        lineIdx++;
    }
}

// Login setup
bool CException::wkStandbyLogin() {
    if (CDesktop::getView() != nullptr) {
        CView* view = this->pssCreateView(mName.c_str(),
                                                               CDesktop::getView(), 0);
        ml::CCol4 color(lbl_eu_8066A480, lbl_eu_8066A480, lbl_eu_8066A480, 1.0f);
        CMsgParamEntry entry;
        view->unk444 = *(ml::CVec4*)&color;

        // Enqueue an EVT_4 message into the view's context ring.
        u32 sum = view->mContextMsg.mRing.mFront + view->mContextMsg.mRing.mSize;
        u32 idx = sum % view->mContextMsg.mRing.mCapacity;
        CMsgParamEntry* slot = reinterpret_cast<CMsgParamEntry*>(
            (u8*)view->mContextMsg.mRing.mArrayPtr + idx * 0x24);
        *slot = entry;
        slot->command = CWorkThread::EVT_4;
        slot->unk23 = 0;
        view->mContextMsg.mRing.mSize += 1;
        view->mContextMsg.mRing.field6 = view->mContextMsg.mRing.mSize - 1;

        GXRenderModeObj* mode = CDeviceVI::getRenderModeObj();
        s16 height = mode->efbHeight;
        mode = CDeviceVI::getRenderModeObj();
        ml::CRect16 rect(0, 0, mode->fbWidth, height);
        view->setRect(rect);
        view->unk460 = 2;
    }

    mAlphaStep = 0.04f;
    mAlpha = 0.04f;
    mAnimState = 0;
    sExceptionState = unk208;
    CDesktop::setAppException(1);
    if (CLibCri::getInstance() != nullptr) {
        CLibCri::getInstance()->wkSetEvent(CWorkThread::EVT_APPEXCEPTION_ON);
    }
    return this->CProc::wkStandbyLogin();
}

// Logout teardown
bool CException::wkStandbyLogout() {
    // Proceed only when fully faded out or one of the override conditions holds.
    if (mChildren.empty() &&
        (lbl_eu_8066A480 == mAlpha || CWorkSystem::isOff() ||
         CLibHbm::isHbmStopPending() || mFlag210 != 0)) {
        CDesktop::setAppException(0);
        if (CLibCri::getInstance() != nullptr) {
            CLibCri::getInstance()->wkSetEvent(CWorkThread::EVT_APPEXCEPTION_OFF);
        }
        if (CWorkRoot::getException() == this) {
            CWorkRoot::setException(nullptr);
        }
        return this->CProc::wkStandbyLogout();
    }
    return false;
}

// Infinite render loop
void CException::logExceptionMessage(const char* message) {
    int index = 0;
    while (index < (int)sExceptionCount) {
        IException* exception = sRegisteredExceptions[index];
        exception->onException();
        index++;
    }
    if (message == nullptr || *message == 0 ||
        CDeviceVI::getInstance() == nullptr) {
        for (;;) {}
    }
    updateCmd2Color__8CGXCacheFv(cacheInstance__9CDeviceGX, &ml::CCol4::black, 1);
    sExceptionState = 0;
    for (;;) {
        CDeviceVI::endFrame();
        CDeviceVI::beginFrame();
        drawExceptionText(message);
    }
}

// Add to global array
void CException::AddToGlobalArray(IException* pException) {
    sRegisteredExceptions[sExceptionCount++] = pException;
}

// Remove from global array
void CException::RemoveFromGlobalArray(IException* pException) {
    int count = sExceptionCount;
    for (int index = 0; index < count; ++index) {
        if (sRegisteredExceptions[index] == pException) {
            // Shift the tail entries down one slot.
            for (int shift = index; shift < count - 1; ++shift) {
                sRegisteredExceptions[shift] = sRegisteredExceptions[shift + 1];
            }
            sExceptionCount--;
            return;
        }
    }
}

// Replace the message the active exception screen shows.
void CException::setGlobalMessage(const char* message) {
    if (spExceptionInstance != nullptr) {
        spExceptionInstance->mMessage = message;
    }
}

// ===== Dissolved monolibdata2 data owned by this TU =====
// The primary vtable, RTTI locator and RTTI base list are emitted by MWCC
// from the real CException class hierarchy (CProc -> CWorkThread -> IWorkEvent).
// Retail ranges: .data 0x8056CCE0-0x8056CDA0, .rodata 0x80522F70-0x80522FD8,
// .sdata 0x80663780-0x80663788, .bss 0x80657B50-0x80657FD8,
// .sbss 0x806656C0-0x806656E0.

// [.rodata] 0x80522F88-0x80522FD8 (0x50): class-name / SJIS message pool
// + "CLib".  (0x80522F70 is the compiler-emitted RTTI class name.)
// [.bss] 0x80657B50-0x80657FD8 (0x488, align 8): exception array + work buffer.
extern "C" {
IException* sRegisteredExceptions[16];   // 0x40
wchar_t sExceptionMessageBuffer[0x200];  // UTF-16 conversion of the message drawn by drawExceptionText
u32  lbl_eu_80657F90[8];           // 0x20
u32  lbl_eu_80657FB0[3];           // 0xC
u32  lbl_eu_80657FBC[3];           // 0xC
u32  lbl_eu_80657FC8[4];           // 0x10
}

// [.sbss] 0x806656C0-0x806656D0 (0x10, align 8): small global state.
extern "C" {
CException* spExceptionInstance;       // 0x0
u32  sExceptionCount;              // 0x4
s32  sExceptionState;              // 0x8
u32  sExceptionDrawCount;          // name-guess: incremented after message conversion (0x8045C218), bit 7 read at 0x8045C7A0
}
