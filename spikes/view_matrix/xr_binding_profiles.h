#pragma once
#include <cstddef>
#include <cstdio>
#include <cstring>
#include "handedness.h"

// The one table of physical controls, shared by the game (d3d9.cpp suggests
// exactly these paths) and by test-xr-binding-profiles.cpp. Rows are written in
// right-handed Touch vocabulary. The hand mirror runs first, then the profile
// translation, so a layout cannot exist in one place and be forgotten in another.
//
// xrSuggestInteractionProfileBindings accepts or rejects a whole profile, so a
// single invalid path removes every control. Update the test with every row.
namespace xrbind {
struct Row {
    const char* action;
    const char* path;   // right-handed, Touch vocabulary
    bool mirrored;      // follows the weapon hand; false = physical in both layouts
};
constexpr Row kRows[]={
    // Sticks are independent of the weapon hand. SwapSticks is a separate setting.
    {"move",       "/user/hand/left/input/thumbstick",        false},
    {"turn",       "/user/hand/right/input/thumbstick",       false},
    {"fire",       "/user/hand/right/input/trigger/value",    true},
    {"altfire",    "/user/hand/left/input/trigger/value",     true},
    // Face buttons mirror as a COMPLETE set (a<->x, b<->y), pause included.
    // Moving health without pause puts both on left Y: one press healed and paused.
    {"ui_select",  "/user/hand/right/input/a/click",          true},
    {"ui_back",    "/user/hand/right/input/b/click",          true},
    {"triangle",   "/user/hand/left/input/y/click",           true},
    // Raw stick clicks: the L3+R3 recentre chord is symmetric; handedness.h
    // decides which one opens the weapon wheel.
    {"l3",         "/user/hand/left/input/thumbstick/click",  false},
    {"r3",         "/user/hand/right/input/thumbstick/click", false},
    {"jump",       "/user/hand/right/input/a/click",          true},
    {"health",     "/user/hand/right/input/b/click",          true},
    {"use",        "/user/hand/right/input/squeeze/value",    true},
    {"antigrav",   "/user/hand/right/input/thumbstick/click", true},
    {"impulse",    "/user/hand/left/input/trigger/value",     true},
    {"ageyoung",   "/user/hand/left/input/x/click",           true},
    {"flashlight", "/user/hand/left/input/y/click",           true},
    {"dash",       "/user/hand/left/input/thumbstick/click",  true},
    // Touch has menu/click on the LEFT controller only and the runtime reserves
    // right system/click, so MirrorPath leaves this row in place.
    {"menu",       "/user/hand/left/input/menu/click",        true},
};
constexpr int kRowCount=(int)(sizeof(kRows)/sizeof(kRows[0]));
inline const Row* Find(const char* action){
    for(const auto& row:kRows)if(action&&!std::strcmp(row.action,action))return &row;
    return nullptr;
}
inline const char* Path(const char* action){const Row* r=Find(action);return r?r->path:nullptr;}

using Mapper=const char* (*)(const char*,bool,char*,std::size_t);
constexpr char kTouch[]="/interaction_profiles/oculus/touch_controller";
constexpr char kIndex[]="/interaction_profiles/valve/index_controller";
constexpr char kSimple[]="/interaction_profiles/khr/simple_controller";

// Touch is the vocabulary the table is written in, so its translation is the identity.
inline const char* TouchPath(const char* p,bool,char*,std::size_t){return p;}

// Splits "/user/hand/<side>" from the component; nullptr = an unhanded path.
inline const char* Component(const char* p,const char*& hand){
    static const char* const hands[]={"/user/hand/left","/user/hand/right"};
    for(const char* h:hands){
        const auto n=std::strlen(h);
        if(!std::strncmp(p,h,n)&&p[n]=='/'){hand=h;return p+n;}
    }
    return nullptr;
}
inline const char* Join(const char* hand,const char* component,char* buf,std::size_t cap){
    const int n=std::snprintf(buf,cap,"%s%s",hand,component);
    return n>0&&(std::size_t)n<cap?buf:nullptr; // never suggest a truncated XR path
}

// Valve Index. sensorRole=true asks "is a hand on this" (squeeze/value);
// false asks "was it pressed" and moves the squeeze to the force sensor.
// Returns nullptr for a control this profile does not have, so it is SKIPPED
// rather than poisoning the whole suggestion.
inline const char* IndexPath(const char* p,bool sensorRole,char* buf,std::size_t cap){
    if(!p)return nullptr;
    const char* hand=nullptr;const char* comp=Component(p,hand);
    if(!comp)return p;
    // Index carries a and b on BOTH hands, so left x/y simply become left a/b.
    // Composed with the left-handed mirror this yields a plain hand swap.
    static const struct{const char* from;const char* to;} map[]={
        {"/input/x/click","/input/a/click"},{"/input/y/click","/input/b/click"},
        {"/input/x/touch","/input/a/touch"},{"/input/y/touch","/input/b/touch"},
        // No menu button here and system/click is reserved: a firm press on the
        // trackpad carries menu instead.
        {"/input/menu/click","/input/trackpad/force"}};
    for(const auto& m:map)if(!std::strcmp(comp,m.from))return Join(hand,m.to,buf,cap);
    if(!std::strcmp(comp,"/input/thumbrest/touch"))return nullptr; // no thumbrest on Index
    if(!sensorRole&&!std::strcmp(comp,"/input/squeeze/value"))
        return Join(hand,"/input/squeeze/force",buf,cap);
    return p; // spelled identically on both profiles
}

// Khronos simple controller: select and menu are its only two inputs. It gives
// hand poses, both triggers and the menu; it can never carry the full layout.
inline const char* SimplePath(const char* p,bool sensorRole,char* buf,std::size_t cap){
    if(!p)return nullptr;
    const char* hand=nullptr;const char* comp=Component(p,hand);
    if(!comp)return nullptr;
    if(!sensorRole&&!std::strcmp(comp,"/input/trigger/value"))
        return Join(hand,"/input/select/click",buf,cap);
    static const char* const same[]={"/input/menu/click","/input/aim/pose",
        "/input/grip/pose","/output/haptic"};
    for(const char* s:same)if(!std::strcmp(comp,s))return p;
    return nullptr;
}

// Final path for one row. mirrorBuffer and buffer must outlive the result.
inline const char* Resolve(Mapper map,bool leftHanded,const char* canonical,bool mirrored,
        bool sensorRole,char* mirrorBuffer,std::size_t mirrorCap,char* buffer,std::size_t cap){
    if(!map||!canonical)return nullptr;
    const char* p=mirrored?handedness::MirrorPath(leftHanded,canonical,mirrorBuffer,mirrorCap):canonical;
    return map(p,sensorRole,buffer,cap);
}
}
