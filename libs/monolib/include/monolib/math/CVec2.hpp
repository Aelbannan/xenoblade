#pragma once

//Exists in XCX. Here the vertices of drawTexturedQuad and the size for blitEffectViewRect use it.
namespace ml {
    struct CVec2 {

        CVec2(){}

        CVec2(float x, float y){
            set(x, y);
        }

        CVec2(const CVec2& vec){
            set(vec.x, vec.y);
        }

        void set(float x, float y){
            this->x = x;
            this->y = y;
        }

        void set(const CVec2& vec){
            x = vec.x;
            y = vec.y;
        }

        bool operator==(const CVec2& vec) const {
            return x == vec.x && y == vec.y;
        }

        bool operator!=(const CVec2& vec) const {
            return x != vec.x || y != vec.y;
        }
        
        //In a nameless struct: a copy of the whole moves words.
        struct{
            float x;
            float y;
        };

    };

} //namespace ml
