#pragma once
#include <optional>

namespace txvr {
// Only the input owner mutates this state. A stick selection stays in
// control until another stick motion or a deliberate ray click.
class ListChoice {
    int stick_{}, highlight_{};
    bool neutral_{}, released_{};
public:
    int highlight()const { return highlight_; }
    std::optional<bool> step(bool visible,float y,int ray,bool trigger,bool select) {
        if(!visible){*this={};return {};}
        const bool centered=y>-.3f && y<.3f;
        if(!neutral_){
            neutral_=centered && !trigger && !select;
            released_=neutral_;
            return {};
        }
        if(y>.6f)stick_=1;
        if(y<-.6f)stick_=2;
        const int pointed=(ray==1 || ray==2)?ray:0;
        highlight_=trigger?pointed:(stick_?stick_:pointed);
        if(!trigger && !select){released_=true;return {};}
        const bool edge=released_;
        released_=false;
        // A missing ray cannot redirect a trigger press to the stick.
        if(!edge || !highlight_)return {};
        return highlight_==1;
    }
};
}
