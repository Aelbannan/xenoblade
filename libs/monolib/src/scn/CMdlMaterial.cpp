// Auto-scaffolded catalog TU for monolib/src/scn/CMdlMaterial
// Replace stubs with high-level C/C++ during decomp.

#include "monolib/scn/CScn.hpp"
#include <harness_catalog.h>
#include <string.h>
#include "monolib/scn/CMdlMaterial.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resmat.h>
#include <nw4r/g3d/g3d_scnmdl.h>
#include <nw4r/db/db_assert.h>
#include <revolution/GX.h>
#include <monolib/util/MemManager.hpp>

// Forward declarations for external C-ABI functions (retail unmangled names).
extern "C" u32 scnImN4PoolHasSpc(CScnItemModelNw4r* model, u32 size);
void* scnImN4PoolAlloc(void* owner, u32 size);



// Node user-data keys owned by this TU (.sdata pointers to short literals).
const char* sMatCullModeKey = "Hide";
const char* sMatGroupIdKey = "PID";



// .sdata2 float constant used to scale colours (255.0f).


// CScnItemModelNw4r helper (retail unmangled symbol).
extern "C" void scnImN4MatFn(CScnItemModelNw4r* model, int show, u32 subIdx);

// ===========================================================================
// Local layout views / context structs for the helpers below.
// ===========================================================================




// =============================================================================
// CMdlMaterial constructor
// =============================================================================
// Zeroes the owner/buffer/index fields; field_0x14 starts at -1. The u16 table
// at 0x18 is left uninitialised (retail stores nothing there).
CMdlMaterial::CMdlMaterial() {
    field_0x04 = 0;
    buffer = 0;
    field_0x0C = 0;
    flag_0x10 = 0;
    field_0x14 = -1;
    field_0x30 = 0;
    field_0x34 = 0;
}

// Buffer-owning teardown (flat retail symbol __dt__804E5DE0): release the
// GXColor array when this object owns it (flag_0x10 == 0).
extern "C" void __dt__804E5DE0(CMdlMaterial* self) {
    if (self->flag_0x10 == 0) {
        if (self->buffer != 0) {
            operator delete[](self->buffer);
            self->buffer = 0;
        }
    } else {
        self->buffer = 0;
    }
}

// =============================================================================
// CMdlMaterial destructor
// =============================================================================
// CMdlMaterial::~CMdlMaterial() - D0 deleting destructor.
// Body is empty; MWCC generates the conditional operator delete via the r4 flag.
CMdlMaterial::~CMdlMaterial() {}

// =============================================================================
// setupFromModel - CMdlMaterial setup from model resource
// =============================================================================
// Initializes the material descriptor from a model resource. Allocates a
// GXColor buffer (4 channels per material), extracts ambient channel colours,
// and scans each material's user-data block for an item whose name matches a
// known constant, accumulating its S32 value into a 16-bit table.
extern "C" void setupFromModel(CMdlMaterial* self, CScnItemModelNw4r* arg) {
    self->field_0x04 = arg;

    // Build a local ResMdl from the model data pointer embedded in arg.
    nw4r::g3d::ResMdl resMdl(arg->field_0x146C);

    // Try to attach to an existing resident buffer first.
    if (scnImN4PoolHasSpc(arg, resMdl.GetResMatNumEntries() * 16) != 0) {
        self->buffer = static_cast<GXColor*>(scnImN4PoolAlloc(arg, resMdl.GetResMatNumEntries() * 16));
        self->flag_0x10 = 1;
    } else {
        // Fallback: allocate via MemManager (buffer owned by this object).
        u32 handle = arg->mParent->getGroupHandle();
        self->buffer = (GXColor*)mtl::MemManager::allocate_array(
            resMdl.GetResMatNumEntries() * 16, handle);
    }

    u32 counter;
    u32 matIdx;
    for (matIdx = 0, counter = 0; matIdx < resMdl.GetResMatNumEntries(); matIdx++) {
        nw4r::g3d::ResMat resMat = resMdl.GetResMat(matIdx);
        nw4r::g3d::ScnMdl::CopiedMatAccess access(
            arg->field_0x147C,
            resMat.GetID());
        nw4r::g3d::ResMatChan chan = access.GetResMatChan(false);

        // Four ambient channels per material; post-increment writes the next
        // slot index before the call (matches the retail store ordering).
        chan.GXGetChanAmbColor((GXChannelID)0,
                               &self->buffer[self->field_0x0C++]);
        chan.GXGetChanAmbColor((GXChannelID)2,
                               &self->buffer[self->field_0x0C++]);
        chan.GXGetChanAmbColor((GXChannelID)1,
                               &self->buffer[self->field_0x0C++]);
        chan.GXGetChanAmbColor((GXChannelID)3,
                               &self->buffer[self->field_0x0C++]);

        // Scan the material's user-data block for an item matching the target
        // name; accumulate its S32 value into the 16-bit table.
        nw4r::g3d::ResUserData userData = resMat.GetResUserData();
        if (userData.IsValid()) {
            for (u32 i = 0; i < userData.GetNumData(); i++) {
                nw4r::g3d::ResUserDataItem item = userData.GetResUserDataItem(i);
                if (strcmp(item.GetName(), sMatCullModeKey) == 0) {
                    self->field_0x18[self->field_0x34++] = counter + item.GetValueS32Array()[0];
                    break;
                }
            }
        }

        counter += 10;
    }
}

// scanNodeUserData - scan a scene-node's user-data block. An item named via the
// sMatGroupIdKey pointer whose name is 8 chars ending in a digit sets the
// group id (digit value); items named via sMatCullModeKey append their S32
// values as bytes to the flag table.
extern "C" void scanNodeUserData(CMdlMaterial* self, nw4r::g3d::ResNode* node,
                                 nw4r::math::MTX34* /*mtx*/) {

    nw4r::g3d::ResUserData userData = node->GetResUserData();
    if (!userData.IsValid()) {
        return;
    }

    for (u32 i = 0; i < userData.GetNumData(); i++) {
        nw4r::g3d::ResUserDataItem item = userData.GetResUserDataItem(i);
        if (strcmp(item.GetName(), sMatGroupIdKey) == 0) {
            // Group id: last char of the owner's name, when the name is 8
            // chars and ends in a digit. Retail re-issues the virtual call for
            // each use.
            if (strlen(self->field_0x04->getName()) == 8 &&
                self->field_0x04->getName()[7] >= '0' &&
                self->field_0x04->getName()[7] <= '9') {
                self->field_0x14 = self->field_0x04->getName()[7] - '0';
            }
        } else if (strcmp(item.GetName(), sMatCullModeKey) == 0) {
            // Append every S32 value of the item to the byte flag table.
            for (u32 j = 0; j < item.GetNumData(); j++) {
                self->field_0x28[self->field_0x30++] = item.GetValueS32Array()[j];
            }
        }
    }
}

// applyCullByGroup: for each entry in the material value table whose
// sub-index (value % 10) matches subIdx, either restore that material's cull
// mode from the model resource (show != 0) or cull it entirely.
extern "C" void applyCullByGroup(CMdlMaterial* material, int show, u32 subIdx) {
    for (s32 i = 0; i < material->field_0x34; i++) {
        s32 entry = material->field_0x18[i];

        // Entries encode <group>*10 + sub-index; select by sub-index.
        if (subIdx != (u32)(entry % 10)) {
            continue;
        }

        nw4r::g3d::ResMat mat =
            nw4r::g3d::ResMdl(material->field_0x04->field_0x146C).GetResMat((int)(entry / 10));
        nw4r::g3d::ScnMdl::CopiedMatAccess access(material->field_0x04->field_0x147C, mat.GetID());
        nw4r::g3d::ResGenMode genMode = access.GetResGenMode(false);
        nw4r::g3d::ResGenMode matGenMode = mat.GetResGenMode();
        genMode.GXSetCullMode(show ? matGenMode.GXGetCullMode()
                                         : GX_CULL_ALL);
    }
}

static inline GXColor packAmbientColor(const f32* rgb) {
    GXColor color;
    color.a = 0xFF;
    color.r = (u8)(255.0f * rgb[0]);
    color.g = (u8)(255.0f * rgb[1]);
    color.b = (u8)(255.0f * rgb[2]);
    return color;
}

// applyAmbientAll: apply a colour (built from an RGB float triple scaled by
// 255.0f) as ambient colour on all four channels of every material.
extern "C" int applyAmbientAll(CMdlMaterial* ap, const f32* rgb) {
    if (ap->buffer == NULL) {
        return false;
    }

    GXColor color = packAmbientColor(rgb);

    for (u32 i = 0;
         i < nw4r::g3d::ResMdl(ap->field_0x04->field_0x146C).GetResMatNumEntries(); i++) {
        nw4r::g3d::ResMat mat =
            nw4r::g3d::ResMdl(ap->field_0x04->field_0x146C).GetResMat(i);
        nw4r::g3d::ScnMdl::CopiedMatAccess access(ap->field_0x04->field_0x147C,
                                                  mat.GetID());
        nw4r::g3d::ResMatChan chan = access.GetResMatChan(false);

        chan.GXSetChanAmbColor((GXChannelID)0, color);
        chan.GXSetChanAmbColor((GXChannelID)2, color);
        chan.GXSetChanAmbColor((GXChannelID)1, color);
        chan.GXSetChanAmbColor((GXChannelID)3, color);
    }

    return true;
}

// applyAmbientByLight: like applyAmbientAll, but restricted to materials whose light
// set index matches the requested one (all materials when lightSet == -1).
// Returns whether any material was updated.
extern "C" int applyAmbientByLight(CMdlMaterial* ap, const f32* rgb, s32 lightSet) {
    bool applied = false;

    if (ap->buffer == NULL) {
        return false;
    }

    GXColor color = packAmbientColor(rgb);

    for (u32 i = 0;
         i < nw4r::g3d::ResMdl(ap->field_0x04->field_0x146C).GetResMatNumEntries(); i++) {
        nw4r::g3d::ResMat mat =
            nw4r::g3d::ResMdl(ap->field_0x04->field_0x146C).GetResMat(i);

        if (lightSet != -1) {
            nw4r::g3d::ResMatMisc misc = mat.GetResMatMisc();
            if (misc.GetLightSetIdx() != lightSet) {
                continue;
            }
        }
        nw4r::g3d::ScnMdl::CopiedMatAccess access(ap->field_0x04->field_0x147C,
                                                  mat.GetID());
        nw4r::g3d::ResMatChan chan = access.GetResMatChan(false);

        chan.GXSetChanAmbColor((GXChannelID)0, color);
        chan.GXSetChanAmbColor((GXChannelID)2, color);
        chan.GXSetChanAmbColor((GXChannelID)1, color);
        chan.GXSetChanAmbColor((GXChannelID)3, color);

        applied = true;
    }

    return applied;
}

// applyAmbientArray: apply per-channel ambient colours taken sequentially from
// the applier's colour array to every material of the model.
extern "C" int applyAmbientArray(CMdlMaterial* ap) {
    if (ap->buffer == NULL) {
        return false;
    }

    GXColor* colors = ap->buffer;

    for (u32 i = 0;
         i < nw4r::g3d::ResMdl(ap->field_0x04->field_0x146C).GetResMatNumEntries(); i++) {
        nw4r::g3d::ResMat mat =
            nw4r::g3d::ResMdl(ap->field_0x04->field_0x146C).GetResMat(i);
        nw4r::g3d::ScnMdl::CopiedMatAccess access(ap->field_0x04->field_0x147C,
                                                  mat.GetID());
        nw4r::g3d::ResMatChan chan = access.GetResMatChan(false);

        chan.GXSetChanAmbColor((GXChannelID)0, *colors++);
        chan.GXSetChanAmbColor((GXChannelID)2, *colors++);
        chan.GXSetChanAmbColor((GXChannelID)1, *colors++);
        chan.GXSetChanAmbColor((GXChannelID)3, *colors++);
    }

    return true;
}

// notifyGroupChain: for each flag byte whose group id (byte / 10) equals the
// owner material's accumulated value, invoke the chain-notify helper with
// the byte's sub-index (byte % 10).
extern "C" void notifyGroupChain(CMdlMaterial* material, u32 param, CScnItemModelNw4r* owner) {
    for (u32 i = 0; i < material->field_0x30; i++) {
        s32 b = material->field_0x28[i];
        s32 subIdx = b % 10;

        if ((u32)(b / 10) == owner->mMaterial.field_0x14) {
            scnImN4MatFn(owner, param, subIdx);
        }
    }
}
