// CDeviceFontLayer - font layer work object.
//
// Holds a queue of text draw commands (reslist at 0x1c4) that are replayed
// into an embedded CDrawGX at 0x220. measureTextWidth measures the widest line
// of a string; drawTextGrid renders a string as a glyph grid; replayQueue
// replays the queued commands.

#include <harness_catalog.h>
#include <string.h>
#include <revolution/GX.h>
#include "monolib/device/CDeviceFontLayer.hpp"
#include "monolib/math.hpp"
#include "monolib/util/MemManager.hpp"
#include <new>
#include <decomp.h>
#include "monolib/device/CDevice.hpp"
#include "monolib/device/CDeviceFont.hpp"

typedef CDeviceFontLayer::LAYER_QUE LAYER_QUE;
typedef CDeviceFontLayer::LAYER_QUE_TEXT LAYER_QUE_TEXT;
typedef CDeviceFontLayer::LAYER_QUE_COLOR LAYER_QUE_COLOR;
typedef CDeviceFontLayer::LAYER_QUE_SCALE LAYER_QUE_SCALE;
typedef CDeviceFontLayer::LAYER_QUE_ARG LAYER_QUE_ARG;

// Takes size bytes from the shared command buffer. `cmd` has to be declared first.
static inline void* allocCommand(u32 size) {
    void* cmd;
    sFontCommandCursor += size;
    cmd = (u8*)sFontCommandBuffer + sFontCommandCursor - size;
    return cmd;
}

CDeviceFontLayer::CDeviceFontLayer(const char* pName, CWorkThread* pParent)
    : CWorkThread(pName, pParent, 0), mScaleX(1.0f), mScaleY(1.0f),
      mFontId(0), mOwner(0), mShadow(1) {
    mRemoveRequest = 0;
    mType = THREAD_CDEVICEFONTLAYER;
    mScaleY = mScaleX = 1.0f;
    mBackColor.set(0.0f, 0.0f, 0.0f, 0.0f);
    mTextColor.set(-1.0f, -1.0f, -1.0f, -1.0f);
    mQueList.clearList();
    mDrawGX.clear();
    mDrawGX.setBlend(true);
    mDirty = 0;
}

CDeviceFontLayer::~CDeviceFontLayer() {}

inline void CDeviceFontLayer::pushCommand(const LAYER_QUE* cmd) {
    mQueList.push_back(cmd);
}

// Queue a text; the string is copied behind the command.
void CDeviceFontLayer::queueText(int x, int y, const char* str) {
    reserveQueue();

    LAYER_QUE_TEXT* cmd = static_cast<LAYER_QUE_TEXT*>(allocCommand(sizeof(LAYER_QUE_TEXT)));
    cmd->mCmd = LAYER_QUE::CMD_TEXT;
    cmd->mX = x;
    cmd->mY = y;

    u32 length = strlen(str) + 1;
    memcpy(allocCommand(length), str, length);

    // Records are 4-byte aligned.
    u32 cursor = sFontCommandCursor;
    if (cursor % 4 != 0) {
        cursor = cursor + 4 - cursor % 4;
    }
    sFontCommandCursor = cursor;
    cmd->mSize = (u8*)sFontCommandBuffer + sFontCommandCursor - (u8*)cmd;

    pushCommand(cmd);
}

// Width of one line of text. Glyphs of every font but the ROM font (id 0) are
// spaced by 2 more pixels.
static inline int measureLine(const char* str, u32 fontId, f32 scale) {
    const char* cur = str;
    IDeviceFontInfo* info = CDeviceFont::getFontInfo(fontId);
    if (info == NULL) {
        return 0;
    }

    int width = 0;
    while (*cur != 0) {
        void* tex;
        u32 texX, texY, glyphWidth;
        cur = info->getCharGlyph(cur, &tex, &texX, &texY, &glyphWidth);
        if (fontId != 0) {
            glyphWidth += 2;
        }
        width = (int)((f32)(int)glyphWidth * scale + (f32)width);
    }
    return width;
}

// Width of the widest line of a string.
u32 CDeviceFontLayer::measureTextWidth(const char* str, u32 fontId, f32 scale) {
    char buf[0x400];
    u32 maxWidth = 0;
    const char* line = str;
    u32 length = 0;

    while (line[length] != 0) {
        if (line[length] == '\n') {
            memcpy(buf, line, length);
            buf[length] = '\0';
            u32 width = measureLine(buf, fontId, scale);
            if (maxWidth < width) {
                maxWidth = width;
            }
            line += length + 1;
            length = 0;
        } else {
            length++;
        }
    }

    u32 width = measureLine(line, fontId, scale);
    if (maxWidth < width) {
        maxWidth = width;
    }
    return maxWidth;
}

// Line height of the layer's font in pixels.
u32 CDeviceFontLayer::getScaledTextHeight() {
    IDeviceFontInfo* info = CDeviceFont::getFontInfo(mFontId);
    if (info == 0) {
        return 0;
    }
    u16 v = info->getLineHeight();
    return (u32)(mScaleY * (f32)v);
}

// Queue a change of the text color unless it already matches.
void CDeviceFontLayer::setTextColor(const ml::CCol4* col) {
    if (mTextColor == *col)
        return;

    reserveQueue();

    LAYER_QUE_COLOR* cmd = static_cast<LAYER_QUE_COLOR*>(allocCommand(sizeof(LAYER_QUE_COLOR)));
    cmd->mCmd = LAYER_QUE::CMD_TEXT_COLOR;
    cmd->mSize = sizeof(LAYER_QUE_COLOR);
    cmd->mCol = *col;

    pushCommand(cmd);

    mTextColor = *col;
}

// Queue a text-scale change; the layer's own scale is updated immediately.
void CDeviceFontLayer::setFontScale(f32 scaleX, f32 scaleY) {
    reserveQueue();

    LAYER_QUE_SCALE* cmd = static_cast<LAYER_QUE_SCALE*>(allocCommand(sizeof(LAYER_QUE_SCALE)));
    cmd->mCmd = LAYER_QUE::CMD_SCALE;
    cmd->mSize = sizeof(LAYER_QUE_SCALE);
    cmd->mScaleX = scaleX;
    cmd->mScaleY = scaleY;

    pushCommand(cmd);

    mScaleX = scaleX;
    mScaleY = scaleY;
}

// Queue a font-id change; the layer's own font id is updated immediately.
void CDeviceFontLayer::setFontId(u32 fontId) {
    reserveQueue();

    LAYER_QUE_ARG* cmd = static_cast<LAYER_QUE_ARG*>(allocCommand(sizeof(LAYER_QUE_ARG)));
    cmd->mCmd = LAYER_QUE::CMD_FONT;
    cmd->mSize = sizeof(LAYER_QUE_ARG);
    cmd->mArg = fontId;

    pushCommand(cmd);

    mFontId = fontId;
}

// Queue a change of the text shadow (see drawTextGrid).
void CDeviceFontLayer::setShadow(u32 on) {
    reserveQueue();

    LAYER_QUE_ARG* cmd = static_cast<LAYER_QUE_ARG*>(allocCommand(sizeof(LAYER_QUE_ARG)));
    cmd->mCmd = LAYER_QUE::CMD_SHADOW;
    cmd->mSize = sizeof(LAYER_QUE_ARG);
    cmd->mArg = on;

    pushCommand(cmd);
}

nw4r::ut::Font* CDeviceFontLayer::getFont(u32 index) {
    IDeviceFontInfo* info = CDeviceFont::getFontInfo(index);
    if (info == 0)
        return 0;
    return info->getFont();
}

// Draws a string at (x, y), one textured quad per glyph. A `col` that is not
// transparent fills a rectangle behind the text. With `flag` the text is drawn
// twice, first as a black shadow 2 pixels to the lower right.
void CDeviceFontLayer::drawTextGrid(CDrawGX* draw, u32 fontId, const char* str,
                                    s16 x, s16 y, f32 scaleX, f32 scaleY,
                                    const ml::CCol4* col, u8 flag) {
    int lineY;
    const char* curStr;
    IDeviceFontInfo* info =
        CDeviceFont::getFontInfo(fontId);
    if (info == 0) {
        return;
    }

    // Save the draw color; it is restored at the end.
    ml::CCol4 drawCol = draw->getCol();

    if (col != 0) {
        draw->setCol(*col);
        if (0.0f != col->a) {
            // A visible background: draw it as a rect sized by the measured
            // text width and the scaled line height.
            u32 w = measureTextWidth(str, fontId, scaleX);
            IDeviceFontInfo* info2 =
                CDeviceFont::getFontInfo(fontId);
            u32 h;
            if (info2 == 0) {
                h = 0;
            } else {
                h = (u32)((f32)info2->getLineHeight() * scaleY);
            }
            ml::CRect16 rect(x, y, w, h);
            draw->renderRect(rect);
        }
    }

    void* lastTex = NULL;
    int lineHeight = info->getLineHeight();
    // Not used, but its copy is in the original code.
    ml::CCol4 colCopy = drawCol;
    ml::CCol4 lineCol[2];
    lineCol[0] = drawCol;
    if (flag != 0) {
        // First pass: a black shadow, offset by 2 pixels.
        lineCol[0].set(0.0f, 0.0f, 0.0f, drawCol.a);
        lineCol[1] = drawCol;
    }

    int lineCount = 1 + (flag != 0);
    for (int i = 0; i < lineCount; i++) {
        curStr = str;
        draw->setCol(lineCol[i]);
        int advance = (lineCount - 1 - i) * 2;
        lineY = y + advance;

        while (*curStr != 0) {
            void* tex;
            u32 texX, texY, glyphWidth;
            curStr = info->getCharGlyph(curStr, &tex, &texX, &texY, &glyphWidth);
            if (fontId != 0) {
                glyphWidth += 2;
            }

            if (lastTex != tex) {
                lastTex = tex;
                u32 texWidth = info->getTexWidth();
                u32 texHeight = info->getTexHeight();
                GXTexFmt format = (GXTexFmt)info->getTexFormat();
                GXTexObj texObj;
                if (format >= GX_TF_C4 && format <= GX_TF_C14X2) {
                    GXTlut tlutName = format == GX_TF_C14X2 ? GX_BIGTLUT0 : GX_TLUT0;
                    GXTlutObj tlut;
                    GXInitTlutObj(&tlut, NULL, GX_TL_IA8, 0);
                    GXLoadTlut(&tlut, tlutName);
                    GXInitTexObjCI(&texObj, tex, texWidth, texHeight, format,
                                   GX_CLAMP, GX_CLAMP, GX_TRUE, tlutName);
                } else {
                    GXInitTexObj(&texObj, tex, texWidth, texHeight, format,
                                 GX_CLAMP, GX_CLAMP, GX_FALSE);
                }
                u32 height = info->getTexHeight();
                u32 width = info->getTexWidth();
                draw->setTex(&texObj, width, height);
            }

            ml::CRect16 rect(x + advance, lineY, (int)((f32)(int)glyphWidth * scaleX),
                             (int)((f32)lineHeight * scaleY));
            ml::CRect16 texRect(texX, texY, glyphWidth, lineHeight);
            draw->begin(0x9, 0x1);
            draw->add(rect, texRect);
            draw->end();
            advance = (int)((f32)(int)glyphWidth * scaleX + (f32)advance);
        }
    }

    draw->setCol(drawCol);
}

// Runs the queued commands, from the last position when mDirty is set. With
// `flag` the queue is emptied and the state reset afterwards.
void CDeviceFontLayer::replayQueue(int flag) {
    if (mQueList.mCapacity == 0) {
        return;
    }

    mDrawGX.setZCompare(0);
    mDrawGX.setZWriteEnable(0);

    reslist<const LAYER_QUE*>::const_iterator it = mQueList.begin();
    if (mDirty) {
        it = mCurIt;
        it++;
        mCurIt = it;
    }
    while (it != mQueList.end()) {
        switch ((*it)->mCmd) {
        case LAYER_QUE::CMD_SCALE: {
            const LAYER_QUE_SCALE* d = static_cast<const LAYER_QUE_SCALE*>(*it);
            mScaleX = d->mScaleX;
            mScaleY = d->mScaleY;
            break;
        }
        case LAYER_QUE::CMD_GX_CACHE:
            mDrawGX.setGXCacheId(static_cast<const LAYER_QUE_ARG*>(*it)->mArg);
            break;
        case LAYER_QUE::CMD_TEXT_COLOR:
            mDrawGX.setCol(static_cast<const LAYER_QUE_COLOR*>(*it)->mCol);
            break;
        case LAYER_QUE::CMD_BACK_COLOR:
            mBackColor = static_cast<const LAYER_QUE_COLOR*>(*it)->mCol;
            break;
        case LAYER_QUE::CMD_TEXT: {
            const LAYER_QUE_TEXT* d = static_cast<const LAYER_QUE_TEXT*>(*it);
            drawTextGrid(
                &mDrawGX, mFontId, d->mText, d->mX, d->mY,
                mScaleX, mScaleY, &mBackColor, mShadow);
            break;
        }
        case LAYER_QUE::CMD_FONT:
            mFontId = static_cast<const LAYER_QUE_ARG*>(*it)->mArg;
            break;
        case LAYER_QUE::CMD_SHADOW:
            mShadow = static_cast<const LAYER_QUE_ARG*>(*it)->mArg != 0;
            break;
        }
        mCurIt = it;
        it++;
    }

    mDirty = 1;
    if (flag != 0) {
        // Reset the text and background colors to their constructor defaults.
        mBackColor.set(0.0f, 0.0f, 0.0f, 0.0f);
        mTextColor.set(-1.0f, -1.0f, -1.0f, -1.0f);
        mQueList.clearList();
        mDrawGX.clear();
        mDrawGX.setBlend(true);
        mDirty = 0;
    }

    mDrawGX.setZCompare(1);
    mDrawGX.setZWriteEnable(1);
}

void CDeviceFontLayer::wkUpdate() {
    if (mRemoveRequest == 0)
        return;
    wkSetEvent(EVT_NONE);
}

bool CDeviceFontLayer::wkStandbyLogout() {
    if (mChildren.empty() && mRemoveRequest != 0)
        return CWorkThread::wkStandbyLogout();
    return false;
}

// Allocates the command buffer that all layers share.
void CDeviceFontLayer::allocFontHeap() {
    if (sFontCommandBuffer != 0)
        return;
    int handle = CDevice::getDevSys1Handle();
    sFontCommandBuffer = ::operator new[](0x10000, handle, 16);
    sFontCommandCursor = 0;
}

void CDeviceFontLayer::freeFontHeap() {
    if (sFontCommandBuffer == 0)
        return;
    if (sFontCommandBuffer != 0) {
        operator delete[](sFontCommandBuffer);
        sFontCommandBuffer = 0;
    }
    sFontCommandCursor = 0;
}

void CDeviceFontLayer::resetFontCursor() { sFontCommandCursor = 0; }

u32 CDeviceFontLayer::getFontHeapSize() { return 0x10000; }

// Command buffer shared by all layers, and its write position.
void* sFontCommandBuffer;
u32 sFontCommandCursor;
