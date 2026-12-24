#pragma once

#include <types.h>

// Sound playback of the home button menu (HBMAxSound.cpp).
namespace homebutton {

void PlaySeq(int seqId);
void InitAxSound(const void* pArchive, void* pWork, u32 workSize);
void ShutdownAxSound();
void AxSoundMain();
void StopAllSeq();
void SetVolumeAllSeq(float volume);
void SetSoundMode(u32 mode);

} // namespace homebutton
