#pragma once

//Types/defines for SB script files.

#include <types.h>

#ifdef __cplusplus
extern "C" {
#endif

//Minimum supported SB version
#define SB_MIN_VERSION 2

enum SBFlags{
    SB_FLAG_LOADED    = 1 << 0, //Stored in the runtime flag byte (offset 0x7)
    SB_FLAG_ENCRYPTED = 1 << 1  //Stored in the normal flag byte (offset 0x6)
};

typedef struct SBSectionHeader{
    int entriesOffset;  //0x0
    int entries; //0x4
    int offsetSize;  //0x8
} SBSectionHeader;

typedef struct SBHeader{
    char magic[4];                      //0x0
    u8 version;                         //0x4
    u8 pad_05; //unused?
    u8 flags;                           //0x6
    /* Reserved by the VM as a place to store various flags during runtime. Only the first bit
    (for the loaded flag) gets used, however. */
    u8 vmFlags;                         //0x7
    SBSectionHeader* codeOfs;            //0x8
    SBSectionHeader* idPoolOfs;          //0xC
    SBSectionHeader* intPoolOfs;         //0x10
    SBSectionHeader* fixedPoolOfs;       //0x14
    SBSectionHeader* stringPoolOfs;      //0x18
    SBSectionHeader* functionPoolOfs;    //0x1C
    SBSectionHeader* pluginImportsOfs;   //0x20
    SBSectionHeader* ocImportsOfs;       //0x24
    SBSectionHeader* functionImportsOfs; //0x28
    SBSectionHeader* staticVarsOfs;      //0x2C
    SBSectionHeader* localPoolOfs;       //0x30
    SBSectionHeader* sysAtrPoolOfs;      //0x34
    SBSectionHeader* usrAtrPoolOfs;      //0x38
    SBSectionHeader* debugSymbolsOfs;    //0x3C
} SBHeader;

//Section specific structs

//Function pool

typedef struct FunctionPoolEntry{
    u16 nameId;     //0x0
    u16 argCount;   //0x2: declared arguments
    u16 retCount;   //0x4: return values
    u16 pad_06;     //0x6
    u16 localPool;  //0x8: local pool id (0xFFFF = none)
    u32 pc;         //0xC: initial pc
    u8 pad_10[0x14 - 0x10];
} FunctionPoolEntry;

//Plugin imports

//Both are ids of names in the file. vmLink replaces them by the numbers of the plugin and of its function.
typedef struct PluginImportEntry{
    u16 plugin; //0x0
    u16 func;   //0x2
} PluginImportEntry;

//OC imports

typedef struct OCImportEntry{
    u16 oc; //0x0 id of the name, then number of the OC
} OCImportEntry;

//Function imports

//Name ids, then the numbers of the package and of its function.
typedef struct FunctionImportEntry{
    u16 package; //0x0
    u16 func;    //0x2
} FunctionImportEntry;

//Local pool

typedef struct LocalPoolEntry{
    u32 offset; //0x0 offset of the values from the entry
    u32 count;  //0x4
} LocalPoolEntry;

#ifdef __cplusplus
}
#endif
