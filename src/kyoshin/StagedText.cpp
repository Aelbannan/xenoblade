// The subtitles of the cutscenes.

#include "kyoshin/StagedText.hpp"

#include "monolib/core/CView.hpp"
#include "monolib/core/CFontLayer.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/CTagProcessor.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/CGameOption.hpp"
#include <nw4r/ut/ut_WideTextWriter.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>

CView* textStateFontLayer;
const u8* textStateEnabled;       // message table (0 = no messages)
const u8* textStateMessageCursor; // scan position in the message table
CTagProcessorBase* textStateTagProcessor;
wchar_t* textStateTextBuffer;
int textStateMessageIndex = -1;
wchar_t* textStateMessageText; // processed text of the current message

void initTextState(CView* view) {
    textStateEnabled = nullptr;
    textStateMessageCursor = nullptr;
    textStateMessageIndex = -1;
    textStateMessageText = nullptr;
    textStateFontLayer = view;

    textStateTagProcessor = new (CLibLayout::getAllocHandle()) CTagProcessor();

    u32 handle2 = CLibLayout::getAllocHandle();
    textStateTextBuffer = (wchar_t*)mtl::MemManager::allocate_head(handle2, 0x400, 0x20);
}

void resetTextState(const u8* messages) {
    textStateEnabled = messages;
    textStateMessageCursor = messages;
    textStateMessageIndex = -1;
    textStateMessageText = nullptr;
}

// Puts a text into the buffer and runs it through the tag processor.
static inline void setMessage(const char* text) {
    if (text == nullptr || *text == '\0') {
        textStateMessageText = nullptr;
        return;
    }
    Utf8ToWcsCopyFix(text, textStateTextBuffer, 0x200);
    textStateMessageText = textStateTagProcessor->Proc(textStateTextBuffer, 0, 38.0f, 38.0f);
}

// Looks for the text of `idx` in the table.
void seekTextIndex(int idx) {
    if (textStateEnabled == nullptr) {
        return;
    }
    if (idx < textStateMessageIndex) {
        // Restart the cursor when moving backwards.
        resetTextState(textStateEnabled);
    }
    if (textStateMessageIndex == idx) {
        return;
    }

    const u8* p = textStateMessageCursor;
    const u8* found = nullptr;
    while (true) {
        u8 idHigh = p[0];
        bool end = idHigh == 0xB8 && p[1] == 0x18;
        if (end) {
            break;
        }
        if (p[1] + (idHigh << 8) > idx) {
            break;
        }
        found = p + 2;
        p = found;
        while (*p++) {}
        textStateMessageCursor = p;
    }

    if (found != nullptr) {
        setMessage((const char*)found);
    }
    textStateMessageIndex = idx;
}

// Draws the text in the middle near the bottom, when subtitles are on.
void drawStagedText() {
    if (CGameOption::getInstance()->mShowSubtitle == 0) {
        return;
    }
    if (textStateEnabled == nullptr) {
        return;
    }
    if (textStateMessageText == nullptr) {
        return;
    }
    // Half frame width (arithmetic shift), PAL-safe bottom margin.
    s32 halfWidth = CDeviceVI::getRenderModeObj()->fbWidth >> 1;
    s32 bottomOffset = CDeviceVI::isTvFormatPal() ? 0x44 : 0x38;
    s32 efbHeight = CDeviceVI::getRenderModeObj()->efbHeight;
    drawTextOrtho(textStateMessageText,
                  halfWidth,
                  efbHeight - bottomOffset);
}

void releaseTextState() {
    textStateEnabled = nullptr;
    textStateMessageCursor = nullptr;
    textStateMessageIndex = -1;
    textStateMessageText = nullptr;
    textStateFontLayer = nullptr;

    if (textStateTagProcessor != nullptr) {
        delete textStateTagProcessor;
        textStateTagProcessor = nullptr;
    }

    if (textStateTextBuffer != nullptr) {
        delete[] textStateTextBuffer;
        textStateTextBuffer = nullptr;
    }
}

void drawTextOrtho(const wchar_t* text, f32 x, f32 y) {
    Mtx44 identity;

    PSMTXIdentity(identity);
    GXLoadPosMtxImm(identity, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);

    Mtx44 projection;
    if (!CDeviceGX::getCacheInstance()->getAdjustFlag()) {
        f32 width = static_cast<f32>(CDeviceVI::getRenderModeObj()->fbWidth);
        f32 height = static_cast<f32>(CDeviceVI::getRenderModeObj()->efbHeight);
        C_MTXOrtho(projection, 0.0f, height,
                   0.0f, width, 0.0f,
                   (-16777216.0f));
    } else {
        f32 renderWidth;
        f32 bottom;
        CGXCache* cache =
            CDeviceGX::getCacheInstance();
        s16 cacheWidth = cache->mViewArea.mSize.x;
        renderWidth =
            static_cast<f32>(CDeviceVI::getRenderModeObj()->fbWidth);
        s16* rect = cache->getSubRectPtr();
        f32 rectRatio = static_cast<f32>(rect[2]) / renderWidth;
        f32 right = static_cast<f32>(cacheWidth) * rectRatio;

        cache = CDeviceGX::getCacheInstance();
        cacheWidth = cache->mViewArea.mSize.x;
        renderWidth =
            static_cast<f32>(CDeviceVI::getRenderModeObj()->fbWidth);
        rect = cache->getSubRectPtr();
        f32 rectRatioLeft = static_cast<f32>(rect[0]) / renderWidth;
        f32 left = static_cast<f32>(cacheWidth) * rectRatioLeft;

        cache = CDeviceGX::getCacheInstance();
        s16 cacheHeight = cache->mViewArea.mSize.y;
        renderWidth =
            static_cast<f32>(CDeviceVI::getRenderModeObj()->efbHeight);
        rect = cache->getSubRectPtr();
        f32 rectRatioBottom = static_cast<f32>(rect[3]) / renderWidth;
        bottom = static_cast<f32>(cacheHeight) * rectRatioBottom;

        cache = CDeviceGX::getCacheInstance();
        cacheHeight = cache->mViewArea.mSize.y;
        renderWidth =
            static_cast<f32>(CDeviceVI::getRenderModeObj()->efbHeight);
        rect = cache->getSubRectPtr();
        f32 rectRatioTop = static_cast<f32>(rect[1]) / renderWidth;
        f32 top = static_cast<f32>(cacheHeight) * rectRatioTop;

        C_MTXOrtho(projection, top, bottom, left, right,
                   0.0f, (-16777216.0f));
    }
    GXSetProjection(projection, GX_ORTHOGRAPHIC);

    nw4r::ut::WideTextWriter writer;
    writer.SetupGX();
    writer.SetTagProcessor(textStateTagProcessor);
    writer.SetDrawFlag(0x110);
    writer.SetScale(1.0f, 1.2658228f);
    writer.SetCharSpace(0.0f);

    const nw4r::ut::Font* font =
        textStateFontLayer->getFont(1);
    writer.SetFont(*font);

    // Shadow pass: four black copies around the final position.
    writer.SetTextColor(nw4r::ut::Color(0, 0, 0, 255));
    writer.SetCursor(x - 1.0f, y - 1.0f, -1.0f);
    writer.Print(text);
    writer.SetCursor(1.0f + x, y - 1.0f, -1.0f);
    writer.Print(text);
    writer.SetCursor(x - 1.0f, 1.0f + y, -1.0f);
    writer.Print(text);
    writer.SetCursor(1.0f + x, 1.0f + y, -1.0f);
    writer.Print(text);

    writer.SetTextColor(nw4r::ut::Color(255, 255, 255, 255));
    writer.SetCursor(x, y, 0.0f);
    writer.Print(text);
    writer.SetCursor(x, y, 0.0f);
    writer.Print(text);
    writer.SetCursor(x, y, 0.0f);
    writer.Print(text);
}
