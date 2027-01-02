#pragma once
#include "txvr_panel_prompt.h"
#include "txvr_controls_ini.h"
#include "txvr_local_profile.h"
#include "txvr_list_choice.h"

namespace profilepanel {
// Single immutable snapshot per paint. Do not read the input owner's
// optional layout or consent slot while drawing the duplicated eye.
constexpr int Rows=7, Columns=42, Yes=4, No=5;
struct Card {
    unsigned bits{};
    static constexpr unsigned Controls=8, Left=16, Swap=32, Restart=64, Error=128;
    int selected()const { return int((bits>>8)&3); }
    bool controls()const { return (bits&Controls)!=0; }
    const char* title()const {return controls()?"TRILEX / CONTROLS / STEROWANIE":"TRILEX / EYE TRACKING / WZROK";}
    const char* footer()const {return u8"LASER / STICK + SELECT / DR\u0104\u017bEK + WYB\u00d3R";}
    const char* row(int i)const {
        switch(i){
        case 0:return controls()?"USE CONTROLS SAVED ON THIS PC":"USE SAVED EYE CALIBRATION";
        case 1:return controls()?u8"U\u017bY\u0106 STEROWANIA Z TEGO KOMPUTERA":u8"U\u017bY\u0106 ZAPISANEJ KALIBRACJI WZROKU";
        case 2:return !controls()?txeye::panel::label(txeye::Device(bits&7)):
            bits&Left?u8"LEFT HAND / LEWA R\u0118KA":u8"RIGHT HAND / PRAWA R\u0118KA";
        case 3:return !controls()?"":bits&Swap?u8"STICKS SWAPPED / ZAMIENIONE DR\u0104\u017bKI":
            u8"STANDARD STICKS / STANDARDOWE DR\u0104\u017bKI";
        case Yes:return selected()==1?"> YES / TAK":"  YES / TAK";
        case No:return selected()==2?"> NO / NIE":"  NO / NIE";
        default:return bits&Error?u8"SAVE FAILED / B\u0141\u0104D ZAPISU":
            bits&Restart?u8"HAND AFTER RESTART / R\u0118KA PO RESTARCIE":"";
        }
    }
};

struct Offer {
    txvr::controls::LocalProfile shared;
    std::optional<txvr::controls::Layout> layout;
    txeye::Device gaze=txeye::Device::Unknown;
    txvr::ListChoice input;
    std::atomic<unsigned> paint{}, drawn{};
    bool deferred{}, draining{}, error{};
    unsigned long long since{};
    void init(){
        if(shared.init(L"Singularity"))layout=shared.pending();
        gaze=txeye::panel::pending();
    }
    bool pending()const {return !deferred&&(gaze!=txeye::Device::Unknown || layout.has_value());}
    void publish(bool left){
        unsigned value=unsigned(gaze);
        if(!value && layout)value=Card::Controls|(layout->left?Card::Left:0)|
            (layout->swap?Card::Swap:0)|(layout->left!=left?Card::Restart:0);
        if(value)paint.store(value|(error?Card::Error:0)|(unsigned(input.highlight())<<8));
    }
    void hide(){
        input={};paint.store(0);drawn.store(0);since=0;draining=false;error=false;
    }
    bool visible()const {
        const unsigned id=paint.load()&15;
        return id && (drawn.load()&15)==id;
    }
    template<class Apply>
    bool answer(bool yes,const wchar_t* ini,Apply apply){
        if(gaze!=txeye::Device::Unknown){
            txeye::panel::answer(gaze,yes);
            txeye::panel::flush();
            gaze=txeye::Device::Unknown;
        }else if(layout){
            if(yes){
                if(!txvr::controls::saveLayout(ini,L"Input",*layout)){
                    error=true;input={};return false;
                }
                apply(layout->left,layout->swap);

            }
            shared.remember(yes);
            layout.reset();
        }
        draining=true;
        return true;
    }
};
}
