#pragma once

#include <types.h>

class CScn;

/**
 * CScnItem - common base of the scene items (camera, id, light, model, anim).
 *
 * It has no vtable of its own in retail (novtable), and its virtuals are inline.
 * getName is pure: CScnItemModel does not define it either.
 *
 * The virtual names are descriptive guesses (no symbols survive).
 */
class __declspec(novtable) CScnItem {
public:
    // name-guess: mType, the classes that derive from this one
    enum ItemType { ITEM_MODEL = 1, ITEM_ANIM, ITEM_LIGHT, ITEM_CAMERA, ITEM_ID };

    CScnItem(CScn* pParent, u16 type) : mParent(pParent), mType(type) {}
    virtual ~CScnItem() {}

    virtual void update() {}                    // 0x0C
    virtual void calcView() {}                  // 0x10
    virtual void apply() {}                     // 0x14
    virtual const char* getName() = 0;          // 0x18
    virtual void* getResData() { return nullptr; } // 0x1C

    CScn* getParent() const { return mParent; }
    u16 getType() const { return mType; }

    CScn* mParent; // 0x04
    u16 mType;     // 0x08 ItemType
}; // 0x0C
