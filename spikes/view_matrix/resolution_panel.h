#pragma once
#include "txvr_scale_rail.h"
#include "nis_upscale.h"
#include <atomic>
#include <cstdio>

namespace resolutionpanel {
using txvr::display::ScaleRail;
inline ScaleRail Track(int left,int px) {
    return {left+20*6*px,left+37*6*px};
}
inline int Hit(int x,int left,int px) {
    const int i=Track(left,px).index(x);
    return i<0?0:ScaleRail::percent(i);
}
inline int Ceiling(unsigned eyeW,unsigned eyeH,unsigned maxW,unsigned maxH,
                   unsigned atlasW,unsigned atlasH) {
    if(!eyeW||!eyeH||eyeW>8192||eyeH>16384)return 100;
    for(int p=200;p>100;p-=5){
        uint32_t w{},h{};
        nis_upscale::ComputeRenderSBS(eyeW*2,eyeH,p*.01f,&w,&h);
        if(eyeW*2*p>1638400u||eyeH*p>1638400u)continue;
        if((!atlasW||w<=atlasW)&&(!atlasH||h<=atlasH)&&
           (!maxW||w/2<=maxW)&&(!maxH||h<=maxH))return p;
    }
    return 100;
}
struct Selection {
    std::atomic<int> percent{100},limit{200};
    bool dirty=false;
    void load(float s){
        percent.store(int(nis_upscale::ClampRenderScale(s)*100.f+.5f));
        dirty=false;
    }
    bool choose(int p){
        if(p<50||p>200)return false;
        const int cap=limit.load();
        if(p>cap)p=cap;
        if(p==percent.load())return false;
        percent.store(p);dirty=true;return true;
    }
    bool step(int dir){
        const int p=percent.load();
        return choose(dir>0?(p/5+1)*5:((p-1)/5)*5);
    }
    template<class Write> bool save(Write write){
        if(!dirty)return true;
        const int p=percent.load();
        char value[12]{};
        std::snprintf(value,sizeof(value),"%d.%02d",p/100,p%100);
        if(!write(value))return false;
        dirty=false;return true;
    }
};
}
