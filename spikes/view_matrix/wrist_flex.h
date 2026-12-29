#pragma once
#include "arm_bind.h"
#include "singularity_bind_reference.h"
#include "arm_natural.h"

// Reduce forearm pronation around the animated wrist. The hand, fingers,
// weapon sockets and power emitters continue to use full tracking.
namespace wristflex {
inline bool Twist(const armbind::Mat& wristBind,const armbind::Mat& elbowBind,
                  const float wristSkin[3][4],float roll,armbind::Mat& out,float yaw=0,float pitch=0){
    using namespace armik;
    armbind::Mat wrist,elbow;
    if(!std::isfinite(roll)||!std::isfinite(yaw)||!std::isfinite(pitch)||!armbind::CurrentJoint(wristBind,wristSkin,wrist)||
       !armbind::CurrentJoint(elbowBind,wristSkin,elbow))return false;
    const V w=armbind::Position(wrist);V axis;
    if(!Unit(w-armbind::Position(elbow),axis))return false;
    // Periodic response avoids a discontinuity when roll crosses +/- pi.
    V up;
    if(!Unit(Cross(axis,{wrist.m[0][0],wrist.m[0][1],wrist.m[0][2]}),up))return false;
    const V lateral=Cross(up,axis);
    // Limit total bend and avoid a discontinuity when tracking crosses +/- pi.
    const V rotation=axis*(-.78f*std::sin(roll))+up*(-.46f*std::sin(yaw))+lateral*(-.50f*std::sin(pitch));
    const float a=Length(rotation);
    if(!Unit(rotation,axis))return false;
    const float c=std::cos(a),s=std::sin(a);
    auto rotate=[&](V v){return v*c+Cross(axis,v)*s+axis*(Dot(axis,v)*(1.f-c));};
    V rows[4]={rotate({1,0,0}),rotate({0,1,0}),rotate({0,0,1}),w-rotate(w)};
    armbind::Mat result{};
    for(int i=0;i<4;++i){result.m[i][0]=rows[i].x;result.m[i][1]=rows[i].y;result.m[i][2]=rows[i].z;}
    result.m[3][3]=1;
    if(!armbind::Rigid(result))return false;
    out=result;return true;
}
inline bool Apply(float (*bones)[3][4], const unsigned* map,int slots,bool tmd,int side,float roll,float yaw=0,float pitch=0){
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
    if(slot<0||!Twist(bind.m[wrist],bind.m[wrist-1],bones[slot],roll,delta,yaw,pitch))return false;
    for(int i=0;i<slots;++i)if(map[i]==fore||map[i]==wrist-1)
        skeletal::TransformBone(bones[i],bones[i],delta.m);
    return true;
}
// Only called for the validated 15-slot TMD sleeve. Its transformed elbow
// provides the forearm frame, with the wrist 21.49 units along its bind axis.
inline bool Sleeve(float (*bones)[3][4],const unsigned* map,int slots,float roll,float yaw,float pitch){
    if(!bones||!map||slots!=15||map[2]!=8)return false;
    static const auto& bind=armnatural::TmdBind();
    armbind::Mat delta;
    if(!bind.ready||!Twist(bind.bind[9],bind.bind[8],bones[2],roll,delta,yaw,pitch))return false;
    for(int i=0;i<slots;++i)if(map[i]!=49&&map[i]!=50&&map[i]!=85)
        skeletal::TransformBone(bones[i],bones[i],delta.m);
    return true;
}
}
