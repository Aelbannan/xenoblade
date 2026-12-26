#pragma once

#include <types.h>
#include "monolib/work/CTTask.hpp"

namespace nw4r {
namespace lyt {
class Layout;
}
} // namespace nw4r
struct CTagProcessor;

// The base of all windows. They are children of CUIWindowManager, which removes one when mRemoveRequest is set and
// asks a talk window to close with mCloseRequest.
class IUIWindow : public CTTask<IUIWindow> {
public:
    IUIWindow()
        : mLayout(nullptr), mField58(nullptr), mTagProc(nullptr), mSelectNum(-1), mRemoveRequest(false), mCloseRequest(0),
          mForceClose(0), mIsBlocking(true), mObjectId(0) {}

    virtual ~IUIWindow() {}
    s32 getSelectNum();

    nw4r::lyt::Layout* mLayout; // 0x54 built in Init
    void* mField58;             // 0x58 nothing reads it
    CTagProcessor* mTagProc;    // 0x5C message tags, only in talk windows
    s32 mSelectNum;             // 0x60 picked choice, -1 until there is one
    bool mRemoveRequest;        // 0x64
    u8 mCloseRequest;           // 0x65
    u8 mForceClose;             // 0x66
    bool mIsBlocking;           // 0x67 counts for CUIWindowManager::isBlocking
    u32 mObjectId;              // 0x68
}; // size: 0x6C
