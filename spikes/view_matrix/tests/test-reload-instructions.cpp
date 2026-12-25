#include "../vr_tutorial.h"
#include "../prompt_tokens.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <initializer_list>
int main(){
    const unsigned meshes[]{5799,11387,8297,11389};
    const char* names[]{"CENTURION","VALKYRIE","VOLK S4","KASIMOV SNV-E99"};
    for(auto language:{vrtutorial::Language::Polish,vrtutorial::Language::English}){
        for(unsigned i=0;i<4;++i){
            const int page=vrtutorial::ReloadStep(meshes[i]);
            assert(page>=0&&page<vrtutorial::kStepCount);
            const auto& s=vrtutorial::GetStep(language,page);
            assert(!std::strcmp(s.title,names[i]));
            assert(std::strstr(s.line[0]," O," )||std::strstr(s.line[0]," O TO"));
            for(const char* line:s.line)assert(line&&*line&&std::strlen(line)<96);
            const auto left=vrtutorial::GetStep(language,page,true);
            // Circle mirrors to Triangle; pause mirrors the other way (page 5).
            assert(std::strstr(left.line[0],language==vrtutorial::Language::Polish?"TROJKAT":"TRIANGLE"));
            const char* shoulder=page==4?left.line[2]:left.line[1];
            assert(std::strstr(shoulder,language==vrtutorial::Language::Polish?"PRAWEGO BARKU":"RIGHT SHOULDER"));
        }
    }
    const auto wheel=vrtutorial::GetStep(vrtutorial::Language::English,2,true);
    assert(std::strstr(wheel.line[0],"L3")&&std::strstr(wheel.line[2],"R3 CANCELS"));
    for(auto language:{vrtutorial::Language::Polish,vrtutorial::Language::English}){
        const auto pause=vrtutorial::GetStep(language,5,true);
        assert(std::strstr(pause.line[0]," O")&&std::strstr(pause.line[1],"L2"));
        assert(std::strstr(vrtutorial::GetStep(language,1,true).line[1],
            language==vrtutorial::Language::Polish?"KWADRAT":"SQUARE"));
        for(int page=0;page<vrtutorial::kStepCount;++page)
            for(const char* line:vrtutorial::GetStep(language,page,true).line)assert(line&&std::strlen(line)<96);
    }
    assert(vrtutorial::ReloadStep(0)==-1&&vrtutorial::ReloadStep(3314)==-1);
    char out[256];
    auto r=prompttokens::Rewrite("[use] [jump] [reload] [health]",out,sizeof(out),true,true,false);
    assert(r.changed&&!r.overflow&&!std::strcmp(out,"RIGHT GRIP RIGHT STICK UP (O) (X)"));
    r=prompttokens::Rewrite("[use] [reload]",out,sizeof(out),false,false,false);
    assert(r.changed&&!std::strcmp(out,"LEFT GRIP LEFT GRIP"));
    r=prompttokens::Rewrite("[use] [jump] [reload] [health]",out,sizeof(out),true,false,false);
    assert(r.changed&&!std::strcmp(out,"LEFT GRIP RIGHT STICK UP TRIANGLE SQUARE"));
    r=prompttokens::Rewrite("[reload] [health]",out,sizeof(out),true,false,true);
    assert(r.changed&&!std::strcmp(out,"TROJKAT KWADRAT"));
    r=prompttokens::Rewrite("Pad 3 [unknown]",out,sizeof(out),true,true,false);
    assert(!r.changed&&!std::strcmp(out,"Pad 3 [unknown]"));
    r=prompttokens::Rewrite("[reload]",out,2,true,true,false);
    assert(r.overflow&&!r.changed&&out[0]==0);
    std::puts("PASS four weapon recipes PL/EN, unknown refusal, English tokens and overflow; NOT native prompt proof");
}
