#pragma once

#include <revolution/GX.h>

namespace ml {
    struct CCol3{
        CCol3(){}
        CCol3(float r, float g, float b){
            set(r, g, b);
        }

        void set(float r, float g, float b){
            this->r = r;
            this->g = g;
            this->b = b;
        }

        //Unofficial: from three packed floats (scnLgtRefreshEntryFade reads its table this way).
        void set(const float* p){
            set(p[0], p[1], p[2]);
        }

        CCol3 operator*(float s) const {
            return CCol3(r * s, g * s, b * s);
        }

        CCol3 operator+(const CCol3& rhs) const {
            return CCol3(r + rhs.r, g + rhs.g, b + rhs.b);
        }

        //Unofficial
        static CCol3 lerp(const CCol3& from, const CCol3& to, float t){
            return to * t + from * (1.0f - t);
        }

        void operator*=(float s) {
            r *= s;
            g *= s;
            b *= s;
        }

        void operator+=(const CCol3& o) {
            r += o.r;
            g += o.g;
            b += o.b;
        }

        void clamp(float min, float max){
            if(r > max) r = max;
            else if(r < min) r = min;
            if(g > max) g = max;
            else if(g < min) g = min;
            if(b > max) b = max;
            else if(b < min) b = min;
        }

        operator GXColor() const {
            GXColor color;
            color.r = (u8)(255.0f * r);
            color.g = (u8)(255.0f * g);
            color.b = (u8)(255.0f * b);
            color.a = 255;
            return color;
        }

        /* Nesting the variables in a nameless makes mwcc use lwz/stw for struct copies,
        which is more efficient than lfs/stfd. */
        struct{
            float r;
            float g;
            float b;
        };

        static CCol3 white;
        static CCol3 gray;
        static CCol3 black;
        static CCol3 red;
        static CCol3 green;
        static CCol3 blue;
        static CCol3 yellow;
        static CCol3 cyan;
        static CCol3 magenta;
        static CCol3 salmon;
        static CCol3 orange;
    };
} //namespace ml
