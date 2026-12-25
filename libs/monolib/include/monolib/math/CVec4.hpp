#pragma once

namespace ml {
    struct CVec4{
        static CVec4 zero __attribute__((aligned(8)));
        static CVec4 unitX;
        static CVec4 unitY;
        static CVec4 unitZ;
        static CVec4 unit;

        CVec4() {}

        CVec4(float x, float y, float z, float w){
            this->x = x;
            this->y = y;
            this->z = z;
            this->w = w;
        }

        //In a nameless struct: a copy of the whole moves words.
        struct{
            float x;
            float y;
            float z;
            float w;
        };

    };
} //namespace ml
