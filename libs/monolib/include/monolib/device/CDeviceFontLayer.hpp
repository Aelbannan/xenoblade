#pragma once

#include <types.h>
#include "monolib/work/CWorkThread.hpp"
#include "monolib/util/reslist.hpp"
#include "monolib/core/CDrawGX.hpp"
#include "monolib/math.hpp"

class CFontLayer;
namespace nw4r { namespace ut { class Font; } }

// Font layer work thread: queues text draw commands (LAYER_QUE records in a shared scratch buffer)
// and replays them into its CDrawGX.
class CDeviceFontLayer : public CWorkThread {
public:
    // Queued draw-command record header; the command's payload follows
    // inline (one of the LAYER_QUE_* records below, selected by mCmd).
    struct LAYER_QUE {
        enum Cmd {
            CMD_TEXT = 0,
            CMD_TEXT_COLOR = 1,
            CMD_BACK_COLOR = 2,
            CMD_SCALE = 3,
            CMD_DEPTH = 4,
            CMD_FONT = 5,
            CMD_SHADOW = 6
        };

        u16 mCmd;  // 0x00
        u16 mSize; // 0x02 total record size
    };

    // CMD_TEXT: text at (mX, mY) with the string inline.
    struct LAYER_QUE_TEXT : LAYER_QUE {
        s16 mX; // 0x04
        s16 mY; // 0x06
        char mText[]; // 0x08 NUL-terminated, record size rounded up to 4
    };

    // CMD_TEXT_COLOR, CMD_BACK_COLOR.
    struct LAYER_QUE_COLOR : LAYER_QUE {
        ml::CCol4 mCol; // 0x04
    };

    // CMD_SCALE.
    struct LAYER_QUE_SCALE : LAYER_QUE {
        f32 mScaleX; // 0x04
        f32 mScaleY; // 0x08
    };

    // CMD_DEPTH (never queued), CMD_FONT (font id), CMD_SHADOW (on or off).
    struct LAYER_QUE_ARG : LAYER_QUE {
        u32 mArg; // 0x04
    };

    CDeviceFontLayer(const char* pName, CWorkThread* pParent);
    virtual ~CDeviceFontLayer();

    DECL_WORKTHREAD_CREATE(CDeviceFontLayer);

    // The thread as a font layer, or null if it is some other thread.
    static CDeviceFontLayer* convertToFontLayer(CWorkThread* pThread){
        CDeviceFontLayer* layer;
        if(pThread == nullptr){
            layer = nullptr;
        }else if(pThread->mType != THREAD_CDEVICEFONTLAYER){
            layer = nullptr;
        }else{
            layer = static_cast<CDeviceFontLayer*>(pThread);
        }
        return layer;
    }

    virtual void wkUpdate();
    virtual bool wkStandbyLogout();

    void queueText(int x, int y, const char* str);
    static u32 measureTextWidth(const char* str, u32 fontId, f32 scale);
    u32 getScaledTextHeight();
    void setTextColor(const ml::CCol4* col);
    void setFontScale(f32 scaleX, f32 scaleY);
    void setFontId(u32 id);
    void setShadow(u32 on);
    nw4r::ut::Font* getFont(u32 index);
    static void drawTextGrid(CDrawGX* draw, u32 fontId, const char* str,
                             s16 x, s16 y, f32 scaleX, f32 scaleY,
                             const ml::CCol4* col, u8 shadow);
    void replayQueue(int flush);
    // Takes the base pointer by value: push_back binds a const LAYER_QUE*.
    void pushCommand(const LAYER_QUE* cmd);
    // Lazy reservation of the 0x180-node command queue.
    void reserveQueue() {
        if (mQueList.mCapacity == 0)
            mQueList.reserve(mAllocHandle, 0x180);
    }

    static void allocFontHeap();
    static void freeFontHeap();
    static void resetFontCursor();
    static u32 getFontHeapSize();

    //0x0-0x1C4: CWorkThread
    reslist<const LAYER_QUE*> mQueList;         // 0x1C4
    reslist<const LAYER_QUE*>::const_iterator mCurIt; // 0x1E4 last command that was run
    u8 mReplayed;                               // 0x1E8 mCurIt is set, a replay goes on behind it
    f32 mScaleX;                                // 0x1EC
    f32 mScaleY;                                // 0x1F0
    u32 mFontId;                                // 0x1F4
    CFontLayer* mOwner;                         // 0x1F8 owning CFontLayer
    u8 mShadow;                                 // 0x1FC text has a shadow
    ml::CCol4 mBackColor;                           // 0x200
    ml::CCol4 mTextColor;                         // 0x210
    CDrawGX mDrawGX;                            // 0x220
    u8 mRemoveRequest;                          // 0x2F0
    u32 pad_2F4;                                // 0x2F4
};

extern u8* sFontCommandBuffer;
extern u32 sFontCommandCursor;
