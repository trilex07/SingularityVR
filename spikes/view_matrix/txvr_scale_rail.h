#pragma once
#include <cstdint>

namespace txvr::display {
// Equal-width targets including both endpoints. Right edge is exclusive.
struct ScaleRail {
    int left, right;
    static constexpr int count=31;
    static constexpr int percent(int index){return 50+5*index;}
    constexpr int edge(int i)const{
        return int(left+(int64_t(right)-left)*i/count);
    }
    constexpr int index(int x)const{
        if(int64_t(right)-left<count || x<left || x>=right)return -1;
        return int(((int64_t(x)-left+1)*count-1)/(int64_t(right)-left));
    }
};
}
