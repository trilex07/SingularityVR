#include "../mirrored_glove.h"
#include "../dual_hand_reference.h"
#include "../weapon_reload_carry.h"
#include "../centurion_physical_polish.h"
#include <cassert>
#include <cstdio>
using namespace mirroredglove;

static const unsigned tmdMap[36]={85,9,10,11,12,23,24,20,17,18,14,13,15,21,16,25,22,19,
    26,51,70,71,72,79,80,76,73,74,82,83,77,84,81,78,75,50};
static const unsigned freeMap[35]={85,51,70,71,72,79,80,76,73,74,82,83,77,84,81,78,75,50,
    9,10,11,12,16,27,23,24,20,17,18,14,15,21,25,22,19};
static Mat Mul(const Mat& a,const Mat& b){Mat r;skeletal::Multiply(r.m,a.m,b.m);return r;}
static Mat Inv(const Mat& a){Mat r;assert(skeletal::Inverse(r.m,a.m));return r;}
static Mat Pose(float yaw,float pitch,float roll,V t,float s=1){
    auto rot=[](int a,int b,float v){Mat m;for(int i=0;i<4;++i)m.m[i][i]=1;
        m.m[a][a]=m.m[b][b]=std::cos(v);m.m[a][b]=std::sin(v);m.m[b][a]=-std::sin(v);return m;};
    Mat r=Mul(Mul(rot(0,1,roll),rot(1,2,pitch)),rot(0,2,yaw));
    for(int i=0;i<3;++i)for(int j=0;j<3;++j)r.m[i][j]*=s;
    r.m[3][0]=t.x;r.m[3][1]=t.y;r.m[3][2]=t.z;return r;
}
static float Det(const Mat& a){const auto& m=a.m;return m[0][0]*(m[1][1]*m[2][2]-m[1][2]*m[2][1])-
    m[0][1]*(m[1][0]*m[2][2]-m[1][2]*m[2][0])+m[0][2]*(m[1][0]*m[2][1]-m[1][1]*m[2][0]);}
static void Near(V a,V b,float e=.01f){assert(armik::Length(a-b)<e);}
static V Mirror(V p,const Plane& q){return p-q.normal*(2*armik::Dot(p-q.point,q.normal));}

int main(){
    static Mat bind[89];assert(armbind::BuildReference(bindassets::tmd,89,bind));
    // The whole method rests on this: partners are mirror images in the reference pose.
    for(unsigned b=0;b<89;++b){
        const int p=Partner(b);
        if(p<0){assert(Side(b)<0);continue;}
        if(b==13||b==27)continue;
        assert(Partner((unsigned)p)==(int)b&&Side(b)==1-Side((unsigned)p));
        const V a=armbind::Position(bind[b]),c=armbind::Position(bind[p]);
        Near(a,{-c.x,c.y,c.z},b==8||b==50?.25f:.15f); // the elbows differ most, 0.22 units
    }
    for(unsigned gun:{5799u,11387u,8297u,11389u,0u})for(int section=0;section<2;++section){
        const unsigned* map=section?freeMap:tmdMap;const int slots=section?35:36;
        const Mat* reference=dualhandreference::Right(gun);assert((gun!=0)==(reference!=nullptr));
        // Two unrelated hand poses with bent fingers.
        Mat now[89];for(auto& m:now)m=bind[0];
        const Mat rightWrist=reference?*reference:Pose(.2f,-.3f,.1f,{-11,-132,12});
        const Mat leftWrist=dualhandreference::Left;
        for(unsigned b=0;b<89;++b)if(Side(b)>=0){
            const bool left=Side(b)==0;const unsigned w=left?9:51;
            if(b==w){now[b]=left?leftWrist:rightWrist;continue;}
            const Mat relative=Mul(bind[b],Inv(bind[w]));
            const float bend=(b==26||b==27||b==85||b==50||b==8)?0.f:.12f*float(b%5);
            now[b]=Mul(Mul(Pose(bend,bend*.5f,0,{}),relative),left?leftWrist:rightWrist);
        }
        float saved[135][4]{},changed[135][4],untouched[135][4];
        for(int s=0;s<slots;++s)armbind::ToGpu(Mul(Inv(bind[map[s]]),now[map[s]]),reinterpret_cast<float(*)[4]>(saved+s*3));
        for(auto& r:changed)for(float& v:r)v=7;
        std::memcpy(untouched,changed,sizeof(changed));
        const Mat local=Pose(.7f,0,0,{310,-205,40},.9f),base=Pose(.1f,.2f,-.1f,{5,3,-2}),
                  gunRide=Pose(-.4f,.3f,.2f,{-20,8,3}),offRide=Pose(.5f,-.2f,.4f,{14,-6,9});
        const Mat submit=Mul(local,base);
        const auto world=[&](unsigned bone,const Mat& ride){return Mul(Mul(now[bone],local),ride);};
        const auto shown=[&](int slot){Mat m;assert(armbind::CurrentJoint(bind[map[slot]],
            reinterpret_cast<const float(*)[4]>(changed+slot*3),m));return Mul(m,submit);};

        Plane grip,worn,open;
        assert(GripPlane(bind,map,slots,saved,local.m,gunRide.m,reference,grip));
        const auto skin=[&](unsigned bone){return reinterpret_cast<const float(*)[4]>(saved+Slot(map,slots,bone)*3);};
        assert(WornPlane(bind[9],skin(9),local.m,offRide.m,worn));
        assert(FreePlane(bind[9],skin(9),local.m,offRide.m,open));
        // The lateral axis of the gun is component X, whatever the ride does.
        V lateral;assert(Axis(Mul(local,gunRide),0,lateral));Near(grip.normal,lateral,.002f);

        assert(Apply(0,map,slots,saved,changed,local.m,base.m,gunRide.m,grip));
        for(int s=0;s<slots;++s)if(Side(map[s])==1)assert(!std::memcmp(changed+s*3,untouched+s*3,48));
        assert(Apply(1,map,slots,saved,changed,local.m,base.m,offRide.m,worn));
        for(int s=0;s<slots;++s){
            const unsigned b=map[s];const bool left=Side(b)==0;
            const Mat& ride=left?gunRide:offRide;const Plane& plane=left?grip:worn;
            const Mat m=shown(s);
            Mat raw;assert(armbind::FromGpu(reinterpret_cast<const float(*)[4]>(changed+s*3),raw));
            assert(Det(raw)>.99f&&Det(raw)<1.01f);            // never inside out, never stretched
            // Every joint is the mirror image of the partner that did this job.
            if(b!=13&&b!=27&&Slot(map,slots,(unsigned)Partner(b))>=0)
                Near(armbind::Position(m),Mirror(armbind::Position(world((unsigned)Partner(b),ride)),plane),.25f);
        }
        // The gauntlet does not move: same wrist, same direction along the arm, same back of the hand.
        const Mat right=shown(Slot(map,slots,51)),was=world(9,offRide);
        Near(armbind::Position(right),armbind::Position(was),.05f);
        V a,c;assert(Axis(right,1,a)&&Axis(was,1,c));Near(a,c,.01f);
        // The two wrist bones have opposite X, so this is the same back of the hand.
        assert(Axis(right,0,a)&&Axis(was,0,c));Near(a,c*-1.f,.01f);
        assert(Axis(right,2,a)&&Axis(was,2,c));Near(a,c*-1.f,.01f);
        // A carried magazine lies in the same palm: its mirror image in the mirrored hand.
        for(auto kind:{weaponreload::Kind::Valkyrie,weaponreload::Kind::Volk,weaponreload::Kind::Kasimov}){
            Mat l,r;assert(weaponcarry::Mount(kind,l)&&weaponcarry::Mount(kind,r,true)&&Det(r)>.99f);
            for(V v:{V{1,2,3},V{-2,5,-7},V{0,0,0}}){
                const auto at=[](V q,const Mat& m){return V{q.x*m.m[0][0]+q.y*m.m[1][0]+q.z*m.m[2][0]+m.m[3][0],
                    q.x*m.m[0][1]+q.y*m.m[1][1]+q.z*m.m[2][1]+m.m[3][1],q.x*m.m[0][2]+q.y*m.m[1][2]+q.z*m.m[2][2]+m.m[3][2]};};
                Near(at({-v.x,v.y,v.z},Mul(r,right)),Mirror(at(v,Mul(l,was)),worn),.1f);
                Near(at({-v.x,v.y,v.z},Mul(centurionphysical::PalmMount(true),right)),
                     Mirror(at(v,Mul(centurionphysical::PalmMount(),was)),worn),.1f);
            }
        }
        const int cup=Slot(map,slots,13);
        if(cup>=0)assert(!std::memcmp(changed+cup*3,changed+Slot(map,slots,9)*3,48));

        // A missing partner or a bad section leaves the palette alone.
        std::memcpy(changed,untouched,sizeof(changed));
        unsigned broken[36];std::memcpy(broken,map,sizeof(unsigned)*slots);broken[Slot(map,slots,51)]=4;
        assert(!Apply(0,broken,slots,saved,changed,local.m,base.m,gunRide.m,grip));
        assert(!Apply(2,map,slots,saved,changed,local.m,base.m,gunRide.m,grip));
        const Mat flat{};assert(!Apply(0,map,slots,saved,changed,local.m,flat.m,gunRide.m,grip));
        assert(!GripPlane(bind,broken,slots,saved,local.m,gunRide.m,dualhandreference::Right(11387),grip));
        assert(!std::memcmp(changed,untouched,sizeof(changed)));
    }
    std::puts("mirrored glove: PASS");
}
