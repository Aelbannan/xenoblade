#pragma once

#include <types.h>

class CScn;

/**
 * CScnItem - common base of the scene items (camera, id, light, model, anim).
 *
 * Retail facts:
 *  - novtable: no CScnItem vtable exists, and no derived ctor or dtor stores
 *    a CScnItem vptr.
 *  - Its virtuals are inline: derived dtors inline the empty ~CScnItem (no
 *    call), and each TU that emits a vtable naming a default emits a weak
 *    copy (the linker keeps CScnItemCameraNw4r's calcView/getResData and
 *    CScnItemId's update/apply). The linker keeps CScnItemId's weak ~CScnItem
 *    (emitted right after the dead-stripped out-of-line CScnItemId ctor).
 *  - getName (slot 0x18) is pure: CScnItemModel leaves the slot 0.
 *  - The RTTI base list of every scene item names CScnItem.
 *
 * The virtual names are descriptive guesses (no symbols survive).
 */
class __declspec(novtable) CScnItem {
public:
    CScnItem(CScn* pParent, u16 type) : mParent(pParent), mType(type) {}
    virtual ~CScnItem() {}

    virtual void update() {}                    // 0x0C
    virtual void calcView() {}                  // 0x10
    virtual void apply() {}                     // 0x14
    virtual const char* getName() = 0;          // 0x18
    virtual void* getResData() { return NULL; } // 0x1C

    CScn* getParent() const { return mParent; }
    u16 getType() const { return mType; }

    CScn* mParent; // 0x04
    u16 mType;     // 0x08
}; // 0x0C
