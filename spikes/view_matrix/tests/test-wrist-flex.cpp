#include "../wrist_flex.h"
#include "../trigger_contact.h"
#include <cassert>
#include <cstdio>
int main(){
    triggercontact::State contact;
    assert(contact.Block(1,true,false,false,true));
    contact.Block(0,true,false,false,true);
    assert(contact.Block(.2f,true,true,false,false));
    assert(!contact.Block(.8f,true,true,false,true));
    assert(!contact.Block(.4f,true,true,false,true));
    assert(contact.Block(.8f,false,false,false,true));
    assert(contact.Block(.8f,true,true,false,true));
    assert(!contact.Block(.2f,true,false,false,false));
    for(bool tmd:{true,false})for(int side:{0,1}){
        unsigned map[]={side?51u:9u,side?85u:26u,side?70u:10u};
        float skin[3][3][4]{};
        for(auto& bone:skin)for(int i=0;i<3;++i)bone[i][i]=1;
        float old[3][3][4];memcpy(old,skin,sizeof(old));
        assert(wristflex::Apply(skin,map,3,tmd,side,1.2f));
        assert(!memcmp(old[0],skin[0],sizeof(old[0])));
        assert(!memcmp(old[2],skin[2],sizeof(old[2])));
        assert(memcmp(old[1],skin[1],sizeof(old[1])));
        armbind::Mat bind[90]{},m;
        assert(armbind::BuildReference(tmd?bindassets::tmd:bindassets::noTmd,tmd?89:90,bind));
        assert(armbind::CurrentJoint(bind[map[0]],skin[1],m));
        assert(armik::Length(armbind::Position(m)-armbind::Position(bind[map[0]]))<.001f);
    }
    puts("PASS trigger contact, four forearm palettes, stable wrist pivot and fingers");
}
