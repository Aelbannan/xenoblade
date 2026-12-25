#include "kyoshin/cf/CPartsChange.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "monolib/util/CPathUtil.hpp"
#include "monolib/util/FixStr.hpp"
#include <string.h>

// 0x58: vtable install, three zeroed scalars, then 0x20 bytes of 0xFF at +0xC.
// (Retail schedules the memset fill byte before the scalar stores.)
cf::CPartsChange::CPartsChange() {
    mField04 = 0;
    mField08 = 0;
    mField2C = 0;
    memset(mData, 0xFF, 0x20);
}

cf::CPartsChange::~CPartsChange() {}

// Prefix the slot names are matched with ("_ppp" + slot number).
const char* sSlotNamePrefix = "_ppp";

// Index of the model node whose name carries the slot's "_pppNN" part, -1 when
// there is none.
// name-guess: findSlotNode
static int findSlotNode(cf::CPartsChange* parts, int slot) {
    if (parts->mField08 == 0) return -1;
    u32 count = parts->mField08->getNodeCount();
    ml::FixStr<16> name;
    ml::FixStr<16> num;
    ml::CPathUtil::itoa(num, slot, 2);
    name.format("%s%s", sSlotNamePrefix, num.c_str());
    for (u32 i = 0; i < count; i++) {
        if (strstr(parts->mField08->getNodeName(i), name.c_str()) != 0) return i;
    }
    return -1;
}

// Bind a model and look up the node of each of the 32 slots.
void cf::CPartsChange::ResolveSlotNames(u8 flag, CScnItemModel* src) {
    if (src == 0) return;
    mField08 = src;
    mField04 = flag;
    for (u32 i = 0; i < 0x20; i++) {
        int node = findSlotNode(this, i);
        if (node >= 0) {
            mData[i] = node;
            mField2C = 1;
        }
    }
    notifySlotStates();
}

// 0x10C: when the slot table is dirty, a name source is bound and the
// +4 flag is clear, walk the 0x20 slot bytes: while nothing has been matched
// the source is queried per live slot, and once something matched the source
// is *notified* with flag 0. If the walk found nothing, notify the first live
// slot with flag 1.
void cf::CPartsChange::notifySlotStates() {
    if (mField2C == 0) return;
    if (mField08 == 0) return;
    if (mField04 != 0) return;
    int found = 0;
    for (u32 i = 0; i < 0x20; i++) {
        u8 slot = mData[i];
        if (slot != 0xFF) {
            if (found != 0) {
                mField08->setNodeVisibleAt(slot, 0);
            } else if (mField08->isNodeVisibleAt(slot) != 0) {
                found = 1;
            }
        }
    }
    if (found != 0) return;
    for (u32 j = 0; j < 0x20; j++) {
        u8 slot = mData[j];
        if (slot != 0xFF) {
            mField08->setNodeVisibleAt(slot, 1);
            return;
        }
    }
}

// 0x130: force the slot table to the bound name source: with the +4 flag
// clear, first notify every live slot with 0, then notify the requested slot
// with the given flag and (when nothing was flagged) notify the first live
// slot other than the requested one with 1.
void cf::CPartsChange::SyncSlotState(u32 idx, int flag) {
    if (mField2C != 0 && mField08 != 0) {
        if (mField04 == 0) {
            if (mField2C != 0 && mField08 != 0) {
                for (u32 i = 0; i < 0x20; i++) {
                    u8 slot = mData[i];
                    if (slot != 0xFF) {
                        mField08->setNodeVisibleAt(slot, 0);
                    }
                }
            }
        }
        u8 slot = mData[idx];
        if (slot != 0xFF) {
            mField08->setNodeVisibleAt(slot, flag);
            if (mField04 != 0) return;
            if (flag != 0) return;
            for (u32 j = 0; j < 0x20; j++) {
                u8 other = mData[j];
                if (other == 0xFF) continue;
                if (j == idx) continue;
                mField08->setNodeVisibleAt(other, 1);
                break;
            }
        }
    }
}
