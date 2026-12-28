#include "../tracked_grip_wrist.h"
#include "../dual_hand_action_pose.h"
#include "../dual_weapon_tmd_policy.h"
#include <cstdio>

static unsigned checks=0,failures=0;
static void Check(bool ok,const char* label){++checks;if(!ok){++failures;std::printf("FAIL %s\n",label);}}
static gloves::Q Euler(float yaw,float pitch,float roll){
    const auto mul=[](gloves::Q a,gloves::Q b){return gloves::Q{
        a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,
        a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};};
    return mul(mul({0,std::sin(yaw/2),0,std::cos(yaw/2)},{std::sin(pitch/2),0,0,std::cos(pitch/2)}),
        {0,0,std::sin(roll/2),std::cos(roll/2)});
}
static gloves::V Forward(gloves::Q q){return gloves::Rotate(q,{0,0,-1});}
static float Degrees(gloves::V a,gloves::V b){
    const float c=gloves::Dot(a,b)/std::sqrt(gloves::Dot(a,a)*gloves::Dot(b,b));
    return std::acos(std::fmax(-1.f,std::fmin(1.f,c)))*57.29578f;
}
static bool Aim(const trackedgrip::SupportLine& line,gloves::Q primary,gloves::V delta,gloves::V& out){
    gloves::V d;gloves::Q q;
    if(!line.Direction(primary,delta,d)||!trackedgrip::SupportOrientation(primary,d,q))return false;
    out=Forward(q);return true;
}
int main(){
    // Real grips: the second hand is below, beside or slightly turned from the barrel.
    for(float yaw:{-2.8f,-.7f,0.f,1.2f,3.1f})for(float pitch:{-.6f,0.f,.5f})for(float roll:{-1.f,0.f,.6f})
    for(gloves::V local:{gloves::V{0,-.06f,-.30f},gloves::V{-.09f,-.03f,-.20f},gloves::V{.05f,.04f,-.12f}}){
        const auto q=Euler(yaw,pitch,roll);const auto delta=gloves::Rotate(q,local);
        trackedgrip::SupportLine line;line.Update(q,delta);gloves::V aim;
        Check(line.valid&&Aim(line,q,delta,aim)&&Degrees(aim,Forward(q))<.1f,"the barrel does not move at the grip");
        // Moving the second hand turns the gun by the same angle.
        const auto level=Euler(yaw,0,0);const auto moved=delta+gloves::Rotate(level,{.06f,0,0});
        const float turn=std::remainder(trackedgrip::SupportLine::Yaw(moved)-trackedgrip::SupportLine::Yaw(delta),6.2831853f);
        if(Aim(line,q,moved,aim))
            Check(std::fabs(std::remainder(trackedgrip::SupportLine::Yaw(aim)-trackedgrip::SupportLine::Yaw(Forward(q))-turn,6.2831853f))<.002f,"the second hand steers");
        else Check(false,"steering available");
        Check(Aim(line,Euler(yaw,pitch,roll+.8f),delta,aim)&&Degrees(aim,Forward(q))<.1f,"rolling the primary wrist does not swing the barrel");
    }
    const auto q=Euler(0,0,0);gloves::V aim;
    // A close grip beside or behind the primary hand must not turn the gun.
    for(gloves::V rear:{gloves::V{-.06f,-.02f,.05f},gloves::V{-.12f,0,0},gloves::V{0,-.02f,-.06f}}){
        trackedgrip::SupportLine line;line.Update(q,rear);
        Check(!line.valid&&!Aim(line,q,rear,aim),"no steering without a usable line");
        const gloves::V front{0,-.05f,-.25f};line.Update(q,front);
        Check(line.valid&&Aim(line,q,front,aim)&&Degrees(aim,Forward(q))<.1f,"steering starts later without a jump");
    }
    trackedgrip::SupportLine line;line.Update(q,{0,0,-.3f});
    Check(Aim(line,q,{.03f,0,-.045f},aim)&&Degrees(aim,Forward(q))<3.f,"touching hands fade to the primary aim");
    Check(!Aim(line,q,{0,0,.3f},aim),"a hand moved behind returns the primary aim");
    Check(!Aim(line,q,{NAN,0,-.3f},aim)&&!Aim(line,{0,0,0,0},{0,0,-.3f},aim),"invalid input refused");
    line.Reset();Check(!line.valid,"release forgets the grip");

    Check(!dualtmd::UseSupportAimVector(true,true,2,true)&&!dualtmd::UseSupportAimVector(true,false,2,true),"pistol keeps the primary aim");
    Check(dualtmd::UseSupportAimVector(true,false,2,false)&&!dualtmd::UseSupportAimVector(true,true,1),"other guns keep their policy");

    dualaction::Context c{true,true,true,true,false,true,false,false,true};
    Check(!dualaction::Eligible(c),"flag OFF: a holstered gun disables both hands");
    c.holsterContinuity=true;
    Check(dualaction::Eligible(c)&&dualaction::SideEligible(false,true,false,true),"the TMD hand stays tracked with a holstered gun");
    Check(!dualaction::SideEligible(false,true,true,true)&&!dualaction::SideEligible(true,true,true,true),"the holstered gun stays on the hip");
    c.nativeAnimation=true;Check(!dualaction::Eligible(c),"native animation still refused");
    std::printf("support line: %u checks %u failures\n",checks,failures);
    return failures?1:0;
}
