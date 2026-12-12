#pragma once

#include <types.h>
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/db/db_assert.h>
#include <monolib/scn/CScnItem.hpp>
#include <monolib/util/FixStr.hpp>

// Panic file/format strings used by the alignment and chr-anm asserts (retail
// linker names; global-scope names are not mangled by MWCC). The sdata2 arg
// string is sized so MWCC emits sda21 addressing, matching the retail call
// sites.
extern char lbl_eu_8052637C[];          // file (ResFile alignment assert, line 0x3c)
extern char lbl_eu_80526354[];          // fmt
extern const char lbl_eu_8056E9D0[];    // file (chr-anm data assert, line 0x27)
extern const char lbl_eu_8056E9B4[];    // fmt
extern const char lbl_eu_8056E9A8[];    // arg

// Host scene object for the item-anim factory ctor (retail placeholder symbol
// __ct__8049E710): scene-item pool at +0x60.
struct CScnItemAnimHost {
    u8 _00[0x60];           // +0x00
    void* mPool;            // +0x60
};

// nw4r::g3d::ResFile as game code saw it through g3d_resfile_ac.h: the
// constructor asserts 32-byte alignment (line 60), which the repo's release
// nw4r header leaves out.
class ResFileAC : public nw4r::g3d::ResFile {
public:
    explicit ResFileAC(void* p) : nw4r::g3d::ResFile(p) {
        (void)(!((u32)p & 0x1f) || (nw4r::db::Panic(lbl_eu_8052637C, 0x3C, lbl_eu_80526354), 0));
    }
};

// ResAnmChr::ref() of g3d_resanmchr_ac.h with its validity assert (line 39),
// then the embedded name.
inline const char* ResAnmChrName(nw4r::g3d::ResAnmChr chr) {
    if (chr.ptr() == 0) {
        nw4r::db::Panic(lbl_eu_8056E9D0, 0x27, lbl_eu_8056E9B4, lbl_eu_8056E9A8, "ref");
    }
    return chr.ofs_to_ptr<char>(chr.ref().name);
}

/**
 * CScnItemAnim - scene animation item (kind 2, 0x58 bytes): binds an nw4r
 * ResFile holding character animations and is named after its first chr-anm
 * entry.
 */
class CScnItemAnim : public CScnItem {
public:
    CScnItemAnim(CScnItemAnimHost* pHost, nw4r::g3d::ResFileData* data)
        : CScnItem((CScn*)pHost, 2), mResFile(data), mName(true), mResFileCopy(data) {
        mName = ResAnmChrName(mResFile.GetResAnmChr(0));
    }
    virtual ~CScnItemAnim();

    virtual const char* getName() { return mName.c_str(); }   // 0x18
    virtual void* getResData() { return mResFileCopy.ptr(); } // 0x1C

    ResFileAC mResFile;              // 0x0C
    ml::FixStr<64> mName;            // 0x10
    nw4r::g3d::ResFile mResFileCopy; // 0x54
}; // 0x58

// Scene-item pool helpers (retail reloc names are unmangled short forms, so
// C-linkage declarations reproduce them; the retail map resolves the symbols).
extern "C" void CScnItemPool_forEachSetLeafAnimTag(void* pPool, void* pItem);



// Runtime throw helper (NMWException.h is not included: it drags in
// __ppc_eabi_linker.h which conflicts with __ppc_eabi_init.h's _stack_addr).
// noreturn: MWCC elides the __end__catch epilogue of a catch handler that
// ends in a terminal call (retail catch-all handlers end with `bl __throw`).
extern "C" __declspec(noreturn) void __throw(char* throwtype, void* location,
                                             void* dtor);
