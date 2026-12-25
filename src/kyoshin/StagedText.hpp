#pragma once

#include <types.h>

class CView;

void initTextState(CView* view);
void resetTextState(const u8* messages);
void seekTextIndex(int index);
void drawStagedText();
void releaseTextState();
void drawTextOrtho(const wchar_t* text, f32 x, f32 y);
