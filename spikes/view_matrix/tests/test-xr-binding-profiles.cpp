// Every game action on every suggested OpenXR profile, in both hand layouts.
// The tables below are the component lists of the Khronos registry (xr.xml),
// typed in on purpose: a path the profile does not have rejects ALL its controls.
#include "../xr_binding_profiles.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <map>
#include <set>
#include <string>
#include <vector>

#define CHECK(c) do{if(!(c)){std::printf("FAIL %s:%d %s\n",__FILE__,__LINE__,#c);std::exit(1);}}while(0)

struct Spec {const char* id;xrbind::Mapper map;std::set<std::string> left,right;};
static std::set<std::string> Both(std::initializer_list<const char*> extra,std::initializer_list<const char*> shared){
    std::set<std::string> s;for(auto p:extra)s.insert(p);for(auto p:shared)s.insert(p);return s;
}
static const std::initializer_list<const char*> kTouchShared={"/input/squeeze/value","/input/trigger/value",
    "/input/trigger/touch","/input/thumbstick","/input/thumbstick/click","/input/thumbstick/touch",
    "/input/thumbrest/touch","/input/grip/pose","/input/aim/pose","/output/haptic"};
static const std::initializer_list<const char*> kIndexShared={"/input/a/click","/input/a/touch","/input/b/click",
    "/input/b/touch","/input/squeeze/value","/input/squeeze/force","/input/trigger/click","/input/trigger/value",
    "/input/trigger/touch","/input/thumbstick","/input/thumbstick/click","/input/thumbstick/touch",
    "/input/trackpad","/input/trackpad/force","/input/trackpad/touch","/input/grip/pose","/input/aim/pose","/output/haptic"};
static const std::initializer_list<const char*> kSimpleShared={"/input/select/click","/input/menu/click",
    "/input/grip/pose","/input/aim/pose","/output/haptic"};

static bool Valid(const Spec& s,const std::string& p){
    const std::string l="/user/hand/left",r="/user/hand/right";
    if(!p.compare(0,l.size()+1,l+"/"))return s.left.count(p.substr(l.size()))!=0;
    if(!p.compare(0,r.size()+1,r+"/"))return s.right.count(p.substr(r.size()))!=0;
    return false;
}
static std::string Resolve(const Spec& s,bool left,const char* path,bool mirrored,bool sensor=false){
    char a[64],b[64];
    const char* p=xrbind::Resolve(s.map,left,path,mirrored,sensor,a,sizeof(a),b,sizeof(b));
    return p?p:"";
}
static std::map<std::string,std::string> Layout(const Spec& s,bool left){
    std::map<std::string,std::string> m;
    for(const auto& row:xrbind::kRows){
        CHECK(!m.count(row.action)); // one row, one control
        m[row.action]=Resolve(s,left,row.path,row.mirrored);
    }
    return m;
}
static bool OnHand(const std::string& p,bool left){return p.find(left?"/left/":"/right/")!=std::string::npos;}

int main(){
    const Spec specs[]={
        {xrbind::kTouch,xrbind::TouchPath,
            Both({"/input/x/click","/input/x/touch","/input/y/click","/input/y/touch","/input/menu/click"},kTouchShared),
            Both({"/input/a/click","/input/a/touch","/input/b/click","/input/b/touch"},kTouchShared)},
        {xrbind::kIndex,xrbind::IndexPath,Both({},kIndexShared),Both({},kIndexShared)},
        {xrbind::kSimple,xrbind::SimplePath,Both({},kSimpleShared),Both({},kSimpleShared)}};

    // Right-handed Touch is the shipped layout. Spelled out so that a change to
    // the shared table cannot alter the default without failing here.
    const std::map<std::string,std::string> shipped={
        {"move","/user/hand/left/input/thumbstick"},{"turn","/user/hand/right/input/thumbstick"},
        {"fire","/user/hand/right/input/trigger/value"},{"altfire","/user/hand/left/input/trigger/value"},
        {"ui_select","/user/hand/right/input/a/click"},{"ui_back","/user/hand/right/input/b/click"},
        {"triangle","/user/hand/left/input/y/click"},{"l3","/user/hand/left/input/thumbstick/click"},
        {"r3","/user/hand/right/input/thumbstick/click"},{"jump","/user/hand/right/input/a/click"},
        {"health","/user/hand/right/input/b/click"},{"use","/user/hand/right/input/squeeze/value"},
        {"antigrav","/user/hand/right/input/thumbstick/click"},{"impulse","/user/hand/left/input/trigger/value"},
        {"ageyoung","/user/hand/left/input/x/click"},{"flashlight","/user/hand/left/input/y/click"},
        {"dash","/user/hand/left/input/thumbstick/click"},{"menu","/user/hand/left/input/menu/click"}};
    CHECK(Layout(specs[0],false)==shipped);
    const std::map<std::string,std::string> shippedIndex={
        {"move","/user/hand/left/input/thumbstick"},{"turn","/user/hand/right/input/thumbstick"},
        {"fire","/user/hand/right/input/trigger/value"},{"altfire","/user/hand/left/input/trigger/value"},
        {"ui_select","/user/hand/right/input/a/click"},{"ui_back","/user/hand/right/input/b/click"},
        {"triangle","/user/hand/left/input/b/click"},{"l3","/user/hand/left/input/thumbstick/click"},
        {"r3","/user/hand/right/input/thumbstick/click"},{"jump","/user/hand/right/input/a/click"},
        {"health","/user/hand/right/input/b/click"},{"use","/user/hand/right/input/squeeze/force"},
        {"antigrav","/user/hand/right/input/thumbstick/click"},{"impulse","/user/hand/left/input/trigger/value"},
        {"ageyoung","/user/hand/left/input/a/click"},{"flashlight","/user/hand/left/input/b/click"},
        {"dash","/user/hand/left/input/thumbstick/click"},{"menu","/user/hand/left/input/trackpad/force"}};
    CHECK(Layout(specs[1],false)==shippedIndex);

    // Actions a player needs at the same moment. These must never share a control.
    // Deliberate pairs elsewhere: jump/ui_select, health/ui_back (gameplay or menu),
    // impulse/altfire (TMD owned or not), antigrav/r3 and dash/l3 (same press),
    // flashlight/triangle (the flashlight row emits nothing).
    const std::vector<std::string> gameplay={"fire","impulse","jump","health","use","antigrav","ageyoung","dash","triangle","menu"};
    for(const auto& s:specs)for(bool left:{false,true}){
        const auto now=Layout(s,left);
        for(const auto& row:now)if(!row.second.empty())CHECK(Valid(s,row.second));
        if(s.map==xrbind::SimplePath)continue;
        std::set<std::string> used;
        for(const auto& a:gameplay){CHECK(!now.at(a).empty());CHECK(used.insert(now.at(a)).second);}
        for(const char* a:{"move","turn","altfire","ui_select","ui_back","l3","r3"})CHECK(!now.at(a).empty());
        CHECK(now.at("ui_select")!=now.at("ui_back"));
        // Weapon hand and off hand, whichever controller that is.
        for(const char* a:{"fire","use","jump","health","antigrav","ui_select","ui_back"})CHECK(OnHand(now.at(a),left));
        for(const char* a:{"impulse","altfire","ageyoung","dash","triangle"})CHECK(OnHand(now.at(a),!left));
        // Locomotion, the recentre chord and the system menu button stay put.
        for(const char* a:{"move","l3","menu"})CHECK(OnHand(now.at(a),true));
        for(const char* a:{"turn","r3"})CHECK(OnHand(now.at(a),false));
        // The same actions share a control in both layouts: the mirror neither
        // creates a collision nor splits a deliberate pair.
        const auto other=Layout(s,!left);
        for(const auto& a:now)for(const auto& b:now){
            const bool raw=a.first=="l3"||a.first=="r3"||b.first=="l3"||b.first=="r3";
            if(!raw)CHECK((a.second==b.second)==(other.at(a.first)==other.at(b.first)));
        }
    }
    // Regression: health moved to left Y while pause stayed there (issue 13).
    const auto left=Layout(specs[0],true);
    CHECK(left.at("health")=="/user/hand/left/input/y/click");
    CHECK(left.at("triangle")=="/user/hand/right/input/b/click");
    CHECK(left.at("impulse")=="/user/hand/right/input/trigger/value");
    CHECK(left.at("ageyoung")=="/user/hand/right/input/a/click");

    // The simple controller has a trigger and a menu button per hand, nothing else.
    for(bool l:{false,true}){
        const auto now=Layout(specs[2],l);
        CHECK(now.at("fire")==(l?"/user/hand/left/input/select/click":"/user/hand/right/input/select/click"));
        CHECK(now.at("impulse")==(l?"/user/hand/right/input/select/click":"/user/hand/left/input/select/click"));
        CHECK(now.at("menu")=="/user/hand/left/input/menu/click");
        for(const char* a:{"move","turn","jump","health","use","ageyoung","triangle"})CHECK(now.at(a).empty());
    }

    // Physical sources that are suggested for both controllers in either layout.
    const char* sources[]={"thumbrest/touch","trigger/touch","thumbstick/touch","squeeze/value","aim/pose","grip/pose"};
    for(const auto& s:specs)for(const char* hand:{"left","right"})for(const char* c:sources)for(bool sensor:{false,true}){
        const auto p=Resolve(s,true,(std::string("/user/hand/")+hand+"/input/"+c).c_str(),false,sensor);
        if(!p.empty())CHECK(Valid(s,p)&&OnHand(p,!std::strcmp(hand,"left")));
    }
    for(const auto& s:specs)for(const char* p:{"/user/hand/left/output/haptic","/user/hand/right/output/haptic",
        "/user/hand/left/input/aim/pose","/user/hand/right/input/grip/pose"})CHECK(Resolve(s,true,p,false)==p);
    CHECK(Resolve(specs[1],false,"/user/hand/left/input/squeeze/value",false,true)=="/user/hand/left/input/squeeze/value");
    CHECK(Resolve(specs[1],false,"/user/hand/left/input/x/touch",false,true)=="/user/hand/left/input/a/touch");
    // A buffer that is too small drops the control instead of suggesting a cut path.
    char a[64],b[8];
    CHECK(!xrbind::Resolve(xrbind::IndexPath,false,"/user/hand/left/input/x/click",true,false,a,sizeof(a),b,sizeof(b)));
    CHECK(!xrbind::Find("missing")&&!xrbind::Path(nullptr));
    std::puts("PASS: every action valid, reachable and unique on Touch and Index in both hand layouts; right-handed tables unchanged; simple controller limits explicit");
}
