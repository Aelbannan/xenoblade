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
 * Shared base of every UI window (menus, system windows, talk windows).
 *
 * Layout (retail sizeof 0x6C):
 *   0x00-0x53  CTTask<IUIWindow> (CProcess header + the Move/Draw ptmf hooks
 *              at 0x3C / 0x48)
 *   0x54       mLayout      - the window's layout, built in Init
 *   0x58       mField58
 *   0x5C       mTagProc     - message tag processor (CTalkWindow::Init); its
 *                             +0x828 timer is read by CUIWindowManager::Move
 *   0x60       mField60     - timer word, initialised to -1
 *   0x64       mField64     - pending-removal flag (CUIWindowManager)
 *   0x65       mField65     - pending mark
 *   0x66       mField66     - removal mark
 *   0x67       mField67     - pending flag, initialised to 1
 *   0x68       mField68     - window id
 *
 * Init/Term stay pure (inherited from CProcess), which is why the retail
 * IUIWindow vtable has null entries in slots 2 and 3.
 */
class IUIWindow : public CTTask<IUIWindow> {
public:
    IUIWindow()
        : mLayout(NULL), mField58(0), mTagProc(0), mField60(-1), mField64(0), mField65(0),
          mField66(0), mField67(1), mField68(0) {}

    virtual ~IUIWindow() {}

    nw4r::lyt::Layout* mLayout; // 0x54
    void* mField58;             // 0x58
    CTagProcessor* mTagProc;    // 0x5C
    s32 mField60;               // 0x60
    u8 mField64;                // 0x64
    u8 mField65;                // 0x65
    u8 mField66;                // 0x66
    u8 mField67;                // 0x67
    u32 mField68;               // 0x68
}; // size: 0x6C
