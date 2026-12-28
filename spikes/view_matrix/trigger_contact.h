#pragma once
namespace triggercontact {
struct State {
    bool neutral=false, squeeze=false;
    bool Block(float value,bool active,bool available,bool touched,bool startup){
        if(!active){neutral=squeeze=false;return true;}
        if(value<.1f){neutral=true;squeeze=false;}
        // Require an observed neutral position before trusting an intentional
        // squeeze through a missing capacitive sample. Re-arm on release.
        if(neutral&&value>=.65f)squeeze=true;
        return !squeeze&&(available?!touched:startup);
    }
};
}
