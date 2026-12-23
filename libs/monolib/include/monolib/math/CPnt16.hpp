#pragma once

#include <types.h>

namespace ml {
    struct CPnt16{
        CPnt16(){}

        CPnt16(int x, int y){
            set(x,y);
        }

        CPnt16(const CPnt16& p){
            set(p.x, p.y);
        }

        void set(s16 x, s16 y){
            this->x = x;
            this->y = y;
        }

        CPnt16 operator-() const {
            return CPnt16(-x, -y);
        }

        CPnt16 operator+(const CPnt16& rhs) const {
            s16 sumX = x + rhs.x;
            s16 sumY = y + rhs.y;
            return CPnt16(sumX, sumY);
        }

        CPnt16 operator-(const CPnt16& rhs) const {
            s16 diffX = x - rhs.x;
            s16 diffY = y - rhs.y;
            return CPnt16(diffX, diffY);
        }

        CPnt16& operator+=(const CPnt16& rhs) {
            x += rhs.x;
            y += rhs.y;
            return *this;
        }

        /* Nesting the variables in a nameless makes mwcc use lwz/stw for struct copies,
        which is more efficient than lhz/sth. */
        struct{
            s16 x;
            s16 y;
        };
    };
} //namespace ml
