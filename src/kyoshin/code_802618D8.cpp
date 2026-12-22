// Shared cutscene subtitle text: the staged message table, its tag
// processor and the outlined text drawn over the frame.

#include "kyoshin/code_802618D8.hpp"

#include "monolib/core/CView.hpp"
#include "monolib/core/CFontLayer.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/CTagProcessor.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/code_80296898.hpp"
#include <nw4r/ut/ut_WideTextWriter.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>

// us-80263b68 - init the shared text globals and allocate the tag
// processor + text buffer on the lib-layout alloc handle.
// These globals are owned by this TU: the -1 initializer puts the index in
// .sdata; the rest are .sbss in retail's declaration order.
CView* textStateFontLayer;
const u8* textStateEnabled;       // message table (0 = no messages)
const u8* textStateMessageCursor; // scan position in the message table
nw4r::ut::TagProcessorBase<wchar_t>* textStateTagProcessor;
u8* textStateTextBuffer;
int textStateMessageIndex = -1;
u16* textStateMessageText;   // processed text of the current message

void TextState_Init(CView* arg) {
    textStateEnabled = 0;
    textStateMessageCursor = 0;
    textStateMessageIndex = -1;
    textStateMessageText = 0;
    textStateFontLayer = arg;

    textStateTagProcessor = new (CLibLayout::getAllocHandle()) CTagProcessor();

    u32 handle2 = CLibLayout::getAllocHandle();
    textStateTextBuffer = (u8*)mtl::MemManager::allocate_head(handle2, 0x400, 0x20);
}

void TextState_Reset(const u8* arg) {
    textStateEnabled = arg;
    textStateMessageCursor = arg;
    textStateMessageIndex = -1;
    textStateMessageText = 0;
}

// Expand text into the staging buffer and run it through the tag processor.
// Inlined below: retail tests the pointer for null twice in a row.
static inline void setMessage(const char* text) {
    if (text == NULL || *text == '\0') {
        textStateMessageText = 0;
        return;
    }
    Utf8ToWcsCopyFix(text, (u16*)textStateTextBuffer, 0x200);
    textStateMessageText = ((CTagProcessorBase*)textStateTagProcessor)
                          ->Proc((wchar_t*)textStateTextBuffer, 0, 38.0f, 38.0f);
}

// us-80263bf0 - scan the packed message table for the entry covering
// idx and stage its string into the text buffer. Entries are [hi id][lo id]
// followed by a nul-terminated string; the B8 18 marker terminates the table.
void IdTable_SeekIndex(int idx) {
    if (textStateEnabled == 0) {
        return;
    }
    if (idx < textStateMessageIndex) {
        // Restart the cursor when moving backwards.
        TextState_Reset(textStateEnabled);
    }
    if (textStateMessageIndex == idx) {
        return;
    }

    const u8* p = textStateMessageCursor;
    const char* found = NULL;
    while (true) {
        u8 idHigh = p[0];
        bool end = idHigh == 0xB8 && p[1] == 0x18;
        if (end) {
            break;
        }
        if (p[1] + (idHigh << 8) > idx) {
            break;
        }
        found = (const char*)p + 2;
        p = (const u8*)found;
        while (*p++) {}
        textStateMessageCursor = p;
    }

    if (found != NULL) {
        setMessage(found);
    }
    textStateMessageIndex = idx;
}

// us-80263d14 - draw the shared message centered horizontally,
// above the bottom of the frame buffer (PAL-safe height offset).
void TextState_DrawStaged() {
    if (Class_80296898::getInstance()->mConfigData[0x22] == 0) {
        return;
    }
    if (textStateEnabled == 0) {
        return;
    }
    if (textStateMessageText == 0) {
        return;
    }
    // Half frame width (arithmetic shift), PAL-safe bottom margin.
    s32 halfWidth = CDeviceVI::getRenderModeObj()->fbWidth >> 1;
    s32 bottomOffset = CDeviceVI::isTvFormatPal() ? 0x44 : 0x38;
    s32 efbHeight = CDeviceVI::getRenderModeObj()->efbHeight;
    TextState_DrawTextOrtho((const wchar_t*)textStateMessageText,
                  halfWidth,
                  efbHeight - bottomOffset);
}

// us-80263dcc - static shutdown for the shared text state: free the
// tag processor and text buffer, then clear all globals.
void __dt__80261B1C() {
    textStateEnabled = 0;
    textStateMessageCursor = 0;
    textStateMessageIndex = -1;
    textStateMessageText = 0;
    textStateFontLayer = NULL;

    // Explicit guard plus delete's own null check reproduces retail's
    // doubled branch on this block.
    if (textStateTagProcessor != NULL) {
        delete textStateTagProcessor;
        textStateTagProcessor = NULL;
    }

    // delete[] of a POD array emits no null check of its own, so the guard
    // must be explicit.
    if (textStateTextBuffer != NULL) {
        delete[] textStateTextBuffer;
        textStateTextBuffer = NULL;
    }
}

void TextState_DrawTextOrtho(const wchar_t* text, f32 x, f32 y) {
    Mtx44 identity;
    Mtx44 projection;

    PSMTXIdentity(identity);
    GXLoadPosMtxImm(identity, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);

    if (!CDeviceGX::getCacheInstance()->getAdjustFlag()) {
        f32 width = static_cast<f32>(CDeviceVI::getRenderModeObj()->fbWidth);
        f32 height = static_cast<f32>(CDeviceVI::getRenderModeObj()->efbHeight);
        C_MTXOrtho(projection, 0.0f, height,
                   0.0f, width, 0.0f,
                   (-16777216.0f));
    } else {
        // renderWidth first so unsigned→float divisor keeps f28; then bottom,
        // left so NV result colors match retail (left=f26, bottom=f27).
        f32 renderWidth;
        f32 bottom;
        f32 left;
        CGXCache* cache =
            CDeviceGX::getCacheInstance();
        s16 cacheWidth = cache->rect4B8.mSize.x;
        renderWidth =
            static_cast<f32>(CDeviceVI::getRenderModeObj()->fbWidth);
        s16* rect = cache->getSubRectPtr();
        f32 rectRatio = static_cast<f32>(rect[2]) / renderWidth;
        f32 right = static_cast<f32>(cacheWidth) * rectRatio;

        cache = CDeviceGX::getCacheInstance();
        cacheWidth = cache->rect4B8.mSize.x;
        renderWidth =
            static_cast<f32>(CDeviceVI::getRenderModeObj()->fbWidth);
        rect = cache->getSubRectPtr();
        f32 rectRatioLeft = static_cast<f32>(rect[0]) / renderWidth;
        left = static_cast<f32>(cacheWidth) * rectRatioLeft;

        // Reload cacheInstance like the right→left transition so MWCC emits
        // the interleaved lwz r30 + lha height into the left float convert.
        cache = CDeviceGX::getCacheInstance();
        s16 cacheHeight = cache->rect4B8.mSize.y;
        renderWidth =
            static_cast<f32>(CDeviceVI::getRenderModeObj()->efbHeight);
        rect = cache->getSubRectPtr();
        f32 rectRatioBottom = static_cast<f32>(rect[3]) / renderWidth;
        bottom = static_cast<f32>(cacheHeight) * rectRatioBottom;

        cache = CDeviceGX::getCacheInstance();
        cacheHeight = cache->rect4B8.mSize.y;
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

    // CFontLayer member called through the view (its base at +0x1C4: a
    // this-adjust, no null check).
    const nw4r::ut::Font* font =
        static_cast<const nw4r::ut::Font*>(textStateFontLayer->getFontSlotData(1));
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
