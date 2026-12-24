#pragma once

// name-guess: main() clears it before the work threads start, and no code that is left in the
// game reads it. It belongs to CScnEnvLgtWork.cpp, the last object in that file's .sdata.
extern bool gScnEnvLgtWorkFlag;
