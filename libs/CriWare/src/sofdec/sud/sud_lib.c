// CriWare SUD (Super Video Object Data) helper library.
//
// These routines support parsing of the .sud container header: they identify
// the stream flavour (divx field / CCS) from the format tag at offset 0x12/0x13
// and search the user data for its tag.

#include <types.h>
#include <string.h>
#include "libs/CriWare/src/sofdec/sud/sud.h"

// Init-once guard counter and the string-table pointer it initialises.
s32 sud_init_cnt;
const char* sud_dummy;
// name-guess
const char sSudVersion[] = "\nCRI SUD/WII Ver.0.05 Build:Oct 28 2009 11:38:06\n";
// name-guess: the texts of the library in the order of their use. The live functions use "<SUDPS_>", "D", "C" and "<";
// the others belong to functions that the game does not link.
const char sSudStrings[36] =
    "<SUDPS_>\0" "<%06X>\0" "02\0" "\n\0" "D\0" "C\0" "I\0" "P\0" "A\0" "<";

/**
 * One-time initialisation: points the module's string table pointer at the
 * default table. The guard counter makes repeated calls a no-op.
 */
void SUD_Init(void) {
    if (sud_init_cnt >= 1)
        return;
    sud_dummy = sSudVersion;
    sud_init_cnt += 1;
}

/**
 * Returns 1 when the buffer's format tag (offset 0x12) marks a "div field"
 * style stream, 0 otherwise (also 0 for null/empty buffers).
 */
s32 SUD_AnalyTypeDivField(const char* buf, s32 len) {
    if (!buf || len < 0)
        return 0;
    return strncmp(buf + 0x12, sSudStrings + 0x15, 1) == 0 ? 1 : 0;
}

/**
 * Returns 1 when the buffer's format tag (offset 0x13) marks a CCS stream,
 * 0 otherwise (also 0 for null/empty buffers).
 */
s32 SUD_AnalyTypeCcs(const char* buf, s32 len) {
    if (!buf || len < 0)
        return 0;
    return strncmp(buf + 0x13, sSudStrings + 0x17, 1) == 0 ? 1 : 0;
}

/**
 * Scans the first `len` bytes of `data` for an entry matching the SUD table
 * signature: the marker byte at table+0x1f followed by the 8-byte key at
 * table. On a hit, stores the match address in *outDat and the entry size
 * (35) in *outSize.
 */
void SUD_SearchSudDat(char* data, s32 len, char** outDat, s32* outSize) {
    const char* table;
    s32 i;
    char* p = data;

    *outDat = NULL;
    *outSize = 0;
    if (p == NULL || len <= 0)
        return;
    {
        table = sSudStrings;
        for (i = 0; i < len; ++p, ++i) {
            if (memcmp(p, table + 0x1f, 1) == 0 && memcmp(p, table, 8) == 0) {
                *outDat = p;
                *outSize = (p == NULL) ? 0 : 35;
            }
        }
    }
}
