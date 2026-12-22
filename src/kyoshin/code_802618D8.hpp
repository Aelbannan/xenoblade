#pragma once

// Declarations for the free functions defined in code_802618D8.cpp.

#include <types.h>

class CView;

void TextState_Init(CView* arg);
void TextState_Reset(const u8* messages);
void IdTable_SeekIndex(int index);
void TextState_DrawStaged();
void __dt__80261B1C();
void TextState_DrawTextOrtho(const wchar_t* text, f32 x, f32 y);
