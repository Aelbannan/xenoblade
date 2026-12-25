#pragma once

// Declarations for the free functions defined in code_802618D8.cpp.

#include <types.h>

class CView;

void initTextState(CView* arg);
void resetTextState(const u8* messages);
void seekTextIndex(int index);
void drawStagedText();
void __dt__80261B1C();
void drawTextOrtho(const wchar_t* text, f32 x, f32 y);
