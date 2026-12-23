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
typedef _reslist_node<const LAYER_QUE*> LayerQueNode;

// Takes size bytes from the shared command buffer.
static inline void* allocCommand(u32 size) {
    sFontCommandCursor += size;
    return (u8*)sFontCommandBuffer + sFontCommandCursor - size;
}

// ---- CDeviceFontLayer constructor (0x80457908) ----
CDeviceFontLayer::CDeviceFontLayer(const char* pName, CWorkThread* pParent,
                                   int unk)
    : CWorkThread(pName, pParent, 0), mScaleX(1.0f), mScaleY(1.0f),
      mFontId(0), mOwner(0), mFlag1FC(1) {
    mFlag2F0 = 0;
    mType = THREAD_CDEVICEFONTLAYER;
    mScaleY = mScaleX = 1.0f;
    mColor.set(0.0f, 0.0f, 0.0f, 0.0f);
    mBgColor.set(-1.0f, -1.0f, -1.0f, -1.0f);
    mQueList.clearList();
    mDrawGX.clear();
    mDrawGX.setFlag4();
    mDirty = 0;
}

// ---- CDeviceFontLayer destructor (0x80457BA4) ----
// Members (mDrawGX, then mQueList with its inlined _reslist_base teardown)
// and the CWorkThread base are destroyed implicitly.
CDeviceFontLayer::~CDeviceFontLayer() {}

inline void CDeviceFontLayer::pushCommand(const LAYER_QUE* cmd) {
    mQueList.push_back(cmd);
}

// Queue a text-draw command (cmd 0) with an inline string payload.
void CDeviceFontLayer::queueText(int x, int y, const char* str) {
    reserveQueue();

    LAYER_QUE_TEXT* cmd = static_cast<LAYER_QUE_TEXT*>(allocCommand(sizeof(LAYER_QUE_TEXT)));
    cmd->mCmd = 0;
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
    IDeviceFontInfo* info = static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(fontId));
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

// Look up the font-info record for this layer's font id; when found, query
// its text length (u16), scale it by mScaleY and return the integer height.
// The float conversions follow the retail double-trick (u16->f32 via 2^52
// lfd) and __cvt_fp2unsigned for the final (u32) cast.
u32 CDeviceFontLayer::getScaledTextHeight() {
    IDeviceFontInfo* info = static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(mFontId));
    if (info == 0) {
        return 0;
    }
    u16 v = info->getLineHeight();
    return (u32)(mScaleY * (f32)v);
}

// Queue a background-color change unless the color already matches.
void CDeviceFontLayer::setBackgroundColor(const ml::CCol4* col) {
    bool same = this->mBgColor.r == col->r && this->mBgColor.g == col->g &&
                this->mBgColor.b == col->b && this->mBgColor.a == col->a;
    if (same)
        return;

    LAYER_QUE_COLOR* cmd;
    reserveQueue();

    // Record addressed via its end pointer
    // end-relative), rebased to the start for the queue append.
    u32 cursor = sFontCommandCursor + 0x14;
    sFontCommandCursor = cursor;
    cmd = (LAYER_QUE_COLOR*)((u8*)sFontCommandBuffer + cursor) - 1;
    cmd->mCmd = 1;
    cmd->mSize = 0x14;
    cmd->mCol = *col;

    // Hand-inlined reslist<const LAYER_QUE*> append (retail walks the slot
    // array with a count + byte-offset pair, then links the node).
    reslist<const LAYER_QUE*>* list = &this->mQueList;
    int i;
    int byteOff;
    int capacity;
    LayerQueNode* sentinel;
    sentinel = list->mStartNodePtr;
    capacity = list->mCapacity;
    for (i = 0, byteOff = 0; i < capacity; i++) {
        if (((LayerQueNode*)((u8*)list->mList + byteOff))->mNext == NULL)
            break;
        byteOff += sizeof(LayerQueNode);
    }
    LayerQueNode* temp = &list->mList[i];
    const LAYER_QUE** ptr = &temp->mItem;
    if (ptr != NULL) {
        try {
            *ptr = cmd;
        } catch (...) {
            throw;
        }
    }
    temp->mNext = sentinel;
    temp->mPrev = sentinel->mPrev;
    sentinel->mPrev->mNext = temp;
    sentinel->mPrev = temp;

    this->mBgColor = *col;
}

// Queue a text-scale change;
// Single chained record-pointer expression: MWCC forms the end-of-record
// pointer, writes the leading fields end-relative, then rebases to the
// record start (subi) for the trailing field and the queue append.
void CDeviceFontLayer::setFontScale(f32 scaleX, f32 scaleY) {
    reserveQueue();

    u32 cursor = sFontCommandCursor + 0xc;
    sFontCommandCursor = cursor;
    LAYER_QUE_SCALE* cmd = (LAYER_QUE_SCALE*)((u8*)sFontCommandBuffer + cursor - 0xc);
    cmd->mCmd = 3;
    cmd->mSize = 0xc;
    cmd->mScaleX = scaleX;
    cmd->mScaleY = scaleY;

    reslist<const LAYER_QUE*>* list = &this->mQueList;
    int i;
    int byteOff;
    int capacity;
    LayerQueNode* sentinel;
    sentinel = list->mStartNodePtr;
    capacity = list->mCapacity;
    for (i = 0, byteOff = 0; i < capacity; i++) {
        if (((LayerQueNode*)((u8*)list->mList + byteOff))->mNext == NULL)
            break;
        byteOff += sizeof(LayerQueNode);
    }
    LayerQueNode* temp = &list->mList[i];
    const LAYER_QUE** ptr = &temp->mItem;
    if (ptr != NULL) {
        try {
            *ptr = cmd;
        } catch (...) {
            throw;
        }
    }
    temp->mNext = sentinel;
    temp->mPrev = sentinel->mPrev;
    sentinel->mPrev->mNext = temp;
    sentinel->mPrev = temp;

    this->mScaleX = scaleX;
    this->mScaleY = scaleY;
}

// Queue a font-id change; the layer's own font id is updated immediately.
// The reslist append follows the CScnItemPool_pushItemToList/CDeviceVI recipe: hand-inlined
// push_back walk with explicit byteOff + comma-init so the register assignment
// matches retail (cmd r4, i r5, byteOff r6, capacity r7, sentinel r8).
void CDeviceFontLayer::setFontId(u32 arg) {
    reserveQueue();

    u32 cursor = sFontCommandCursor + 8;
    sFontCommandCursor = cursor;
    LAYER_QUE* cmd = (LAYER_QUE*)((u8*)sFontCommandBuffer + cursor - 8);
    cmd->mCmd = 5;
    cmd->mSize = 8;
    static_cast<LAYER_QUE_ARG*>(cmd)->mArg = arg;

    reslist<const LAYER_QUE*>* list = &this->mQueList;
    int i;
    int byteOff;
    int capacity;
    LayerQueNode* startNode;
    startNode = list->mStartNodePtr;
    capacity = list->mCapacity;
    for (i = 0, byteOff = 0; i < capacity; i++) {
        if (((LayerQueNode*)((u8*)list->mList + byteOff))->mNext == NULL)
            break;
        byteOff += sizeof(LayerQueNode);
    }
    LayerQueNode* temp = &list->mList[i];
    _reslist_construct<const LAYER_QUE*>(&temp->mItem, cmd);
    temp->mNext = startNode;
    temp->mPrev = startNode->mPrev;
    startNode->mPrev->mNext = temp;
    startNode->mPrev = temp;

    this->mFontId = arg;
}

// ---------------------------------------------------------------------------
// queueLineMode (0x80458604) - queue a draw command.
//
// Lazily reserves the 0x180-node slot array (8-byte command records in the
// shared scratch buffer), then appends an {cmd=6, size=8, arg} record to the
// scratch cursor and links a queue node pointing at it (push_back).
// ---------------------------------------------------------------------------
void CDeviceFontLayer::queueLineMode(u32 arg) {
    // Lazily allocate the slot array via the shared reserve() helper.
    reserveQueue();

    // Append the command record at the scratch-buffer write cursor. The
    // record is addressed via the end-of-record pointer, one 8-byte header
    // back (retail keeps the end pointer live and stores at [-1]).
    u32 cursor = sFontCommandCursor + 8;
    sFontCommandCursor = cursor;
    LAYER_QUE* cmd = (LAYER_QUE*)((u8*)sFontCommandBuffer + cursor - 8);
    cmd->mCmd = 6;
    cmd->mSize = 8;
    static_cast<LAYER_QUE_ARG*>(cmd)->mArg = arg;

    reslist<const LAYER_QUE*>* list = &this->mQueList;
    int i;
    int byteOff;
    int capacity;
    LayerQueNode* startNode;
    startNode = list->mStartNodePtr;
    capacity = list->mCapacity;
    for (i = 0, byteOff = 0; i < capacity; i++) {
        if (((LayerQueNode*)((u8*)list->mList + byteOff))->mNext == NULL)
            break;
        byteOff += sizeof(LayerQueNode);
    }
    LayerQueNode* temp = &list->mList[i];
    _reslist_construct<const LAYER_QUE*>(&temp->mItem, cmd);
    temp->mNext = startNode;
    temp->mPrev = startNode->mPrev;
    startNode->mPrev->mNext = temp;
    startNode->mPrev = temp;
}



// Font-info lookup + slot-9 dispatch for the given font index.
void* CDeviceFontLayer::getFontSlotData(u32 index) {
    IDeviceFontInfo* info = static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(index));
    if (info == 0)
        return 0;
    return info->getFont();
}

// ---------------------------------------------------------------------------
// drawTextGrid (0x804587C4) - render a string as a glyph grid.
//
// Draws the string at (x, y) with the given scales. When `col` is given and
// its alpha is not fully opaque, a measurement rect is drawn first. The text
// is rendered one line at a time (1 or 2 lines depending on `flag`), each
// glyph as a textured quad via the font-info provider.
// ---------------------------------------------------------------------------
void CDeviceFontLayer::drawTextGrid(CDrawGX* draw, u32 fontId, const char* str,
                                    s16 x, s16 y, f32 scaleX, f32 scaleY,
                                    const ml::CCol4* col, u8 flag) {
    int lineY;
    const char* curStr;
    IDeviceFontInfo* info =
        static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(fontId));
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
                static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(fontId));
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
    // Copy kept by retail (unused afterwards); mirrors the color layout.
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
                u32 texWidth = info->getState();
                u32 texHeight = info->getMode();
                GXTexFmt format = (GXTexFmt)info->getBufferSize();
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
                u32 height = info->getMode();
                u32 width = info->getState();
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

// ---------------------------------------------------------------------------
// replayQueue (0x80458C60) - replay the queued draw commands.
//
// Walks the command list (from the current node when dirty), dispatching each
// command into the draw GX. When `flag` is nonzero the command list is
// cleared and the state reset afterward.
// ---------------------------------------------------------------------------
void CDeviceFontLayer::replayQueue(int flag) {
    if (this->mQueList.mCapacity == 0) {
        return;
    }

    this->mDrawGX.setZCompare(0);
    this->mDrawGX.setZWriteEnable(0);

    reslist<const LAYER_QUE*>::const_iterator it = this->mQueList.begin();
    if (this->mDirty) {
        it = this->mCurIt;
        it++;
        this->mCurIt = it;
    }
    while (it != this->mQueList.end()) {
        switch ((*it)->mCmd) {
        case 3: {
            const LAYER_QUE_SCALE* d = static_cast<const LAYER_QUE_SCALE*>(*it);
            this->mScaleX = d->mScaleX;
            this->mScaleY = d->mScaleY;
            break;
        }
        case 4:
            this->mDrawGX.setGXCacheId(static_cast<const LAYER_QUE_ARG*>(*it)->mArg);
            break;
        case 1:
            this->mDrawGX.setCol(static_cast<const LAYER_QUE_COLOR*>(*it)->mCol);
            break;
        case 2:
            this->mColor = static_cast<const LAYER_QUE_COLOR*>(*it)->mCol;
            break;
        case 0: {
            const LAYER_QUE_TEXT* d = static_cast<const LAYER_QUE_TEXT*>(*it);
            drawTextGrid(
                &this->mDrawGX, this->mFontId, d->mText, d->mX, d->mY,
                this->mScaleX, this->mScaleY, &this->mColor, this->mFlag1FC);
            break;
        }
        case 5:
            this->mFontId = static_cast<const LAYER_QUE_ARG*>(*it)->mArg;
            break;
        case 6:
            this->mFlag1FC = static_cast<const LAYER_QUE_ARG*>(*it)->mArg != 0;
            break;
        }
        this->mCurIt = it;
        it++;
    }

    this->mDirty = 1;
    if (flag != 0) {
        // Reset the text and background colors to their constructor defaults.
        this->mColor.set(0.0f, 0.0f, 0.0f, 0.0f);
        this->mBgColor.set(-1.0f, -1.0f, -1.0f, -1.0f);
        // Unlink every queued node and reset the list ring to empty.
        LayerQueNode* n = this->mQueList.mStartNodePtr->mNext;
        while (n != this->mQueList.mStartNodePtr) {
            LayerQueNode* done = n;
            n = n->mNext;
            done->mNext = NULL;
        }
        this->mQueList.mStartNodePtr->mNext = this->mQueList.mStartNodePtr;
        this->mQueList.mStartNodePtr->mPrev = this->mQueList.mStartNodePtr;
        this->mDrawGX.clear();
        this->mDrawGX.setFlag4();
        this->mDirty = 0;
    }

    this->mDrawGX.setZCompare(1);
    this->mDrawGX.setZWriteEnable(1);
}

void CDeviceFontLayer::wkUpdate() {
    if (this->mFlag2F0 == 0)
        return;
    wkSetEvent(EVT_NONE);
}

bool CDeviceFontLayer::wkStandbyLogout() {
    if (mChildren.empty() && this->mFlag2F0 != 0)
        return CWorkThread::wkStandbyLogout();
    return false;
}

// Cross-unit helpers (retail mangled names; not included as C++ here).





// Lazily allocate the font-layer scratch object once: if the global slot is
// still null, grab the device heap handle, allocate 0x10000 bytes aligned 16,
// and reset the adjacent word.
// The scratch buffer and its write cursor are defined at the top of this TU.

void CDeviceFontLayer::allocFontHeap() {
    if (sFontCommandBuffer != 0)
        return;
    int handle = CDevice::getDevSys1Handle();
    sFontCommandBuffer = ::operator new[](0x10000,
                                                                  handle, 16);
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

// .sbss 0x80665690 (0x8) - zero-initialized globals
void* sFontCommandBuffer;
u32 sFontCommandCursor;


