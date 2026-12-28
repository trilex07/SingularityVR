#pragma once
#include "arm_bind.h"
#include "singularity_bind_reference.h"

// Reduce forearm pronation around the animated wrist. The hand, fingers,
// weapon sockets and power emitters continue to use full tracking.
namespace wristflex {
inline bool Twist(const armbind::Mat& wristBind,const armbind::Mat& elbowBind,
                  const float wristSkin[3][4],float roll,armbind::Mat& out){
    using namespace armik;
    armbind::Mat wrist,elbow;
    if(!std::isfinite(roll)||!armbind::CurrentJoint(wristBind,wristSkin,wrist)||
       !armbind::CurrentJoint(elbowBind,wristSkin,elbow))return false;
    const V w=armbind::Position(wrist);V axis;
    if(!Unit(w-armbind::Position(elbow),axis))return false;
    // Periodic response avoids a discontinuity when roll crosses +/- pi.
    const float a=-.42f*std::sin(roll),c=std::cos(a),s=std::sin(a);
    auto rotate=[&](V v){return v*c+Cross(axis,v)*s+axis*(Dot(axis,v)*(1.f-c));};
    V rows[4]={rotate({1,0,0}),rotate({0,1,0}),rotate({0,0,1}),w-rotate(w)};
    armbind::Mat result{};
    for(int i=0;i<4;++i){result.m[i][0]=rows[i].x;result.m[i][1]=rows[i].y;result.m[i][2]=rows[i].z;}
    result.m[3][3]=1;
    if(!armbind::Rigid(result))return false;
    out=result;return true;
}
inline bool Apply(float (*bones)[3][4], const unsigned* map,int slots,bool tmd,int side,float roll){
    struct Bind {
        armbind::Mat m[90]{};
        bool valid;
        explicit Bind(bool device):valid(armbind::BuildReference(device?bindassets::tmd:bindassets::noTmd,device?89:90,m)){}
    };
    static const Bind normal(false),device(true);
    const auto& bind=tmd?device:normal;
    if(!bind.valid||!bones||!map||slots<1||slots>45)return false;
    const unsigned wrist=side?51:9,fore=side?85:26;
    int slot=-1;
    for(int i=0;i<slots;++i)if(map[i]==wrist)slot=i;
    armbind::Mat delta;
    if(slot<0||!Twist(bind.m[wrist],bind.m[wrist-1],bones[slot],roll,delta))return false;
    for(int i=0;i<slots;++i)if(map[i]==fore||map[i]==wrist-1)
        skeletal::TransformBone(bones[i],bones[i],delta.m);
    return true;
}
}
