#include "../resolution_panel.h"
#include "../settings_panel.h"
#include <cassert>
#include <string>

int main(){
    using namespace resolutionpanel;
    Selection state;
    state.load(.77f);
    assert(state.percent==77 && state.save([](const char*){assert(false);return false;}));
    assert(state.step(1) && state.percent==80);
    assert(!state.save([](const char*){return false;}) && state.dirty);
    assert(state.save([](const char* text){return std::string(text)=="0.80";}));
    assert(!state.dirty);
    for(int width:{1280,1920,3840,5264,10240})for(bool stereo:{false,true}){
        const auto l=settingspanel::Make(width,width/2,stereo,10,40,40);
        const int left=l.half/2-l.width/2;
        const auto t=Track(left,l.px);
        assert(t.right<=left+l.width && !Hit(t.left-1,left,l.px) && !Hit(t.right,left,l.px));
        for(int i=0;i<31;++i){
            const int x=(t.edge(i)+t.edge(i+1))/2;
            const int p=Hit(x,left,l.px);
            assert(p==50+5*i);
            assert(settingspanel::RowAt(l,width/2,(x+.5f)/l.half,(l.y+2*l.line+4.f*l.px)/(width/2))==0);
            assert(state.choose(p));
            assert(state.save([&](const char* text){
                uint32_t w{},h{};
                nis_upscale::ComputeRenderSBS(5120,2560,std::stof(text),&w,&h);
                return w==5120u*p/100 && h==2560u*p/100;
            }));
        }
        assert(!state.step(1) && state.percent==200);
    }
    assert(Ceiling(2560,2560,5120,5120,10240,8192)==200);
    assert(Ceiling(2560,2560,3840,5000,16384,16384)==150);
    assert(Ceiling(2560,2560,5120,5120,6400,8192)==125);
    state.load(1.f);state.limit.store(125);
    assert(state.choose(200) && state.percent==125 && !state.step(1));
    assert(state.choose(50) && !state.step(-1));
    uint32_t w{},h{};
    nis_upscale::ComputeRenderSBS(10240,5120,2.f,&w,&h);
    assert(w==16384 && h==8192);
    puts("Resolution panel: 310 mono/stereo hits, 31 saves, manual scale, limits, retries PASS");
}
