// The subtitles of the cutscenes.

#include "kyoshin/StagedText.hpp"

#include "monolib/core/CView.hpp"
#include "monolib/core/CFontLayer.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/CTagProcessor.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CGameOption.hpp"
#include <nw4r/ut/ut_WideTextWriter.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>

CView* sSubtitleView;
// Table of the messages, null for none: each has two bytes with the frame it starts at (the high one first) and its
// text. The frame 0xB818 ends the table.
const u8* sSubtitles;
const u8* sSubtitleCursor; // the first message that is still to come
CTagProcessorBase* sSubtitleTagProcessor;
wchar_t* sSubtitleBuffer;
int sSubtitleFrame = -1; // the frame that was looked for last
wchar_t* sSubtitleText; // processed text of the current message, null for none

void initSubtitles(CView* view) {
    sSubtitles = nullptr;
    sSubtitleCursor = nullptr;
    sSubtitleFrame = -1;
    sSubtitleText = nullptr;
    sSubtitleView = view;

    sSubtitleTagProcessor = new (CLibLayout::getAllocHandle()) CTagProcessor();

    u32 handle = CLibLayout::getAllocHandle();
    sSubtitleBuffer = (wchar_t*)mtl::MemManager::allocate_head(handle, 0x400, 0x20);
}

void setSubtitles(const u8* messages) {
    sSubtitles = messages;
    sSubtitleCursor = messages;
    sSubtitleFrame = -1;
    sSubtitleText = nullptr;
}

// Puts a text into the buffer and runs it through the tag processor.
static inline void setMessage(const char* text) {
    if (text == nullptr || *text == '\0') {
        sSubtitleText = nullptr;
        return;
    }
    Utf8ToWcsCopyFix(text, sSubtitleBuffer, 0x200);
    sSubtitleText = sSubtitleTagProcessor->Proc(sSubtitleBuffer, 0, 38.0f, 38.0f);
}

// Looks in the table for the text that is shown at this frame of the cutscene.
void seekSubtitle(int frame) {
    if (sSubtitles == nullptr) {
        return;
    }
    if (frame < sSubtitleFrame) {
        // The cutscene has gone back: start at the first message.
        setSubtitles(sSubtitles);
    }
    if (sSubtitleFrame == frame) {
        return;
    }

    const u8* p = sSubtitleCursor;
    const u8* found = nullptr;
    while (true) {
        u8 frameHigh = p[0];
        bool end = frameHigh == 0xB8 && p[1] == 0x18;
        if (end) {
            break;
        }
        if (p[1] + (frameHigh << 8) > frame) {
            break;
        }
        found = p + 2;
        p = found;
        while (*p++) {}
        sSubtitleCursor = p;
    }

    if (found != nullptr) {
        setMessage((const char*)found);
    }
    sSubtitleFrame = frame;
}

// Draws the text in the middle near the bottom, when subtitles are on.
void drawSubtitle() {
    if (CGameOption::getInstance()->mShowSubtitle == 0) {
        return;
    }
    if (sSubtitles == nullptr) {
        return;
    }
    if (sSubtitleText == nullptr) {
        return;
    }
    s32 halfWidth = CDeviceVI::getRenderModeObj()->fbWidth >> 1;
    s32 bottomOffset = CDeviceVI::isTvFormatPal() ? 0x44 : 0x38;
    s32 efbHeight = CDeviceVI::getRenderModeObj()->efbHeight;
    drawSubtitleText(sSubtitleText,
                  halfWidth,
                  efbHeight - bottomOffset);
}

void releaseSubtitles() {
    sSubtitles = nullptr;
    sSubtitleCursor = nullptr;
    sSubtitleFrame = -1;
    sSubtitleText = nullptr;
    sSubtitleView = nullptr;

    if (sSubtitleTagProcessor != nullptr) {
        delete sSubtitleTagProcessor;
        sSubtitleTagProcessor = nullptr;
    }

    if (sSubtitleBuffer != nullptr) {
        delete[] sSubtitleBuffer;
        sSubtitleBuffer = nullptr;
    }
}

void drawSubtitleText(const wchar_t* text, f32 x, f32 y) {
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
    writer.SetTagProcessor(sSubtitleTagProcessor);
    writer.SetDrawFlag(0x110);
    writer.SetScale(1.0f, 1.2658228f);
    writer.SetCharSpace(0.0f);

    const nw4r::ut::Font* font =
        sSubtitleView->getFont(1);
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
