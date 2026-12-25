#pragma once

#include <types.h>
#include "monolib/work/CTTask.hpp"

namespace nw4r {
namespace lyt {
class Layout;
}
} // namespace nw4r
struct CTagProcessor;

/*
 * Shared base of every UI window (menus, system windows, talk windows). The
 * windows are children of CUIWindowManager, which removes one when
 * mRemoveRequest is set and asks a talk window to close through mCloseRequest.
 *
 * Init/Term stay pure (inherited from CProcess), which is why the retail
 * IUIWindow vtable has null entries in slots 2 and 3.
 */
class IUIWindow : public CTTask<IUIWindow> {
public:
    IUIWindow()
        : mLayout(NULL), mField58(0), mTagProc(0), mSelectNum(-1), mRemoveRequest(0), mCloseRequest(0),
          mForceClose(0), mIsBlocking(1), mObjectId(0) {}

    virtual ~IUIWindow() {}
    s32 getSelectNum();

    nw4r::lyt::Layout* mLayout; // 0x54 built in Init
    void* mField58;             // 0x58
    CTagProcessor* mTagProc;    // 0x5C message tags, only in talk windows
    s32 mSelectNum;             // 0x60 picked choice, -1 until there is one
    u8 mRemoveRequest;          // 0x64
    u8 mCloseRequest;           // 0x65
    u8 mForceClose;             // 0x66
    u8 mIsBlocking;             // 0x67 counts for CUIWindowManager::isBlocking
    u32 mObjectId;              // 0x68
}; // size: 0x6C
