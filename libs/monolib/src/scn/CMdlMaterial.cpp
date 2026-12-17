// Auto-scaffolded catalog TU for monolib/src/scn/CMdlMaterial
// Replace stubs with high-level C/C++ during decomp.

#include "monolib/scn/CScn.hpp"
#include <harness_catalog.h>
#include <string.h>
#include "monolib/scn/CMdlMaterial.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resmat.h>
#include <nw4r/g3d/res/g3d_resuserdata.h>
#include <nw4r/g3d/g3d_scnmdl.h>
#include <nw4r/db/db_assert.h>
#include <revolution/GX.h>
#include <monolib/util/MemManager.hpp>

// Forward declarations for external C-ABI functions (retail unmangled names).
extern "C" u32 scnImN4PoolHasSpc(CScnItemModelNw4r* model, u32 size);
void* scnImN4PoolAlloc(void* owner, u32 size);



// .sdata "ref" Panic args (defined at the bottom of this TU, after the RTTI
// locator, to keep the retail .sdata order). Retail: __FUNCTION__ statics of
// the inlined asserting nw4r ResCommon<T>::ref() accessors; they become
// compiler-emitted once the nw4r g3d headers carry their asserts.
extern char sResUserDataRefFn[4];
extern char sResUserDataItemRefFn2[4];
extern char sResUserDataItemRefFn[4];
extern char sResDicRefFn[4];

// Assertion strings emitted by the inlined nw4r ResUserData/ResDict accessors
// (declared here at global scope; C++ does not mangle global variable names,
// so these emit the raw lbl_* symbols).
extern const char lbl_eu_80530D18[];
extern const char lbl_eu_80530CFC[];
extern const char lbl_eu_80530CF0[];
extern const char lbl_eu_80530F08[];
extern const char lbl_eu_80530EE0[];
extern const char lbl_eu_80530D54[];
extern const char lbl_eu_80530D2C[];
extern const char lbl_eu_80530DC4[];
extern const char lbl_eu_80530DA8[];
extern const char lbl_eu_80530D68[];
extern const char lbl_eu_80530E1C[];
extern const char lbl_eu_80530DD8[];
extern const char lbl_eu_80530D94[];
extern const char lbl_eu_80530D78[];
extern const char lbl_eu_8056E43C[];
extern const char lbl_eu_8056E420[];
extern const char lbl_eu_8056E3D0[];
extern const char lbl_eu_8056E398[];

// Node user-data keys owned by this TU (.sdata pointers to short literals).
const char* sMatCullModeKey = "Hide";
const char* sMatGroupIdKey = "PID";



// .sdata2 float constant used to scale colours (255.0f).


// CScnItemModelNw4r helper (retail unmangled symbol).
extern "C" void scnImN4MatFn(CScnItemModelNw4r* model, int show, u32 subIdx);

// ===========================================================================
// Local layout views / context structs for the helpers below.
// ===========================================================================




// ---------------------------------------------------------------------------
// Inlined nw4r g3d ResUserData accessors (retail debug asserts).
// The retail g3d_resuser_ac.h / g3d_resdict_ac.h accessors carry assertion
// panics that were inlined at every use site; reproducing them keeps the
// panic call sites byte-identical.
// ---------------------------------------------------------------------------

// GetNumData(): null + alignment asserts, then the item count.
static inline u32 ResUserDataNumData(const void* ud, ResUserDataDic* dic) {
    if (ud == NULL) {
        nw4r::db::Panic(lbl_eu_80530D18, 0x57, lbl_eu_80530CFC,
                        lbl_eu_80530CF0, sResUserDataRefFn);
    }
    if (reinterpret_cast<u32>(dic) & 3) {
        nw4r::db::Panic(lbl_eu_80530F08, 0x54, lbl_eu_80530EE0);
    }
    return (dic != NULL) ? dic->numData : 0;
}

// operator[](int): null + bounds asserts, then resolve the item pointer.
static inline ResUserDataItem* ResUserDataItemAt(const void* ud,
                                                 ResUserDataDic* dic,
                                                 s32 idx) {
    if (ud == NULL) {
        nw4r::db::Panic(lbl_eu_80530D18, 0x57, lbl_eu_80530CFC,
                        lbl_eu_80530CF0, sResUserDataRefFn);
    }
    if (reinterpret_cast<u32>(dic) & 3) {
        nw4r::db::Panic(lbl_eu_80530F08, 0x54, lbl_eu_80530EE0);
    }

    ResUserDataItem* item = NULL;

    if (dic != NULL) {
        if (idx >= 0 && idx <= static_cast<s32>(dic->numData) - 1) {
            item = reinterpret_cast<ResUserDataItem*>(1);  // valid marker
        }
        if (item == NULL) {
            if (dic == NULL) {
                nw4r::db::Panic(lbl_eu_8056E43C, 0x54, lbl_eu_8056E420,
                                lbl_eu_80663928, sResDicRefFn);
            }
            nw4r::db::Panic(lbl_eu_8056E3D0, 0x2A, lbl_eu_8056E398, idx, 0,
                            static_cast<s32>(dic->numData) - 1);
        }
        if (dic == NULL) {
            nw4r::db::Panic(lbl_eu_8056E43C, 0x54, lbl_eu_8056E420,
                            lbl_eu_80663928, sResDicRefFn);
        }
        s32 refOff = dic->refs[idx].dataOffset;
        if (refOff != 0) {
            item = reinterpret_cast<ResUserDataItem*>(
                reinterpret_cast<u8*>(dic) + refOff);
        } else {
            item = NULL;
        }
    }

    return item;
}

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

    u32 counter = 0;

    for (u32 matIdx = 0; matIdx < resMdl.GetResMatNumEntries(); matIdx++) {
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
        void* ud = resMat.GetResUserData();

        if (ud != NULL) {
            ResUserDataDic* dic =
                reinterpret_cast<ResUserDataDic*>(reinterpret_cast<u8*>(ud) + 4);

            for (u32 i = 0; i < ResUserDataNumData(ud, dic); i++) {
                ResUserDataItem* item =
                    ResUserDataItemAt(ud, dic, static_cast<s32>(i));

                if (reinterpret_cast<u32>(item) & 3) {
                    nw4r::db::Panic(lbl_eu_80530D54, 0x26, lbl_eu_80530D2C);
                }
                if (item == NULL) {
                    nw4r::db::Panic(lbl_eu_80530DC4, 0x26, lbl_eu_80530DA8,
                                    lbl_eu_80530D68, sResUserDataItemRefFn);
                }

                const char* name = (item->nameOffset != 0)
                    ? reinterpret_cast<const char*>(
                          reinterpret_cast<const u8*>(item) + item->nameOffset)
                    : NULL;

                if (strcmp(name, sMatCullModeKey) == 0) {
                    if (item == NULL) {
                        nw4r::db::Panic(lbl_eu_80530DC4, 0x26, lbl_eu_80530DA8,
                                        lbl_eu_80530D68, sResUserDataItemRefFn);
                    }
                    if (item->valueType != 0) {
                        nw4r::db::Panic(lbl_eu_80530E1C, 0x36, lbl_eu_80530DD8);
                    }
                    if (item == NULL) {
                        nw4r::db::Panic(lbl_eu_80530D94, 0x26, lbl_eu_80530D78,
                                        lbl_eu_80530D68, sResUserDataItemRefFn2);
                    }

                    u8* data = (item->dataOffset != 0)
                        ? reinterpret_cast<u8*>(item) + item->dataOffset
                        : NULL;

                    self->field_0x18[self->field_0x34] =
                        (u16)(counter + *reinterpret_cast<const u32*>(data));
                    self->field_0x34++;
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

    // Pass the node handle straight through (no stack temporary).
    void* ud = node->GetResUserData();

    if (ud == NULL) {
        return;
    }

    ResUserDataDic* dic =
        reinterpret_cast<ResUserDataDic*>(reinterpret_cast<u8*>(ud) + 4);

    for (u32 i = 0; i < ResUserDataNumData(ud, dic); i++) {
        ResUserDataItem* item = ResUserDataItemAt(ud, dic, static_cast<s32>(i));

        if (reinterpret_cast<u32>(item) & 3) {
            nw4r::db::Panic(lbl_eu_80530D54, 0x26, lbl_eu_80530D2C);
        }
        if (item == NULL) {
            nw4r::db::Panic(lbl_eu_80530DC4, 0x26, lbl_eu_80530DA8,
                            lbl_eu_80530D68, sResUserDataItemRefFn);
        }

        const char* name = (item->nameOffset != 0)
            ? reinterpret_cast<const char*>(
                  reinterpret_cast<const u8*>(item) + item->nameOffset)
            : NULL;

        if (strcmp(name, sMatGroupIdKey) == 0) {
            // Group id: last char of the owner's vtable+0x18 string, when the
            // string is 8 chars and ends in a digit. Retail re-issues the
            // virtual call for each use.
            const char* s1 = self->field_0x04->getName();
            if (strlen(s1) == 8) {
                const char* s2 = self->field_0x04->getName();
                char c = s2[7];
                if (c >= '0') {
                    if (c <= '9') {
                        const char* s3 = self->field_0x04->getName();
                        self->field_0x14 = s3[7] - '0';
                    }
                }
            }
        } else {
            // Second compare re-resolves the name pointer.
            const char* name2 = (item->nameOffset != 0)
                ? reinterpret_cast<const char*>(
                      reinterpret_cast<const u8*>(item) + item->nameOffset)
                : NULL;
            if (strcmp(name2, sMatCullModeKey) != 0) {
                continue;
            }

            // Append every S32 value of the item to the byte flag table.
            for (u32 j = 0; j < item->field_0x08; j++) {
                if (item == NULL) {
                    nw4r::db::Panic(lbl_eu_80530DC4, 0x26, lbl_eu_80530DA8,
                                    lbl_eu_80530D68, sResUserDataItemRefFn);
                }
                if (item->valueType != 0) {
                    nw4r::db::Panic(lbl_eu_80530E1C, 0x36, lbl_eu_80530DD8);
                }
                if (item == NULL) {
                    nw4r::db::Panic(lbl_eu_80530D94, 0x26, lbl_eu_80530D78,
                                    lbl_eu_80530D68, sResUserDataItemRefFn2);
                }

                u8* data = (item->dataOffset != 0)
                    ? reinterpret_cast<u8*>(item) + item->dataOffset
                    : NULL;

                self->field_0x28[self->field_0x30] =
                    static_cast<u8>(*reinterpret_cast<const u32*>(data));
                self->field_0x30++;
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
// ===== Dissolved monolibdata2 (blob surgery) data owned by this TU =====
// [.sdata] after sMatCullModeKey/sMatGroupIdKey and the weak RTTI: the
// "ref" Panic args.

// name-guess: __FUNCTION__ of the inlined ResCommon<T>::ref() accessors of
// ResUserData, ResUserDataItem (x2) and ResDic, named after the class-name
// string each is paired with at its Panic call sites. ResMat's two come first
// and are compiler-emitted (g3d_resmat_ac.h).
char sResUserDataRefFn[4] = "ref";
char sResUserDataItemRefFn2[4] = "ref";
char sResUserDataItemRefFn[4] = "ref";
char sResDicRefFn[4] = "ref";
