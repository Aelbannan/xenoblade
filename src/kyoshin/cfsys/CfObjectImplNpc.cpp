#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cfsys/CfObjectImplNpc.hpp"
#include "kyoshin/code_800AA008_Tok.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// NPC-kind move implementation: a CfObjectImplMove with the NPC effect table
// at +0x68 and a talk-level index at +0x368.

// name-guess: retail .data pointer table names the ten NPC resource keys.
const char* NpcResNames[10] = {
    "np02030", "np63010", "np66010", "np67010", "np71010",
    "np73010", "np76010", "np77010", "np81010", "np45080",
};

// name-guess: retail .rodata table holds the ten NPC talk volume levels.
static const f32 sNpcTalkValues[10] = {
    0.4f, 0.4f, 0.4f, 0.4f, 0.4f,
    0.4f, 0.4f, 0.4f, 0.4f, 0.1f,
};

// Bind the voice to the driver when it has one, then look the driver's
// resource name up in NpcResNames; a hit sets object flag 0x400 and records
// the talk index.
void cf::CfObjectImplNpc::initFields()
{
    mTalkIndex = -1;
    CfObjectImplMove::initFields();
    if ((mDriver->unk64 & 0x80000000) != 0) {
        attachOwner(&mVoice, mDriver);
    }
    if (mDriver != 0) {
        char* name = Tok_FormatRes((void*)mDriver->mTarget70);
        for (u32 i = 0; i < 10; i++) {
            if (strstr(name, NpcResNames[i]) != 0) {
                toggleObjectMask8(0x400, true);
                mTalkIndex = (s16)i;
                break;
            }
        }
    }
}

// While the driver is active, keep its event object at this NPC's talk level
// and the voice at the driver's position.
void cf::CfObjectImplNpc::updateState()
{
    if (mDriver != 0) {
        noopDC();
        if (mDriver->field_0x90 != 0) {
            s16 idx = mTalkIndex;
            if (idx >= 0) {
                mDriver->mSubObj98->vfunc5C(sNpcTalkValues[idx]);
            }
            if ((mDriver->unk64 & 0x80000000) != 0) {
                updatePosition(&mVoice);
            }
        }
    }
}

void cf::CfObjectImplNpc::noopDC() {}

// After the base dispatch, the entry-2 / param-8 NPC notifies its event
// object with "core" once scenario 0x167 is reached.
void cf::CfObjectImplNpc::startDispatch()
{
    CfObjectImplMove::startDispatch();
    u32 out14;
    u32 out10;
    u32 outC;
    u32 out8;
    Tok_Unpack(mDriver->mTarget70, &out14, &out10, &outC, &out8);
    if (out14 == 2 && out10 == 8) {
        if (cf::CfGameManager::getQueuedFileEventCount() >= 0x167) {
            mDriver->mSubObj98->vfunc28("core", 0);
        }
    }
}

cf::CfObjectImplNpc::~CfObjectImplNpc() {}

cf::CCharEffect* cf::CfObjectImplNpc::getCharEffect() { return &mEffect; }

void cf::CfObjectImplNpc::pushEventId() {}

void cf::CfObjectImplNpc::resetFull() {}

void cf::CfObjectImplNpc::noopA8(const ml::CVec3* vec) {}
