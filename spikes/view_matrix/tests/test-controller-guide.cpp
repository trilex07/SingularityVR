#include "../controller_guide.h"
#include "../prompt_tokens.h"
#include "../vr_legacy_prompts.h"
#include <cassert>
#include <cstring>

static int width(const char* line){
    int n=0;
    for(const unsigned char* p=(const unsigned char*)line;*p;++p)
        if((*p&192)!=128)++n;
    return n;
}
int main(){
    using namespace svrguide;
    using F=Family;
    Pair pairs[]={{F::Sense,F::Sense},{F::Touch,F::Touch},{F::Index,F::Index},
                  {F::Generic,F::Generic},{F::Index,F::Touch}};
    int count=0,maxWidth=0;
    for(const auto pads:pairs)for(unsigned mask=0;mask<128;++mask){
        const bool pl=mask&1,left=mask&2,swap=mask&4,physical=mask&8,motion=mask&16,gaze=mask&32;
        Layout cfg{pads,left,swap,physical,motion,gaze,(mask&64)?15u:0u};
        if(!pl&&pads.left==F::Sense){
            assert(!strcmp(cfg.off(false).trigger,left?"R2":"L2"));
            assert(!strcmp(cfg.off(false).first,left?"CROSS":"SQUARE"));
            assert(!strcmp(cfg.off(false).grip,left?"R1":"L1"));
        }
        if(!pl&&pads.left==F::Index&&pads.right==F::Index)assert(!strcmp(cfg.off(false).first,left?"R A":"L A"));
        char footer[96]{};
        cfg.footer(footer,pl);
        assert(width(footer)<=42 && strstr(footer,cfg.weapon(pl).trigger));
        assert(strstr(footer,cfg.weapon(pl).second)&&strstr(footer,cfg.move(pl)));
        for(int i=0;i<vrtutorial::kStepCount;++i){
            Page page(cfg,pl,i);
            assert(page.title[0]&&page.line[0][0]);
            for(const auto& line:page.line){
                if(width(line)>maxWidth)maxWidth=width(line);
                assert(width(line)<=42&&strlen(line)<95);
            }
            if(i==0){
                assert(strstr(page.line[0],cfg.move(pl)));
                assert(strstr(page.line[1],physical&&!swap?cfg.turn(pl):cfg.weapon(pl).first));
            }
            if(i==1)assert(strstr(page.line[1],physical&&!swap?cfg.weapon(pl).first:cfg.weapon(pl).second));
            if(i==2){
                assert(strstr(page.line[0],cfg.weapon(pl).click));
                assert(strstr(page.line[2],cfg.off(pl).click));
                if(!pl&&motion&&gaze)assert(strstr(page.line[1],"LOOK"));
            }
            if(i==5)assert(strstr(page.line[0],cfg.off(pl).second)&&strstr(page.line[2],cfg.weapon(pl).second));
            if(i==3||i==4||i==6||i==7){
                if(physical&&!swap&&cfg.manuals)assert(strstr(page.line[0],cfg.weapon(pl).second));
                else {assert(strstr(page.line[2],"ReloadControlLayout"));if(i==4)assert(strstr(page.line[3],"CenturionCylinderGestures"));}
            }
            ++count;
        }
    }
    const Pair index{F::Index,F::Index},touch{F::Touch,F::Touch};
    Layout custom{touch,false,false,false,false,false,0,15};
    Page move(custom,false,0),use(custom,false,1);
    assert(strstr(move.line[1],"CUSTOM")&&strstr(move.line[2],"CUSTOM"));
    assert(strstr(use.line[0],"CUSTOM")&&strstr(use.line[1],"CUSTOM"));
    using namespace vrprompts;
    assert(Path("/user/hand/left/input/a/click",index)==Square);
    assert(Path("/user/hand/left/input/a/click",touch)==Unbound);
    assert(Path("/user/hand/left/input/b/click",index)==Triangle);
    Control c[Count]{};c[Health]=Square;c[Reload]=Triangle;c[Fire]=L2;
    char out[96]{};
    auto r=Rewrite("[health] [reload] [fire]",out,sizeof out,c,false,nullptr,nullptr,&index);
    assert(r.changed&&!strcmp(out,"L A L B LT"));
    r=Rewrite("[reload]",out,sizeof out,c,false,"Subtitles","Reload",&index);
    assert(!r.changed&&!strcmp(out,"[reload]"));
    r=Rewrite("[reload]",out,2,c,false,nullptr,nullptr,&index);
    assert(r.overflow&&!r.changed&&!out[0]);
    auto t=prompttokens::Rewrite("[health] [reload]",out,sizeof out,true,false,false,&touch);
    assert(t.changed&&!strcmp(out,"X Y"));
    t=prompttokens::Rewrite("[health] [reload]",out,sizeof out,true,true,false,&index);
    assert(t.changed&&!strcmp(out,"R A R B"));
    assert(count==5120);
    printf("PASS %d guide pages, max width %d, both native prompt paths\n",count,maxWidth);
}
