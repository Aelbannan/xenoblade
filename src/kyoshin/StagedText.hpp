#pragma once

#include <types.h>

class CView;

// The subtitles of the cutscenes. name-guess: the names.
void initSubtitles(CView* view);
void setSubtitles(const u8* messages);
void seekSubtitle(int frame);
void drawSubtitle();
void releaseSubtitles();
void drawSubtitleText(const wchar_t* text, f32 x, f32 y);
