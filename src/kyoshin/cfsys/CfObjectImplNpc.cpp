#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cfsys/CfObjectImplNpc.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// The driver of an NPC, with its effect table and its talk level.

// name-guess: names of the ten files of an NPC.
const char* NpcResNames[10] = {
    "np02030", "np63010", "np66010", "np67010", "np71010",
    "np73010", "np76010", "np77010", "np81010", "np45080",
};

// name-guess: the ten volumes of the talk of an NPC.
static const f32 sNpcTalkValues[10] = {
    0.4f, 0.4f, 0.4f, 0.4f, 0.4f,
    0.4f, 0.4f, 0.4f, 0.4f, 0.1f,
};

// Bind the voice to the driver when it has one, then look the driver's
// resource name up in NpcResNames; a hit sets FLAG_OWN_MOUTH_SCALE and records
// the talk index.
void cf::CfObjectImplNpc::initFields()
{
    mTalkIndex = -1;
    CfObjectImplMove::initFields();
    if ((mDriver->mKindFlags & cf::CfObject::KIND_HUMAN_NPC) != 0) {
        mVoice.attachOwner(mDriver);
    }
    if (mDriver != nullptr) {
        const char* name = formatResToken((u32)mDriver->mResToken)->c_str();
        for (u32 i = 0; i < 10; i++) {
            if (strstr(name, NpcResNames[i]) != nullptr) {
                setObjectFlags(cf::CfObjectImpl::FLAG_OWN_MOUTH_SCALE, true);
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
    if (mDriver != nullptr) {
        updateTalkWindow();
        if (mDriver->mModelData != nullptr) {
            if (mTalkIndex >= 0) {
                mDriver->mModel->setMouthScale(sNpcTalkValues[mTalkIndex]);
            }
            if ((mDriver->mKindFlags & cf::CfObject::KIND_HUMAN_NPC) != 0) {
                mVoice.updatePosition();
            }
        }
    }
}

void cf::CfObjectImplNpc::updateTalkWindow() {}

// After the base dispatch, the entry-2 / param-8 NPC notifies its event
// object with "core" once scenario 0x167 is reached.
void cf::CfObjectImplNpc::startDispatch()
{
    CfObjectImplMove::startDispatch();
    u32 out14;
    u32 out10;
    u32 outC;
    u32 out8;
    unpackToken(mDriver->mResToken, &out14, &out10, &outC, &out8);
    if (out14 == 2 && out10 == 8) {
        if (cf::CfGameManager::getStoryProgress() >= 0x167) {
            mDriver->mModel->setNodeVisible("core", 0);
        }
    }
}

cf::CfObjectImplNpc::~CfObjectImplNpc() {}

cf::CCharEffect* cf::CfObjectImplNpc::getCharEffect() { return &mEffect; }

void cf::CfObjectImplNpc::addModelCallback() {}

void cf::CfObjectImplNpc::resetFull() {}

void cf::CfObjectImplNpc::noopA8(const ml::CVec3* vec) {}
