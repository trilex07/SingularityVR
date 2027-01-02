#pragma once
#include "txvr_pad_ascii.h"
#include "txvr_pad_faces.h"
#include "vr_tutorial.h"
#include <cstdio>

namespace svrguide {
using namespace txvr::hints;
// All state is captured by value. Rendering and localization never query XR.
inline ShortNames names(Family family,bool right,bool pl){
    if(family==Family::Generic)
        return {pl?"DOLNY":"LOWER",pl?"G\303\223RNY":"UPPER",
            right?(pl?"P SPUST":"R TRIGGER"):(pl?"L SPUST":"L TRIGGER"),
            right?(pl?"P CHWYT":"R GRIP"):(pl?"L CHWYT":"L GRIP"),
            right?(pl?"KLIK P":"R CLICK"):(pl?"KLIK L":"L CLICK")};
    auto n=shortNames(family,right,pl);
    if(family!=Family::Sense)n.grip=right?(pl?"P CHWYT":"R GRIP"):(pl?"L CHWYT":"L GRIP");
    return n;
}
struct Layout {
    Pair pads;
    bool left,swap,reload,motion,gaze;
    unsigned manuals;
    enum Override : unsigned {Jump=1,Health=2,Use=4,Crouch=8};
    unsigned overrides=0;
    bool physical()const{return reload&&!swap;}
    ShortNames weapon(bool pl)const{return names(pads.side(!left),!left,pl);}
    ShortNames off(bool pl)const{return names(pads.side(left),left,pl);}
    const char* move(bool pl)const{return swap?(pl?"PRAWA":"RIGHT"):(pl?"LEWA":"LEFT");}
    const char* turn(bool pl)const{return swap?(pl?"LEWA":"LEFT"):(pl?"PRAWA":"RIGHT");}
    void footer(char (&out)[96],bool pl)const{
        auto w=weapon(pl);
        std::snprintf(out,sizeof out,pl?"%s GA\305\201KA  LASER %s  %s WSTECZ":"%s STICK  LASER %s  %s BACK",move(pl),w.trigger,w.second);
    }
};
// Own all four lines; pointers into a temporary Step would dangle on return.
struct Page {
    char title[72]{},line[4][96]{};
    Page(Layout cfg,bool pl,int index){
        const auto tr=[&](const char* en,const char* pol){return pl?pol:en;};
        const auto old=vrtutorial::GetStep(pl?vrtutorial::Language::Polish:vrtutorial::Language::English,index,cfg.left);
        const auto w=cfg.weapon(pl),o=cfg.off(pl);
        const unsigned bit=index==3?1:index==4?2:index==6?4:index==7?8:0;
        const bool disabled=bit&&(!cfg.physical()||!(cfg.manuals&bit));
        std::snprintf(title,sizeof title,"%s",old.title);
        for(unsigned i=0;i<4;++i)std::snprintf(line[i],sizeof line[i],"%s",old.line[i]);
        const auto put=[&](int row,const char* fmt,const char* a,const char* b=""){
            std::snprintf(line[row],sizeof line[row],fmt,a,b);
        };
        switch(index){
        case 0:
            put(0,tr("%s STICK TO MOVE","%s GA\305\201KA TO RUCH"),cfg.move(pl));
            if(cfg.physical())put(1,tr("%s STICK UP TO JUMP","%s GA\305\201KA W G\303\223R\304\230 TO SKOK"),cfg.turn(pl));
            else if(cfg.overrides&Layout::Jump)put(1,"%s",tr("JUMP  CUSTOM INPUT","SKOK  W\305\201ASNE USTAWIENIA"));
            else put(1,tr("%s TO JUMP","%s TO SKOK"),w.first);
            if(cfg.overrides&Layout::Crouch)put(2,"%s",tr("CROUCH  CUSTOM INPUT","KUCANIE  W\305\201ASNE USTAWIENIA"));
            else put(2,tr("%s STICK DOWN TO CROUCH","%s GA\305\201KA W D\303\223\305\201 TO KUCANIE"),cfg.turn(pl));
            break;
        case 1:
            if(cfg.overrides&Layout::Use)put(0,"%s",tr("USE  CUSTOM INPUT","INTERAKCJA  W\305\201ASNE USTAWIENIA"));
            else put(0,tr("%s TO PICK UP ITEMS","%s PODNOSI PRZEDMIOTY"),w.grip);
            if(!cfg.physical()&&(cfg.overrides&Layout::Health))put(1,"%s",tr("HEALTH  CUSTOM INPUT","APTECZKA  W\305\201ASNE USTAWIENIA"));
            else put(1,tr("%s TO USE A MEDKIT","%s TO APTECZKA"),cfg.physical()?w.first:w.second);
            put(2,"%s",tr("FOLLOW THE PROMPT ON SCREEN","SPRAWD\305\271 PODPOWIED\305\271 NA EKRANIE"));
            break;
        case 2:
            put(0,tr("HOLD %s TO OPEN THE WHEEL","PRZYTRZYMAJ %s, BY OTWORZY\304\206 KO\305\201O"),w.click);
            if(cfg.motion&&cfg.gaze)put(1,"%s",tr("LOOK AT A SLOT OR MOVE THE GUN HAND","SP\303\223JRZ NA SLOT LUB PORUSZ R\304\230K\304\204 Z BRONI\304\204"));
            else if(cfg.motion)put(1,"%s",tr("MOVE THE GUN HAND TO A SLOT","WSKA\305\273 SLOT R\304\230K\304\204 Z BRONI\304\204"));
            else put(1,tr("PICK WITH THE %s STICK","WYB\303\223R SLOTU  %s GA\305\201KA"),cfg.left?tr("LEFT","LEWA"):tr("RIGHT","PRAWA"));
            put(2,tr("RELEASE TO EQUIP  %s CANCELS","PU\305\232\304\206, BY WYBRA\304\206  %s ANULUJE"),o.click);
            break;
        case 5:
            put(0,tr("%s TO PAUSE","%s TO PAUZA"),o.second);
            put(1,tr("LASER AND %s TO SELECT","WSKA\305\273 LASEREM I NACI\305\232NIJ %s"),w.trigger);
            put(2,tr("%s TO GO BACK","%s TO POWR\303\223T"),w.second);
            break;
        case 3:case 4:case 6:case 7:
            if(disabled){
                put(0,"%s",tr("MANUAL RELOAD IS OFF","R\304\230CZNE PRZE\305\201ADOWANIE WY\305\201\304\204CZONE"));
                if(cfg.swap)put(1,"%s",tr("RESTORE THE ORIGINAL STICK LAYOUT","PRZYWR\303\223\304\206 PIERWOTNY UK\305\201AD GA\305\201EK"));
                else put(1,"%s",index==4?"CenturionManualReload":tr("CHECK THE INPUT SETTINGS IN THE INI","SPRAWD\305\271 USTAWIENIA INPUT W INI"));
                put(2,"%s","ReloadControlLayout");
                put(3,"%s",index==3?"ValkyrieManualReload":index==4?"CenturionCylinderGestures":index==6?"VolkManualReload":"KasimovManualReload");
            }else if(index==4){
                put(0,tr("%s TO OPEN THE CYLINDER","%s OTWIERA B\304\230BEN"),w.second);
                put(2,tr("%s  NEW DRUM BEHIND %s SHOULDER","%s  NOWY B\304\230BEN ZZA %s BARKU"),o.grip,cfg.left?tr("RIGHT","PRAWEGO"):tr("LEFT","LEWEGO"));
            }else{
                put(0,tr("%s TO RELEASE THE MAGAZINE","%s ZWALNIA MAGAZYNEK"),w.second);
                put(1,tr("%s  REACH BEHIND %s SHOULDER","%s  SI\304\230GNIJ ZA %s BARK"),o.grip,cfg.left?tr("RIGHT","PRAWY"):tr("LEFT","LEWY"));
            }
            break;
        }
    }
};
}
