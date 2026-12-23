#pragma once

#include <types.h>
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/db/db_assert.h>
#include <monolib/scn/CScnItem.hpp>
#include <monolib/util/FixStr.hpp>

// Panic file/format strings used by the alignment assert (retail
// linker names; global-scope names are not mangled by MWCC).
extern char sG3dResfileAcFileName[];          // file (ResFile alignment assert, line 0x3c)
extern char sNw4rAssertAlign32Msg[];          // fmt

// nw4r::g3d::ResFile as game code saw it through g3d_resfile_ac.h: the
// constructor asserts 32-byte alignment (line 60), which the repo's release
// nw4r header leaves out.
class ResFileAC : public nw4r::g3d::ResFile {
public:
    explicit ResFileAC(void* p) : nw4r::g3d::ResFile(p) {
        (void)(!((u32)p & 0x1f) || (nw4r::db::Panic(sG3dResfileAcFileName, 0x3C, sNw4rAssertAlign32Msg), 0));
    }
};

// Name embedded in a character animation.
inline const char* ResAnmChrName(const nw4r::g3d::ResAnmChr chr) {
    return chr.ofs_to_ptr<char>(chr.ref().name);
}

/**
 * CScnItemAnim - scene animation item (kind 2, 0x58 bytes): binds an nw4r
 * ResFile holding character animations and is named after its first chr-anm
 * entry.
 */
class CScnItemAnim : public CScnItem {
public:
    CScnItemAnim(CScn* pScn, nw4r::g3d::ResFileData* data)
        : CScnItem(pScn, 2), mResFile(data), mName(true), mResFileCopy(data) {
        mName = ResAnmChrName(mResFile.GetResAnmChr(0));
    }
    virtual ~CScnItemAnim();

    virtual const char* getName();   // 0x18
    virtual void* getResData();      // 0x1C

    int findChrIndex(const char* name);
    nw4r::g3d::ResAnmChr getChr(int index);
    int getChrNum() const { return mResFile.GetResAnmChrNumEntries(); }

    ResFileAC mResFile;              // 0x0C
    ml::FixStr<64> mName;            // 0x10
    nw4r::g3d::ResFile mResFileCopy; // 0x54
}; // 0x58





// Runtime throw helper (NMWException.h is not included: it drags in
// __ppc_eabi_linker.h which conflicts with __ppc_eabi_init.h's _stack_addr).
// noreturn: MWCC elides the __end__catch epilogue of a catch handler that
// ends in a terminal call (retail catch-all handlers end with `bl __throw`).
extern "C" __declspec(noreturn) void __throw(char* throwtype, void* location,
                                             void* dtor);
