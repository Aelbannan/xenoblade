#ifndef RVL_SDK_CX_CX_UNCOMPRESSION_H
#define RVL_SDK_CX_CX_UNCOMPRESSION_H

#ifdef __cplusplus
extern "C" {
#endif

#include <types.h>

u32 CXGetUncompressedSize(const u8* src);
void CXUncompressHuffman(const u8* src, u8* dst);

#ifdef __cplusplus
}
#endif
#endif
