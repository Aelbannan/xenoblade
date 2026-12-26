#pragma once

// Bit patterns that isErrFloat takes for memory nobody has written. name-guess: the first two are
// the values the debug SDK's heaps fill freed and allocated memory with.
#define FLOAT_FREED_HEX 0xD3D3D3D3
#define FLOAT_ALLOCATED_HEX 0xF3F3F3F3
#define FLOAT_NAN 0xFFFFFFFF
#define FLOAT_TO_HEX(f) (*(u32*)&f)


namespace ml{
    namespace math{
        bool isErrFloat(float f);
    } //namespace math
} //namespace ml
