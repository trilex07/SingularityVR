#define NOMINMAX
#include <windows.h>
#include <d3d9.h>
#include "../singularity_bind_reference.h"
#include "../wrist_equipment_occlusion.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <utility>
int main(){
    // Verify NATIVE wrist axes from the full named reference hierarchy.
    // A PSK child's positive local Y is reflected before native composition.
    for(const auto* refs:{bindassets::noTmd,bindassets::tmd}){
        armbind::Mat bind[90],inverse,elbow,index;
        assert(armbind::BuildReference(refs,refs==bindassets::noTmd?90:89,bind));
        assert(skeletal::Inverse(inverse.m,bind[9].m));
        skeletal::Multiply(elbow.m,bind[8].m,inverse.m); // l_arm_elbow
        skeletal::Multiply(index.m,bind[23].m,inverse.m); // l_index_1
        assert(elbow.m[3][1]>21.f&&index.m[3][1]<-8.f);
        // Left-handed layout: every finger joint of the right hand is the left one with
        // X negated in its own wrist frame, so one authored attachment serves both.
        armbind::Mat rightInverse;
        assert(skeletal::Inverse(rightInverse.m,bind[51].m));
        for(const auto& pair:{std::pair<int,int>{8,50},{10,70},{14,82},{17,73},{23,79}}){
            armbind::Mat l,r;
            skeletal::Multiply(l.m,bind[pair.first].m,inverse.m);
            skeletal::Multiply(r.m,bind[pair.second].m,rightInverse.m);
            assert(std::fabs(l.m[3][0]+r.m[3][0])<.02f&&std::fabs(l.m[3][1]-r.m[3][1])<(pair.first==8?.25f:.02f)&&
                   std::fabs(l.m[3][2]-r.m[3][2])<.02f);
        }
    }
    // The mirrored display keeps its attachment and stays readable: with the text
    // columns reversed, right x up points away from the skin on both wrists.
    for(bool inner:{false,true})for(bool quarter:{false,true}){
        const auto point=[&](bool right,float x,float y){
            if(right)x=1.f-x;
            if(quarter)wristdepth::QuarterTurn(x,y);
            return wristdepth::WornPoint(right,(x-.5f)*.155f,(.5f-y)*.104f,0,.094f,.080f,.01f,inner);
        };
        const auto l0=wristdepth::SurfacePoint(0,0,0,.094f,.080f,.01f,inner);
        const auto lc=point(false,.5f,.5f),rc=point(true,.5f,.5f);
        assert(hipknife::Length(lc-l0)<1e-6f);
        assert(std::fabs(lc.x+rc.x)<1e-6f&&std::fabs(lc.y-rc.y)<1e-6f&&std::fabs(lc.z-rc.z)<1e-6f);
        float facing[2];
        for(int side=0;side<2;++side){
            const auto c=point(side==1,.5f,.5f),a=point(side==1,1.f,.5f)-c,b=point(side==1,.5f,0.f)-c;
            facing[side]=a.y*b.z-a.z*b.y; // the X part of right x up
        }
        assert(std::fabs(facing[0])>1e-4f&&std::fabs(facing[0]+facing[1])<1e-6f);
    }
    // Source wrist-to-elbow length, not its sign in cooked wrist coordinates.
    const float forearmM=bindassets::noTmd[9].pskPosition.y/52.5f;
    assert(forearmM>.40f&&forearmM<.42f);
    assert(std::fabs(bindassets::tmd[9].pskPosition.y-
                     bindassets::noTmd[9].pskPosition.y)<.001f);
    const float length=.155f,width=.104f,centreFromWrist=.080f;
    const float nearEnd=centreFromWrist-length*.5f;
    const float farEnd=centreFromWrist+length*.5f;
    assert(nearEnd>=0.f&&farEnd<forearmM*.5f);
    assert(width<.11f);
    std::printf("PASS source wrist-to-elbow %.1f mm; panel forearm %.1f..%.1f mm, cross-width %.1f mm\n",
                forearmM*1000,nearEnd*1000,farEnd*1000,width*1000);
}
